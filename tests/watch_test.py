import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/release'))
import queued
import watch


class Queue(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.tip, self.sha = 'a' * 40, 'b' * 40
        repo = dict(full_name=watch.REPO, id=watch.REPO_ID)
        self.run = dict(id=11, run_attempt=1, event='workflow_dispatch', head_branch='main',
                        head_sha=self.tip, repository=repo, head_repository=repo,
                        status='completed', conclusion='success', workflow_id=477048408,
                        path=watch.WORKFLOW, actor=dict(id=9), triggering_actor=dict(id=9),
                        created_at='2026-02-02T00:00:00Z')
        self.issue = dict(number=5, state='open', title='[ID-00005] [RELEASE] v1.0.0',
                          body='Never execute $(false)', labels=[], assignees=[dict(id=9)])
        self.trust = dict(owner=9, after=10, live='live-' + '0'*16, build_enabled=True,
                          blobs={p: 'blob' for p in watch.PINS})
        self.digest = hashlib.sha256((self.issue['title'] + '\n' + self.issue['body']).encode()).hexdigest()
        self.state = {}
        self.results = []
        self.record = self.root / 'requests/11-1.json'

    def get(self, path):
        if path.startswith(watch.RUNS):
            return dict(total_count=1, workflow_runs=[self.run])
        if path == 'branches/main':
            return dict(protected=True)
        if path.startswith('git/trees/'):
            folders = {'.github': 'c' * 40, 'tools': 'd' * 40}
            if '?' not in path:
                return dict(truncated=False, tree=[dict(path=k, type='tree', sha=v) for k, v in folders.items()])
            folder = next(k for k, v in folders.items() if path == 'git/trees/' + v + '?recursive=1')
            return dict(truncated=False, tree=[dict(path=p.split('/', 1)[1], type='blob', mode='100644', sha='blob')
                                               for p in watch.PINS if p.startswith(folder + '/')])
        if path.endswith('jobs?per_page=100'):
            job = dict(run_id=self.run['id'], head_sha=self.tip, conclusion='success')
            receipt = f"Frozen prepare 5 {self.sha} {self.digest} {self.trust['live']}"
            return dict(total_count=2, jobs=[dict(job, name=n) for n in ('Validate', receipt)])
        if path == 'issues/5':
            return self.issue
        if path.startswith('compare/'):
            return dict(status='ahead', merge_base_commit=dict(sha=path[8:48]))
        if path.startswith('actions/workflows/'):
            return dict(workflow_runs=[dict(workflow_id=int(path.split('/')[2]), head_sha=self.sha,
                                            event='push', head_branch='main', status='completed',
                                            conclusion='success', updated_at='2026-02-01T00:00:00Z')])
        self.assertEqual(path, 'actions/runs/' + str(self.run['id']))
        return self.run

    def build(self, key, item, folder, validate):
        self.results.append(validate(key, item))
        watch.save(folder / (key + '.json'), dict(state='awaiting owner approval', upload_enabled=False))

    def consume(self):
        watch.save(self.root / 'trust.json', self.trust)
        watch.save(self.root / 'status.json', self.state)
        queued.consume(self.root, self.build, 1000, self.get)

    def test_sleep_restart_pages_and_duplicate_polls(self):
        def page(path):
            if path.endswith('&page=1'):
                return dict(total_count=101, workflow_runs=[])
            return self.get(path)
        watch.poll(self.state, self.trust, 1, page)
        self.state = json.loads(json.dumps(self.state))
        watch.poll(self.state, self.trust, 800, page)
        self.consume()
        watch.poll(self.state, self.trust, 900, self.get)
        self.consume()
        self.assertEqual(self.results, [self.sha])
        self.assertFalse(json.loads(self.record.read_text())['upload_enabled'])

    def test_interruption_and_invalidation(self):
        watch.poll(self.state, self.trust, 1, self.get)
        self.record.parent.mkdir()
        for status in ['building', 'invalidated', 'failed']:
            watch.save(self.record, dict(state=status))
            self.consume()
            self.assertFalse(self.results)
            self.assertNotEqual(json.loads(self.record.read_text())['state'], 'building')

    def test_receipt_accepts_every_number_that_fits_an_issue_id(self):
        rest = f" {self.sha} {self.digest} {self.trust['live']}"
        for number in ('5', '9999', '10000', '99999'):
            self.assertEqual(watch.RECEIPT.fullmatch('Frozen prepare ' + number + rest)[2], number)
        for number in ('0', '00005', '100000'):
            self.assertIsNone(watch.RECEIPT.fullmatch('Frozen prepare ' + number + rest), number)

    def test_backoff(self):
        def limited(path):
            raise watch.Backoff(600)
        watch.poll(self.state, self.trust, 1, limited)
        watch.poll(self.state, self.trust, 599, self.get)
        self.assertNotIn('candidates', self.state)
        watch.poll(self.state, self.trust, 601, self.get)
        self.assertIn('11-1', self.state['candidates'])

    def test_failed_untrusted_or_edited(self):
        for key, bad in dict(conclusion='failure', actor=dict(id=7), head_branch='other',
                             event='release', workflow_id=1, run_attempt=2, repository={},
                             head_sha='../bad', path='other').items():
            self.assertFalse(watch.candidate(dict(self.run, **{key: bad}), 9))
        self.issue['body'] += ' edited'
        watch.poll(self.state, self.trust, 1, self.get)
        self.assertEqual(self.state['candidates']['11-1']['state'], 'rejected')

    def test_recheck_before_build(self):
        watch.poll(self.state, self.trust, 1, self.get)
        self.issue['state'] = 'closed'
        self.consume()
        self.assertEqual(json.loads(self.record.read_text())['state'], 'invalidated')
        self.issue['state'] = 'open'
        self.consume()
        self.assertFalse(self.results)

    def test_invalid_first_request_does_not_starve_second(self):
        watch.poll(self.state, self.trust, 1, self.get)
        first = self.run
        self.run = dict(first, id=12)
        watch.poll(self.state, self.trust, 61, self.get)
        get = self.get

        def changed(path):
            if path == 'actions/runs/11':
                return dict(first, triggering_actor=dict(id=2))
            return get(path)
        self.get = changed
        self.consume()
        self.assertEqual(json.loads(self.record.read_text())['state'], 'invalidated')
        self.assertEqual(self.results, [self.sha])
        self.assertTrue((self.record.parent / '12-1.json').exists())
        self.consume()
        self.assertEqual(self.results, [self.sha])

    def test_pins_cover_audit_dependencies(self):
        root = Path(__file__).resolve().parents[1]
        workflow = (root / watch.WORKFLOW).read_text()
        self.assertNotIn('npm run', workflow)
        expected = {watch.WORKFLOW}
        expected.update('tools/governance/' + name + '.mjs'
                        for name in ['audit', 'api', 'policy', 'freeze', 'release', 'tag-plan'])
        expected.add('tools/release/record.mjs')
        expected.update('.github/' + name + '.ruleset.json'
                        for name in ['main', 'commit', 'privacy', 'tags'])
        self.assertEqual(set(watch.PINS), expected)
        for path in expected:
            self.assertTrue((root / path).is_file())
            self.trust['blobs'][path] = 'wrong'
            with self.assertRaises(ValueError):
                watch.validate(self.run, self.trust, self.get)
            self.trust['blobs'][path] = 'blob'

    def test_read_budget_and_replacement(self):
        calls = []

        def counted(path):
            calls.append(path)
            data = self.get(path)
            if path.startswith(watch.RUNS):
                data.update(remaining=watch.PAIR + watch.FLOOR, reset=3605)
                data['workflow_runs'].append(dict(self.run, id=12))
            return data

        watch.poll(self.state, self.trust, 1, counted)
        self.assertEqual(list(self.state['candidates']), ['11-1'])
        self.assertEqual(self.state['next'], 3605)
        watch.poll(self.state, self.trust, 3604, counted)
        self.assertEqual(len(calls), 1 + watch.VALIDATION)
        original = self.get
        self.get = lambda path: calls.append(path) or original(path)
        self.consume()
        self.assertEqual(len(calls), 1 + watch.PAIR)
        self.assertEqual(self.results, [self.sha])
        self.get = original
        watch.poll(self.state, self.trust, 3605, counted)
        self.assertIn('12-1', self.state['candidates'])

    def test_defer_before_first_validation(self):
        def low(path):
            self.assertTrue(path.startswith(watch.RUNS))
            return dict(self.get(path), remaining=watch.PAIR + watch.FLOOR - 1, reset=1000)

        watch.poll(self.state, self.trust, 1, low)
        self.assertEqual(self.state['next'], 1000)
        self.assertFalse(self.state['candidates'])
        watch.poll(self.state, self.trust, 1000, self.get)
        self.assertIn('11-1', self.state['candidates'])

    def test_public_headers_and_worker_reserve(self):
        def request(path, remaining):
            response = (f'HTTP/2 200 OK\r\nx-ratelimit-remaining: {remaining}\r\n'
                        'x-ratelimit-reset: 4600\r\n\r\n{}')
            with patch('watch.subprocess.run') as run, patch('watch.time.time', return_value=1000):
                run.return_value.stdout = response.encode()
                return watch.api(path)
        path = watch.RUNS + '?per_page=100&page=1'
        self.assertEqual(request(path, 60)['poll_delay'], 257)
        self.assertEqual(request(path, 24)['poll_delay'], 300)
        self.assertEqual(request(path, 23)['poll_delay'], 3605)
        with self.assertRaises(watch.Backoff) as stopped:
            request('actions/runs/11', 12)
        self.assertEqual(stopped.exception.args[0], 4605)
        self.assertEqual(request('actions/runs/11', 13), {})

    def test_incomplete_or_changed_tree_stops_builder(self):
        original = self.get
        for change in ('truncated', 'mode', 'sha', 'missing'):
            def changed(path):
                data = original(path)
                if path.endswith('?recursive=1'):
                    if change == 'truncated':
                        data['truncated'] = True
                    elif change == 'missing':
                        data['tree'].clear()
                    else:
                        data['tree'][0][change] = '120000'
                return data
            with self.assertRaises(ValueError):
                watch.validate(self.run, self.trust, changed)
        watch.poll(self.state, self.trust, 1, original)
        self.get = changed
        self.consume()
        self.assertFalse(self.results)
        self.assertEqual(json.loads(self.record.read_text())['state'], 'invalidated')

    def test_required_prerelease_job_must_succeed(self):
        for result in ('skipped', 'cancelled', 'failure', None, 'absent'):
            def failed(path):
                data = self.get(path)
                if path.endswith('jobs?per_page=100'):
                    if result == 'absent':
                        data['jobs'].pop()
                        data['total_count'] = 1
                    else:
                        data['jobs'][1]['conclusion'] = result
                return data
            with self.subTest(result=result), self.assertRaises(ValueError):
                watch.validate(self.run, self.trust, failed)

    def test_preparation_only(self):
        watch.poll(self.state, self.trust, 1, self.get)
        self.trust['build_enabled'] = False
        self.consume()
        self.assertFalse(self.results)


if __name__ == '__main__':
    unittest.main()
