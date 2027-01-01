#!/usr/bin/env python3
"""Compare the *_Frlg maps, layouts, tilesets and wild encounters in this source tree
with a retail FireRed ROM.  Reads both, writes neither.

    python3 dev_scripts/verify_frlg_maps.py path/to/firered.gba

Tables are located by searching for Pallet Town's block data, so any revision works.
ROMs and anything dumped from them do not belong in this repository.
"""
import difflib, json, os, re, struct, subprocess, sys, tempfile
from collections import Counter, defaultdict

BASE = 0x08000000
DIRS = {"down": 1, "up": 2, "left": 3, "right": 4, "dive": 5, "emerge": 6}


def load(path):
    with open(path) as f:
        return json.load(f)


def num(v):
    return int(str(v), 0)


class Rom:
    def __init__(self, path):
        self.d = open(path, "rb").read()
        self.code = self.d[0xAC:0xB0].decode()
        self.version = {"BPRE": "FireRed"}[self.code]

    def u8(self, a): return self.d[a - BASE]
    def u16(self, a): return struct.unpack_from("<H", self.d, a - BASE)[0]
    def s16(self, a): return struct.unpack_from("<h", self.d, a - BASE)[0]
    def u32(self, a): return struct.unpack_from("<I", self.d, a - BASE)[0]
    def raw(self, a, n): return self.d[a - BASE:a - BASE + n]
    def is_ptr(self, v): return BASE < v < BASE + len(self.d)

    def refs(self, addr):
        pat, i = struct.pack("<I", addr), self.d.find(struct.pack("<I", addr))
        while i >= 0:
            if i % 4 == 0:
                yield i + BASE
            i = self.d.find(pat, i + 1)

    def lz77(self, a):
        size = self.u32(a) >> 8
        assert self.u8(a) == 0x10
        out, p = bytearray(), a - BASE + 4
        while len(out) < size:
            flags = self.d[p]; p += 1
            for bit in range(8):
                if len(out) >= size:
                    break
                if flags & (0x80 >> bit):
                    b0, b1 = self.d[p], self.d[p + 1]; p += 2
                    disp = ((b0 & 15) << 8 | b1) + 1
                    for _ in range((b0 >> 4) + 3):
                        out.append(out[-disp])
                else:
                    out.append(self.d[p]); p += 1
        return bytes(out[:size])


class Source:
    def __init__(self):
        g = load("data/maps/map_groups.json")
        self.groups = [g[n] for n in g["group_order"] if n.endswith("_Frlg")]
        self.maps, self.by_id = {}, {}
        for group in self.groups:
            for name in group:
                m = load(f"data/maps/{name}/map.json")
                self.maps[name] = m
                self.by_id[m["id"]] = name
        self.layouts = {l["id"]: l for l in load("data/layouts/layouts.json")["layouts"] if l.get("layout_version") == "frlg"}
        wild = load("src/data/wild_encounters.json")["wild_encounter_groups"]
        self.wild = next(x for x in wild if x["label"] == "gWildMonHeaders")["encounters"]
        self.tilesets = self.read_tilesets()

    @staticmethod
    def read_tilesets():
        headers = open("src/data/tilesets/headers.h").read()
        blob = "".join(open(f"src/data/tilesets/{n}.h").read() for n in ("graphics", "metatiles"))
        out = {}
        for name, body in re.findall(r"struct Tileset (gTileset_\w+)\s*=\s*\{(.*?)\n\};", headers, re.S):
            ref = {k: re.sub(r"^[^\w]+|[^\w]+$", "", v) for k, v in re.findall(r"\.(\w+) = ([^,]+),", body)}
            info = {"compressed": ref.get("isCompressed") == "TRUE"}
            for key in ("tiles", "metatiles", "palettes"):
                m = re.search(r"\b" + re.escape(ref.get(key, "?")) + r"\[\](?:\[16\])?\s*=\s*(.*?);", blob, re.S)
                info[key] = re.findall(r'"([^"]+/[^"]+)"', m.group(1)) if m else []
            out[name] = info
        return out


def pallet_groups(rom, src):
    """Find gMapGroups: block data -> layout -> map header -> group array -> group table."""
    town = next(i for i, g in enumerate(src.groups) if g[0] == "PalletTown_Frlg")
    block = open("data/layouts/PalletTown_Frlg/map.bin", "rb").read()
    layout = next(rom.refs(rom.d.index(block) + BASE)) - 12
    for header in rom.refs(layout):
        for array in rom.refs(header):
            for slot in rom.refs(array):
                table = slot - 4 * town
                if rom.is_ptr(rom.u32(table)) and rom.is_ptr(rom.u32(slot + 4)):
                    layouts = next(a for a in rom.refs(layout) if a != header)
                    return table, layouts
    raise SystemExit("gMapGroups not found")


def check_maps(rom, src, bad):
    table, _ = pallet_groups(rom, src)
    starts, a = [], table
    while rom.is_ptr(rom.u32(a)) and (not starts or rom.u32(a) > starts[-1]) and rom.u32(a) < table:
        starts.append(rom.u32(a)); a += 4
    ends = starts[1:] + [table]
    sizes = [(e - s) // 4 for s, e in zip(starts, ends)]
    print(f"  ROM: {len(sizes)} map groups, {sum(sizes)} maps; source: {len(src.groups)} groups, {len(src.maps)} maps")
    # Pair the two lists in order by layout contents, so maps the source lacks are reported.
    rom_list = [(gi, mi, rom.u32(starts[gi] + 4 * mi)) for gi, n in enumerate(sizes) for mi in range(n)]
    rom_keys, src_list = [], [n for g in src.groups for n in g]
    for _, _, h in rom_list:
        layout = rom.u32(h)
        w, ht = rom.u32(layout), rom.u32(layout + 4)
        rom_keys.append((w, ht, rom.raw(rom.u32(layout + 12), w * ht * 2)))
    src_keys = []
    for n in src_list:
        L = src.layouts[src.maps[n]["layout"]]
        w, ht = num(L["width"]), num(L["height"])
        src_keys.append((w, ht, open(L["blockdata_filepath"], "rb").read()[:w * ht * 2]))
    where, headers, tilesets, layout_ok = {}, {}, {}, set()
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, rom_keys, src_keys, autojunk=False).get_opcodes():
        for (gi, mi, h), name in zip(rom_list[i1:i2], src_list[j1:j2]):
            where[(gi, mi)] = name
            headers[name] = h
        n = min(i2 - i1, j2 - j1)
        for gi, mi, h in rom_list[i1 + n:i2]:
            ev, layout = rom.u32(h + 4), rom.u32(h)
            bad["map only in ROM"].append(f"{gi}.{mi} {rom.u32(layout)}x{rom.u32(layout + 4)}, {rom.u8(ev)} objects, {rom.u8(ev + 1)} warps, {'has' if rom.u32(h + 12) else 'no'} connections")
        for name in src_list[j1 + n:j2]:
            bad["map only in source"].append(name)
    dest = lambda g, m: where.get((g, m), (g, m))
    count = Counter()
    for name, h in headers.items():
        m = src.maps[name]
        layout, events, _, conns = (rom.u32(h + 4 * i) for i in range(4))
        L = src.layouts[m["layout"]]
        block = open(L["blockdata_filepath"], "rb").read()
        border = open(L["border_filepath"], "rb").read()
        w, ht, bp, mp, ts1, ts2 = (rom.u32(layout + 4 * i) for i in range(6))
        if (w, ht, rom.u8(layout + 24), rom.u8(layout + 25)) != tuple(num(L[k]) for k in ("width", "height", "border_width", "border_height")):
            bad["layout size"].append(name)
        if rom.raw(mp, w * ht * 2) != block[:w * ht * 2]:
            n = sum(x != y for x, y in zip(struct.iter_unpack("<H", rom.raw(mp, w * ht * 2)), struct.iter_unpack("<H", block[:w * ht * 2])))
            bad["blocks"].append(f"{name} ({n} of {w * ht})")
        if rom.raw(bp, len(border)) != border:
            bad["border"].append(name)
        layout_ok.add(m["layout"])
        tilesets[L["primary_tileset"]] = ts1
        tilesets[L["secondary_tileset"]] = ts2
        # connections
        got = []
        if conns:
            for i in range(rom.u32(conns)):
                c = rom.u32(conns + 4) + 12 * i
                got.append((rom.u8(c), struct.unpack("<i", rom.raw(c + 4, 4))[0], dest(rom.u8(c + 8), rom.u8(c + 9))))
        want = [(DIRS[c["direction"]], num(c["offset"]), src.by_id.get(c["map"], c["map"])) for c in m.get("connections") or []]
        count["connections"] += len(got)
        if got != want:
            bad["connections"].append(f"{name}: ROM {got} source {want}")
        # events; shared_events_map reuses another map's
        e = src.maps[src.by_id.get(m["shared_events_map"], m["shared_events_map"])] if m.get("shared_events_map") else m
        nobj, nwarp, ncoord, nbg = (rom.u8(events + i) for i in range(4))
        pobj, pwarp, _, _ = (rom.u32(events + 4 + 4 * i) for i in range(4))
        warps = []
        for i in range(nwarp):
            q = pwarp + 8 * i
            warps.append((rom.s16(q), rom.s16(q + 2), rom.u8(q + 5), rom.u8(q + 6), rom.u8(q + 7)))
        ws = e["warp_events"]
        count["warps"] += nwarp
        if len(ws) != nwarp:
            bad["warps"].append(f"{name}: ROM {nwarp} source {len(ws)}")
        for i, (r, s) in enumerate(zip(warps, ws)):
            wid = {"WARP_ID_DYNAMIC": 127, "WARP_ID_SECRET_BASE": 126, "WARP_ID_NONE": 255}.get(str(s["dest_warp_id"]))
            wid = num(s["dest_warp_id"]) if wid is None else wid
            target = "dynamic" if (r[3], r[4]) == (127, 127) else dest(r[4], r[3])
            starget = "dynamic" if s["dest_map"] == "MAP_DYNAMIC" else src.by_id.get(s["dest_map"], s["dest_map"])
            if (r[0], r[1], r[2], target) != (num(s["x"]), num(s["y"]), wid, starget):
                bad["warps"].append(f"{name} #{i}: ROM {(r[0], r[1], r[2], target)} source {(s['x'], s['y'], s['dest_warp_id'], starget)}")
        robj = [(rom.s16(pobj + 24 * i + 4), rom.s16(pobj + 24 * i + 6)) for i in range(nobj)]
        sobj = [(num(o["x"]), num(o["y"])) for o in e["object_events"]]
        count["objects"] += nobj
        if robj != sobj:
            bad["object positions"].append(f"{name}: {nobj} in ROM, {len(sobj)} in source")
        count["signs and hidden items"] += nbg
        if (ncoord, nbg) != (len(e["coord_events"]), len(e["bg_events"])):
            bad["trigger or sign count"].append(f"{name}: ROM {(ncoord, nbg)} source {(len(e['coord_events']), len(e['bg_events']))}")
        count["maps"] += 1
    unused = sorted(set(src.layouts) - layout_ok)
    print("  compared:", ", ".join(f"{v} {k}" for k, v in count.items()), f"+ {len(layout_ok)} layouts ({len(unused)} source layouts belong to no map)")
    return where, tilesets


def check_tilesets(rom, src, tilesets, bad):
    with tempfile.TemporaryDirectory() as tmp:
        for name, a in sorted(tilesets.items()):
            info = src.tilesets.get(name)
            if not info or not info["metatiles"]:
                bad["tileset not parsed"].append(name); continue
            compressed, tiles, pals, metas = rom.u8(a), rom.u32(a + 4), rom.u32(a + 8), rom.u32(a + 12)
            meta = open(info["metatiles"][0], "rb").read()
            if rom.raw(metas, len(meta)) != meta:
                n = sum(rom.raw(metas + i, 16) != meta[i:i + 16] for i in range(0, len(meta), 16))
                bad["metatiles"].append(f"{name} ({n} of {len(meta) // 16})")
            first, last = (7, 13) if rom.u8(a + 1) else (0, 7)
            for i in range(first, last):
                rows = open(os.path.splitext(info["palettes"][i])[0] + ".pal").read().split("\n")[3:19]
                pal = b"".join(struct.pack("<H", sum((int(c) >> 3) << (5 * k) for k, c in enumerate(r.split()))) for r in rows)
                if rom.raw(pals + 32 * i, 32) != pal:
                    bad["palettes"].append(f"{name} #{i}")
            png = info["tiles"][0].split(".")[0] + ".png"
            out = os.path.join(tmp, "t.4bpp")
            r = subprocess.run(["tools/gbagfx/gbagfx", png, out], capture_output=True, text=True)
            if r.returncode:
                bad["tiles not converted"].append(f"{name}: {r.stderr.strip()[:80]}"); continue
            want = open(out, "rb").read()
            got = rom.lz77(tiles) if compressed else rom.raw(tiles, len(want))
            n = min(len(want), len(got))
            if want[:n] != got[:n] or any(want[n:]) or any(got[n:]):
                bad["tiles"].append(f"{name} ({sum(want[i:i+32] != got[i:i+32] for i in range(0, max(len(want), len(got)), 32))} tiles)")
    print(f"  compared: {len(tilesets)} tilesets (tiles, metatiles, palettes)")


def species_names(rom):
    enc = lambda s: bytes(0xBB + ord(c) - 65 for c in s)
    i = rom.d.index(enc("BULBASAUR") + b"\xff") - 11
    names = {}
    for n in range(412):
        raw = rom.d[i + 11 * n:i + 11 * n + 11].split(b"\xff")[0]
        s = "".join(chr(b - 0xBB + 65) if 0xBB <= b <= 0xD4 else {0xB5: "_M", 0xB6: "_F", 0xA3: "2"}.get(b, "") for b in raw)
        names[n] = s.replace("_", "")
    return names


def check_wild(rom, src, where, bad):
    names = species_names(rom)
    entries = {}
    for e in src.wild:
        if rom.version in e["base_label"]:
            entries.setdefault(e["map"], []).append(e)
    want = [(src.by_id[k], x) for k in entries for x in entries[k]]
    # The header table is the longest run of 20-byte records whose (group, num) are real maps.
    rows, a = [], None
    route1 = next(k for k, v in where.items() if v == "Route1_Frlg")
    key = bytes([route1[0], route1[1], 0, 0])
    for m in re.finditer(re.escape(key), rom.d):
        a = m.start() + BASE
        ok = lambda p: (rom.u8(p), rom.u8(p + 1)) in where and rom.u16(p + 2) == 0 and all(v == 0 or rom.is_ptr(v) for v in (rom.u32(p + 4 + 4 * i) for i in range(4))) and any(rom.u32(p + 4 + 4 * i) for i in range(4))
        if a % 4 or not ok(a) or not ok(a + 20) or not ok(a - 20):
            continue
        while ok(a - 20):
            a -= 20
        while ok(a):
            rows.append(a); a += 20
        break
    kinds = (("land_mons", 12), ("water_mons", 5), ("rock_smash_mons", 5), ("fishing_mons", 10))
    got = {}
    for p in rows:
        rec = {}
        for i, (kind, n) in enumerate(kinds):
            info = rom.u32(p + 4 + 4 * i)
            if info:
                mons = rom.u32(info + 4)
                rec[kind] = (rom.u8(info), [(rom.u8(mons + 4 * j), rom.u8(mons + 4 * j + 1), names[rom.u16(mons + 4 * j + 2)]) for j in range(n)])
        got.setdefault(where[(rom.u8(p), rom.u8(p + 1))], []).append(rec)
    print(f"  compared: {len(rows)} encounter headers in ROM, {len(want)} in source")
    for name in sorted(set(got) | {n for n, _ in want}):
        s = []
        for n, e in want:
            if n == name:
                s.append({k: (e[k]["encounter_rate"], [(x["min_level"], x["max_level"], x["species"].replace("SPECIES_", "").replace("_", "")) for x in e[k]["mons"]]) for k, _ in kinds if k in e})
        if s != got.get(name):
            bad["encounters"].append(f"{name}: {diff(got.get(name), s)}")
    return got


def diff(a, b):
    if not a or not b or len(a) != len(b):
        return f"ROM has {len(a or [])} tables, source has {len(b or [])}"
    for x, y in zip(a, b):
        for k in sorted(set(x) | set(y)):
            if x.get(k) != y.get(k):
                if k not in x or k not in y or x[k][0] != y[k][0]:
                    return f"{k} rate or presence"
                return f"{k} " + "; ".join(f"slot {i} ROM {p} source {q}" for i, (p, q) in enumerate(zip(x[k][1], y[k][1])) if p != q)


def main():
    src, wild, failed = Source(), {}, False
    for path in sys.argv[1:]:
        rom, bad = Rom(path), defaultdict(list)
        print(f"{rom.version} ({rom.code} rev {rom.d[0xBC]})")
        where, tilesets = check_maps(rom, src, bad)
        check_tilesets(rom, src, tilesets, bad)
        wild[rom.version] = check_wild(rom, src, where, bad)
        for k, v in bad.items():
            failed = True
            print(f"  DIFFERENT {k}: {len(v)}")
            for line in v[:int(os.environ.get("SHOW", 8))]:
                print("     ", line[:260])
        if not bad:
            print("  everything compared is identical")
    return failed


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    sys.exit(main())
