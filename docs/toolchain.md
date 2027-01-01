# Apple Silicon and Docker build check

Run `python3 tools/toolchain/check.py` from the repository root on a trusted checkout. Use `native` or `docker` as an argument to run just one side. The default runs both and compares the SHA-256 digests of the same freestanding ARM code. A difference fails the command.

The fixture compiles a C++17 host tool against libpng, generates a small C function, links it for ARM7TDMI and extracts its code bytes. No game files or publishing credentials are needed. Matching results validate the toolchains for this fixture. Product builds, save compatibility and release parity require separate checks.

## Prepare the Mac

Use Apple command line tools, Python 3.11 or newer, Git, GNU Make, pkg-config, libpng and Node 26.7.0. The native probe uses the Apple Silicon Homebrew prefix and system tools. The helper downloads Arm GNU 13.3.Rel1 from Arm's distribution storage and verifies each platform archive against its pinned SHA-256 before use. It keeps the archives and a private native installation in `~/Library/Caches/pokeinfinity`. The shell startup files and system compiler stay unchanged.

For other native checks in the current shell, use the verified installation after a successful native run.

```sh
export PATH="$HOME/Library/Caches/pokeinfinity/arm-gnu-toolchain-13.3.rel1-darwin-arm64-arm-none-eabi/bin:$PATH"
arm-none-eabi-gcc -dumpfullversion
```

The game build uses that installation by itself when it is there. It also fixes the language to `C`. Set `LC_ALL=C` when you run `make` in `game/` yourself, because Make 3.81 on the Mac links the files in the order of the shell's language and another order gives another cartridge.

## Prepare a Linux runner

`tools/toolchain/linux-x64.sh` installs GCC 13.3.1 from a pinned archive on a disposable x86-64 Ubuntu machine. The game checks use it. It writes to system folders, so do not run it on a personal machine.

## Prepare Docker once

```sh
brew install docker docker-buildx colima
mkdir -p "$HOME/.docker/cli-plugins"
docker buildx version || ln -s "$(brew --prefix)/lib/docker/cli-plugins/docker-buildx" "$HOME/.docker/cli-plugins/docker-buildx"
colima start pokeinfinity --runtime docker --vm-type vz --arch aarch64 \
  --cpu 4 --memory 6 --disk 32 --mount none --activate=false --ssh-agent=false
docker --context colima-pokeinfinity version
```

Use the dedicated profile. Check an existing profile for host mounts and agent forwarding before reuse. The helper sends only the Dockerfile, smoke script and verified Linux compiler archive to the builder. Initial setup needs network access for the archive, pinned Node base and Debian packages. The packages come from one dated Debian archive, so a rebuild gets the same versions. To update them, change the date in the Dockerfile and run the game comparison below.

The fixture runs as an unprivileged user with no network, capabilities or host volumes. The root filesystem is read-only and scratch output lives in a disposable tmpfs. Run only trusted code on this machine.

## Compare the games

```sh
node tools/toolchain/parity.mjs
```

This builds the current commit from nothing on the Mac and in Docker at the same time, then compares every game file, build input and site file. It first runs the check above. Each side has its own checkout, npm cache and outputs. Docker receives one commit, without credentials, host folders or the Docker socket, and its network is cut before the build. The commit must be clean.

Any difference fails the command, except another Node version and a different compression of the same game. Those are listed as explained. Add `--tests` to also run the repository checks, both games' native tests and the full platform suite with its headless browser in Docker. The native tests use the bundled x86-64 emulator, which Colima runs through its own translation. Checks that need a visible browser or a person stay on the Mac.

The logs, both records and the tool versions are in `build/parity/<commit>/`. They hold full build evidence, so keep them off GitHub.

## Stop or recover

Use `colima stop pokeinfinity` when idle and `colima start pokeinfinity` to resume. To rebuild after a suspect download, quarantine the affected archive and matching extracted directory, then rerun the check. On a mismatch, compare the reported tool versions and fixture digests before proceeding. Keep the existing release process unchanged.
