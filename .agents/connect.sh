#!/bin/sh
# Connects one client to the shared hooks, settings and skills in .agents/ for this worktree.
# Clients read hooks only from their own folder, so this writes ignored copies there. It changes
# no tracked file, never overwrites a different file and can run again at any time.
root=$(cd "$(dirname "$0")/.." && pwd) || exit 1
failed=0
place() {
  if [ ! -e "$root/$2" ]; then
    { mkdir -p "$(dirname "$root/$2")" && cp "$root/.agents/clients/$1" "$root/$2" && echo "Wrote $2."; } || failed=1
  elif cmp -s "$root/.agents/clients/$1" "$root/$2"; then echo "$2 is current."
  else
    echo "$2 differs from .agents/clients/$1 and was left alone. Compare them, remove it and run this again." >&2
    failed=1
  fi
}
case "${1:-}" in
  claude)
    place claude-settings.json .claude/settings.json
    # Codex finds .agents/skills itself. Claude Code needs a link per skill.
    mkdir -p "$root/.claude/skills" || failed=1
    for skill in "$root"/.agents/skills/*/; do
      name=$(basename "$skill")
      [ -e "$root/.claude/skills/$name" ] || ln -s "../../.agents/skills/$name" "$root/.claude/skills/$name" || failed=1
    done ;;
  codex)
    place codex-hooks.json .codex/hooks.json
    place codex-config.toml .codex/config.toml
    echo 'Trust this project in Codex, then approve the hooks once with /hooks.' ;;
  *) echo 'Usage: sh .agents/connect.sh claude|codex' >&2; exit 2 ;;
esac
[ "$failed" = 0 ] || exit 1
echo 'Restart the client. Then ask it to run: ALLOW_PROD=1 true'
echo 'The guard is on when that command is refused.'
