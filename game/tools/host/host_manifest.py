#!/usr/bin/env python3
"""Write a target's manifest: what it was built from, its size and its save layout.

usage: host_manifest.py [--host] --target NAME --cc CC --readelf READELF --cflags FLAGS ROM MAP OUT
       host_manifest.py --standalone ROM  confirm a default ROM has no interface

With --host the manifest also holds the v1 host interface, read from the
descriptor compiled into a HOST=1 ROM and cross-checked against the linker map
and the layout agreed at Sync 01. A host manifest names the committed revision,
so it is refused for a tree with uncommitted or untracked changes. For any other
build of such a tree the revision is null.

The build fails when the ROM reaches SIZE_FAIL, or when the save layout is not the
accepted one (save_layout.py).
"""
import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import sys

import save_layout

MAGIC = b"EXPHOSTIF-v1".ljust(16, b"\0")
LEGACY = struct.pack("<I", 0x57474D50)
AGREED_LAYOUT_SHA256 = "5a2c0dd6eecca9399d53543ef315d922fda5db0fbcfd56ec60dbb3ef0c13e8ec"
ROM_BASE = 0x08000000
EWRAM = (0x02000000, 0x02040000)
DESCRIPTOR = struct.Struct("<16sHHHHIIII32s")
REGION = struct.Struct("<12sHHB3s")
WRITERS = {0: "engine", 1: "host"}
MB = 1024 * 1024
CARTRIDGE = 32 * MB
SIZE_WARN = 30 * MB
SIZE_FAIL = 31 * MB
CONTRIBUTORS = 20
KNOWN_CAPS = (1 << 8) - 1 | 1 << 9 | 1 << 10 | 1 << 11 | 1 << 12


def fail(message, out=None):
    if out and os.path.exists(out):
        os.remove(out)
    sys.exit(f"host_manifest: {message}")


def symbols(map_path, names):
    found = {}
    pattern = re.compile(r"^\s+0x([0-9a-f]{8})\s+(\w+)\s*$")
    with open(map_path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = pattern.match(line)
            if m and m.group(2) in names:
                found[m.group(2)] = int(m.group(1), 16)
    missing = set(names) - set(found)
    if missing:
        raise ValueError(f"{', '.join(sorted(missing))} not in {map_path}")
    return found


def measure_size(rom, map_path):
    """Bytes used and free, and the object files that take the most room."""
    end = None
    placed, section = [], False
    with open(map_path, encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("Linker script and memory map"):
                section = True
            m = section and re.match(r"^\s+0x([0-9a-f]+)\s+__rom_end = ", line)
            if m:
                end = int(m[1], 16) - ROM_BASE
                break
            # A long section name puts its address, size and file on the next line.
            m = section and re.match(r"^ (?:\S+)?\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (\S.*?)\s*$", line)
            if m:
                placed.append((int(m[1], 16) - ROM_BASE, int(m[2], 16), m[3]))
    if end is None:
        raise ValueError(f"__rom_end not in {map_path}")
    if rom[end:].strip(b"\xff"):
        raise ValueError(f"the ROM has data after __rom_end {end:#x}")
    placed = [p for p in placed if 0 <= p[0] < end]
    totals = {}
    for (start, size, name), (following, _, _) in zip(placed, placed[1:] + [(end, 0, None)]):
        # Merged strings are listed at their size before merging, so stop at the next file.
        name = re.sub(r"^.*/(lib\w+\.a)", r"\1", name)
        totals[name] = totals.get(name, 0) + max(0, min(size, following - start))
    largest = sorted(totals.items(), key=lambda kv: (-kv[1], kv[0]))[:CONTRIBUTORS]
    return {"romBytes": end, "freeBytes": CARTRIDGE - end, "largest": [[name, size] for name, size in largest]}


def revision():
    head = subprocess.run(["git", "rev-parse", "HEAD"], capture_output=True, text=True, check=True).stdout.strip()
    dirty = subprocess.run(["git", "status", "--porcelain"], capture_output=True, text=True, check=True).stdout
    if dirty.strip():
        raise ValueError("the tree has uncommitted or untracked changes; commit them first "
                         "(`make HOST=1 pokeemerald-host.gba` builds the ROM alone)")
    if not re.fullmatch(r"[0-9a-f]{40}", head):
        raise ValueError(f"unexpected revision {head!r}")
    return head


def read_manifest(rom, syms):
    hits = [m.start() for m in re.finditer(re.escape(MAGIC), rom)]
    if len(hits) != 1:
        raise ValueError(f"expected one descriptor magic, found {len(hits)}")
    offset = hits[0]
    if offset != syms["gHostDescriptor"] - ROM_BASE or offset % 4:
        raise ValueError(f"descriptor at {offset:#x} does not match gHostDescriptor {syms['gHostDescriptor']:#x}")
    (magic, size, major, minor, count, caps, mailbox, mailbox_size, table, digest) = DESCRIPTOR.unpack_from(rom, offset)
    if (size, major, minor, count, mailbox_size) != (DESCRIPTOR.size, 1, 0, 8, 768):
        raise ValueError(f"descriptor header {(size, major, minor, count, mailbox_size)} is not v1")
    if caps & ~KNOWN_CAPS:
        raise ValueError(f"unknown capability bits in {caps:#x}")
    if mailbox != syms["gHostMailbox"] or mailbox % 32 or not EWRAM[0] <= mailbox <= EWRAM[1] - mailbox_size:
        raise ValueError(f"mailbox {mailbox:#x} is misplaced (gHostMailbox {syms['gHostMailbox']:#x})")
    start = table - ROM_BASE
    if table % 4 or not 0 <= start <= len(rom) - REGION.size * count:
        raise ValueError(f"region table {table:#x} is outside the ROM")

    regions, end = [], 0
    for i in range(count):
        raw, off, length, writer, pad = REGION.unpack_from(rom, start + i * REGION.size)
        name = raw.rstrip(b"\0")
        if b"\0" in name or not name.isascii() or pad != b"\0\0\0" or writer not in WRITERS:
            raise ValueError(f"region entry {i} is malformed")
        if off != end or off % 4 or length % 4 or length == 0:
            raise ValueError(f"region {name.decode()} at {off} size {length} overlaps or leaves a gap")
        end = off + length
        regions.append([name.decode(), off, length, WRITERS[writer]])
    if end != mailbox_size:
        raise ValueError(f"regions cover {end} of {mailbox_size} bytes")

    layout = hashlib.sha256(json.dumps(regions, separators=(",", ":")).encode()).hexdigest()
    if layout != digest.hex() or layout != AGREED_LAYOUT_SHA256:
        raise ValueError(f"layout digest {layout} disagrees with the descriptor or the agreed v1 layout")
    interface = rom[offset:offset + DESCRIPTOR.size] + rom[start:start + REGION.size * count]
    if LEGACY in interface:
        raise ValueError("the descriptor contains the legacy signature")

    return {
        "major": major,
        "minor": minor,
        "endianness": "little",
        "revision": None,
        "romSha256": hashlib.sha256(rom).hexdigest(),
        "descriptorOffset": offset,
        "mailboxAddress": mailbox,
        "mailboxSize": mailbox_size,
        "capabilities": caps,
        "layoutSha256": layout,
        "regions": regions,
    }


def main(argv):
    if len(argv) == 3 and argv[1] == "--standalone":
        rom = open(argv[2], "rb").read()
        if b"EXPHOSTIF" in rom:
            sys.exit("host_manifest: the standalone ROM contains a host descriptor")
        print(f"standalone {hashlib.sha256(rom).hexdigest()} has no host descriptor")
        return
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--host", action="store_true")
    for name in ("--target", "--cc", "--readelf", "--cflags"):
        ap.add_argument(name, required=True)
    for name in ("rom", "map", "out"):
        ap.add_argument(name)
    args = ap.parse_args(argv[1:])
    try:
        with open(args.rom, "rb") as f:
            rom = f.read()
        if args.host:
            manifest = read_manifest(rom, symbols(args.map, {"gHostDescriptor", "gHostMailbox"}))
            manifest["revision"] = revision()
        else:
            manifest = {"revision": None, "romSha256": hashlib.sha256(rom).hexdigest()}
            try:
                manifest["revision"] = revision()
            except (OSError, ValueError, subprocess.CalledProcessError):
                pass  # An ordinary build may have local changes, or no git at all.
        size = measure_size(rom, args.map)
        layout = save_layout.measure(args.cc, args.readelf, args.cflags)
        accepted = save_layout.load_accepted()
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as e:
        fail(str(e), args.out)
    manifest = {"target": args.target, **manifest, **size, **layout}

    used = size["romBytes"]
    if used >= SIZE_WARN:
        for name, count in size["largest"]:
            print(f"{count:>10}  {name}")
    print(f"{args.target}: ROM {used} bytes, {size['freeBytes']} free; "
          f"save schema {layout['saveSchema']}, layout {layout['saveLayoutSha256']}")
    problems = []
    if used >= SIZE_FAIL:
        problems.append(f"{args.target} takes {used / MB:.2f} MB, the limit is {SIZE_FAIL // MB} MB")
    elif used >= SIZE_WARN:
        print(f"host_manifest: warning: {args.target} takes {used / MB:.2f} MB, "
              f"the build fails at {SIZE_FAIL // MB} MB", file=sys.stderr)
    why = save_layout.problem(args.target, layout, accepted)
    if why:
        problems.append(why)
    if problems:
        fail("\nhost_manifest: ".join(problems), args.out)
    with open(args.out, "w", encoding="utf-8") as f:
        f.write(json.dumps(manifest, indent=2) + "\n")
    print(f"{args.out}: {manifest['revision']} rom {manifest['romSha256']}")


if __name__ == "__main__":
    main(sys.argv)
