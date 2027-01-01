// The host's side of a shared battle's move choices, for both seats. A choice waits here until
// the cartridge takes it: a read can miss while the game rewrites its telemetry, so a choice for
// the prompt still open is tried again on the next tick. A choice for an older prompt, or one
// for a prompt that already holds a move, is dropped; a move that is not on offer gets the open
// prompt offered again. The cartridge's mailbox takes one move per prompt, so nothing commits twice.
export function hostChoices(cartridge, offer) {
  const pending = [null, null];
  function settle(seat, state) {
    const want = pending[seat];
    // No reading this time: keep the choice for the next tick.
    if (!want || !state?.battle) return;
    const prompt = state.prompts[seat];
    if (!prompt || prompt.request !== want.request || prompt.chosen) pending[seat] = null;
    else if (!prompt.options.some((o) => o.slot === want.slot)) {
      pending[seat] = null;
      offer(seat, prompt);
    } else if (cartridge.choose(seat, want.request, want.slot)) pending[seat] = null;
  }
  return {
    choose(seat, request, slot, state) {
      if ((seat !== 0 && seat !== 1) || !Number.isInteger(request) || !Number.isInteger(slot)) return;
      pending[seat] = { request, slot };
      settle(seat, state);
    },
    tick(state) {
      settle(0, state);
      settle(1, state);
    },
  };
}

// The World owns the grace period. Only an expired absence is sent to the ROM.
// In a link battle a trainer who drops has this long to come back, and so has one whose game stands
// still (a hidden tab). After that the other wins.
export const RECONNECT_MS = 60_000;
// Closing or reloading the page gives a link battle up at once. Without this it counts as a drop.
export const CLOSING_LOSES = true;

// One game's end of the link cable between two players. The World carries the commands in numbered
// messages, and either end keeps what it sent until the other has it, so nothing is lost when a
// connection drops. A World takes 40 messages a second from a player, of 4096 characters.
const CABLE_GAP_MS = 40, CABLE_ACK_MS = 400, CABLE_RETRY_MS = 3000, CABLE_BEAT_MS = 5000, CABLE_BYTES = 2880;
const joined = (a, b) => { const all = new Uint8Array(a.length + b.length); all.set(a); all.set(b, a.length); return all; };
// `frame()` changes while the game runs. The World hears of that in `live`, at least every five seconds.
export function cableEnd(send, now = Date.now, frame = () => 0) {
  let ring = null, sentAt = 0, movedAt = 0, seen = 0;
  let base = 0, sent = new Uint8Array(), next = 0; // sent[0] is byte `base`; `next` goes out next
  let got = 0, acked = 0, held = new Uint8Array(); // received in order, and what the game has no room for yet
  return {
    plug(cable) { ring = cable; },
    receive({ at: from, ack, bytes }) {
      if (ack > base && ack <= base + sent.length) {
        sent = sent.slice(ack - base);
        base = ack;
        next = Math.max(next, base);
        movedAt = now();
      }
      let data;
      try { data = Uint8Array.from(atob(bytes), c => c.charCodeAt(0)); } catch { return; }
      if (from > got || from + data.length <= got) return; // a gap is sent again
      held = joined(held, data.subarray(got - from));
      got = from + data.length;
      if (ring) held = held.slice(ring.push(held));
    },
    // After a lost connection: everything the other end has not named goes out again.
    resend() { next = base; sentAt = 0; },
    tick() {
      if (!ring) return;
      const t = now(), out = ring.pull();
      if (out.length) sent = joined(sent, out);
      if (held.length) held = held.slice(ring.push(held));
      if (next === base) movedAt = t;
      else if (t - movedAt > CABLE_RETRY_MS) { next = base; movedAt = t; }
      const waiting = base + sent.length - next;
      if (t - sentAt < (waiting ? CABLE_GAP_MS : got === acked ? CABLE_BEAT_MS : CABLE_ACK_MS)) return;
      const at = frame(), live = !!at && at !== seen;
      if (!waiting && got === acked && !live) return;
      const part = sent.subarray(next - base, next - base + CABLE_BYTES);
      if (!send({ at: next, ack: got, bytes: btoa(String.fromCharCode(...part)), ...(live && { live }) })) return;
      if (live) seen = at;
      next += part.length;
      acked = got;
      sentAt = t;
    },
    get counts() { return { out: base + sent.length, in: got }; },
  };
}

export function decision(prompt, option) {
  const { match, seat, request } = prompt;
  return { match, seat, request, type: option.type, arg: option.arg };
}

// A field prompt names moves by slot: the browser has no move names.
export function describeChoices(legal) {
  return legal.entries.map(({ type, arg }) => type === 5 ? "Struggle" : ["", "Move ", "Mega + move ", "Z-Move ", "Switch to "][type] + (arg + 1));
}

const FORFEIT = 6;
const kinds = { 1: 'action', 2: 'replacement' };

// The host's match client for a ROM with HOST_CAP_BATTLE (Round 05). It starts a field
// match, asks LEGAL for each prompt, and sends at most one ACTION per (match, seat, request).
// For a Plaza match it only sends MATCH (and CABLE, against another player), waits for the outcome and sends FINISH. Seats are absolute.
// Its mode is 1 between two players, 3 against an agent and 4 when an agent plays this game too.
//
// link (adapters/emerald/client.js hostLink): send(kind, fields) -> seq, or nothing for a payload
// Deploy refuses; take(seq) -> the decoded reply, or nothing yet; session() -> the decoded session
// or nothing on a missed read. One command is in flight at a time. A reply that never comes is
// sent again under a new seq after retryMs; the ROM answers a second ACTION for the same request
// with 5, and lastAccepted settles whether the first one counted.
//
// Prompts go out through onPrompt(seat, prompt | null) carrying only that seat's own LEGAL list,
// labelled by describe(seat, legal). The guest's copy is relayed as is: it never holds seat 0's
// prompt, build or choice. The timers live here: a prompt left open for promptMs gets the
// LEGAL entry pick() names, through ACTION, like any other choice.
export function matchClient({
  link, match, matchId, rival, field, spot, look = 0, localSide = 0, mode = 3, onCable = () => {}, describe = (seat, legal) => describeChoices(legal), onPrompt = () => {}, onStart = () => {},
  onEnd = () => {}, now = Date.now, promptMs = 60000, retryMs = 1500, attempts = 8,
  pick = (legal) => legal.entries[0],
}) {
  const trace = [];
  const queue = [];
  const seats = [0, 1].map(() => ({ request: 0, legal: null, deadline: 0, choice: null, accepted: 0 }));
  let inflight = null,
    phase = 'setup',
    session = null,
    outcome = null,
    stopping = null,
    forfeitSeat = null,
    pausedAt = null,
    done = null;

  const enqueue = (kind, fields, then, still = () => true) => queue.push({ kind, fields, then, still, tries: 0 });
  function finish(result) {
    if (done) return;
    done = result;
    phase = 'done';
    queue.length = 0;
    inflight = null;
    for (const seat of [0, 1]) if (seats[seat].request) onPrompt(seat, null);
    onEnd(result);
  }
  const fail = (error) => finish({ error, outcome: null, ranked: false });

  function send(c, t) {
    const seq = link.send(c.kind, c.fields);
    if (!seq) return fail('Refused ' + c.kind + ' before sending.');
    c.seq = seq;
    c.at = t;
    c.tries++;
    inflight = c;
  }
  function pump(t) {
    if (inflight) {
      const reply = link.take(inflight.seq);
      if (reply?.seq !== inflight.seq) {
        if (t - inflight.at < retryMs) return;
        if (inflight.tries >= attempts) return fail('The host game stopped answering.');
        return send(inflight, t);
      }
      const c = inflight;
      inflight = null;
      if (!reply.status) {
        const echo = { match: ['matchId', 'mode', 'localSide'], fieldStart: ['matchId', 'mode', 'localSide'],
          legal: ['matchId', 'requestId', 'seat'], action: ['matchId', 'requestId', 'seat', 'type', 'arg'],
          finish: ['matchId', 'outcome'], abort: [], cable: [], gone: ['matchId'] }[c.kind];
        if (echo.some(key => reply[key] !== c.fields[key]) ||
            (c.kind === 'action' && reply.target !== 0) ||
            (c.kind === 'abort' && reply.matchId && reply.matchId !== matchId))
          return fail('The host game answered a different ' + c.kind + '.');
      }
      trace.push(entry(c, reply));
      c.then(reply, c.tries > 1);
      if (done) return;
    }
    while (!inflight && queue.length) {
      const c = queue.shift();
      if (c.still()) send(c, t);
      if (done) return;
    }
  }
  function entry(c, reply) {
    const f = c.kind === start ? { matchId, mode: c.fields.mode, localSide } : { ...c.fields };
    return { seq: reply.seq, command: c.kind.toUpperCase(), ...f, status: reply.status, tries: c.tries };
  }

  // A field match imports only the remote lead and asks for every choice. A Plaza match hands the
  // rival's team over and opens no prompts: the game plays it and this waits for the outcome.
  // Both starts can answer 3 on retry, so check the session before treating a lost reply as success.
  const start = field ? 'fieldStart' : 'match';
  const fields = field ? { ...field, matchId, localSide } : { matchId, mode, localSide, look, rival, ...(spot !== undefined && { spot }) };
  const ourSession = s => s?.exhibition === 2 && s.matchId === matchId && Boolean(s.field) === Boolean(field) &&
    s.mode === fields.mode && s.localSide === localSide;
  enqueue(start, fields, (r, retried) => {
    const ours = ourSession(session);
    if (r.status && !(retried && r.status === 3 && ours)) return fail('START refused (' + r.status + ').');
    phase = 'battle';
    // Two players: their games are joined by a link cable, which MATCH has plugged in.
    if (!field && mode === 1) enqueue('cable', {}, r => r.status ? fail('CABLE refused (' + r.status + ').') : onCable(r));
    onStart(r.status ? null : r);
    if (stopping) stop(stopping);
  });

  function prompt(seat) {
    const s = seats[seat];
    if (seat === forfeitSeat || !s.request || !s.legal || s.choice || s.accepted === s.request) return null;
    const labels = describe(seat, s.legal);
    return {
      match, seat, request: s.request, kind: kinds[s.legal.kind], turn: s.legal.turn, deadline: s.deadline,
      options: s.legal.entries.map((e, i) => ({ type: e.type, arg: e.arg, label: labels[i] ?? 'Choice ' + (i + 1),
        ...(e.score && { score: e.score }) })),
    };
  }
  function onLegal(seat, request, r) {
    const s = seats[seat];
    // 5: the request closed before LEGAL ran; the next session read opens the new one.
    if (s.request !== request || s.choice || outcome) return;
    if (r.status) {
      if (r.status === 5) { s.request = 0; return; }
      return fail('LEGAL refused (' + r.status + ').');
    }
    const row = session.prompts[seat];
    if (field && (r.kind !== 1 || r.flags || r.active !== (fields.mode === 2 ? seat : 0) ||
        r.entries.some(e => e.type !== 1 && e.type !== 5))) return fail('Invalid field choices.');
    if (row.kind !== r.kind || row.count !== r.entries.length || row.flags !== r.flags || row.active !== r.active)
      return fail('LEGAL disagrees with the open prompt.');
    s.legal = r;
    if (!s.choice) onPrompt(seat, prompt(seat));
  }
  function submit(seat, choice, why) {
    const s = seats[seat], request = s.request;
    s.choice = why;
    enqueue('action', { matchId, requestId: request, seat, type: choice.type, arg: choice.arg }, (r) => {
      if (s.request !== request) return;
      if (!r.status) s.accepted = request;
      else if (r.status === 4) {
        // Not in this request's list: the prompt stays open; offer it again.
        s.choice = null;
        onPrompt(seat, prompt(seat));
      } else if (r.status === 5) {
        if (session.lastAccepted[seat] === request) s.accepted = request;
        else s.request = 0; // Re-read LEGAL if still open on the next snapshot.
      } else fail('ACTION refused (' + r.status + ').');
    }, () => s.request === request && !done);
    onPrompt(seat, null);
  }

  // A decision from a player, an agent or the relay. Returns '' once queued, else why not.
  // The guest's relay must pass seat 1; nothing a peer sends can act for seat 0.
  function choose(seat, d) {
    const s = seats[seat];
    if (phase !== 'battle' || pausedAt !== null || done || stopping || outcome || seat === forfeitSeat) return 'No battle is running.';
    if ((seat !== 0 && seat !== 1) || d?.seat !== seat || d.match !== match || (d.target ?? 0) !== 0) return 'That choice is for another match.';
    if (!s?.request || d.request !== s.request) return 'That prompt is closed.';
    if (s.choice || s.accepted === s.request) return 'This prompt already has a choice.';
    if (d.type === FORFEIT && d.arg === 0) {
      submit(seat, { type: FORFEIT, arg: 0 }, 'forfeit');
      return '';
    }
    if (!s.legal?.entries.some((e) => e.type === d.type && e.arg === d.arg)) return 'That choice is not on offer.';
    submit(seat, { type: d.type, arg: d.arg }, 'player');
    return '';
  }

  // Ends the match with no outcome reported: ABORT, after a forfeit if the battle is running
  // (ABORT in battle gives 3). Before START it only clears what was staged.
  function stop(why = 'stopped') {
    if (done) return;
    stopping = why;
    if (phase === 'setup') {
      queue.length = 0;
      if (inflight?.kind !== start) {
        if (field) finish({ outcome: null, ranked: false, reason: stopping });
        else abort(0, 1);
      }
      return;
    }
    if (outcome && inflight?.kind !== 'finish') {
      queue.length = 0;
      abort();
    }
  }
  function abort(id = matchId, reason = 2) {
    if (inflight?.kind === 'abort') return;
    enqueue('abort', { matchId: id, reason }, r => {
      if (r.status) return fail('ABORT refused (' + r.status + ').');
      finish({ outcome: null, ranked: false, reason: stopping });
    });
  }
  // The other player of a link battle is not coming back. The game says so and ends the match, and
  // its outcome comes as after any battle. It refuses once the match is over, which is as good.
  const gone = () => { if (!done) enqueue('gone', { matchId }, () => {}); };
  function report(o) {
    enqueue('finish', { matchId, outcome: o.outcome }, r => {
      // A lost FINISH followed by a refusal cannot prove that the match
      // ended normally. Never rank a reset or an unacknowledged outcome.
      if (r.status) return fail('FINISH refused (' + r.status + ').');
      finish({ outcome: r.outcome, endReason: o.endReason, ranked: true });
    });
  }
  function absent(seat) {
    if (done || outcome || (seat !== 0 && seat !== 1)) return;
    forfeitSeat = seat;
    onPrompt(seat, null);
  }
  function pause() {
    pausedAt ??= now();
  }
  function resume() {
    if (pausedAt !== null) {
      const delta = now() - pausedAt;
      if (inflight) inflight.at += delta;
      for (const s of seats) if (s.request) s.deadline += delta;
      pausedAt = null;
    }
    for (const seat of [0, 1]) onPrompt(seat, prompt(seat));
  }
  function tick(t = now()) {
    if (done || pausedAt !== null) return;
    const s = link.session();
    if (s) session = s;
    if (phase === 'battle' && s) {
      if (!ourSession(s)) {
        if (!queue.length && !inflight) fail('The match is no longer active on the host game.');
      } else if (s.outcome && !outcome) {
        outcome = s.outcome;
        for (const seat of [0, 1]) if (seats[seat].request) onPrompt(seat, null), (seats[seat].request = 0);
        queue.splice(0, queue.length, ...queue.filter((c) => c.kind !== 'legal' && c.kind !== 'action'));
        if (stopping) abort();
        else report(outcome);
      } else if (stopping && !s.inBattle && !outcome) {
        queue.length = 0;
        abort();
      } else if (!outcome) {
        for (const seat of [0, 1]) {
          const me = seats[seat];
          const open = s.prompts[seat]?.requestId ?? 0;
          if (field && open && !(s.seatsAlive & (1 << seat))) return fail('Field prompt for a fainted lead.');
          if (open !== me.request) {
            const was = me.request;
            Object.assign(me, { request: open, legal: null, choice: null, deadline: t + promptMs });
            if (was) onPrompt(seat, null);
            if (open) enqueue('legal', { matchId, requestId: open, seat }, (r) => onLegal(seat, open, r), () => me.request === open && !me.choice);
          }
          if (!open || me.choice || me.accepted === open) continue;
          if (seat === forfeitSeat || stopping) submit(seat, { type: FORFEIT, arg: 0 }, 'forfeit');
          else if (me.legal && t >= me.deadline) submit(seat, pick(me.legal), 'timeout');
        }
      }
    }
    pump(t);
  }

  return {
    tick(t) {
      try { tick(t); }
      catch (error) { fail(error.message); }
    },
    choose, stop, absent, gone, pause, resume, trace,
    get done() { return done; },
    get phase() { return phase; },
    prompt,
  };
}
