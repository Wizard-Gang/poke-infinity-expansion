export async function api(path, account, options = {}) {
  const response = await fetch('/api/v1/' + path, {
    ...options,
    cache: 'no-store',
    signal: AbortSignal.timeout(15000),
    headers: { 'X-Game': 'wizardgang-v1', 'X-Profile': account || 'local', ...options.headers },
  });
  if (!response.ok && response.status !== 304) {
    const data = await response.json().catch(() => ({}));
    const error = Error(data.error || 'Could not reach the player service.');
    error.status = response.status;
    throw error;
  }
  return response;
}
async function post(path, account, data = {}) {
  return (
    await api(path, account, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(data),
    })
  ).json();
}
// The page signs in before any cartridge loads (ADR-001). A passkey or link code opens a trainer;
// a device without passkeys can mint a trainer that lives only in this browser's cookie.
export const session = async () => (await api('session')).json();
export const startSession = (name) => post('session', null, name ? { name } : {});
export const logout = (account) => post('logout', account);

// NEW GAME uses the low and high halves as Trainer ID and Secret ID.
export async function trainerId(id) {
  const digest = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(id));
  return new DataView(digest).getUint32(0, true) || 1;
}

export const passkeySupported = () => !!window.SimpleWebAuthnBrowser?.browserSupportsWebAuthn();
export async function usePasskey(operation, account, { signal, remaining } = {}) {
  const provider = window.SimpleWebAuthnBrowser;
  if (!passkeySupported()) throw Error('This browser cannot use passkeys. Use a link code instead.');
  const optionsJSON = await post('passkeys/options', account, { operation });
  // With a time budget, reserve one full verification request and five seconds for the reply.
  signal?.throwIfAborted();
  const budget = remaining && Math.floor(remaining() - 20000);
  if (remaining && budget <= 0) throw new DOMException('Passkey timed out.', 'TimeoutError');
  if (remaining) optionsJSON.timeout = Math.min(optionsJSON.timeout ?? budget, budget);
  const cancel = () => provider.WebAuthnAbortService?.cancelCeremony();
  const timer = remaining && setTimeout(cancel, budget);
  signal?.addEventListener('abort', cancel, { once: true });
  let credential;
  try {
    credential = operation === 'register'
      ? await provider.startRegistration({ optionsJSON })
      : await provider.startAuthentication({ optionsJSON });
  } finally {
    clearTimeout(timer);
    signal?.removeEventListener('abort', cancel);
  }
  signal?.throwIfAborted();
  if (remaining && remaining() < 20000) throw new DOMException('Passkey timed out.', 'TimeoutError');
  return post('passkeys/verify', account, credential);
}

// A link code moves this device's trainer to another device, which types it on its sign-in screen.
export const linkCode = (account) => post('link/start', account);
export const useLinkCode = (code, account) => post('link/verify', account, { code });

export const authError = (error) =>
  error.name === 'NotAllowedError' ? 'Passkey cancelled. You can try again.' : error.message;
