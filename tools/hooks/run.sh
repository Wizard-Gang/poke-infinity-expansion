#!/bin/sh
# Starts the guard. Without Node it cannot read commands properly, so it refuses anything that looks risky.
if command -v node >/dev/null 2>&1; then exec node "$(dirname "$0")/guard.mjs"; fi
if grep -Eq 'wrangler|cloudflare|ALLOW_PROD|release|publish|push|secret|DELETE'; then
  echo 'Guard: Node is missing, so this command was refused. Install Node 22 or later. See docs/setup.md.' >&2
  exit 2
fi
