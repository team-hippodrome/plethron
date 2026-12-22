#!/usr/bin/env python3
"""Check translations/port_kana.csv against the code.

The port's own strings (enhancement overlays, the language select note) show their kana from port_kana.csv when the
game runs in the original language (にほんご). The code names them as Str("PORT_ID", "English") or
Port_Text_KanaOr("PORT_ID", ...). This lists ids the code uses that have no row or an empty kana cell, and rows
nothing uses. Exit status 1 when something is missing.
"""
import csv
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
USE = re.compile(r'(?:\bStr|Port_Text_KanaOr)\(\s*"([A-Z][A-Z0-9_]+)"')


def main():
    used = set()
    for path in list((ROOT / "src/port").rglob("*.c*")) + list((ROOT / "game/src").rglob("*.c")):
        used.update(USE.findall(path.read_text(encoding="utf-8", errors="replace")))
    with open(ROOT / "translations/port_kana.csv", encoding="utf-8", newline="") as f:
        rows = {r["id"]: r["kana"] for r in csv.DictReader(f)}
    missing = sorted(i for i in used if not rows.get(i))
    unused = sorted(set(rows) - used)
    for i in missing:
        print("missing or empty: %s" % i)
    for i in unused:
        print("unused row: %s" % i)
    print("%d ids in the code, %d rows, %d missing, %d unused" % (len(used), len(rows), len(missing), len(unused)))
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
