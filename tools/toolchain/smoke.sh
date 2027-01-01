#!/bin/sh
# Run in a disposable directory. Only the fixture digest goes to stdout.
set -eu
version=$(arm-none-eabi-gcc -dumpfullversion)
if [ "$version" != 13.3.1 ] || [ "$(arm-none-eabi-gcc -dumpmachine)" != arm-none-eabi ]; then
    echo "Expected Arm GNU 13.3.1 for arm-none-eabi" >&2
    exit 1
fi
node -e 'if (process.version !== "v26.7.0") throw Error("Expected Node v26.7.0")'
printf 'ARM GCC %s, Node %s, libpng %s\n' "$version" "$(node -v)" "$(pkg-config --modversion libpng)" >&2
make --version >/dev/null
python3 --version >/dev/null
git --version >/dev/null

cat > host.cpp <<'CPP'
#include <png.h>
#include <iostream>
#include <string_view>
int main() {
    if (png_access_version_number() != PNG_LIBPNG_VER) return 1;
    constexpr std::string_view source =
        "unsigned entry(unsigned input) { return (input * 17u) ^ 0x1234u; }";
    std::cout << source << '\n';
}
CPP
c++ -std=c++17 -Wall -Werror host.cpp $(pkg-config --cflags --libs libpng) -o host
./host > fixture.c
arm-none-eabi-gcc -mcpu=arm7tdmi -mthumb -Os -ffreestanding -nostdlib \
    -Wl,--build-id=none,-e,entry,-Ttext=0x08000000 fixture.c -o fixture.elf
arm-none-eabi-objcopy -O binary -j .text fixture.elf fixture.bin
test -s fixture.bin
node -e 'console.log(require("node:crypto").createHash("sha256").update(require("node:fs").readFileSync("fixture.bin")).digest("hex"))'
