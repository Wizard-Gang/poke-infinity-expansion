"""Second launch agent. Own the lock through Docker and stop at the local review state."""
import fcntl
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))
from watch import Backoff, api, require, save, validate


def consume(root, process, now, get=api):
    trust = json.loads((root / 'trust.json').read_text())
    if not trust.get('build_enabled'):
        return
    folder = root / 'requests'
    folder.mkdir(mode=0o700, exist_ok=True)
    state = json.loads((root / 'status.json').read_text())
    for key, item in state['candidates'].items():
        if not re.fullmatch('[1-9][0-9]*-1', key) or item.get('state') != 'awaiting verification':
            continue
        path = folder / (key + '.json')
        old = json.loads(path.read_text()) if path.exists() else {}
        if old.get('state') == 'building':
            save(path, dict(old, state='interrupted; inspect before retry'))
            continue
        if old.get('state') not in (None, 'retry') or old.get('retry_after', 0) > now:
            continue
        if state.get('status') != 'ok':
            return
        # Re-read authoritative data before Docker. Never take a command or path from GitHub.
        try:
            run = get('actions/runs/' + key.split('-')[0])
            fresh = validate(run, trust, get)
            require(key == str(fresh['run']) + '-1' and fresh['run'] > trust['after']
                    and fresh['action'] == 'prepare'
                    and dict(fresh, state='awaiting verification') == item, 'Stale request')
        except Backoff as err:
            save(path, dict(state='retry', retry_after=err.args[0], upload_enabled=False))
            return
        except (OSError, subprocess.SubprocessError):
            save(path, dict(state='retry', retry_after=now + 900, upload_enabled=False))
            return
        except (ValueError, KeyError, TypeError, IndexError):
            save(path, dict(state='invalidated', request=key, updated=now, upload_enabled=False))
            continue

        # The adapter records building before Docker. Pass only the already checked identity.
        process(key, item, folder, validate=lambda request, queued: fresh['sha'])
        return  # Recheck preparation-only mode and configuration between builds.


def main():
    import worker92  # Installed, reviewed Mac adapter. Never imported from the candidate.
    os.umask(0o077)
    with (ROOT / '.worker.lock').open('a') as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            return
        consume(ROOT, worker92.process, int(time.time()))


if __name__ == '__main__':
    main()
