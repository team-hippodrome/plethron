#!/usr/bin/env python3
"""Checks translations/launcher.csv against the launcher's code (src/port/launcher_text.h).

The launcher's strings are the English text inside LT("..."), LTF("...", ...) and N_("...") in src/port/ (adjacent
literals joined, a "##id" suffix dropped). This lists the strings the table lacks, the rows no code uses any more and
the rows with an empty language cell, and exits 1 when a string is missing.

    python3 tools/text/check_launcher_text.py            # report
    python3 tools/text/check_launcher_text.py --write    # also add the missing strings as rows (en filled, rest empty)
"""
import argparse
import csv
import io
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent.parent
TABLE = ROOT / "translations" / "launcher.csv"
COLUMNS = ["id", "en", "ja", "es", "de", "pt", "ko", "fr", "it", "note"]
LANGS = COLUMNS[2:-1]
LITERAL = r'"(?:[^"\\\n]|\\.)*"'
CALL = re.compile(r'\b(?:LT|LTF|N_)\(\s*((?:' + LITERAL + r'\s*)+)[,)]')
ESCAPES = {"n": "\n", "t": "\t", '"': '"', "\\": "\\", "'": "'"}


def unescape(body):
    return re.sub(r'\\(.)', lambda m: ESCAPES.get(m.group(1), m.group(1)), body)


def code_strings():
    found = {}
    for path in sorted((ROOT / "src" / "port").rglob("*.c*")):
        text = path.read_text(encoding="utf-8")
        for m in CALL.finditer(text):
            parts = re.findall(LITERAL, m.group(1))
            s = "".join(unescape(p[1:-1]) for p in parts)
            s = s.split("##")[0]
            if s:
                line = text.count("\n", 0, m.start()) + 1
                found.setdefault(s, f"{path.relative_to(ROOT)}:{line}")
    return found


def make_id(en, taken):
    base = re.sub(r"[^A-Z0-9]+", "_", en.upper()).strip("_")[:40].rstrip("_") or "TEXT"
    ident, n = "LAUNCHER_" + base, 2
    while ident in taken:
        ident, n = f"LAUNCHER_{base}_{n}", n + 1
    taken.add(ident)
    return ident


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--write", action="store_true", help="add the missing strings to the table")
    args = ap.parse_args()
    rows = list(csv.DictReader(TABLE.open(encoding="utf-8", newline=""))) if TABLE.exists() else []
    have = {r["en"]: r for r in rows}
    used = code_strings()
    missing = [s for s in used if s not in have]
    unused = [r["en"] for r in rows if r["en"] not in used]
    empty = {lang: [r["id"] for r in rows if not r.get(lang)] for lang in LANGS}
    for s in missing:
        print(f"missing: {used[s]}: {s!r}")
    for s in unused:
        print(f"unused row: {have[s]['id']}: {s!r}")
    for lang, ids in empty.items():
        if ids:
            print(f"{lang}: {len(ids)} empty cells ({', '.join(ids[:5])}{' ...' if len(ids) > 5 else ''})")
    print(f"{len(used)} strings in the code, {len(rows)} rows, {len(missing)} missing, {len(unused)} unused")
    if args.write and missing:
        taken = {r["id"] for r in rows}
        for s in missing:
            rows.append({"id": make_id(s, taken), "en": s, "note": ""})
        out = io.StringIO()
        w = csv.DictWriter(out, fieldnames=COLUMNS, lineterminator="\n")
        w.writeheader()
        for r in rows:
            w.writerow({c: r.get(c, "") or "" for c in COLUMNS})
        TABLE.write_text(out.getvalue(), encoding="utf-8")
        print(f"added {len(missing)} rows to {TABLE.relative_to(ROOT)}")
        return 0
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
