#!/bin/sh
# Prepares a disposable cloud session: the pinned compiler and the locked platform packages.
# Does nothing on a personal machine. A failure is reported and never stops the session.
[ "${CLAUDE_CODE_REMOTE:-}" = true ] || exit 0
root=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$root/build"
as_root() { if [ "$(id -u)" = 0 ]; then "$@"; else sudo "$@"; fi; }
if [ "$(arm-none-eabi-gcc -dumpfullversion 2>/dev/null)" != 13.3.1 ]; then
  if as_root sh "$root/tools/toolchain/linux-x64.sh" >"$root/build/setup-toolchain.log" 2>&1
  then echo 'Compiler ready: GCC 13.3.1.'
  else echo 'Compiler NOT installed, so games cannot be built. See the end of build/setup-toolchain.log.'; fi
fi
if [ ! -d "$root/platform/node_modules" ]; then
  if npm --prefix "$root/platform" ci --ignore-scripts >"$root/build/setup-platform.log" 2>&1
  then echo 'Platform packages ready.'
  else echo 'Platform packages NOT installed. See the end of build/setup-platform.log.'; fi
fi
exit 0
