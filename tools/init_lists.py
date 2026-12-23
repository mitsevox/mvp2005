#!/usr/bin/env python3
"""Make a compiled file's start-up and exit entries fit the original's two lists.

GCC gives a file with global objects a function that runs at start-up and puts its address in .ctors.
When an object also has a destructor there is one for the end of the program, with its address in
.dtors. EA's linker gathered the .ctors words of all files in one list and the .dtors words in a
second one right after it, both in one DOL section, which splits.txt calls .ctordtor.

  start-up  The file's word has its own range in splits.txt, so .ctors only takes the name .ctordtor.
  exit      dtk puts the objects in one order for the whole link, and a file cannot come before and
            after the same other file. So a file cannot have a second range in .ctordtor, and the exit
            list stays one piece of the DOL's asm. Each word there names the exit function it points
            at, so once the file links, the word is the address of the function our source compiled to.
            This tool checks that the object asks for that word and no other, keeps its own .dtors out of
            the link, and lets the list see the function, which GCC makes static.

A start-up function is named after the first public name in its file. For a file without one GCC takes
the file's path and six characters that it draws anew in every run. This tool drops those six, so that
symbols.txt can name the function.

The build fails when the object has an entry splits.txt or the original's exit list has no place for.

usage: init_lists.py --unit <unit> <object>   (configure.py runs it for units that link)
"""
import argparse
import os
import re
import struct
import sys

from linkonce_data import dol_reader, symbol_addresses
from strip_unused import ROOT, SHT_RELA, STT_FUNC, STT_SECTION, VER, Elf, unit_ranges

R_PPC_ADDR32 = 1
LIST_START = 0xFFFFFFFF
LISTS = ".ctordtor"
SHF_ALLOC = 0x2


def exit_list(read):
    """The addresses in the original's exit list: the word 0xFFFFFFFF, the addresses, then a zero."""
    with open(os.path.join(ROOT, "config", VER, "symbols.txt")) as f:
        found = re.search(r"^__DTOR_LIST__ = \.\w+:0x(\w+);.*\bsize:0x(\w+)", f.read(), re.M)
    if not found:
        sys.exit("init_lists: symbols.txt has no __DTOR_LIST__ with a size")
    start, size = (int(x, 16) for x in found.groups())
    words = struct.unpack(f">{size // 4}I", read(start, size))
    if words[0] != LIST_START or 0 not in words:
        sys.exit("init_lists: __DTOR_LIST__ does not start with 0xFFFFFFFF and end with 0")
    return words[1 : words.index(0)]


def relocations(elf, section):
    """The section's relocations: (place, symbol, type, addend)."""
    for i, header in enumerate(elf.sections):
        if header[1] == SHT_RELA and header[7] == section:
            for place, info, addend in struct.iter_unpack(">IIi", bytes(elf.contents[i])):
                yield place, info >> 8, info & 0xFF, addend


def exit_function(elf):
    """The index of the function the object's .dtors word points at."""
    section = elf.index(".dtors")
    relocs = list(relocations(elf, section))
    if len(elf.contents[section]) != 4 or len(relocs) != 1 or relocs[0][2] != R_PPC_ADDR32:
        sys.exit("init_lists: .dtors is not one address")
    _, index, _, addend = relocs[0]
    syms, _ = elf.symbols()
    target = syms[index]
    if target[3] & 0xF == STT_SECTION:
        for i, s in enumerate(syms):
            if s[3] & 0xF == STT_FUNC and s[5] == target[5] and s[1] == addend:
                return i
    elif target[3] & 0xF == STT_FUNC and not addend:
        return index
    sys.exit("init_lists: .dtors does not point at a function")


def drop_random_letters(elf):
    """Name the start-up and exit functions of a file without a public name after its path alone."""
    symtab = elf.index(".symtab")
    strings = elf.contents[elf.sections[symtab][6]]
    for i, name in enumerate(elf.symbols()[1]):
        found = re.fullmatch(r"(_GLOBAL_\.[ID]\..+\.cpp)\w{6}", name)
        if found:
            struct.pack_into(">I", elf.contents[symtab], i * 16, len(strings))
            strings += found.group(1).encode() + b"\0"


def place(elf, unit, ranges, addresses, exits):
    """Fit the object's entries to the original's lists. ranges: the unit's in splits.txt;
    addresses: symbol_addresses(); exits: the addresses in the original's exit list."""
    drop_random_letters(elf)
    if ".ctors" in elf.names:
        if LISTS not in ranges:
            sys.exit(f"init_lists: {unit} has a start-up function and no {LISTS} range in splits.txt")
        elf.rename_section(".ctors", LISTS)
    if ".dtors" in elf.names:
        index = exit_function(elf)
        name = elf.symbols()[1][index]
        address = addresses.get(name, (None, None))[0]
        if address is None or not any(start <= address < end for start, end in ranges[".text"]):
            sys.exit(f"init_lists: symbols.txt has no {name} in {unit}")
        if address not in exits:
            sys.exit(f"init_lists: {name} is not in the original's exit list")
        elf.sections[elf.index(".dtors")][2] &= ~SHF_ALLOC  # not part of the program, so not linked in
        elf.make_global([index])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit", required=True)
    ap.add_argument("object")
    args = ap.parse_args()
    ranges = unit_ranges(args.unit)
    if ranges is None:
        sys.exit(f"init_lists: unit {args.unit} not in splits.txt")
    with open(args.object, "rb") as f:
        elf = Elf(f.read())
    place(elf, args.unit, ranges, symbol_addresses(), exit_list(dol_reader()))
    elf.write(args.object)


if __name__ == "__main__":
    main()
