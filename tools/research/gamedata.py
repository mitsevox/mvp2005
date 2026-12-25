#!/usr/bin/env python3
"""Check whose .data each stretch of the game's .data is: one row per game object in splits.txt.

The linker lays out the objects' .data in the order of their .text (class tables come later, in
one pool, so they are not between them). Three things in main.dol say where one object ends:

1. The debug pages' pair. EA's header of the debug menu's pages defines two floats, 0.1 and 0
   (gIncrementStep and gNoStep, the steps of its lines "Increment" and "LastVelocityMPH"). An
   object that reads the header has the pages' texts in its .rodata and its own pair in .data.
2. Pointers. A word of an object's .data that points to a text points into its own .rodata.
3. Reads. An item that one object's code alone reads is mostly that object's.

An object's .data starts at a multiple of 8. Columns: the range; the copies of the page texts in
the object's .rodata; the addresses of its pairs; the pointers into its own .rodata and into
other objects'; the items only its code reads, items it shares and items only others read.
The last row counts the texts and the pairs. The mode code's two objects have no .rodata range in
splits.txt (dtk's link order, docs/filemap.md), so their ranges stand here.

  python configure.py && ninja && python3 tools/research/gamedata.py
"""
import bisect
import collections
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from objedges import DOL, SPLITS, Dol, load_functions  # noqa: E402

BAND = (0x8060F128, 0x80622E38)     # the first object's data to the first render method's
PAGE_TEXT = b"VelocityMPHVariance\0"
PAIR = struct.pack(">2f", 0.1, 0.0)
# floats 0.1 with a 0 behind them that code reads as settings of their own
READ_SETTINGS = {0x8061D470, 0x8061F78C, 0x8061F7D4, 0x8062077C}
MODE = {"common/frontend/screens/screens_all.cpp": {".rodata": (0x805F3568, 0x805FDA00), ".data": (0x806215B8, 0x80622810)},
        "common/tourneylogic/tourneylogic_all.cpp": {".rodata": (0x805FDA00, 0x80605478), ".data": (0x80622810, 0x80622E38)}}


def sections():
    units, cur = collections.defaultdict(dict), None
    for line in SPLITS.open():
        if line.strip().endswith(":") and not line[0].isspace():
            cur = line.strip()[:-1]
        m = re.match(r"\s+(\.\w+)\s+start:0x(\w+) end:0x(\w+)", line)
        if m:
            units[cur][m[1]] = (int(m[2], 16), int(m[3], 16))
    for name, ranges in MODE.items():
        units[name].update(ranges)
    return units


def main():
    dol, units = Dol(DOL), sections()
    objects = sorted((r[".data"], n) for n, r in units.items() if ".data" in r and BAND[0] <= r[".data"][0] < BAND[1])
    text = sorted((r[".text"], n) for n, r in units.items() if ".text" in r)
    rodata = [(r[".rodata"], n) for n, r in units.items() if ".rodata" in r]
    starts = [t[0][0] for t in text]
    readers = collections.defaultdict(set)
    for f in load_functions():
        k = bisect.bisect_right(starts, f["start"]) - 1
        for a, _ in f["refs"]:
            if BAND[0] <= a < BAND[1]:
                readers[a].add(text[k][1])
    print("start\tend\tunit\tpage texts\tpairs\town pointers\tother pointers\tonly own reads\tshared\tonly others")
    texts, pairs, last = 0, 0, BAND[0]
    for (lo, hi), name in objects:
        if lo - last >= 8 or lo < last or lo % 8:
            print(f"# {last:08X}..{lo:08X}: a gap, an overlap or a start that is no multiple of 8")
        last = hi
        ro = units[name].get(".rodata", (0, 0))
        n = dol.read(ro[0], ro[1] - ro[0]).count(PAGE_TEXT) if ro[0] else 0
        mine = [a for a in range(lo, hi, 4) if dol.read(a, 8) == PAIR and a not in READ_SETTINGS]
        words = [struct.unpack(">I", dol.read(a, 4))[0] for a in range(lo, hi - 3, 4)]
        own = sum(ro[0] <= w < ro[1] for w in words)
        other = sum(a <= w < b for w in words for (a, b), u in rodata if u != name)
        kinds = collections.Counter("own" if r == {name} else "shared" if name in r else "others"
                                    for a, r in readers.items() if lo <= a < hi)
        texts, pairs = texts + n, pairs + len(mine)
        print(f"{lo:08X}\t{hi:08X}\t{name}\t{n}\t{','.join(f'{a:08X}' for a in mine) or '-'}\t{own}\t{other}"
              f"\t{kinds['own']}\t{kinds['shared']}\t{kinds['others']}")
    print(f"# {texts} objects' .rodata hold the page texts, {pairs} pairs")


if __name__ == "__main__":
    main()
