// Sign-in on the page (ADR-001). Every account step happens here, before any cartridge loads and
// beside the game afterwards. The cartridge never sees a session, a passkey or a link code.
import * as player from './account.js';

export const linkValue = (text) => String(text).toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 8);
export const trainerName = (text) => String(text).replace(/[^A-Za-z0-9]/g, '').slice(0, 7);
const linkPattern = /^[2-9A-HJ-NP-Z]{8}$/;
const busyText = {
  passkey: 'Waiting for your passkey…',
  new: 'Creating your passkey…',
  link: 'Checking the code…',
  device: 'Opening your trainer…',
  name: 'Opening your trainer…',
};

// Resolves with { account, keyed } once this device holds a trainer session. A device that is
// already signed in goes straight on. Agent consoles (?agent=1) have no authenticator, so they
// keep or mint a cookie trainer without a screen.
export async function signIn({ ui, account = player, agent = false }) {
  const current = await account.session();
  if (current?.account) return current;
  if (agent) {
    await account.startSession();
    return account.session();
  }
  // Only a local dev server lets anyone in by trainer name (scripts/local-login.js).
  ui.open({ passkeys: account.passkeySupported(), ...(current?.names && { names: true }) });
  for (;;) {
    const { action, code, name } = await ui.choice();
    if (!busyText[action]) continue;
    if (action === 'link' && !linkPattern.test(linkValue(code))) {
      ui.status('A link code has 8 letters and numbers, like 4F7K-92QX.');
      continue;
    }
    ui.busy(true, busyText[action]);
    try {
      // A new trainer exists only once its passkey is saved: the server mints the account in
      // passkeys/verify, so a canceled prompt leaves nothing behind.
      if (action === 'passkey') await account.usePasskey('login', null);
      else if (action === 'new') await account.usePasskey('register', null);
      else if (action === 'link') await account.useLinkCode(linkValue(code), null);
      else await account.startSession(action === 'name' ? trainerName(name) : undefined);
      const result = await account.session();
      if (!result?.account) throw Error('Sign-in did not finish. Please try again.');
      ui.close();
      return result;
    } catch (error) {
      ui.busy(false);
      ui.status(account.authError(error));
    }
  }
}

// The sign-in screen in index.html (#signin).
export function signInScreen(root) {
  const $ = (name) => root.querySelector('[data-signin="' + name + '"]');
  const controls = () => root.querySelectorAll('button, input');
  let pick;
  const choose = (action, extra = {}) => pick?.({ action, ...extra });
  $('passkey').onclick = () => choose('passkey');
  $('new').onclick = () => choose('new');
  $('device').onclick = () => choose('device');
  $('linkForm').onsubmit = (event) => {
    event.preventDefault();
    choose('link', { code: $('code').value });
  };
  $('nameForm').onsubmit = (event) => {
    event.preventDefault();
    choose('name', { name: $('name').value });
  };
  $('code').oninput = () => {
    const value = linkValue($('code').value);
    $('code').value = value.length > 4 ? value.slice(0, 4) + '-' + value.slice(4) : value;
  };
  return {
    open({ passkeys, names = false }) {
      $('nameForm').hidden = !names;
      $('passkey').hidden = $('new').hidden = !passkeys;
      $('noPasskeys').hidden = passkeys;
      $('device').classList.toggle('primary', !passkeys);
      root.hidden = false;
      (names ? $('name') : passkeys ? $('passkey') : $('device')).focus();
    },
    choice: () => new Promise((resolve) => { pick = resolve; }),
    busy(on, text = '') {
      for (const node of controls()) node.disabled = on;
      root.setAttribute('aria-busy', String(on));
      $('status').textContent = text;
    },
    status(text) {
      $('status').textContent = text;
    },
    close() {
      $('code').value = '';
      root.hidden = true;
    },
  };
}

// The trainer panel beside the game: protect the trainer, link a device, sign out. Every step
// first saves the running game, because a passkey can open another trainer and signing out ends
// this one. Opening another trainer reloads the page, which boots that trainer's save.
export function trainerPanel({ root, current, save, leave, notify, account = player, confirm = globalThis.confirm, reload = () => location.reload() }) {
  const $ = (name) => root.querySelector('[data-trainer="' + name + '"]');
  let codeTimer, working = false;
  const switched = Error('Opening another trainer');

  function refresh() {
    const { keyed } = current();
    $('state').textContent = keyed
      ? 'This trainer is protected with a passkey. Sign in with it on any device.'
      : 'This trainer has no passkey yet. Clearing this browser’s data would lose it.';
    $('protect').textContent = keyed ? 'Add another passkey' : 'Protect with a passkey';
    $('protect').hidden = !account.passkeySupported();
  }
  function showCode(code, seconds) {
    clearInterval(codeTimer);
    const end = Date.now() + seconds * 1000;
    const tick = () => {
      const left = Math.ceil((end - Date.now()) / 1000);
      if (left <= 0) {
        clearInterval(codeTimer);
        $('code').hidden = true;
        return;
      }
      $('code').textContent = code.slice(0, 4) + '-' + code.slice(4) + ' · works for ' +
        Math.floor(left / 60) + ':' + String(left % 60).padStart(2, '0');
    };
    $('code').hidden = false;
    tick();
    codeTimer = setInterval(tick, 1000);
  }
  // Confirm this device with the trainer's passkey. A passkey for another trainer opens that one.
  async function confirmHere() {
    const { account: id } = current();
    const result = await account.usePasskey('login', id);
    if (result.account !== id) {
      notify('Opening that trainer…');
      reload();
      throw switched;
    }
  }
  async function step(label, operation) {
    if (working) return;
    working = true;
    for (const node of root.querySelectorAll('button')) node.disabled = true;
    $('status').textContent = label;
    try {
      await save();
      await operation();
      $('status').textContent = '';
    } catch (error) {
      $('status').textContent = error === switched ? '' : account.authError(error);
    } finally {
      working = false;
      for (const node of root.querySelectorAll('button')) node.disabled = false;
      refresh();
    }
  }

  $('protect').onclick = () => step('Waiting for your passkey…', async () => {
    const me = current();
    try {
      await account.usePasskey('register', me.account);
    } catch (error) {
      // A keyed trainer adds a passkey only from a device that just used one.
      if (error.status !== 403) throw error;
      await confirmHere();
      await account.usePasskey('register', me.account);
    }
    me.keyed = true;
    notify('Passkey saved.');
  });
  $('link').onclick = () => step('Getting a link code…', async () => {
    let link;
    try {
      link = await account.linkCode(current().account);
    } catch (error) {
      if (error.status !== 403 || !account.passkeySupported()) throw error;
      await confirmHere();
      link = await account.linkCode(current().account);
    }
    if (!linkPattern.test(link.code) || !(link.seconds > 0)) throw Error('Could not get a link code.');
    showCode(link.code, link.seconds);
  });
  $('signOut').onclick = () => {
    if (!current().keyed && !confirm('This trainer has no passkey, so signing out loses it for good. Sign out anyway?')) return;
    void step('Saving your trainer…', async () => {
      await account.logout(current().account);
      leave();
      reload();
    });
  };
  refresh();
  return { refresh };
}
