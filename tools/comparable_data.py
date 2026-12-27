#!/usr/bin/env python3
"""Let objdiff compare all the data of a ProDG object. No byte of the game changes.

Three things in the objects of SN's compiler hide data that is the same as the original's:

  unnamed  objdiff compares a section up to the end of its last named symbol. GCC gives its strings and
           constants no names, so a section can count as empty. A symbol called data_end goes on the
           last byte of each data section. When the original's section ends in zeros that symbols.txt
           does not name, which is what a linker puts between two files, data_end goes before them, for
           there objdiff stops in the original too.
  addends  SN's assembler writes the addend of a relocation into the section as well, where the
           original's objects have 0. The linker takes the addend from the relocation and overwrites the
           word, so the word becomes 0. objdiff compares the relocations themselves.
  labels   linkonce_data.py names the constants that a pooled function uses, without a size. objdiff takes
           such a label to reach to the next symbol, and a pointer to anything it covers for a pointer to
           the label. So a label gets the size that symbols.txt gives it.

objdiff gives a section 100% when each named symbol of the original's has an identical partner in ours,
wherever that stands and whatever else ours holds. So a section is left as the compiler made it unless it
can be the original's: not longer, with every symbol that symbols.txt names at the same offset, and with
main.dol's bytes wherever symbols.txt names nothing, for objdiff does not look there. In a section that
passes, a byte that differs, a constant that is missing and a pointer to another place still keep the
score below 100%. The one thing this can not tell from a gap is a last constant of zero that symbols.txt
does not name and that ours lacks.

usage: comparable_data.py --unit <unit> <object>   (tools/project.py runs it last for every ProDG object)
"""
import argparse
import os
import re
import struct

import leftover_data
from strip_unused import ROOT, SHT_NOBITS, SHT_RELA, VER, Elf, unit_ranges

SHF_ALLOC, SHF_EXECINSTR = 0x2, 0x4
END = "data_end"


def originals(unit):
    """{section: (size, named, offsets, unnamed)} of the unit's data ranges in the game: the range's size, the
    end of the last symbol symbols.txt has there, where each of those symbols stands, from the range's start,
    and the bytes that no symbol covers, {offset: byte}."""
    ranges = {
        s: spans[0]
        for s, spans in (unit_ranges(unit) or {}).items()
        if s not in (".text", ".bss", ".sbss") and len(spans) == 1
    }
    if not ranges:
        return {}
    dol = leftover_data.Dol(leftover_data.DOL)
    found = {
        section: (end - start, 0, {}, dict(enumerate(dol.read(start, end)))) for section, (start, end) in ranges.items()
    }
    with open(os.path.join(ROOT, "config", VER, "symbols.txt")) as f:
        for line in f:
            m = re.match(r"^(\S+) = (\.\w+):0x(\w+);(?:.*\bsize:0x(\w+))?", line)
            if m and m[2] in ranges:
                start, end = ranges[m[2]]
                address = int(m[3], 16)
                if start <= address < end:
                    size, named, offsets, unnamed = found[m[2]]
                    offset, length = address - start, int(m[4] or "0", 16)
                    offsets[m[1]] = offset
                    for covered in range(offset, offset + length):
                        unnamed.pop(covered, None)
                    found[m[2]] = size, max(named, offset + length), offsets, unnamed
    return found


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


def can_be_original(elf, section, original):
    """Whether nothing that objdiff does not look at differs from the original's section."""
    size, named, offsets, unnamed = original
    content = elf.contents[section]
    entries, names = elf.symbols()
    return not named or (
        len(content) <= size
        and all(byte == (content[offset] if offset < len(content) else 0) for offset, byte in unnamed.items())
        and all(offsets.get(n, e[1]) == e[1] for e, n in zip(entries, names) if e[5] == section)
    )


def add_ends(elf, ends):
    """Name the byte before each of the ends, {section: offset}."""
    elf.add_objects([(END, section, end - 1, 1) for section, end in ends.items()])


def symbol_sizes():
    """{name: size} of the data symbols of symbols.txt that have a size."""
    with open(os.path.join(ROOT, "config", VER, "symbols.txt")) as f:
        found = re.findall(r"^(\S+) = \.\w+:0x\w+;.*\btype:object\b.*\bsize:0x(\w+)", f.read(), re.M)
    return {name: int(size, 16) for name, size in found}


def size_labels(elf, sizes):
    """Give each label without a type and a size its size from sizes, {name: size}."""
    table = elf.contents[elf.index(".symtab")]
    sections = data_sections(elf)
    for number, (entry, name) in enumerate(zip(*elf.symbols())):
        if entry[5] in sections and not entry[2] and not entry[3] & 0xF and name in sizes:
            struct.pack_into(">I", table, number * 16 + 8, sizes[name])


def make_comparable(elf, originals):
    """Whether there was a section to change."""
    ends = {}
    for section in data_sections(elf):
        original = originals.get(elf.names[section], (0, 0, {}, {}))
        if can_be_original(elf, section, original):
            ends[section] = min(original[1] or len(elf.contents[section]), len(elf.contents[section]))
    if ends:
        clear_addends(elf, ends)
        add_ends(elf, ends)
    return bool(ends)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit", required=True)
    ap.add_argument("object")
    args = ap.parse_args()
    with open(args.object, "rb") as f:
        elf = Elf(f.read())
    size_labels(elf, symbol_sizes())
    if make_comparable(elf, originals(args.unit)):
        elf.write(args.object)


if __name__ == "__main__":
    main()
