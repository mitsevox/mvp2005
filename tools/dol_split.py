#!/usr/bin/env python3
"""Split the original into objects with dtk when part of its .text was linked out of order.

EA's linker put the mode code (the menu screens and the franchise code) at the end of .text, after
the SDK, but the data of the same two objects between the game's and the libraries'. dtk works out
one order of the objects for the whole link, so it sees them both before and after the libraries and
stops with "Cyclic dependency encountered while resolving link order".

The order only clashes inside .text. This tool runs `dtk dol split` on a copy of the original in which
that section is two: the DOL header lists the code from the cut on as a section of its own. No byte of
the code or data differs. dtk reads copies of config.yml, symbols.txt and splits.txt that use the second
section's name for the addresses from the cut on; the objects it writes call both .text. The link script
(config/<target id>/ldscript.tpl) puts the objects from the cut on after all others, which gives the
original's one section back.

config/<target id>/ knows nothing of this. What dtk changes in its copies of symbols.txt and splits.txt
is written back there with the one name .text.

usage: dol_split.py --dtk <dtk> --cut <address> --name <section> <config.yml> <out dir>
       (configure.py: config.late_text)
"""
import argparse
import hashlib
import re
import struct
import subprocess
import sys
from pathlib import Path

TEXT_SLOTS = 7
SLOTS = 18
OFFSETS, ADDRESSES, SIZES = 0x00, 0x48, 0x90   # the DOL header's three tables, one word per section
WORK = "dtk"                                   # the copies' folder in the output directory
CUT_ALIGN = 32

SYMBOL = re.compile(r"^(\S+ = )\.text(:0x([0-9A-Fa-f]+);)", re.M)
SPLIT = re.compile(r"^(\t)\.text( +start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+).*)$", re.M)
SECTION = re.compile(r"^\t\.text .*\n", re.M)
ADDRESS = re.compile(r"\.text(:0x([0-9A-Fa-f]+))")


def cut_header(dol, cut):
    """The DOL with its .text section listed as two, the second from the cut on."""
    word = lambda at: struct.unpack_from(">I", dol, at)[0]
    texts = [i for i in range(TEXT_SLOTS) if word(SIZES + 4 * i)]
    slot = next((i for i in texts if word(ADDRESSES + 4 * i) < cut < word(ADDRESSES + 4 * i) + word(SIZES + 4 * i)), None)
    if slot is None:
        sys.exit(f"dol_split: no code section holds {cut:#010x}")
    if slot != texts[-1] or slot + 1 == TEXT_SLOTS:
        sys.exit("dol_split: the section to cut has to be the last code section, with a free place after it")
    out = bytearray(dol)
    offset, address, size = (word(table + 4 * slot) for table in (OFFSETS, ADDRESSES, SIZES))
    first = cut - address
    struct.pack_into(">I", out, SIZES + 4 * slot, first)
    for table, value in ((OFFSETS, offset + first), (ADDRESSES, cut), (SIZES, size - first)):
        struct.pack_into(">I", out, table + 4 * (slot + 1), value)
    return bytes(out)


def split_symbols(text, cut, name):
    return SYMBOL.sub(lambda m: f"{m[1]}{name if int(m[3], 16) >= cut else '.text'}{m[2]}", text)


def split_ranges(text, cut, name):
    def line(m):
        start, end = int(m[3], 16), int(m[4], 16)
        if start < cut < end:
            sys.exit(f"dol_split: the range {start:#010x}..{end:#010x} in splits.txt runs over the cut {cut:#010x}")
        return f"{m[1]}{name}{m[2]} rename:.text" if start >= cut else m[0]

    text, found = SECTION.subn(lambda m: f"{m[0]}\t{name} type:code align:{CUT_ALIGN}\n", text, count=1)
    if not found:
        sys.exit("dol_split: splits.txt lists no .text section")
    return SPLIT.sub(line, text)


def join_symbols(text, name):
    return re.sub(rf"^(\S+ = ){re.escape(name)}:", r"\1.text:", text, flags=re.M)


def join_ranges(text, name):
    """The one-section form again, with the column width of the other lines."""
    pattern = re.escape(name)
    text = re.sub(rf"^\t{pattern} +type:.*\n", "", text, flags=re.M)
    return re.sub(rf"^\t{pattern} +(start:\S+ end:\S+.*?) rename:\.text$", r"\t.text       \1", text, flags=re.M)


def setting(config, key):
    found = re.search(rf"^{key}: *(\S+)", config, re.M)
    if not found:
        sys.exit(f"dol_split: config.yml has no {key}")
    return found[1]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--dtk", required=True)
    ap.add_argument("--cut", required=True, type=lambda x: int(x, 0))
    ap.add_argument("--name", required=True)
    ap.add_argument("config", type=Path)
    ap.add_argument("out", type=Path)
    args = ap.parse_args()

    config = args.config.read_text(encoding="utf-8")
    original = Path(setting(config, "object_base")) / setting(config, "object")
    symbols, splits = Path(setting(config, "symbols")), Path(setting(config, "splits"))
    dol = original.read_bytes()
    if hashlib.sha1(dol).hexdigest() != setting(config, "hash"):
        sys.exit(f"dol_split: {original} is not the original config.yml names")

    work = args.out / WORK
    work.mkdir(parents=True, exist_ok=True)
    cut_dol = cut_header(dol, args.cut)
    (work / "main.dol").write_bytes(cut_dol)
    for path, split in ((symbols, split_symbols), (splits, split_ranges)):
        text = split(path.read_text(encoding="utf-8"), args.cut, args.name)
        (work / path.name).write_text(text, encoding="utf-8")
    values = {
        "object_base": work,
        "object": "main.dol",
        "hash": hashlib.sha1(cut_dol).hexdigest(),
        "symbols": work / symbols.name,
        "splits": work / splits.name,
    }
    for key, value in values.items():
        config = re.sub(rf"^{key}: .*$", lambda m: f"{key}: {value}", config, flags=re.M)
    config = ADDRESS.sub(lambda m: (args.name if int(m[2], 16) >= args.cut else ".text") + m[1], config)
    (work / "config.yml").write_text(config, encoding="utf-8")

    done = subprocess.run([args.dtk, "dol", "split", str(work / "config.yml"), str(args.out)])
    if done.returncode:
        sys.exit(done.returncode)

    for path, join in ((symbols, join_symbols), (splits, join_ranges)):
        text = join((work / path.name).read_text(encoding="utf-8"), args.name)
        if text != path.read_text(encoding="utf-8"):
            path.write_text(text, encoding="utf-8")

    # ninja looks at the files dtk read: name the ones the copies were made from
    dep = args.out / "dep"
    text = dep.read_text(encoding="utf-8")
    for name, path in (("main.dol", original), (symbols.name, symbols), (splits.name, splits)):
        text = text.replace((work / name).as_posix(), path.as_posix())
    dep.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    main()
