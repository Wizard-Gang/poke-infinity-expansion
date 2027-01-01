"""Daily reference check. Only the installed copy runs unattended."""
import datetime
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

UP = "rh-hideout/pokeemerald-expansion"
FORK = "Wizard-Gang/pokeemerald-expansion"
REF = "refs/heads/master"
INITIAL = "11a7f5518c92964cc3b6151d7b080c2e19b31882"


def require(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def url(name):
    return "https://github.com/" + name + ".git"


def metadata(name):
    return json.loads(subprocess.check_output([
        "/usr/bin/curl", "-qfsS", "--max-time", "30",
        "https://api.github.com/repos/" + name
    ]))


def identity(read):
    for name, number in [(UP, 303467293), (FORK, 1517077313)]:
        info = read(name)
        require(info["id"] == number and info["full_name"] == name
                and info["private"] is False and info["default_branch"] == "master",
                "unexpected repository")
    require(info["fork"] and info["parent"]["id"] == 303467293
            and info["parent"]["full_name"] == UP, "wrong parent")


def git(*args, **extra):
    env = dict(PATH="/usr/bin:/bin", HOME=str(Path.cwd()),
               GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_GLOBAL="/dev/null",
               GIT_TERMINAL_PROMPT="0", GIT_CEILING_DIRECTORIES=str(Path.cwd().parent))
    return subprocess.check_output(["git", *args], env={**env, **extra},
                                   timeout=600, text=True).strip()


def tip(remote):
    sha, ref = git("ls-remote", "--exit-code", remote, REF).split()
    require(ref == REF and re.fullmatch("[0-9a-f]{40}", sha), "invalid master")
    return sha


def executable(name, body):
    file = Path(name).absolute()
    file.write_text("#!/bin/sh\nset -eu\n" + body)
    file.chmod(0o700)
    return str(file)


def advance(remote, old, new):
    # Check the advertisement used by this push. receive-pack also checks
    # the advertised old object when committing the update.
    executable("pre-push", '''read -r source after ref before
test "$after $ref $before" = "$NEW refs/heads/master $OLD"
if read -r extra; then exit 1; fi
''')
    ask = Path(__file__).resolve().parent / "credential"
    if remote == url(FORK):
        require(ask.is_file() and os.access(ask, os.X_OK), "missing credential helper")
    git("-c", "core.hooksPath=" + str(Path.cwd()), "-c", "credential.username=x-access-token",
        "-c", "http.followRedirects=false", "push", remote, new + ":" + REF,
        GIT_ASKPASS=str(ask), OLD=old, NEW=new)


def sync(previous, write=False, read=metadata, upstream=url(UP), fork=url(FORK)):
    identity(read)
    old, new = tip(fork), tip(upstream)
    require(old == previous, "fork changed outside sync")
    if old != new:
        git("init", "--bare", ".")
        git("fetch", "--no-tags",
            upstream, REF)
        require(git("rev-parse", "FETCH_HEAD") == new,
                "upstream moved during fetch")
        git("merge-base", "--is-ancestor", old, new)
        require(write, "advance pending, comparison only")
        identity(read)
        require(tip(upstream) == new and tip(fork) == old, "concurrent change")
        advance(fork, old, new)
    require(tip(upstream) == new and tip(fork) == new, "verification failed")
    return new


def run(home, write):
    stop = home / "STOP"
    last = home / "verified"
    if stop.exists():
        return
    os.chdir(home)
    with stop.open("x") as guard:
        guard.write("Interrupted comparison\n")
    try:
        previous = last.read_text().strip() if last.exists() else INITIAL
        with tempfile.TemporaryDirectory(dir=home) as work:
            os.chdir(work)
            try:
                new = sync(previous, write)
            finally:
                os.chdir(home)
        tmp = home / "verified.tmp"
        tmp.write_text(new + "\n")
        tmp.replace(last)
        print(datetime.datetime.now().isoformat(), "verified", new, flush=True)
        stop.unlink()
    except Exception as error:
        stop.write_text(str(error) + "\n")
        raise


if __name__ == "__main__":
    os.umask(0o077)
    run(Path(__file__).resolve().parent, sys.argv[1:] == ["--advance"])
