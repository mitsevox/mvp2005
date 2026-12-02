#!/usr/bin/env python3
"""Check EA's game-code objects edge by edge: one static initializer, one header block, data in order.

EA built its game code one object per folder group (docs/filemap.md "The gameplay objects").
Three checks, each from a different part of the binary, say where one object ends:

1. Static-init end. GCC 2.95 ends every object that has global objects with `_GLOBAL_$I` (or
   `_GLOBAL_$D`), listed in .ctors/.dtors; the next function starts a new object. The ends come
   from config/<target>/filemap.tsv.
2. Header block. EA's asserts put the shared header paths (geomlib.h, geomray.h, ... main/tp.h)
   into the .rodata of each object that includes them, one copy per object; most copies are not
   referenced by any code (tuheaders.py). This counts the geomray.h copies that fall inside each
   object's .rodata span: exactly one means the stretch between two static-init ends holds one
   object that includes those headers, not two.
3. Data order. GCC 2.95 writes an object's .rodata function by function in .text order (float
   pools per function, each string literal once per object, at its first use), and the linker
   lays objects' .rodata out in the same order as their .text. So the object-local data the last
   functions before an edge read must all lie below the data the first functions after it read.
   Object-local data here: lfs/lfd constants and C strings addressed with addi, in the game
   .rodata band. Data read from both sides of any static-init end is a shared global (an `extern
   const`, a pooled constant) and is left out; the count is printed.

The third check confirms edges; it does not find them (constant pools alone found 72 of 206 real
edges in the library block, docs/filemap.md "What did not work"). The edges this tool scores are
the static-init ends; checks 2 and 3 say whether each stretch between them is one object.

Run after a build (it reads the dtk asm for relocations):

  python configure.py && ninja
  python3 tools/research/objedges.py            # scorecard: every game-code static-init end
  python3 tools/research/objedges.py --splits   # the .text units the scorecard proves
"""
import argparse
import collections
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TARGET = "GV4E69-rev0"
DOL = ROOT / "orig" / TARGET / "sys" / "main.dol"
SYMBOLS = ROOT / "config" / TARGET / "symbols.txt"
FILEMAP = ROOT / "config" / TARGET / "filemap.tsv"
SPLITS = ROOT / "config" / TARGET / "splits.txt"
ASM = ROOT / "build" / TARGET / "asm"

RODATA = (0x805A2DA0, 0x80609480)  # game .rodata band: .rodata start up to the first EA library unit (snd saems.c)
KEY = rb"(?:C:)?/mvp2004/source/common/geomlib/geomray\.h\x00"
CPP = re.compile(rb"(?:C:)?/mvp2004/source/([\x20-\x7e]+?\.cpp)\x00")
# game code: before the linkonce pool and EA libraries, and the mode code after the SDK
GAME = [(0x800034A0, 0x803414A4), (0x8043FDB8, 0x805A2BC0)]


class Dol:
    def __init__(self, path):
        self.data = path.read_bytes()
        offs = struct.unpack(">18I", self.data[0:72])
        addrs = struct.unpack(">18I", self.data[72:144])
        sizes = struct.unpack(">18I", self.data[144:216])
        self.secs = [(o, a, s) for o, a, s in zip(offs, addrs, sizes) if s]

    def read(self, addr, n):
        for o, a, s in self.secs:
            if a <= addr < a + s:
                return self.data[o + addr - a:o + addr - a + n]
        return b""

    def cstr(self, addr):
        """The C string starting at addr (printable, 3+ chars, previous byte NUL), else None."""
        b = self.read(addr, 512)
        end = b.find(b"\0")
        if end < 3 or self.read(addr - 1, 1) not in (b"\0", b""):
            return None
        s = b[:end]
        return s if all(32 <= c < 127 or c in (9, 10) for c in s) else None

    def find_all(self, pattern, lo, hi):
        """Addresses in [lo, hi) where the regex matches."""
        out = []
        for o, a, s in self.secs:
            if a <= lo < a + s:
                blob = self.data[o + lo - a:o + min(hi, a + s) - a]
                out += [(lo + m.start(), m) for m in re.finditer(pattern, blob)]
        return out


def load_functions():
    """Every .text function in address order: start, end, and the data its instructions address."""
    symaddr = {}
    for line in SYMBOLS.open():
        m = re.match(r"(\S+) = \.\w+:0x([0-9A-Fa-f]+);", line)
        if m:
            symaddr[m.group(1)] = int(m.group(2), 16)
    ref = re.compile(r"([A-Za-z_$@.][\w$@.<>,:]*?)(?:\+0x([0-9A-Fa-f]+))?@(l|sda21)\b")
    fns, seen = {}, {}
    for path in ASM.rglob("*.s"):
        sec, cur = None, None
        for line in path.open(errors="replace"):
            if line.startswith((".text", ".init", ".section", ".data", ".rodata", ".bss", ".sdata", ".sbss")):
                sec = line.split()[1].rstrip(",") if line.startswith(".section") else line.split()[0]
                continue
            if sec != ".text":
                continue
            if line.startswith(".fn "):
                cur = {"name": line[4:].split(",")[0].strip(), "start": None, "end": None, "refs": [], "sda": 0}
            elif line.startswith(".endfn"):
                if cur and cur["start"] is not None:
                    if cur["start"] in seen:
                        # an old asm file left by an earlier split layout: the report would mix two layouts
                        raise SystemExit(f"stale asm: {cur['start']:08X} is in {seen[cur['start']]} and {path.relative_to(ASM)}; "
                                         f"delete {ASM} and rebuild")
                    seen[cur["start"]] = path.relative_to(ASM)
                    fns[cur["start"]] = cur
                cur = None
            elif cur is not None and line.startswith("/* "):
                addr = int(line[3:11], 16)
                if cur["start"] is None:
                    cur["start"] = addr
                cur["end"] = addr + 4
                body = line.split("*/", 1)[1].split(None, 1)
                insn, ops = (body + ["", ""])[:2]
                for m in ref.finditer(ops):
                    if m.group(3) == "sda21":
                        cur["sda"] += 1
                    if m.group(1) in symaddr:
                        cur["refs"].append((symaddr[m.group(1)] + int(m.group(2) or "0", 16), insn))
    return [fns[k] for k in sorted(fns)]


def static_init_ends():
    """Start addresses of the functions that follow a game-code static-init end (filemap.tsv)."""
    ends = []
    for line in FILEMAP.open():
        c = line.rstrip("\n").split("\t")
        if len(c) > 7 and c[0] == "game" and c[2] == "end" and c[7] == "exact":
            ends.append(int(c[5], 16))
    return ends


def split_units():
    units, cur = [], None
    for line in SPLITS.open():
        if line and not line[0].isspace() and line.rstrip().endswith(":") and not line.startswith("Sections"):
            cur = line.strip()[:-1]
        m = re.match(r"\s+\.text\s+start:0x(\w+) end:0x(\w+)", line)
        if m and cur:
            units.append((int(m.group(1), 16), int(m.group(2), 16), cur))
    return units


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--splits", action="store_true", help="print the proven .text units in splits.txt form")
    args = ap.parse_args()

    dol = Dol(DOL)
    fns = load_functions()
    idx = {f["start"]: i for i, f in enumerate(fns)}
    in_game = lambda a: any(lo <= a < hi for lo, hi in GAME)

    # object-local candidates: float constants and C strings in the game .rodata band
    def candidates(f):
        out = []
        for a, insn in f["refs"]:
            if not RODATA[0] <= a < RODATA[1]:
                continue
            if insn in ("lfs", "lfd") or (insn == "addi" and dol.cstr(a)):
                out.append(a)
        return out
    data = [candidates(f) for f in fns]

    # stretches between static-init ends; the edge is the function after the end
    after = []
    for e in static_init_ends():
        i = idx.get(e)
        if i is not None and i + 1 < len(fns):
            after.append(i + 1)
    after = sorted(set(after))
    game_bounds = sorted({idx[lo] for lo, _ in GAME if lo in idx} | {i for i in after})
    # every stretch is [b, next b) within one GAME range
    stretches = []
    for lo, hi in GAME:
        bs = [b for b in game_bounds if lo <= fns[b]["start"] < hi]
        last = max(i for i, f in enumerate(fns) if f["start"] < hi) + 1
        if fns[last - 1]["name"].startswith("gap_"):
            last -= 1                                   # trailing linker padding
        for a, b in zip(bs, bs[1:] + [last]):
            if any(not fns[i]["name"].startswith(("pad_", "gap_")) for i in range(a, b)):
                stretches.append((a, b))                # skip a stretch of linker padding only

    # shared globals: data read from more than one stretch
    owner = collections.defaultdict(set)
    for k, (a, b) in enumerate(stretches):
        for i in range(a, b):
            for x in data[i]:
                owner[x].add(k)
    shared = {x for x, ks in owner.items() if len(ks) > 1}
    local = [[x for x in d if x not in shared] for d in data]

    blocks = [a for a, _ in dol.find_all(KEY, *RODATA)]
    cpps = [(a, m.group(1).decode()) for a, m in dol.find_all(CPP, *RODATA)]
    splits = split_units()

    def unit_at(addr):
        for s, e, u in splits:
            if s <= addr < e:
                return (s, e, u)
        return None

    # Stretches in .rodata order (the mode code's .text sits after the libraries, its .rodata does
    # not). A read past the middle of a neighbouring stretch's data is a cross-object read (an
    # extern const in another object): listed as a stray and left out of the spans.
    reads = [[(x, i) for i in range(a, b) for x in local[i]] for a, b in stretches]
    med = [sorted(x for x, _ in r)[len(r) // 2] if r else None for r in reads]
    order = sorted((k for k in range(len(stretches)) if med[k] is not None), key=lambda k: med[k])
    pos = {k: n for n, k in enumerate(order)}
    # The claim is that .rodata follows .text: the stretches' .rodata order must be their .text
    # order (game code, then the mode code, whose .text sits after the SDK but whose .rodata does not).
    text_order = [k for k in range(len(stretches)) if med[k] is not None]
    misplaced = {k for n, k in enumerate(order) if text_order[n] != k}
    stray = {}
    for n, k in enumerate(order):
        lo = med[order[n - 1]] if n else RODATA[0]
        hi = med[order[n + 1]] if n + 1 < len(order) else RODATA[1]
        stray[k] = [(x, i) for x, i in reads[k] if not lo < x < hi]
    kept = {k: [x for x, i in reads[k] if (x, i) not in set(stray[k])] for k in order}
    top = {k: max(kept[k]) for k in order}
    bottom = {k: min(kept[k]) for k in order}

    print(f"# .rodata order equals .text order for {len(order) - len(misplaced)} of {len(order)} stretches")
    print(f"# {len(stretches)} game-code stretches between static-init ends; {len(shared)} .rodata addresses "
          f"read from two or more stretches left out; {len(blocks)} geomray.h copies in .rodata")
    print("start\tend\tfns\tsplit\tdata-order\tstray\tblocks\tsda21\tcpp")
    rows = []
    for k, (a, b) in enumerate(stretches):
        s0, s1 = fns[a]["start"], fns[b - 1]["end"]
        u = unit_at(s0)
        sda = sum(fns[i]["sda"] for i in range(a, b))
        if k not in pos:
            rows.append((s0, s1, b - a, u, "-", 0, 0, sda, []))
            print(f"{s0:08X}\t{s1:08X}\t{b - a}\t{u[2] if u else '-'}\tno data\t0\t-\t{sda}\t")
            continue
        n = pos[k]
        below = top[order[n - 1]] if n else RODATA[0] - 1
        verdict = "ok" if below < bottom[k] else f"FAIL ({below:08X} >= {bottom[k]:08X})"
        if not n:
            verdict = "first"
        if k in misplaced:
            verdict = f"FAIL (.rodata position {n}, .text position {text_order.index(k)})"
        span = (below, top[k])
        nb = [x for x in blocks if span[0] < x <= span[1]]
        paths = sorted({p for x, p in cpps if span[0] < x <= span[1]})
        st = stray[k]
        st_txt = f"{len(st)}" + (" (" + ", ".join(f"{fns[i]['start']:08X}->{x:08X}" for x, i in st[:3]) + ")" if st else "")
        rows.append((s0, s1, b - a, u, verdict, len(st), len(nb), sda, paths))
        print(f"{s0:08X}\t{s1:08X}\t{b - a}\t{u[2] if u else '-'}\t{verdict}\t{st_txt}\t{len(nb)}\t{sda}\t{' '.join(paths)}")

    if args.splits:
        print()
        for s0, s1, n, u, verdict, nst, nb, sda, paths in rows:
            if u is None and nb == 1 and verdict in ("ok", "first"):
                print(f"{s0:08X}..{s1:08X}\t{n} functions\t{' '.join(paths) or '(no .cpp path)'}")


if __name__ == "__main__":
    main()
