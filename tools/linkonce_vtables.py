#!/usr/bin/env python3
"""Take the vtables that one game object gave the original into an object of their own.

GCC 2.95 puts each vtable in a weak `.gnu.linkonce.d._vt.<class>` section. SN's ngcld put them all
after every object's .data, object by object in link order, and kept the first copy of each class
(docs/compiler.md "Vtables"). So each game object has one unbroken run of them, and each run is a unit:
linkonce/vtables/<path of the game object>.s. `linkonce_data.py` takes the tables out of our objects,
because dtk cannot give a game object a range that far back.

This tool makes the compiled side of such a unit. For every vtable symbols.txt names in the unit's
range, in address order, it takes the copy of that one game object. A run can have a table that only a
function the linker dropped made that object write; the unit then names a second object of ours
(configure.py, "also"), and the copy comes from the first of them that has one. A table that none of
them makes stays absent. It adds no data. A copy is left out
too when it is not the original's: another size, a pointer that does not reach the address the
original's has, or another number, a missing pointer included. The build prints how many of the tables
are absent or left out; --verbose, and a build that fails, says which and why.

A unit whose tables are all there is Matching in configure.py: the game then links this object, and
main.dol: OK proves every number and every pointer of it. With --strict (configure.py passes it for
those units) an absent table, or one that was left out, fails the build.

usage: linkonce_vtables.py --unit <unit> [--strict] [--verbose] --out <object> @<file naming the objects' files>
"""
import argparse
import os
from pathlib import Path
import struct
import sys

from linkonce_data import ROOT, VER, dol_reader
from linkonce_pool import STB_GLOBAL, Pool, Section, named
from literal_check import R_PPC_ADDR32, Elf, Symbols
from strip_unused import unit_ranges

PREFIX = ".gnu.linkonce.d."
STT_OBJECT = 1


def pointers(path, elf, index):
    """[(offset, name, addend)] of the pointers in a vtable's section, the empty first entries aside."""
    found = []
    for off, typ, sym, addend in elf.relocs.get(index, []):
        target = named(path, elf, elf.symbols[sym], addend)
        if typ != R_PPC_ADDR32 or not target:
            sys.exit(f"linkonce_vtables: {path}: {elf.sections[index]['name']}+{off:#x} is not a pointer to a function")
        found.append((off, *target))
    return found


def difference(address, size, body, found, symbols, read):
    """The first thing in which our table is not the original's, or None."""
    if len(body) != size:
        return f"it is {len(body)} bytes and the original is {size}"
    pointers = {off: (name, addend) for off, name, addend in found}
    for off in range(0, size, 4):
        reached, = struct.unpack(">I", read(address + off, 4))
        if off not in pointers:
            number, = struct.unpack_from(">I", body, off)
            if number != reached:
                return f"it has the number {number:#x} at +{off:#x} and the original has {reached:#010x}"
            continue
        name, addend = pointers[off]
        if name not in symbols.by_name:
            return f"it has {name} at +{off:#x}, which symbols.txt does not name"
        if reached not in [a + addend for a in symbols.by_name[name]]:
            return f"it has {name} at +{off:#x} and the original has {reached:#010x}"
    return None


def main():
    parser = argparse.ArgumentParser(description="Take one game object's vtables into an object of their own.")
    parser.add_argument("--unit", required=True)
    parser.add_argument("--strict", action="store_true")
    parser.add_argument("--verbose", action="store_true")
    parser.add_argument("--out", required=True)
    parser.add_argument("objects", help="@file with the objects' paths")
    args = parser.parse_args()
    (start, end), = unit_ranges(args.unit)[".data"]
    symbols, read = Symbols(os.path.join(ROOT, "config", VER, "symbols.txt")), dol_reader()
    ours = {}
    for path in Path(args.objects.lstrip("@")).read_text().split():
        elf = Elf(path)
        for index, section in enumerate(elf.sections):
            if section["name"].startswith(PREFIX):
                ours.setdefault(section["name"][len(PREFIX):], (path, elf, index))

    pool = Pool()
    data = Section(".data")
    pool.sections = {".data": data}
    absent, kept = [], 0
    for address, (name, size) in sorted(symbols.by_address.items()):
        if not start <= address < end:
            continue
        if name not in ours:
            absent.append(f"{name}: absent, our object does not make it")
            continue
        path, elf, index = ours[name]
        found = pointers(path, elf, index)
        body = bytearray(elf.section_bytes(index))
        wrong = difference(address, size, body, found, symbols, read)
        if wrong:
            absent.append(f"{name}: left out, {wrong}")
            continue
        for off, _, _ in found:
            body[off:off + 4] = bytes(4)  # SN's assembler leaves a number under each pointer
        at = data.add(body, 8)
        kept += 1
        pool.symbols["", name] = (name, at, len(body), STB_GLOBAL, STT_OBJECT, ".data")
        for off, target, addend in found:
            data.relocs.append((at + off, R_PPC_ADDR32, pool.external(target), addend))
    pool.write(args.out)
    if absent:
        print(f"linkonce_vtables: {args.unit}: {len(absent)} of {len(absent) + kept} tables are absent or not right",
              file=sys.stderr)
    if args.verbose or args.strict:
        for line in absent:
            print(f"  {line}", file=sys.stderr)
    if absent and args.strict:
        sys.exit(1)


if __name__ == "__main__":
    main()
