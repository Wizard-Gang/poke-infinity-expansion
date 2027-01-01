import { test } from 'node:test';
import { execFileSync } from 'node:child_process';

test('reference sync isolation and Git updates', () => {
  execFileSync('python3', ['-IB', 'tests/reference.py'], { stdio: 'inherit' });
});
