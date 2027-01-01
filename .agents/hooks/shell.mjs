// Reads shell commands for the guard. Not a hook itself.
// It throws on text it cannot follow, such as a quote that never closes, and the guard then refuses the command.
const keywords = new Set(['if', 'then', 'else', 'elif', 'while', 'until', 'do', '{', '!', 'coproc']);
// Programs that run the command after them, and their options that take the next word as a value.
const wrappers = {
  exec: '-a', time: '-f -o --format --output', command: '', nohup: '', setsid: '', nice: '-n --adjustment', stdbuf: '-i -o -e --input --output --error',
  env: '-u -C --unset --chdir', caffeinate: '-t -w', timeout: '-k -s --kill-after --signal',
  sudo: '-u -g -h -p -C -T -r -t -D -R -U --user --group --host --prompt --close-from --command-timeout --role --type --chdir --chroot --other-user',
  xargs: '-n -P -I -L -s -d -a -E --max-args --max-procs --replace --max-lines --max-chars --delimiter --arg-file',
  ssh: '-B -b -c -D -E -e -F -I -i -J -L -l -m -O -o -P -p -Q -R -S -W -w',
  parallel: '-j -P -n -N -L -a -S -d -C -I -s -E --jobs --max-procs --max-args --max-replace-args --max-lines --arg-file --sshlogin --slf --sshloginfile ' +
    '--sshdelay --delimiter --colsep --joblog --results --tmpdir --workdir --wd --timeout --delay --retries --halt --halt-on-error --load --memfree --memsuspend ' +
    '--nice --env --tagstring --header --basefile --bf --return --trc --transferfile --tf --block --recstart --recend --max-chars --profile -J --id --semaphorename --st --semaphoretimeout',
};
wrappers.gtimeout = wrappers.timeout;
wrappers.sem = wrappers.parallel;
// These join their words and hand the text to a shell.
const joins = new Set(['ssh', 'parallel', 'sem']);
const optionsOf = Object.fromEntries(Object.entries(wrappers).map(([name, options]) => [name, new Set(options.split(' '))]));
const nameOf = token => token.replace(/^.*\//, '');
const isShell = token => /^(?:ba|z|da)?sh$/.test(nameOf(token));

// Whether an option takes the next word as its value. In a group such as -nu, only the last letter can.
function takesNext(token, options) {
  if (options.has(token)) return true;
  if (!/^-[A-Za-z]+$/.test(token)) return false;
  const at = [...token.slice(1)].findIndex(letter => options.has('-' + letter));
  return at === token.length - 2;
}

const quote = token => "'" + String(token).replaceAll("'", "'\\''") + "'";

// A command arrives as text, or as an argument list from some clients.
export function commandOf(input) {
  const value = input?.command ?? input?.cmd ?? input?.argv;
  if (Array.isArray(value)) return value.map(quote).join(' ');
  return typeof value === 'string' ? value : undefined;
}

// Keywords, leading VAR=value assignments and wrappers such as sudo or timeout do not change which program runs.
function strip(tokens) {
  const env = {};
  let i = 0, joined;
  while (i < tokens.length) {
    const token = tokens[i], assignment = /^([A-Za-z_]\w*)=([\s\S]*)$/.exec(token), wrapper = nameOf(token);
    i++;
    if (assignment) env[assignment[1]] = assignment[2];
    else if (token === 'function') i++;
    else if (token === 'coproc' && keywords.has(tokens[i + 1])) i++; // Its name, which only a compound command can have.
    else if (Object.hasOwn(optionsOf, wrapper)) {
      const skipOptions = () => {
        while (/^-./.test(tokens[i] ?? '')) i += takesNext(tokens[i], optionsOf[wrapper]) ? 2 : 1;
      };
      skipOptions();
      if (/^g?timeout$/.test(wrapper)) i++;
      if (wrapper === 'ssh') {
        i++; // The host. More options can follow it.
        skipOptions();
      }
      if (joins.has(wrapper)) joined ??= { wrapper, words: tokens.slice(i) };
    } else if (!keywords.has(token) && !token.startsWith('-')) {
      i--;
      break;
    }
  }
  return { env, tokens: tokens.slice(i), joined };
}

// What ssh or parallel passes to a shell. Without any, they read commands from their input.
function textsOf({ wrapper, words }) {
  const at = wrapper === 'ssh' ? -1 : words.findIndex(word => /^:::/.test(word));
  if (at < 0) return words.length ? [words.join(' ')] : [];
  const values = words.slice(at).filter(word => !/^:::/.test(word));
  // Each value becomes part of the command, or is a command itself when there is none.
  return at ? [[...words.slice(0, at), ...values.map(quote)].join(' ')] : values;
}
const readsInput = ({ tokens, joined }) => isShell(tokens[0] ?? '') || (!!joined && !joined.words.length);

class Reader {
  at = 0;
  heredocs = [];
  constructor(text, out, seen = new Set()) {
    this.text = text;
    this.out = out;
    this.seen = seen;
    this.line = out.length;
  }

  // One simple command. Text that it hands to a shell is read as commands too.
  add(words) {
    const command = strip(words), [head, ...rest] = command.tokens;
    this.out.push(command);
    for (let i = 0; i < words.length; i++) {
      if (!isShell(words[i])) continue;
      let next = i + 1, runs = false;
      for (; /^[-+]./.test(words[next] ?? ''); next++) {
        if (/^-[A-Za-z]*c/.test(words[next])) runs = true;
        if (/^[-+][A-Za-z]*[oO]|^--(rcfile|init-file)$/.test(words[next])) next++;
      }
      if (runs && words[next]) this.nested(words[next]);
    }
    const split = words.findIndex(word => /^(-[a-z]*S|--split-string)/.test(word));
    if (split > 0 && words.slice(0, split).some(word => nameOf(word) === 'env')) {
      const attached = words[split].replace(/^(-[a-z]*S|--split-string=?)/, '');
      this.nested([attached, ...words.slice(split + 1)].join(' '));
    }
    if (head === 'eval') this.nested(rest.join(' '));
    if (head === 'trap') this.nested(rest.find(word => !word.startsWith('-')) ?? '');
    if (command.joined) for (const text of textsOf(command.joined)) this.nested(text);
    if (nameOf(head ?? '') === 'find') rest.forEach((word, i) => /^-(exec|ok)(dir)?$/.test(word) && this.add(rest.slice(i + 1)));
    return head;
  }

  // The same text can be reached by more than one route, so it is read only once.
  nested(text) {
    if (this.seen.has(text)) return;
    this.seen.add(text);
    new Reader(text, this.out, this.seen).commands();
  }

  // Reads up to the end of the text, or to the bracket that closes a substitution.
  commands(inside = false) {
    let words = [], word = null, redirect = null, depth = 0, cases = 0;
    const endWord = () => {
      if (word === null) return;
      if (redirect === null) words.push(word);
      else if (redirect === '<<<' && (words.some(isShell) || readsInput(strip(words)))) this.nested(word);
      word = redirect = null;
    };
    const endCommand = () => {
      endWord();
      redirect = null;
      const head = words.length ? this.add(words) : null;
      if (head === 'case') cases++;
      if (head === 'esac') cases--;
      words = [];
    };
    const { text } = this;
    while (this.at < text.length) {
      const char = text[this.at], rest = text.slice(this.at, this.at + 3);
      if (char === '#' && word === null) {
        while (this.at < text.length && text[this.at] !== '\n') this.at++;
      } else if (rest.startsWith("$'")) {
        this.at += 2;
        word = (word ?? '') + this.quoted(true);
      } else if (char === "'") {
        this.at++;
        word = (word ?? '') + this.quoted(false);
      } else if (char === '"') {
        this.at++;
        word = (word ?? '') + this.expanded('"');
      } else if (char === '\\') {
        if (text[this.at + 1] !== '\n') word = (word ?? '') + (text[this.at + 1] ?? '');
        this.at += 2;
      } else if (rest.startsWith('$(') || char === '`' || /^[<>]\(/.test(rest)) {
        word = (word ?? '') + this.substitution();
      } else if (rest.startsWith('((') && word === null && words.length === 0 && this.arithmetic(2)) {
        // An arithmetic command, where << is not a heredoc.
      } else if (/^(&>|[<>])/.test(rest)) {
        // A number just before belongs to the redirection.
        if (/^\d+$/.test(word ?? '')) word = null;
        endWord();
        redirect = /^(&>>?|<<<|<<-?|<>|[<>]&|>>|>\||[<>])/.exec(rest)[0];
        this.at += redirect.length;
        if (/^<<-?$/.test(redirect)) {
          this.heredocs.push(this.delimiter(redirect === '<<-'));
          redirect = null;
        }
      } else if (char === '\n') {
        this.at++;
        endCommand();
        this.bodies();
      } else if (/\s/.test(char)) {
        this.at++;
        endWord();
      } else if (';&|()'.includes(char)) {
        this.at++;
        endCommand();
        if (char === '(') depth++;
        else if (char === ')' && depth) depth--;
        else if (char === ')' && inside && !cases) return;
      } else {
        word = (word ?? '') + char;
        this.at++;
      }
    }
    if (inside) throw Error('a substitution never closes');
    endCommand();
    if (this.heredocs.length) throw Error('a heredoc has no text');
  }

  quoted(escapes) {
    let value = '';
    for (; this.at < this.text.length; this.at++) {
      const char = this.text[this.at];
      if (char === "'") {
        this.at++;
        return value;
      }
      value += escapes && char === '\\' ? this.text[++this.at] ?? '' : char;
    }
    throw Error('a quote never closes');
  }

  // Text in double quotes or in a heredoc is data, but its substitutions run.
  expanded(end) {
    let value = '';
    const { text } = this;
    while (this.at < text.length) {
      const char = text[this.at];
      if (char === end) {
        this.at++;
        return value;
      }
      if (char === '\\') {
        value += text[this.at + 1] ?? '';
        this.at += 2;
      } else if (char === '`' || (char === '$' && text[this.at + 1] === '(')) value += this.substitution();
      else {
        value += char;
        this.at++;
      }
    }
    if (end) throw Error('a quote never closes');
    return value;
  }

  substitution() {
    const { text } = this;
    if (text[this.at] === '`') {
      const start = ++this.at;
      while (this.at < text.length && text[this.at] !== '`') this.at += text[this.at] === '\\' ? 2 : 1;
      if (this.at >= text.length) throw Error('a substitution never closes');
      this.nested(text.slice(start, this.at++).replace(/\\([`$\\])/g, '$1'));
    } else if (!text.startsWith('$((', this.at) || !this.arithmetic(3)) {
      this.at += 2;
      this.commands(true);
    }
    return '$()';
  }

  // Skips (( ... )). Returns false when the brackets are nested commands instead.
  arithmetic(length) {
    const { text } = this, start = this.at + length;
    let depth = 2, end = start;
    for (; end < text.length && depth; end++) depth += text[end] === '(' ? 1 : text[end] === ')' ? -1 : 0;
    const inner = text.slice(start, end - 2);
    if (depth || text[end - 2] !== ')' || /[\n;'"#]/.test(inner)) return false;
    new Reader(inner, this.out, this.seen).expanded(null);
    this.at = end;
    return true;
  }

  delimiter(tabs) {
    const { text } = this;
    while (/[ \t]/.test(text[this.at] ?? '')) this.at++;
    const start = this.at;
    let word = '';
    while (this.at < text.length && !/[\s;&|()<>]/.test(text[this.at])) {
      const char = text[this.at++];
      if (char === "'" || char === '"') {
        const close = text.indexOf(char, this.at);
        if (close < 0) throw Error('a quote never closes');
        word += text.slice(this.at, close);
        this.at = close + 1;
      } else word += char === '\\' ? text[this.at++] ?? '' : char;
    }
    if (this.at === start) throw Error('a heredoc has no name');
    return { tabs, word, literal: /['"\\]/.test(text.slice(start, this.at)) };
  }

  // The heredocs of the line that just ended. A body is data, unless a shell on that line reads it.
  bodies() {
    const runs = this.out.slice(this.line).some(readsInput);
    for (const { tabs, word, literal } of this.heredocs.splice(0)) {
      const lines = [];
      for (;;) {
        if (this.at >= this.text.length) throw Error('a heredoc never ends');
        const stop = this.text.indexOf('\n', this.at), end = stop < 0 ? this.text.length : stop;
        const line = this.text.slice(this.at, end).replace(tabs ? /^\t+/ : /^/, '');
        this.at = end + 1;
        if (line === word) break;
        lines.push(line);
      }
      const body = lines.join('\n');
      if (runs) this.nested(body);
      else if (!literal) new Reader(body, this.out, this.seen).expanded(null);
    }
    this.line = this.out.length;
  }
}

export function parse(command) {
  const out = [];
  new Reader(command, out).commands();
  return out;
}
