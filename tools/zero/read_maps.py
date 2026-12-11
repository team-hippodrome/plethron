#!/usr/bin/env python3 -I
"""Reads the per-image link maps of a Stadium Zero decomp build (pokestadium0: `make rom`, which writes
build/production/<image>/link.map) into one JSON table: for every image (resident, fragment000..258) its ROM range,
link address and every symbol the image defines or PROVIDEs. The port's generators read this table instead of the
maps, so they run without a decomp checkout once it exists.

Every address is read from the link map, where the linker has already resolved it, so this works for both the
fixed-address link scripts (pokestadium0 before d0882d48) and the shiftable ones (since d0882d48), whose parts are
placed by `ALIGN(...)` expressions and whose symbols are `PROVIDE(x = ADDR(.part_N) + off)` or `__bss + off`.
The shiftable build leaves a fragment's relocation table out of its parts (it is appended after linking), and bss
that overlays that table is NOLOAD there: the table is put back from the image size in the extraction manifest
(assets/production/manifest.json), as part of the last part when that is opaque bytes (a `.gap_*`) and as a part of
its own after an object's section, as the fixed-address scripts placed it; NOLOAD bss inside the stored image is
dropped, as the fixed-address scripts
had it (INFO). For the same decomp source both formats give the same table. The shiftable build PROVIDEs a `T_XXXXXXXX` marker for every raw address in its listings; those are not names and
are skipped (the few T_ labels the listings define themselves are kept, as before).

Usage: tools/zero/read_maps.py <pokestadium0 checkout> <out.json>"""
import json, re, sys, pathlib

dec = pathlib.Path(sys.argv[1])
out = {}
# each image's ROM offset (the decomp's storage mapping); the resident image's link map starts at ROM 0
roms = {"resident": 0}
for m in re.finditer(r"\[0x([0-9A-Fa-f]+), bin, fragment_image_(\d{3})_", (dec / "yamls/jp/mapping.yaml").read_text()):
    roms["fragment" + m.group(2)] = int(m.group(1), 16)
sizes = {}
manifest = dec / "assets/production/manifest.json"
if manifest.exists():
    sizes = {g["name"]: g["size"] for g in json.loads(manifest.read_text())["groups"]}
sym = re.compile(r"^\s+0x([0-9a-f]{8,16})\s+([A-Za-z_.$][\w.$]*)\s*$")
prov = re.compile(r"^\s+0x([0-9a-f]{8,16})\s+PROVIDE \(([A-Za-z_]\w*) = ")
marker = re.compile(r"^T_[0-9A-F]{8}$")
# output section headers: name, vram, size and (for loaded parts) the load address = offset in the image's ROM range.
# A long name would put the numbers on the next line; .part_N/.nobits_N are short enough not to.
sect = re.compile(r"^\.(part|nobits)_(\d+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)(?:\s+load address 0x([0-9a-f]+))?")


for img in sorted((dec / "build/production").iterdir()):
    mp = img / "link.map"
    if not mp.exists():
        continue
    ld = (img / "link.ld").read_text(errors="replace")
    # only NOLOAD bss is runtime-only storage; INFO bss overlays bytes the image stores (relocation scratch)
    noload = set(re.findall(r"^\.nobits_(\d+)\s[^\n]*\(NOLOAD\)", ld, re.M))
    defined, provided, parts, nobits = {}, {}, [], []
    gaps = set()  # parts that hold opaque bytes (assembly.o's .gap_* sections)
    in_map = False
    for line in mp.read_text(errors="replace").splitlines():
        if not in_map:
            in_map = line.startswith("Linker script and memory map")
            continue
        m = sect.match(line)
        if m:
            kind, idx, va, size, lma = m.group(1), m.group(2), int(m.group(3), 16), int(m.group(4), 16), m.group(5)
            if kind == "part" and size:
                parts.append([va, int(lma, 16), size])
            elif kind == "nobits" and idx in noload:
                nobits.append([va, size])
            continue
        if parts and re.match(r"^ \.gap_[0-9A-Fa-f]+\s", line):
            gaps.add(len(parts) - 1)
            continue
        m = prov.match(line)
        if m:
            if not marker.match(m.group(2)):
                provided[m.group(2)] = int(m.group(1), 16)
            continue
        m = sym.match(line)
        if m:
            defined.setdefault(m.group(2), int(m.group(1), 16))
    if parts and img.name.startswith("fragment") and img.name in sizes:
        i = max(range(len(parts)), key=lambda i: parts[i][1])
        va, off, size = parts[i]
        if off + size < sizes[img.name]:
            if i in gaps:
                parts[i][2] = sizes[img.name] - off
            else:
                parts.append([va + size, off + size, sizes[img.name] - off - size])
    nobits = [n for n in nobits if not any(p[0] <= n[0] and n[0] + n[1] <= p[0] + p[2] for p in parts)]
    out[img.name] = {"vram": min(p[0] for p in parts) if parts else None, "rom": roms.get(img.name, 0),
                     "parts": parts, "nobits": nobits, "defined": defined, "provided": provided}
json.dump(out, open(sys.argv[2], "w"), indent=1, sort_keys=True)
print(len(out), "images,", sum(len(v["defined"]) for v in out.values()), "defined symbols")
