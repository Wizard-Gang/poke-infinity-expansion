#!/bin/sh
# Installs GCC 13.3.1 for the games on a disposable x86-64 Linux runner: sudo sh linux-x64.sh
# Another release builds a ROM with another SHA-256, which staging refuses.
set -eu
version=13.3.1-1.1
name=xpack-arm-none-eabi-gcc-$version
sum=006c89337eced277fdf4c1c3bf3aebe55c85e8d52cba8d412009717fb781b959
url=https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/download/v$version/$name-linux-x64.tar.gz
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
apt-get update
apt-get install -y --no-install-recommends build-essential ca-certificates curl libpng-dev pkg-config python3
curl -fsSL --retry 3 -o "$tmp/gcc.tgz" "$url"
echo "$sum  $tmp/gcc.tgz" | sha256sum -c -
tar -xzf "$tmp/gcc.tgz" -C /opt
ln -sf /opt/"$name"/bin/arm-none-eabi-* /usr/local/bin/
[ "$(arm-none-eabi-gcc -dumpfullversion)" = 13.3.1 ]
