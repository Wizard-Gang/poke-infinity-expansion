"""Prepare and compare synthetic Apple Silicon and Docker ARM builds."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
CACHE = Path.home() / "Library/Caches/pokeinfinity"
DOCKER = ["docker", "--context", "colima-pokeinfinity"]
IMAGE = "pokeinfinity/toolchain:13.3.1"
DIGESTS = {
    "darwin-arm64": "fb6921db95d345dc7e5e487dd43b745e3a5b4d5c0c7ca4f707347148760317b4",
    "aarch64": "c8824bffd057afce2259f7618254e840715f33523a3d4e4294f471208f976764",
}


def archive(arch):
    name = f"arm-gnu-toolchain-13.3.rel1-{arch}-arm-none-eabi.tar.xz"
    target = CACHE / name
    if not target.exists():
        url = "https://armkeil.blob.core.windows.net/developer/Files/downloads/gnu/13.3.rel1/binrel/"
        with tempfile.TemporaryDirectory(dir=CACHE) as tmp:
            download = Path(tmp) / name
            subprocess.run(["curl", "-fsS", "--retry", "2", "-o", download, url + name], check=True)
            verify(download, arch)
            download.replace(target)
    else:
        verify(target, arch)
    return target


def verify(path, arch):
    with path.open("rb") as source:
        if hashlib.file_digest(source, "sha256").hexdigest() != DIGESTS[arch]:
            raise SystemExit(f"Checksum mismatch for {path.name}. Quarantine the download.")


def native():
    source = archive("darwin-arm64")
    prefix = CACHE / source.name.removesuffix(".tar.xz")
    if not prefix.exists():
        with tempfile.TemporaryDirectory(dir=CACHE) as tmp:
            subprocess.run(["tar", "-xJf", source, "-C", tmp], check=True)
            (Path(tmp) / prefix.name).rename(prefix)
    env = {"PATH": f"{prefix}/bin:/opt/homebrew/bin:/usr/bin:/bin"}
    with tempfile.TemporaryDirectory() as tmp:
        return subprocess.check_output(["sh", ROOT / "smoke.sh"], cwd=tmp, env=env, text=True).strip()


def container():
    source = archive("aarch64")
    # Send only the verified archive and the two reviewed build files.
    with tempfile.TemporaryDirectory() as tmp:
        for path in [source, ROOT / "Dockerfile", ROOT / "smoke.sh"]:
            shutil.copyfile(path, Path(tmp) / path.name)
        subprocess.run(DOCKER + ["build", "--platform", "linux/arm64", "-t", IMAGE, tmp], check=True)
    return subprocess.check_output(DOCKER + [
        "run", "--rm", "--network=none", "--read-only", "--cap-drop=ALL",
        "--security-opt=no-new-privileges", "--tmpfs", "/tmp:exec,nosuid,size=128m",
        IMAGE], text=True).strip()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["native", "docker", "compare"], default="compare", nargs="?")
    mode = parser.parse_args().mode
    CACHE.mkdir(parents=True, exist_ok=True, mode=0o700)
    results = {}
    for label, build in [("native", native), ("docker", container)]:
        if mode in (label, "compare"):
            results[label] = build()
            print(label, results[label], flush=True)
    if len(set(results.values())) != 1:
        raise SystemExit("ARM fixture digests differ")
