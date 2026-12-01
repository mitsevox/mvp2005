#!/usr/bin/env python3
"""Count EA's game-code objects by their copies of shared header paths (docs/filemap.md).

EA's assert macro passes __FILE__, so an inline from a header that asserts puts that header's
path into the .rodata of every object that uses it. The linker keeps one copy per object. In
MVP's game code the paths of geomlib.h, geomray.h, ... and main/tp.h always appear together, as
one block per object, usually ahead of that object's own .cpp paths (not always: geomlib's
collisionmesh.cpp and collisionspheregroup.cpp sit before its block; no code references them, and
they are geomlib's only because its exact .rodata range holds them). An object's files are settled
by .text references to their paths where any exist, otherwise by .rodata position, provisional
unless an exact .rodata range bounds it. This prints the blocks (keyed on
geomray.h) and the .cpp paths around them in .rodata order, then compares the block COUNT with
the static-init file ends in filemap.tsv; it does not check the pairing. An object with neither
a static initializer nor a header block is invisible to it.

  python tools/research/tuheaders.py
"""
import re
import struct

DOL = "orig/GV4E69-rev0/sys/main.dol"
FILEMAP = "config/GV4E69-rev0/filemap.tsv"
KEY = b"common/geomlib/geomray.h"


def sections(data: bytes):
    offs = struct.unpack(">18I", data[0:72])
    addrs = struct.unpack(">18I", data[72:144])
    sizes = struct.unpack(">18I", data[144:216])
    return [(o, a, s) for o, a, s in zip(offs, addrs, sizes) if s]


def to_addr(secs, off: int):
    for o, a, s in secs:
        if o <= off < o + s:
            return a + off - o
    return None


def main() -> None:
    data = open(DOL, "rb").read()
    secs = sections(data)
    events = []
    for m in re.finditer(rb"[A-Za-z:]*/mvp2004/source/([\x20-\x7e]+?\.(?:cpp|h))\x00", data):
        path = m.group(1)
        if path == KEY:
            events.append((to_addr(secs, m.start()), "BLOCK"))
        elif path.endswith(b".cpp"):
            events.append((to_addr(secs, m.start()), path.decode()))
    events.sort()
    blocks = 0
    for addr, what in events:
        if what == "BLOCK":
            blocks += 1
            print(f"{addr:08X}  header block {blocks}")
        else:
            print(f"{addr:08X}    {what}")
    ends = {"game": 0}
    for line in open(FILEMAP):
        cols = line.rstrip("\n").split("\t")
        if len(cols) > 2 and cols[2] == "end" and cols[0] == "game":
            ends["game"] += 1
    print(f"header blocks: {blocks}; static-init ends in game code (filemap.tsv): {ends['game']}")


if __name__ == "__main__":
    main()
