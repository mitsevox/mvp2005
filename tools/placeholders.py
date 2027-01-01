#!/usr/bin/env python3
"""The placeholder names in the game code: classes, functions and variables named by an offset, an
address or a number because what they are is not known yet (fidelity rule 6). They are allowed while the code around
them is in progress, and this list keeps every one of them in sight until it gets a real name.

    python3 tools/placeholders.py show     print the list and its count
    python3 tools/placeholders.py write    rewrite docs/placeholders.tsv from the source and symbols
    python3 tools/placeholders.py check    fail when docs/placeholders.tsv is not current

`check` runs in CI (Tool tests). A PR that adds or removes a placeholder therefore changes
docs/placeholders.tsv, and the count moves where a reviewer sees it.

What counts as a placeholder:
- a class, struct or union defined in game source (src/, imported units excluded) whose name holds `Unk`
  (`cAIManagerUnk8`, `cFielderAIUnkC4`) or ends in an offset: a capitalised word, then two or
  more uppercase hex digits with at least one digit (`cPlayerPart580`, `cSub5F4`, `cPlayerNode618`);
- a named function or global in config/<target>/symbols.txt whose own name holds `Unk` or names a
  vtable slot (`Unk801D7FCC`, `GetUnk28`, `OnSetUnk40`, `Slot8`, `ChooserSlot13`). Members of a
  placeholder class are covered by the class's row; dtk's default names (`fn_`, `lbl_`) are
  unnamed, not placeholders;
- a function declared in game source with such a name (`Unk08`, `Slot8`, `ClipSlot17`) that has no
  symbol of its own (a pure or not yet split virtual, an inline, a declared-only call), listed as
  `Class::Name` with its file;
- a function or global, in either of those two lists, whose name says that nothing uses it and then
  has a number or an address (`UnusedQuery7`, `gUnusedLoopWord1`, `sUnused8061F84C`), which is there
  because its role is not known. Without one (`gUnusedList`, `DrawUnusedDebugText`) the name says
  which thing it is;
- a unit in config/<target>/splits.txt named by an address because no map, path or string names its
  file: `snd/Unk803A9450.c`, `unk_800034a0.cpp`, or anything in a folder named `unk`.
`Unknown` is a word, not a placeholder, and the classes in FORMAT_NAMES only look as if they ended in
an offset."""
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
# Names of animation formats: F1 and F3 are the one or three floats of a key, not an offset. The
# three players have EA's names (refnames/moh3.tsv), and the three maps are named after them.
FORMAT_NAMES = {"DeltaF1", "DeltaF3", "StatelessF3", "FnDeltaF1", "FnDeltaF3", "FnStatelessF3"}
OFFSET_CLASS = re.compile(r"[A-Z][a-z]+(?=[0-9A-F]*[0-9])[0-9A-F]{2,}$")
CLASS_DEF = re.compile(r"^\s*(?:class|struct|union)\s+(\w+)\s*(?::[^;{]*)?\{", re.M)
# A function declaration or in-class definition: a return type, then the name and its parameters.
# A constructor (no return type), a member initializer (`mUnk68(1)`) or a call does not match.
DECLARATION = re.compile(
    r"^[ \t]*(?:(?:virtual|static|inline|extern)\s+)*(?:const\s+)?"
    r"(?!return\b|delete\b|else\b|new\b)[A-Za-z_][\w:<>]*[ \t*&]+(\w+)\s*\([^;{}]*\)\s*"
    r"(?:const\s*)?(?:=\s*0\s*)?[;{]", re.M)
SLOT_NAME = re.compile(r"^[A-Za-z]*Slot\d+$")
UNUSED_NUMBER = re.compile(r"(?:Unused|Unread)(?:\w*\d|8[0-9A-F]{7})$")
SYMBOL = re.compile(r"^(\S+)\s*=\s*\.?\w+:0x([0-9A-Fa-f]+);")


def is_placeholder(name):
    return name not in FORMAT_NAMES and bool(UNK.search(name) or OFFSET_CLASS.search(name))


def is_placeholder_member(name):
    """Whether a function's or variable's own name is a placeholder."""
    return bool(UNK.search(name) or SLOT_NAME.match(name) or UNUSED_NUMBER.search(name))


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


def class_spans(text):
    """(start, end, name) of every class, struct or union body in text, by brace matching."""
    spans = []
    for m in CLASS_DEF.finditer(text):
        depth, i = 0, m.end() - 1
        while i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        spans.append((m.end(), i, m.group(1)))
    return spans


def owner_at(spans, pos):
    inside = [(start, name) for start, end, name in spans if start <= pos <= end]
    return max(inside)[1] if inside else None


def source_declarations(with_symbols=()):
    """Placeholder-named functions declared in game source that have no symbol of their own."""
    skip = imported_units()
    rows = {}
    for path in sorted((ROOT / "src").rglob("*")):
        if path.suffix not in (".h", ".hpp", ".c", ".cpp"):
            continue
        rel = path.relative_to(ROOT / "src").as_posix()
        if Path(rel).with_suffix("").as_posix() in skip:
            continue
        text = path.read_text(errors="replace")
        spans = class_spans(text)
        for m in DECLARATION.finditer(text):
            name = m.group(1)
            if not is_placeholder_member(name):
                continue
            owner = owner_at(spans, m.start(1))
            if name == owner or (owner, name) in with_symbols:  # a constructor, or has code
                continue
            rows.setdefault(f"{owner}::{name}" if owner else name, "src/" + rel)
    return [("declared", name, where) for name, where in rows.items()]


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
        if name and is_placeholder_member(name):
            rows.append(("symbol", symbol, "0x" + address))
    return rows


UNIT_PLACEHOLDER = re.compile(r"^unk_?[0-9A-Fa-f]{6,8}$", re.I)


def is_placeholder_unit(unit):
    """A split unit named by an address because no evidence names its file: `snd/Unk803A9450.c`,
    `unk/unk_800034a0.cpp`, or anything in a folder named `unk`."""
    path = Path(unit)
    return bool(UNK.search(path.name) or UNIT_PLACEHOLDER.match(path.stem)
                or "unk" in (part.lower() for part in path.parts[:-1]))


def split_units(text=None):
    rows = []
    if text is None:
        text = (ROOT / "config" / TARGET / "splits.txt").read_text()
    unit = None
    for line in text.splitlines():
        if line and not line[0].isspace() and line.endswith(":") and line != "Sections:":
            unit = line[:-1]
            continue
        m = re.match(r"\s+\.text\s+start:0x([0-9A-Fa-f]+)", line)
        if m and unit and is_placeholder_unit(unit):
            rows.append(("unit", unit, "0x" + m.group(1).upper()))
    return rows


def collect():
    symbols = symbol_names()
    with_code = {(mangled_class(r[1]), own_name(r[1])) for r in symbols}
    return (sorted(source_classes()) + sorted(source_declarations(with_code))
            + sorted(symbols, key=lambda r: r[2]) + sorted(split_units(), key=lambda r: r[2]))


def render(rows):
    lines = ["\t".join(HEADER)]
    lines += ["\t".join(row) for row in rows]
    return "\n".join(lines) + "\n"


def summary(rows):
    count = {kind: sum(1 for r in rows if r[0] == kind) for kind in ("class", "declared", "symbol", "unit")}
    return (f"{len(rows)} placeholders: {count['class']} classes, {count['declared']} declared "
            f"functions with no symbol, {count['symbol']} functions and globals, {count['unit']} units")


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
