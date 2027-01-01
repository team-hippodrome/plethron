#!/usr/bin/env python3
"""Refresh translations/pt_moves.csv: Portuguese with the moves' Portuguese names.

  python3 tools/text/pt_moves.py           rewrite the derived rows
  python3 tools/text/pt_moves.py --check   exit 1 when the file is out of date (CI-safe, no ROM)

Portuguese has no official translation of the moves' names, and the `pt` cells of ai.csv and human.csv keep the
English ones. pt_moves.csv holds the same strings with the Portuguese names, used while Options > Move names is
Portuguese (port setting gPort.EnglishMoveNames = 0); with English, the default, the port reads the tables as before.

The file has two kinds of rows:
- `*_MOVE_NAME`: the Portuguese name of each move, kept by hand (from stadion's T25 `pt` column, Title Case).
- every other row is derived: a string whose `pt` cell (human.csv first, then ai.csv) names a move in English, with
  the name replaced. The TM cards' columns are padded again. Rows whose note starts with "By hand" are kept as they
  are (line breaks chosen by hand); the script only warns when their source changed.

Item names (THUNDER_STONE_ITEM_NAME), species categories (*_CATEGORY) and DEBUG_* rows keep the English words.
"""
import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import tables  # noqa: E402

NAME = "pt_moves"
SKIP = re.compile(r"(_ITEM_NAME|_CATEGORY)$|^DEBUG_")
DERIVED_NOTE = "Derived by tools/text/pt_moves.py from the pt cell"
TM_NAME_COL, TM_TYPE_COL = 15, 24  # where the TM card's type and "PP" start (see any *_TM_CARD row)


def tm_line(line, en_name, pt_name):
    """The TM card's first line with the Portuguese name: the type and PP columns kept where they fit."""
    m = re.match(r"^(.*?) +(\S+?) *(PP .*)$", line)  # (some cells lack the space before PP)
    assert m and m.group(1) == en_name, (line, en_name)
    typ, pp = m.group(2), m.group(3)
    head = pt_name.ljust(TM_NAME_COL - 1) + " "
    return (head + typ).ljust(TM_TYPE_COL - 1) + " " + pp


def derive(key, text, names, pattern):
    if key.endswith("_TM_CARD"):
        first, rest = text.split("\n", 1)
        m = pattern.match(first)
        return tm_line(first, m.group(1), names[m.group(1)]) + "\n" + rest
    return pattern.sub(lambda m: names[m.group(1)], text)


def build():
    ai, p1 = tables.read("ai")
    human, p2 = tables.read("human")
    cur, p3 = tables.read(NAME)
    problems = p1 + p2 + p3
    names = {}  # English name -> Portuguese
    moves = []
    for key, row in cur.items():
        if key.endswith("_MOVE_NAME"):
            base = ai.get(key)
            if base is None:
                problems.append("%s.csv %s: id not in ai.csv" % (NAME, key))
                continue
            moves.append(dict(row, md5=base["md5"], addr=base["addr"]))
            en, _ = tables.effective(key, "pt", human, ai)
            if row["pt"]:
                names[en] = row["pt"]
    pattern = re.compile(r"(?<![\w'-])(" + "|".join(map(re.escape, sorted(names, key=len, reverse=True))) +
                         r")(?![\w'-])")
    out = list(moves)
    for key, base in ai.items():
        if key.endswith("_MOVE_NAME") or SKIP.search(key):
            continue
        text, _ = tables.effective(key, "pt", human, ai)
        if not text or not pattern.search(text):
            continue
        new = derive(key, text, names, pattern)
        old = cur.get(key)
        if old is not None and old["note"].startswith("By hand"):
            if pattern.sub(lambda m: names[m.group(1)], text).replace("\n", " ") != old["pt"].replace("\n", " "):
                print("warning: %s is kept by hand but its pt source changed" % key, file=sys.stderr)
            out.append(dict(old, md5=base["md5"], addr=base["addr"]))
            continue
        row = {h: "" for h in tables.HEADER}
        row.update(id=key, md5=base["md5"], addr=base["addr"], pt=new, note=DERIVED_NOTE)
        out.append(row)
    return out, cur, problems


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    out, cur, problems = build()
    for p in problems:
        print(p, file=sys.stderr)
    if problems:
        return 1
    if a.check:
        same = [r["id"] for r in out] == list(cur) and all(cur[r["id"]] == r for r in out)
        if not same:
            print("%s.csv is out of date: run tools/text/pt_moves.py" % NAME, file=sys.stderr)
        return 0 if same else 1
    tables.write(NAME, out)
    print("%s.csv: %d move names, %d derived rows" % (NAME, sum(r["id"].endswith("_MOVE_NAME") for r in out),
                                                   sum(not r["id"].endswith("_MOVE_NAME") for r in out)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
