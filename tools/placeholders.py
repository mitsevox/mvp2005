#!/usr/bin/env python3
"""The placeholder names in the game code: classes and functions named by an offset or an address
because what they are is not known yet (fidelity rule 6). They are allowed while the code around
them is in progress, and this list keeps every one of them in sight until it gets a real name.

    python3 tools/placeholders.py show     print the list and its count
    python3 tools/placeholders.py write    rewrite docs/placeholders.tsv from the source and symbols
    python3 tools/placeholders.py check    fail when docs/placeholders.tsv is not current

`check` runs in CI (Tool tests). A PR that adds or removes a placeholder therefore changes
docs/placeholders.tsv, and the count moves where a reviewer sees it.

What counts as a placeholder:
- a class or struct defined in game source (src/, imported units excluded) whose name holds `Unk`
  (`cPitcherAIUnk440`, `cPitcherAIUnkList`) or ends in an offset: a capitalised word, then two or
  more uppercase hex digits with at least one digit (`cPlayerPart580`, `cSub5F4`, `cPlayerNode618`);
- a named function or global in config/<target>/symbols.txt whose own name holds `Unk` or names a
  vtable slot (`Unk801D7FCC`, `GetUnk28`, `OnSetUnk40`, `Slot8`, `ChooserSlot13`). Members of a
  placeholder class are covered by the class's row; dtk's default names (`fn_`, `lbl_`) are
  unnamed, not placeholders;
- a virtual function declared in game source by its vtable slot (`Slot8`, `ClipSlot17`), listed as
  `Class::Name` with its header when it has no symbol of its own (a pure or not yet split slot).
`Unknown` is a word, not a placeholder."""
import argparse
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TARGET = "GV4E69-rev0"
LIST = ROOT / "docs" / "placeholders.tsv"
HEADER = ["kind", "name", "where"]

UNK = re.compile(r"Unk(?!now)")
OFFSET_CLASS = re.compile(r"[A-Z][a-z]+(?=[0-9A-F]*[0-9])[0-9A-F]{2,}$")
CLASS_DEF = re.compile(r"^\s*(?:class|struct)\s+(\w+)\s*(?::[^;{]*)?\{", re.M)
SLOT = re.compile(r"\b[A-Za-z]*Slot\d+(?=\s*\()")
SLOT_NAME = re.compile(r"^[A-Za-z]*Slot\d+$")
SYMBOL = re.compile(r"^(\S+)\s*=\s*\.?\w+:0x([0-9A-Fa-f]+);")


def is_placeholder(name):
    return bool(UNK.search(name) or OFFSET_CLASS.search(name))


def imported_units():
    units = set()
    path = ROOT / "config" / TARGET / "imported_units.tsv"
    if path.exists():
        with path.open(newline="") as f:
            for row in csv.DictReader(f, delimiter="\t"):
                units.add(Path(row["unit"]).with_suffix("").as_posix())
    return units


def source_classes():
    skip = imported_units()
    rows = {}
    for path in sorted((ROOT / "src").rglob("*")):
        if path.suffix not in (".h", ".hpp", ".c", ".cpp"):
            continue
        rel = path.relative_to(ROOT / "src").as_posix()
        if Path(rel).with_suffix("").as_posix() in skip:
            continue
        text = path.read_text(errors="replace")
        for m in CLASS_DEF.finditer(text):
            name = m.group(1)
            if is_placeholder(name):
                where = "src/" + rel
                # A class defined in several files (a stand-in and its owner) is listed once.
                rows.setdefault(name, where)
    return [("class", name, where) for name, where in rows.items()]


def source_slots(with_symbols=()):
    skip = imported_units()
    rows = {}
    for path in sorted((ROOT / "src").rglob("*.h")):
        rel = path.relative_to(ROOT / "src").as_posix()
        if Path(rel).with_suffix("").as_posix() in skip:
            continue
        text = path.read_text(errors="replace")
        classes = [(m.start(), m.group(1)) for m in CLASS_DEF.finditer(text)]
        for m in SLOT.finditer(text):
            owner = [name for start, name in classes if start < m.start()]
            if not owner:
                continue
            key = (owner[-1], m.group(0))
            if key not in with_symbols:
                rows.setdefault(f"{owner[-1]}::{m.group(0)}", "src/" + rel)
    return [("virtual", name, where) for name, where in rows.items()]


def own_name(symbol):
    """The function's or global's own name in a GCC 2.95 symbol; None for a constructor,
    destructor, vtable or static initializer, which belong to their class."""
    if symbol.startswith(("_vt.", "__vt", "_._", "_GLOBAL_", "__ti", "__tf")):
        return None
    if re.match(r"__\d|__[QHt]", symbol):
        return None
    if re.match(r"_\d+\w*\.", symbol):  # static member: _7cPlayer.sActionPool
        return symbol.rsplit(".", 1)[1]
    cut = symbol.find("__", 1)
    return symbol[:cut] if cut > 0 else symbol


def mangled_class(symbol):
    """The class a GCC 2.95 method symbol belongs to (`Name__<len><class>...`), or None."""
    cut = symbol.find("__", 1)
    m = re.match(r"(\d+)", symbol[cut + 2:]) if cut > 0 else None
    if not m:
        return None
    start = cut + 2 + len(m.group(1))
    return symbol[start:start + int(m.group(1))]


def symbol_names():
    rows = []
    path = ROOT / "config" / TARGET / "symbols.txt"
    for line in path.read_text().splitlines():
        m = SYMBOL.match(line)
        if not m:
            continue
        symbol, address = m.group(1), m.group(2).upper()
        if symbol.startswith(("fn_", "lbl_", "@")):
            continue
        name = own_name(symbol)
        if name and (UNK.search(name) or SLOT_NAME.match(name)):
            rows.append(("symbol", symbol, "0x" + address))
    return rows


def collect():
    symbols = symbol_names()
    with_code = {(mangled_class(r[1]), own_name(r[1])) for r in symbols}
    return (sorted(source_classes()) + sorted(source_slots(with_code))
            + sorted(symbols, key=lambda r: r[2]))


def render(rows):
    lines = ["\t".join(HEADER)]
    lines += ["\t".join(row) for row in rows]
    return "\n".join(lines) + "\n"


def summary(rows):
    count = {kind: sum(1 for r in rows if r[0] == kind) for kind in ("class", "virtual", "symbol")}
    return (f"{len(rows)} placeholders: {count['class']} classes, {count['virtual']} virtual slots, "
            f"{count['symbol']} functions and globals")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("command", choices=["show", "write", "check"])
    args = parser.parse_args()
    rows = collect()
    text = render(rows)
    if args.command == "show":
        sys.stdout.write(text)
        print(summary(rows))
        return 0
    if args.command == "write":
        LIST.write_text(text)
        print(f"placeholders: wrote {LIST.relative_to(ROOT)}; {summary(rows)}")
        return 0
    current = LIST.read_text() if LIST.exists() else ""
    if current == text:
        print(f"placeholders: list current; {summary(rows)}")
        return 0
    have = set(current.splitlines()[1:])
    want = set(text.splitlines()[1:])
    for line in sorted(want - have):
        print(f"placeholders: not listed: {line}")
    for line in sorted(have - want):
        print(f"placeholders: listed but gone: {line}")
    if have == want:
        print("placeholders: same entries, different order")
    print("placeholders: run `python3 tools/placeholders.py write` and commit docs/placeholders.tsv")
    return 1


if __name__ == "__main__":
    sys.exit(main())
