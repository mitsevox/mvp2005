#!/usr/bin/env python3
"""Cut the game objects' .rodata and .bss: where each object's data starts and ends, edge by edge.

The game objects' .text units come from objedges.py (one object per stretch between static-init
ends). The linker lays out each object's .rodata and .bss in the same order as its .text, so the
data of object k sits between the data of objects k-1 and k+1. Two kinds of evidence say where:

1. Reads. The data the object's own code addresses (any instruction, through the dtk relocations
   in the build asm). Data read from two or more objects is a shared global (an `extern const`, a
   pooled constant) and is left out.
2. Header block (.rodata only). Every game object includes EA's shared headers, and their inline
   functions put the same strings into its .rodata, one copy per object: "soa allocator NEW"
   (sometimes not present), "X", the geomlib header paths from geomray.h on, then
   "EAGL::GCBuffer::mbegin". objedges.py counts one geomray.h copy per object, 33 in all. The
   block comes at the start of the object's .rodata: the first one starts the game .rodata
   section itself, and in 30 of the 33 objects every read lies at or above the block (the other
   three read 1 or 2 items just below it, which the cut then includes).

Per edge (the start of object k):
  .rodata cut = the start of k's header block, or k's first read item where k reads data
                below its block (above everything k-1 reads)
  .bss cut    = k's first read item
  exact       = only alignment padding (zero bytes, under 8) lies between the end of k-1's last
                read item and the cut: both sides' evidence meets at the cut
  provisional = unread data lies between them; the rule above places it, and the window
                (its size and first strings) is printed
A read of object k outside its own span is a stray (a read of another object's data through an
extern); strays are counted and left out.

Run after a build (it reads the dtk asm for relocations):

  python configure.py && ninja
  python3 tools/research/datacuts.py            # scorecard, one row per object and section
  python3 tools/research/datacuts.py --splits   # the .rodata/.bss lines for splits.txt
"""
import argparse
import bisect
import collections
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from objedges import DOL, GAME, KEY, SYMBOLS, Dol, load_functions, split_units  # noqa: E402

BANDS = {
    # game .rodata: the .rodata section start up to the first EA library unit (snd saems.c)
    ".rodata": (0x805A2DA0, 0x80609480),
    # game .bss: the .bss section start up to the end of the last SDK unit's .bss (vi.c). The
    # linker puts the COMMON block (uninitialised non-static globals, read from many objects)
    # after every object's .bss, so it belongs to no object and is left out.
    ".bss": (0x80686860, 0x806E01A8),
}
SOA = b"soa allocator NEW\x00"


def load_symbols():
    """dtk symbols per section: sorted starts and their sizes."""
    syms = collections.defaultdict(dict)
    for line in SYMBOLS.open():
        m = re.match(r"\S+ = (\.\w+):0x([0-9A-Fa-f]+);.*?size:0x([0-9A-Fa-f]+)", line)
        if m:
            syms[m.group(1)][int(m.group(2), 16)] = int(m.group(3), 16)
    return {sec: (sorted(d), d) for sec, d in syms.items()}


def header_blocks(dol, lo, hi):
    """Start of each header block in .rodata: "soa allocator NEW" and "X" before the geomray.h path."""
    out = []
    for a, _ in dol.find_all(KEY, lo, hi):
        while dol.read(a - 1, 1) not in (b"\x00", b""):
            a -= 1                                       # back to the start of the path string
        if dol.read(a - 4, 2) == b"X\x00":
            a -= 4
            if dol.read(a - 0x14, len(SOA)) == SOA:
                a -= 0x14
        out.append(a)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--splits", action="store_true", help="print the .rodata/.bss lines per unit")
    args = ap.parse_args()

    dol = Dol(DOL)
    fns = load_functions()
    syms = load_symbols()
    in_game = lambda a: any(lo <= a < hi for lo, hi in GAME)
    units = [u for u in split_units() if in_game(u[0])]
    units.sort()
    starts = [f["start"] for f in fns]

    def reads_of(unit, lo, hi):
        s, e, _ = unit
        out = collections.defaultdict(set)
        for i in range(bisect.bisect_left(starts, s), bisect.bisect_left(starts, e)):
            for a, insn in fns[i]["refs"]:
                if lo <= a < hi:
                    out[a].add(insn)
        return out

    def item_end(sec, a, insns):
        """End of the item read at a, and whether its size is known: a C string's NUL or the load's
        width. Anything else (an array or struct read through its base address) is at least 4 bytes;
        dtk's symbol sizes run up to the next symbol, so they say nothing about where it ends."""
        s = dol.cstr(a) if sec == ".rodata" and "addi" in insns else None
        if s is not None:
            return a + len(s) + 1, True
        if insns and insns <= {"lfd", "stfd", "lfs", "stfs"} and insns & {"lfd", "stfd"}:
            return a + 8, True
        for width, ops in ((4, {"lfs", "stfs", "lwz", "stw"}), (2, {"lhz", "lha", "sth"}), (1, {"lbz", "stb"})):
            if insns and insns <= ops:
                return a + width, True
        return a + 4, False

    def is_symbol_start(sec, a):
        return a in syms[sec][1]

    def window(lo, hi):
        blob = dol.read(lo, max(0, hi - lo)) if lo < hi else b""
        strs = [m.group().decode() for m in re.finditer(rb"[\x20-\x7e]{3,}", blob)]
        return blob, strs

    game_fns = {i for u in units for i in range(bisect.bisect_left(starts, u[0]), bisect.bisect_left(starts, u[1]))}
    rows, cuts = [], collections.defaultdict(list)
    for sec, (lo, hi) in BANDS.items():
        allreads = [reads_of(u, lo, hi) for u in units]
        reads = [set(r) for r in allreads]
        owner = collections.defaultdict(set)
        for k, r in enumerate(reads):
            for a in r:
                owner[a].add(k)
        # left out: data two game objects read, and data code outside them reads (an SDK or
        # library global the game reads through an extern)
        shared = {a for a, ks in owner.items() if len(ks) > 1}
        shared |= {a for i, f in enumerate(fns) if i not in game_fns for a, _ in f["refs"] if lo <= a < hi}
        own = [sorted(a for a in r if a not in shared) for r in reads]

        if sec == ".rodata":
            blocks = header_blocks(dol, lo, hi)
            if len(blocks) != len(units):
                raise SystemExit(f"{len(blocks)} header blocks for {len(units)} objects")
            span = [(blocks[k], blocks[k + 1] if k + 1 < len(units) else hi) for k in range(len(units))]
        else:
            # .bss has no bytes: span each object from the middle of its reads to its neighbours'
            med = [o[len(o) // 2] for o in own]
            if med != sorted(med):
                raise SystemExit(".bss order differs from .text order")
            span = [(med[k - 1] + 1 if k else lo, med[k + 1] if k + 1 < len(units) else hi) for k in range(len(units))]

        inside = [[a for a in own[k] if span[k][0] <= a < span[k][1]] for k in range(len(units))]
        # reads of k below its header block, above everything k-1 reads: k's data before the block
        early = [[] for _ in units]
        if sec == ".rodata":
            for k in range(1, len(units)):
                top = max(inside[k - 1])
                early[k] = [a for a in own[k] if top < a < span[k][0]]
        if sec == ".rodata":
            below = [f"{units[k][2].split('/')[-1]} {len(e)}" for k, e in enumerate(early) if e]
        mine = [sorted(early[k] + inside[k]) for k in range(len(units))]
        stray = [len(own[k]) - len(mine[k]) for k in range(len(units))]

        for k, u in enumerate(units):
            if not mine[k]:
                raise SystemExit(f"{u[2]}: no {sec} reads")
            if sec == ".rodata":
                start = min(mine[k][0], span[k][0])
            else:
                start = mine[k][0] if k else lo
            if k == 0:
                start, grade, note = lo, "exact", "section start"
            else:
                p = max(mine[k - 1])
                prev_end, known = item_end(sec, p, allreads[k - 1][p])
                gap = start - prev_end
                if gap < 0:
                    raise SystemExit(f"{u[2]} {sec}: {units[k - 1][2]} data runs past the cut {start:08X}")
                blob, strs = window(prev_end, start) if sec == ".rodata" else (b"", [])
                if known and gap < 8 and not blob.strip(b"\x00"):
                    grade, note = "exact", f"padding {gap:#x}"
                else:
                    grade = "provisional"
                    note = f"window {gap:#x} after {units[k - 1][2].split('/')[-1]}"
                    if strs:
                        note += f" ({len(strs)} strings: " + ", ".join(x[-40:] for x in strs[:3]) + ")"
                    if not known:
                        note += f"; its last read {p:08X} is an array or struct of unknown size"
            if not is_symbol_start(sec, start):
                note += "; not a dtk symbol start"
            cuts[u[2]].append([sec, start, None])
            rows.append([u[2], sec, start, grade, len(mine[k]), stray[k], note])
        # each object ends where the next starts; the last ends where code outside the game objects
        # first reads above it (the linkonce pool's and the libraries' data follow the game's)
        top = max(mine[-1])
        after = min(a for i, f in enumerate(fns) if i not in game_fns for a, _ in f["refs"] if top < a < hi)
        top_end, known = item_end(sec, top, allreads[-1][top])
        if top_end > after:
            raise SystemExit(f"{sec}: the last game object's data runs past {after:08X}")
        tail = rows[-1]
        tail[-1] += f"; ends at {after:08X}, the first {sec} read by code outside the game objects"
        tail[-1] += f" ({after - top_end:#x} after its last read item{'' if known else ' of unknown size'})"
        for k, u in enumerate(units):
            cuts[u[2]][-1][2] = cuts[units[k + 1][2]][-1][1] if k + 1 < len(units) else after
        for r, u in zip(rows[-len(units):], units):
            r.insert(3, cuts[u[2]][-1][2])

    # The mode code's .text sits after the SDK while its .rodata and .bss sit before the libraries'
    # data. dtk derives one link order from every section, so it could not place these two objects'
    # data when the first cuts were made: --splits leaves them out. Since 2026-12-25 tools/dol_split.py
    # shows dtk their .text as a section of its own, and splits.txt has their ranges by hand.
    mode = {u[2] for u in units if u[0] >= GAME[1][0]}
    print(f"# {len(units)} game objects; .rodata cut at each object's header block, .bss at its first read item")
    print(f"# .rodata reads below the object's own header block: {', '.join(below) or 'none'}")
    print(f"# --splits leaves out the {len(mode)} mode-code objects ({', '.join(sorted(mode))}): their .text "
          "follows the SDK, their data precedes the libraries', and dtk needs one link order")
    print("unit\tsection\tstart\tend\tedge\treads\tstray\tnote")
    for name, sec, start, end, grade, n, st, note in rows:
        print(f"{name}\t{sec}\t{start:08X}\t{end:08X}\t{grade}\t{n}\t{st}\t{note}")

    if args.splits:
        print()
        for name, cs in cuts.items():
            if name in mode:
                continue
            print(f"{name}:")
            for sec, s, e in cs:
                print(f"\t{sec:<11} start:0x{s:08X} end:0x{e:08X}")


if __name__ == "__main__":
    main()
