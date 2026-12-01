#!/usr/bin/env python3
"""Place a related EA build's library objects in MVP's code (docs/filemap.md, "Library objects").

An SN linker map gives every object file's .text extent in the reference build. For each library
object (a member of a `.a` archive), this finds where the same object sits in MVP and checks the
bytes at both of its edges:

  1. Anchors. Each function the map lists in the object is fingerprinted as refmatch.py does
     (branch targets and 16-bit address immediates masked). A function whose fingerprint occurs
     exactly once among MVP's functions in the searched block is an anchor, at any size.
  2. Head and tail. The object's code from its first byte up to the first anchor, and from the last
     anchor to its last byte, is compared word for word (masked) with MVP's code at the same
     offsets from those anchors. When the head is identical and lands on an MVP function start,
     the object's start in MVP is that address; the same for the tail and the object's end
     (trailing zero padding is trimmed back to a function boundary).
  3. Whole object. With one offset for every anchor, the whole object is compared as well and the
     identical word count is reported; a lower count means MVP's version differs between the
     anchors.

The report says where each edge lands and whether its bytes were checked. It does not say which
object owns the MVP functions next to an edge: an edge is `exact` only when the neighbouring
object's own edge, or a static-init end (filemap.tsv), meets it, and that grading is done by hand in
evidence.tsv. Nothing from the reference build is written: the output is MVP addresses, the
object's file name and counts.

    python tools/research/objalign.py --elf REF.elf --map REF.map [--tsv out.tsv]
           [--block 0x80364000 0x80403F08]

Needs `ninja` to have run once (orig/ main.dol and config/ symbols.txt).
"""
import argparse
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import refmatch  # noqa: E402

# An SN ngcld map line: address, size, alignment, then a name indented by column.
LINE = re.compile(r"^([0-9a-f]{8}) ([0-9a-f]{8}) +\d+ (.*)$")


def map_objects(path):
    """The .text objects of an SN map, in link order: (file, address, size, [(addr, size)])."""
    objs, in_text, cur = [], False, None
    for raw in path.read_text(encoding="latin-1").splitlines():
        m = LINE.match(raw)
        if not m:
            continue
        addr, size, rest = int(m.group(1), 16), int(m.group(2), 16), m.group(3)
        indent, name = len(rest) - len(rest.lstrip(" ")), rest.strip()
        if indent == 8:
            in_text = name == ".text"
        elif in_text and indent == 16:
            cur = (name, addr, size, [])
            objs.append(cur)
        elif in_text and indent == 24 and cur and size:
            cur[3].append((addr, size))
    return objs


def words(image, addr, size):
    data = image.read(addr, size) if size > 0 else b""
    if data is None:
        return None
    return refmatch.mask(struct.unpack(">%dI" % (len(data) // 4), data[: len(data) // 4 * 4]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--elf", type=Path, required=True)
    ap.add_argument("--map", type=Path, required=True)
    ap.add_argument("--tsv", type=Path)
    ap.add_argument("--block", nargs=2, default=["0x80364000", "0x80403F08"])
    args = ap.parse_args()
    lo, hi = (int(x, 16) for x in args.block)

    mimg, mfuncs = refmatch.load_mvp()
    sizes = {addr: size for _, addr, size in mfuncs}
    by_fp = {}
    for _, addr, size in mfuncs:
        if lo <= addr < hi:
            by_fp.setdefault((refmatch.fingerprint(mimg.read(addr, size))[0], size), []).append(addr)
    rimg, _ = refmatch.load_elf(args.elf)

    rows = []
    for path, addr, size, funcs in map_objects(args.map):
        if ".a(" not in path:
            continue
        anchors = []
        for faddr, fsize in sorted(set(funcs)):
            hits = by_fp.get((refmatch.fingerprint(rimg.read(faddr, fsize))[0], fsize), [])
            if len(hits) == 1:
                anchors.append((faddr, hits[0]))
        # Keep the anchors that run forward together (a look-alike elsewhere breaks the chain).
        chain = anchors[:1]
        for faddr, maddr in anchors[1:]:
            if 0 < maddr - chain[-1][1] < 0x4000:
                chain.append((faddr, maddr))
        if not chain:
            continue
        (rfirst, mfirst), (rlast, mlast) = chain[0], chain[-1]
        start, end = addr + mfirst - rfirst, addr + size + mlast - rlast
        head = words(rimg, addr, rfirst - addr) == words(mimg, start, rfirst - addr)
        tail_len = addr + size - rlast
        tail = words(rimg, rlast, tail_len) == words(mimg, mlast, tail_len)
        while end not in sizes and end > start and mimg.read(end - 4, 4) == b"\0\0\0\0":
            end -= 4
        same = "-"
        if mfirst - rfirst == mlast - rlast:
            n = min(size, end - start) // 4 * 4
            ref_w, mvp_w = words(rimg, addr, n), words(mimg, start, n)
            same = "%d/%d" % (sum(a == b for a, b in zip(ref_w, mvp_w)), len(ref_w))
        rows.append((start, end, path.replace("\\", "/").split("/")[-1],
                     "yes" if head and start in sizes else "no",
                     "yes" if tail and (end in sizes or end >= hi) else "no",
                     len(chain), len(set(funcs)), same))

    rows.sort()
    out = open(args.tsv, "w") if args.tsv else sys.stdout
    out.write("start\tend\tobject\thead_checked\ttail_checked\tanchors\tlisted_functions\tidentical_words\n")
    for start, end, obj, head, tail, n_anchor, n_funcs, same in rows:
        out.write(f"0x{start:08X}\t0x{end:08X}\t{obj}\t{head}\t{tail}\t{n_anchor}\t{n_funcs}\t{same}\n")


if __name__ == "__main__":
    sys.exit(main())
