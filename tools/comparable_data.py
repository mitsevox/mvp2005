#!/usr/bin/env python3
"""Let objdiff compare all the data of a ProDG object. No byte of the game changes.

Two things in the objects of SN's compiler hide data that is the same as the original's:

  unnamed  objdiff compares a section up to the end of its last named symbol. GCC gives its strings and
           constants no names, so a section can count as empty. A symbol called data_end goes on the
           last byte of each data section. When the original's section ends in zeros that symbols.txt
           does not name, which is what a linker puts between two files, data_end goes before them, for
           there objdiff stops in the original too.
  addends  SN's assembler writes the addend of a relocation into the section as well, where the
           original's objects have 0. The linker takes the addend from the relocation and overwrites the
           word, so the word becomes 0. objdiff compares the relocations themselves.

A byte that differs, a constant that is missing and a pointer to another place still keep a section
below 100%.

usage: comparable_data.py --unit <unit> <object>   (tools/project.py runs it last for every ProDG object)
"""
import argparse
import os
import re
import struct

from strip_unused import ROOT, SHT_NOBITS, SHT_RELA, STB_LOCAL, STT_OBJECT, VER, Elf, unit_ranges

SHF_ALLOC, SHF_EXECINSTR = 0x2, 0x4
FILE_ALIGNMENT = 8  # the next file starts at a multiple of this at most, so a gap has fewer zeros
END = "data_end"


def named_ends(unit):
    """{section: (named, size)} of the unit's data ranges: the end of the last symbol symbols.txt has there,
    from the start of the range, and the range's size."""
    ranges = {s: spans[0] for s, spans in (unit_ranges(unit) or {}).items() if s != ".text" and len(spans) == 1}
    ends = {section: (0, end - start) for section, (start, end) in ranges.items()}
    with open(os.path.join(ROOT, "config", VER, "symbols.txt")) as f:
        for line in f:
            m = re.match(r"^\S+ = (\.\w+):0x(\w+);.*\bsize:0x(\w+)", line)
            if m and m[1] in ranges:
                start, end = ranges[m[1]]
                address, size = int(m[2], 16), int(m[3], 16)
                if start <= address < end:
                    ends[m[1]] = (max(ends[m[1]][0], address + size - start), end - start)
    return ends


def data_sections(elf):
    return [
        i
        for i, header in enumerate(elf.sections)
        if header[2] & SHF_ALLOC and not header[2] & SHF_EXECINSTR and header[1] != SHT_NOBITS and elf.contents[i]
    ]


def clear_addends(elf, sections):
    for i, header in enumerate(elf.sections):
        if header[1] == SHT_RELA and header[7] in sections:
            for place, _, _ in struct.iter_unpack(">IIi", bytes(elf.contents[i])):
                elf.contents[header[7]][place : place + 4] = bytes(4)


def compared_size(content, named, size):
    """How much of a section to compare: all of it, but for the zeros after the original's last symbol. A
    section that is longer than the original's is compared whole."""
    is_gap = 0 < named <= len(content) <= size < named + FILE_ALIGNMENT and not any(content[named:])
    return named if is_gap else len(content)


def add_ends(elf, sections, ends):
    """Name the last byte of each section. A symbol table holds its local symbols first, so the new ones
    go behind those and the relocations take the new numbers."""
    table = elf.index(".symtab")
    strings, first_global = elf.sections[table][6], elf.sections[table][7]
    name = len(elf.contents[strings])
    elf.contents[strings] += END.encode() + b"\0"
    at = first_global * 16
    elf.contents[table][at:at] = b"".join(
        struct.pack(
            ">IIIBBH",
            name,
            compared_size(elf.contents[i], *ends.get(elf.names[i], (0, 0))) - 1,
            1,
            STB_LOCAL << 4 | STT_OBJECT,
            0,
            i,
        )
        for i in sections
    )
    elf.sections[table][7] += len(sections)
    for i, header in enumerate(elf.sections):
        if header[1] == SHT_RELA:
            elf.contents[i] = bytearray().join(
                struct.pack(">IIi", place, info + (len(sections) << 8 if info >> 8 >= first_global else 0), addend)
                for place, info, addend in struct.iter_unpack(">IIi", bytes(elf.contents[i]))
            )


def make_comparable(elf, ends):
    sections = data_sections(elf)
    if sections:
        clear_addends(elf, sections)
        add_ends(elf, sections, ends)
    return bool(sections)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit", required=True)
    ap.add_argument("object")
    args = ap.parse_args()
    with open(args.object, "rb") as f:
        elf = Elf(f.read())
    if make_comparable(elf, named_ends(args.unit)):
        elf.write(args.object)


if __name__ == "__main__":
    main()
