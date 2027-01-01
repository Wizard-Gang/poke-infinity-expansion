// Wrangler's settings. wrangler.jsonc is for local runs only: its name and address belong to no live service,
// so a plain wrangler command can never reach one. live.json holds what makes a deployment the live service.
import { readFileSync } from 'node:fs';

export const localConfig = () => parseJsonc(readFileSync('wrangler.jsonc', 'utf8'));

// wrangler.jsonc: JSON with comments and trailing commas.
export function parseJsonc(text) {
  let out = '';
  for (let i = 0, quoted = false; i < text.length; i++) {
    const c = text[i];
    if (quoted) {
      out += c;
      if (c === '\\') out += text[++i];
      else if (c === '"') quoted = false;
    } else if (c === '/' && text[i + 1] === '/') {
      while (i < text.length && text[i] !== '\n') i++;
      out += '\n';
    } else if (c === '/' && text[i + 1] === '*') {
      i = text.indexOf('*/', i + 2) + 1;
    } else {
      if (c === '"') quoted = true;
      out += c;
    }
  }
  return JSON.parse(out.replace(/,(\s*[}\]])/g, '$1'));
}
