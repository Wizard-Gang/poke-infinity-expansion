#!/usr/bin/env python3
"""Fingerprint the save layout a target compiles to, and compare it with the accepted one.

usage: save_layout.py --accept TARGET --cc CC --readelf READELF --cflags FLAGS

The fingerprint covers what is written to flash: the offset and size of every
field of every saved structure, down to single bit-fields, the sectors they go
to, and how much of each sector its checksum covers. It leaves out names and
comments, so renaming a field, grouping fields in a struct or changing other
code keeps it. It cannot see a field that gets a new meaning at the same place
and size: bump the schema for that by hand.

The accepted fingerprint and schema of each target are in save_layouts.json.
host_manifest.py fails the build when the two disagree with it. --accept records
the present layout, and refuses a changed layout under an unchanged schema.
"""
import argparse
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ACCEPTED = os.path.join(ROOT, "tools", "host", "save_layouts.json")

# Everything the game writes to flash: the save slot, then the special sectors.
STRUCTS = ["SaveSector", "SaveBlock1", "SaveBlock2", "SaveBlock3", "PokemonStorage",
           "HallofFameTeam", "TrainerHillChallenge", "TrainerHillFloor", "RecordedBattleSave"]
CONSTANTS = ["NUM_SAVE_SLOTS", "NUM_SECTORS_PER_SLOT", "SECTOR_ID_SAVEBLOCK2", "SECTOR_ID_SAVEBLOCK1_START",
             "SECTOR_ID_SAVEBLOCK1_END", "SECTOR_ID_PKMN_STORAGE_START", "SECTOR_ID_PKMN_STORAGE_END",
             "SECTOR_ID_HOF_1", "SECTOR_ID_HOF_2", "SECTOR_ID_TRAINER_HILL", "SECTOR_ID_RECORDED_BATTLE",
             "SECTORS_COUNT", "SECTOR_CHECKSUM_SIZE"]
SCHEMA = "SAVE_SCHEMA"
PROBE = ("".join(f'#include "{h}"\n' for h in ("global.h", "save.h", "pokemon_storage_system.h", "hall_of_fame.h",
                                               "trainer_hill.h", "recorded_battle.h", "constants/save.h"))
         + "enum { " + ", ".join(f"PROBE_{n} = {n}" for n in CONSTANTS + [SCHEMA]) + " } gProbeConstants;\n"
         + "".join(f"struct {s} gProbe{s};\n" for s in STRUCTS))

DIE = re.compile(r"^ <(\d+)><([0-9a-f]+)>: Abbrev Number: \d+ \(DW_TAG_(\w+)\)")
ATTR = re.compile(r"^\s+<[0-9a-f]+>\s+DW_AT_(\w+)\s*: (?:\(indirect (?:line )?string, offset: (?:0x)?[0-9a-f]+\): )?(.*?)\s*$")
WRAPPERS = {"typedef", "const_type", "volatile_type"}
SCALARS = {"base_type", "enumeration_type", "pointer_type"}
RECORDS = {"structure_type", "union_type"}


class Die:
    def __init__(self, tag):
        self.tag, self.attrs, self.children = tag, {}, []

    def int(self, name, default=None):
        value = self.attrs.get(name)
        if value is None:
            return default
        return int(value.split()[0], 0)


def read_dwarf(text):
    """Parse `readelf --debug-dump=info` into {offset: Die} with children attached."""
    dies, stack, die = {}, [], None
    for line in text.splitlines():
        m = DIE.match(line)
        if m:
            depth, die = int(m[1]), Die(m[3])
            dies[m[2]] = die
            del stack[depth:]
            if stack:
                stack[-1].children.append(die)
            stack.append(die)
        elif die:
            m = ATTR.match(line)
            if m:
                die.attrs[m[1]] = m[2]
    return dies


class Layout:
    def __init__(self, dies):
        self.dies, self.cache = dies, {}

    def follow(self, die):
        """The type a DIE refers to, without typedefs and qualifiers."""
        while True:
            ref = die.attrs.get("type")
            if ref is None:
                raise ValueError(f"a {die.tag} has no type")
            die = self.dies[ref.strip("<>").removeprefix("0x")]
            if die.tag not in WRAPPERS:
                return die

    def fields(self, die):
        """(size in bits, frozen set of (bit offset, bit size)) of every scalar in a type."""
        key = id(die)
        if key not in self.cache:
            self.cache[key] = self.measure(die)
        return self.cache[key]

    def measure(self, die):
        if die.tag in SCALARS:
            bits = die.int("byte_size") * 8
            return bits, frozenset({(0, bits)})
        if die.tag == "array_type":
            count = 1
            for dim in die.children:
                if dim.tag == "subrange_type":
                    count *= dim.int("count", dim.int("upper_bound", -1) + 1)
            bits, inner = self.fields(self.follow(die))
            return bits * count, frozenset((i * bits + o, s) for i in range(count) for o, s in inner)
        if die.tag in RECORDS:
            if "declaration" in die.attrs:
                raise ValueError(f"struct {die.attrs.get('name')} is only declared")
            found = set()
            for member in die.children:
                if member.tag != "member":
                    continue
                if "bit_size" in member.attrs:
                    found.add((member.int("data_bit_offset"), member.int("bit_size")))
                    continue
                base = member.int("data_member_location", 0) * 8
                found.update((base + o, s) for o, s in self.fields(self.follow(member))[1])
            return die.int("byte_size") * 8, frozenset(found)
        raise ValueError(f"cannot lay out a {die.tag}")


def measure(cc, readelf, flags):
    """Compile the probe with the target's own flags and return its schema, sizes and fingerprint."""
    with tempfile.TemporaryDirectory() as tmp:
        obj = os.path.join(tmp, "probe.o")
        for cmd, source in (([cc, *shlex.split(flags), "-fno-lto", "-gdwarf-5", "-x", "c", "-c", "-o", obj, "-"], PROBE),
                            ([readelf, "--debug-dump=info", obj], None)):
            p = subprocess.run(cmd, input=source, capture_output=True, text=True, cwd=ROOT)
            if p.returncode:
                raise ValueError(f"{cmd[0]} failed on the save layout probe: {p.stderr.strip()[:2000]}")
    dies = read_dwarf(p.stdout)
    variables = {d.attrs["name"]: d for d in dies.values() if d.tag == "variable" and "name" in d.attrs}
    values = {d.attrs["name"].removeprefix("PROBE_"): d.int("const_value") for d in dies.values()
              if d.tag == "enumerator" and d.attrs["name"].startswith("PROBE_")}

    layout, blocks, digest = Layout(dies), {}, hashlib.sha256()
    for name in CONSTANTS:
        digest.update(f"{name} {values[name]}\n".encode())
    for name in STRUCTS:
        bits, fields = layout.fields(layout.follow(variables[f"gProbe{name}"]))
        blocks[name] = bits // 8
        digest.update(f"{name} {bits}\n".encode())
        for offset, size in sorted(fields):
            digest.update(f"{offset} {size}\n".encode())
    return {"saveSchema": values[SCHEMA], "saveLayoutSha256": digest.hexdigest(), "saveBytes": blocks}


def load_accepted():
    with open(ACCEPTED, encoding="utf-8") as f:
        return json.load(f)


def changes(old, new):
    moved = [f"{name} {old['saveBytes'].get(name)} -> {size} bytes" for name, size in new["saveBytes"].items()
             if old["saveBytes"].get(name) != size]
    return ", ".join(moved) or "fields moved, sizes are the same"


def problem(target, found, accepted):
    """Why this layout may not be built, or None."""
    record = f"make accept-save-layout BUILD={target}"
    old = accepted.get(target)
    if old is None:
        return f"{target} has no accepted save layout. Record it with: {record}"
    if found["saveSchema"] < old["saveSchema"]:
        return f"{SCHEMA} went back from {old['saveSchema']} to {found['saveSchema']}. A schema number is never reused"
    changed = found["saveLayoutSha256"] != old["saveLayoutSha256"]
    if found["saveSchema"] == old["saveSchema"]:
        if changed:
            return (f"the save layout of {target} changed but {SCHEMA} is still {old['saveSchema']} "
                    f"({changes(old, found)}). Undo the change, or bump the schema in include/constants/save.h")
        return None
    return f"{SCHEMA} is now {found['saveSchema']}, accepted for {target} is {old['saveSchema']}. Record it with: {record}"


def accept(target, found):
    accepted = load_accepted()
    old = accepted.get(target)
    if old and found["saveSchema"] <= old["saveSchema"]:
        why = problem(target, found, accepted)
        if why:
            raise ValueError(why)
        return f"{target}: already accepted, schema {found['saveSchema']}"
    accepted[target] = found
    with open(ACCEPTED, "w", encoding="utf-8") as f:
        f.write(json.dumps(accepted, indent=2, sort_keys=True) + "\n")
    return f"{target}: accepted schema {found['saveSchema']}, layout {found['saveLayoutSha256']}"


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--accept", metavar="TARGET", required=True)
    ap.add_argument("--cc", required=True)
    ap.add_argument("--readelf", required=True)
    ap.add_argument("--cflags", required=True)
    args = ap.parse_args(argv[1:])
    try:
        print(accept(args.accept, measure(args.cc, args.readelf, args.cflags)))
    except (OSError, ValueError, KeyError) as err:
        sys.exit(f"save_layout: {err}")


if __name__ == "__main__":
    main(sys.argv)
