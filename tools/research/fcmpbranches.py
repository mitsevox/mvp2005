#!/usr/bin/env python3
"""Count how each float compare in a split asm file is used: the -ffast-math signature.

GCC 2.95 (ProDG) branches on a plain float compare differently with and without -ffast-math
(docs/compiler.md "Gameplay objects"): without it, > and < skip with ble/bge and >= and <= with
cror + bns; with it, > and < skip with cror + bso and >= and <= with blt/bgt.

Rule: for each fcmpu/fcmpo, read forward to the first of: a conditional branch (any b<cond>,
including the branch-to-LR and -to-CTR forms such as bsolr, bltlr), an mfcr (the compare is used
as a value), the next fcmp, or an unconditional b, blr or bctr (then it counts as other). Calls
(bl) and other instructions in between are read past. The condition is the mnemonic with lr/ctr and +/- hints stripped.

Output per file: counts of ordered (so, gt, lt), unordered-signature (ns, le, ge), equality
(eq, ne), value (mfcr) and other (no conditional branch before the next fcmp or an unconditional branch, or bun/bnu), then the
branches by condition.

usage: fcmpbranches.py <asm file>...
"""
import re
import sys

ORDERED = {"so", "gt", "lt"}
NO_FAST_MATH = {"ns", "le", "ge"}
EQUALITY = {"eq", "ne"}


def classify(lines, i, conds):
    for line in lines[i + 1:]:
        op = line.split()[0] if line.split() else ""
        if op.startswith("fcmp") or op in ("b", "blr", "bctr"):
            return "other"
        if op.startswith("mfcr"):
            return "value"
        m = re.match(r"b(so|ns|gt|lt|ge|le|eq|ne|un|nu)(lr|ctr)?l?[+-]?$", op)
        if m:
            c = m.group(1)
            conds[c] = conds.get(c, 0) + 1
            if c in ORDERED:
                return "ordered"
            if c in NO_FAST_MATH:
                return "no-fast-math"
            if c in EQUALITY:
                return "equality"
            return "other"
    return "other"


def main():
    for path in sys.argv[1:]:
        lines = [l.split("*/\t", 1)[1].strip() for l in open(path) if l.startswith("/*") and "*/\t" in l]
        counts = {k: 0 for k in ("fcmp", "ordered", "no-fast-math", "equality", "value", "other")}
        conds = {}
        for i, line in enumerate(lines):
            if line.startswith(("fcmpu", "fcmpo")):
                counts["fcmp"] += 1
                counts[classify(lines, i, conds)] += 1
        print(path, " ".join(f"{k}={v}" for k, v in counts.items()),
              "|", " ".join(f"b{c}={n}" for c, n in sorted(conds.items())))


if __name__ == "__main__":
    main()
