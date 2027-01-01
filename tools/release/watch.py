"""Read-only Mac preparation queue. Install outside checkouts beside the local builder."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import time

ROOT = Path(__file__).resolve().parent
REPO = 'Wizard-Gang/poke-infinity-expansion'
REPO_ID = 1520818646
WORKFLOW = '.github/workflows/release.yml'
PINS = (WORKFLOW, 'tools/governance/release.mjs', 'tools/governance/freeze.mjs',
        'tools/governance/api.mjs', 'tools/governance/policy.mjs', 'tools/governance/audit.mjs',
        'tools/release/record.mjs', 'tools/governance/tag-plan.mjs',
        '.github/main.ruleset.json', '.github/commit.ruleset.json',
        '.github/privacy.ruleset.json', '.github/tags.ruleset.json')
RUNS = 'actions/workflows/470782671/runs'
SHA = r'[0-9a-f]{40}'
# Branch, root and two subtrees, jobs, issue, up to two comparisons and two check runs.
VALIDATION = 1 + 3 + 1 + 1 + 2 + 2
PAIR = VALIDATION * 2 + 1  # The builder also reads the run by ID.
FLOOR = 3
RECEIPT = re.compile(r'Frozen (prepare|noop) ([1-9][0-9]{0,3}) (' + SHA + r') ([0-9a-f]{64}) (\S+)')
VERSION = r'v(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)'


class Backoff(Exception):
    pass


def require(value, reason):
    if not value:
        raise ValueError(reason)


def save(path, data):
    tmp = path.with_suffix('.tmp')
    tmp.write_text(json.dumps(data, indent=2) + '\n')
    tmp.replace(path)


def api(path):
    # Public GETs only. No token, redirect, shell or listener.
    result = subprocess.run(['/usr/bin/curl', '-q', '-sS', '--max-time', '25', '--proto', '=https',
                             '-D', '-', 'https://api.github.com/repos/' + REPO + '/' + path],
                            check=True, capture_output=True)
    body = result.stdout
    while body.startswith(b'HTTP/'):
        raw, body = body.split(b'\r\n\r\n', 1)
    lines = raw.decode('latin1').splitlines()
    code = int(lines[0].split()[1])
    headers = {k.lower(): v.strip() for k, v in (s.split(':', 1) for s in lines[1:] if ':' in s)}
    remaining = int(headers.get('x-ratelimit-remaining', 0))
    if code in (403, 429) or remaining < FLOOR:
        now = int(time.time())
        raise Backoff(max(now + int(headers.get('retry-after', 60)),
                          int(headers.get('x-ratelimit-reset', now + 60)) + 5))
    if code in (404, 410) and path.startswith('issues/'):
        raise ValueError('Release issue unavailable')
    if code != 200:
        raise OSError('GitHub HTTP ' + str(code))
    data = json.loads(body)
    now = int(time.time())
    reset = max(now + 60, int(headers.get('x-ratelimit-reset', now + 60)) + 5)
    if path.startswith(RUNS + '?'):
        # Spread spare reads across this window. Leave two attempts when possible.
        spare = remaining - (2 * PAIR + 1 + FLOOR)
        delay = max(60, min(300, (reset - now) // max(1, spare)))
        if remaining < PAIR + FLOOR:
            delay = reset - now
        data.update(poll_delay=delay, remaining=remaining, reset=reset)
    elif re.fullmatch(r'actions/runs/[0-9]+', path) and remaining < VALIDATION + FLOOR:
        # Other clients on the same network may have consumed the reserve.
        raise Backoff(reset)
    return data


def candidate(run, owner):
    return (type(owner) is int and owner > 0 and type(run.get('id')) is int and run['id'] > 0
            and run.get('run_attempt') == 1 and run.get('event') == 'workflow_dispatch'
            and run.get('head_branch') == 'main' and run.get('status') == 'completed'
            and run.get('conclusion') == 'success' and run.get('workflow_id') == 470782671
            and run.get('path') == WORKFLOW and re.fullmatch(SHA, run.get('head_sha', ''))
            and all((run.get(k) or {}).get('id') == owner for k in ('actor', 'triggering_actor'))
            and all((run.get(k) or {}).get('id') == REPO_ID and run[k]['full_name'] == REPO
                    for k in ('repository', 'head_repository')))


def validate(run, trust, get):
    require(candidate(run, trust['owner']), 'Untrusted run')
    tip = run['head_sha']
    require(get('branches/main')['protected'], 'Unprotected branch')
    # Pin the workflow and its preparation code to the independently installed copies.
    root = get('git/trees/' + tip)
    require(root['truncated'] is False, 'Incomplete root tree')
    trees = {entry['path']: entry['sha'] for entry in root['tree'] if entry['type'] == 'tree'}
    blobs = {}
    for folder in ('.github', 'tools'):
        tree = trees[folder]
        require(re.fullmatch(SHA, tree), 'Invalid tree ID')
        listing = get('git/trees/' + tree + '?recursive=1')
        require(listing['truncated'] is False, 'Incomplete subtree')
        for entry in listing['tree']:
            if entry['type'] == 'blob' and entry['mode'] in ('100644', '100755'):
                blobs[folder + '/' + entry['path']] = entry['sha']
    for path in PINS:
        require(path in blobs and blobs[path] == trust['blobs'][path], 'Untrusted code')
    jobs = get('actions/runs/' + str(run['id']) + '/attempts/1/jobs?per_page=100')
    require(jobs['total_count'] == len(jobs['jobs']) == 2 and all(
        j['run_id'] == run['id'] and j['head_sha'] == tip and j['conclusion'] == 'success'
        for j in jobs['jobs']), 'Incomplete preparation')
    receipts = [RECEIPT.fullmatch(j['name']) for j in jobs['jobs'] if j['name'].startswith('Frozen ')]
    require(len(receipts) == 1 and receipts[0], 'Missing receipt')
    action, number, sha, digest, live = receipts[0].groups()
    require(live == trust['live'] and re.fullmatch(r'live-[0-9a-f]{16}|' + VERSION, live), 'Live record changed')
    issue = get('issues/' + number)
    prefix = f'[ID-{int(number):04d}] [RELEASE] '
    title = issue['title']
    version = title[len(prefix):]
    require(issue['number'] == int(number) and 'pull_request' not in issue and issue['state'] == 'open'
            and title.startswith(prefix) and re.fullmatch(VERSION, version)
            and [a['id'] for a in issue['assignees']] == [trust['owner']]
            and not any(label['name'] == 'status:blocked' for label in issue['labels'])
            and hashlib.sha256((title + '\n' + issue['body']).encode()).hexdigest() == digest,
            'Release issue changed')
    require((action == 'noop') == (version == live), 'Incorrect live version')
    for before, after in ((tip, 'main'), (sha, tip)):
        if before != after:
            comparison = get('compare/' + before + '...' + after + '?per_page=1')
            require(comparison['status'] in ('ahead', 'identical') and
                    comparison['merge_base_commit']['sha'] == before, 'Outside main history')
    if action == 'prepare':
        for workflow in (470444369, 470885371):
            runs = get(f'actions/workflows/{workflow}/runs?event=push&branch=main&head_sha={sha}')['workflow_runs']
            require(runs and runs[0]['workflow_id'] == workflow and runs[0]['head_sha'] == sha
                    and runs[0]['event'] == 'push' and runs[0]['head_branch'] == 'main'
                    and runs[0]['status'] == 'completed' and runs[0]['conclusion'] == 'success'
                    and runs[0]['updated_at'] <= run['created_at'], 'Unverified SHA')
    return dict(sha=sha, dispatch=tip, action=action, issue=int(number), version=version,
                previous=live, digest=digest, run=run['id'], attempt=1)


def poll(state, trust, now, get=api):
    if now < state.get('next', 0):
        return
    state.update(last_check=now, next=now + 60)
    try:
        page = state.get('page', 1)
        # No search filters: the filtered runs API truncates long histories.
        data = get(f'{RUNS}?per_page=100&page={page}')
        state['next'] = now + data.get('poll_delay', 60)
        queue = state.setdefault('candidates', {})
        remaining = data.get('remaining', 60)
        for run in data['workflow_runs']:
            if not candidate(run, trust['owner']) or run['id'] <= trust['after']:
                continue
            key = str(run['id']) + '-1'
            if key in queue:
                continue
            if remaining < PAIR + FLOOR:
                # Keep this page for the next window. Do not reject an unexamined request.
                state.update(next=data['reset'], last_success=now, status='ok', failures=0)
                return
            remaining -= PAIR
            try:
                item = validate(run, trust, get)
                item['state'] = 'awaiting verification' if item['action'] == 'prepare' else 'already live'
            except (KeyError, ValueError, TypeError, IndexError):
                item = dict(state='rejected')
            queue[key] = item
            if remaining < PAIR + FLOOR and 'reset' in data:
                state['next'] = data['reset']
        state.update(page=page + 1 if page * 100 < data['total_count'] else 1,
                     last_success=now, status='ok', failures=0)
    except Backoff as err:
        state.update(next=max(now + 60, err.args[0]), status='rate limited')
    except (OSError, subprocess.SubprocessError, KeyError, ValueError, TypeError):
        failures = state.get('failures', 0) + 1
        state.update(status='poll failed', failures=failures, next=now + min(1800, 60 * 2**min(5, failures)))


def main():
    os.umask(0o077)
    path = ROOT / 'status.json'
    state = json.loads(path.read_text()) if path.exists() else {}
    trust = json.loads((ROOT / 'trust.json').read_text())
    poll(state, trust, int(time.time()))
    save(path, state)


if __name__ == '__main__':
    main()
