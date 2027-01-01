import os
from pathlib import Path
from subprocess import CalledProcessError
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/reference"))
import sync


def repo(name):
    return dict(id=303467293 if name == sync.UP else 1517077313,
                full_name=name, private=False, default_branch="master",
                fork=True, parent=dict(id=303467293, full_name=sync.UP))


class Reference(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(work.name)
        self.root = Path.cwd()
        self.up = str(self.root / "up")
        self.fork = str(self.root / "fork")
        sync.git("init", "-b", "master", self.up)
        self.old = self.commit("first")
        sync.git("clone", "--bare", self.up, self.fork)
        Path("job").mkdir()
        os.chdir("job")

    def commit(self, message):
        sync.git("-C", self.up, "-c", "user.name=test", "-c",
                 "user.email=test@example.invalid", "commit", "--allow-empty", "-m", message)
        return sync.tip(self.up)

    def check(self, read=repo, write=True):
        return sync.sync(self.old, write, read, self.up, self.fork)

    def test_equal(self):
        self.assertEqual(self.check(), self.old)

    def test_advance(self):
        new = self.commit("next")
        product = str(self.root / "product")
        sync.git("clone", self.fork, product)
        sync.git("-C", product, "tag", "frozen", self.old)
        before = sync.git("-C", product, "show-ref")
        with patch.dict(os.environ, GIT_DIR=product + "/.git", GIT_WORK_TREE=product):
            self.assertEqual(self.check(), new)
        self.assertEqual(sync.git("-C", product, "show-ref"), before)
        self.assertEqual(sync.tip(self.fork), new)
        self.assertEqual(sync.git("-C", self.fork, "show-ref"), new + " " + sync.REF)

    def test_compare_only(self):
        self.commit("next")
        with self.assertRaisesRegex(RuntimeError, "comparison only"):
            self.check(write=False)
        self.assertEqual(sync.tip(self.fork), self.old)

    def test_divergence(self):
        sync.git("-C", self.up, "switch", "--orphan", "other")
        self.commit("unrelated")
        sync.git("-C", self.up, "branch", "-M", "master")
        with self.assertRaises(CalledProcessError):
            self.check()
        self.assertEqual(sync.tip(self.fork), self.old)

    def test_parent(self):
        with self.assertRaisesRegex(RuntimeError, "wrong parent"):
            self.check(lambda name: dict(repo(name), parent=dict(id=0)))

    def test_unavailable(self):
        self.up += "-missing"
        with self.assertRaises(CalledProcessError):
            self.check()

    def test_concurrent_fast_forward(self):
        other = self.commit("concurrent")
        self.commit("next")
        push = sync.advance

        def race(remote, old, new):
            sync.git("-C", self.up, "push", remote, other + ":" + sync.REF)
            push(remote, old, new)

        with patch.object(sync, "advance", race), self.assertRaises(CalledProcessError):
            self.check()
        self.assertEqual(sync.tip(self.fork), other)

    def test_stop(self):
        state = Path.cwd()
        (state / "verified").write_text(self.old)
        with patch.object(sync, "sync", side_effect=RuntimeError("offline")) as call:
            with self.assertRaises(RuntimeError):
                sync.run(state, True)
            sync.run(state, True)
            call.assert_called_once()
        self.assertEqual((state / "verified").read_text(), self.old)


unittest.main()
