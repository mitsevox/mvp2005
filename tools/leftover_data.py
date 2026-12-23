#!/usr/bin/env python3
"""Put the data EA's linker left behind into a finished unit's object, so the unit can link.

SN's ngcld dropped the functions the game never uses but kept their strings and constants. No code
is left to say what those functions did, so our C cannot make this data and does not pretend to
(docs/fidelity.md rule 4); without it, though, everything after it in the section would move.
config/<ver>/leftover_data.tsv lists each piece, one row each, and this tool copies its bytes from
the original main.dol into the object (owner, 2026-12-22). They are put in between our bytes and never
over them: every other byte of the section is what our C compiled to, and main.dol: OK holds only if it
is right.

The rows, in address order for each section:
  leftover  the bytes start..end that no code reads, copied from main.dol. They are whole objects of
            symbols.txt, each with the alignment after it.
  filler    (start = end) the 4 zero bytes our object has before the 8-byte constant at start, only
            because the leftovers before it are missing. They are dropped.
  shared    a text start..end that our code does read, but that our object has later on. GCC writes
            each text once, where the file first has it. The first place was an inline function of a
            header that the game never uses, so it is lost with the leftovers around it. Our own text
            moves there from the place of its first use, and no byte is copied.

The build fails when a listed leftover is read. The tool looks through all of main.dol's code for
instructions that make or use an address in it, and through the data for pointers to it. Code that
indexes a table makes only the address of its start, so a row may not start or end inside an object:
the start of every object a row covers is a listed byte, and is searched for with the rest. It fails
too when the instructions of main.dol that read a shared text are not the same ones as our object's.

It also fails when a row lies outside the unit's range in splits.txt, when a filler is not 4 zero
bytes, when something in the object points at one, or when the section does not end up at the size in
splits.txt. configure.py refuses rows for a unit that is not Matching.

usage: leftover_data.py --unit <unit> <object>   (configure.py runs it for Matching game units)
       leftover_data.py check                    (the list's form and the reads, without an object)
"""
import argparse
import csv
import os
import re
import struct
import sys

from strip_unused import ROOT, SHT_RELA, STT_SECTION, VER, Elf, unit_ranges

CONFIG = os.path.join(ROOT, "config", VER)
LIST = os.path.join(CONFIG, "leftover_data.tsv")
DOL = os.path.join(ROOT, "orig", VER, "sys", "main.dol")
COLUMNS = ["unit", "section", "kind", "start", "end", "reason"]
HIGH_HALVES = (5, 6)  # R_PPC_ADDR16_HI and _HA: the lis before the instruction that reads
COPIED, DROPPED, MOVED = "leftover", "filler", "shared"
FILLER = 4  # the compiler pads to 8 bytes, and every constant is at least 4


class Dol:
    def __init__(self, path):
        with open(path, "rb") as f:
            data = f.read()
        offsets, addresses, sizes = (struct.unpack_from(">18I", data, o) for o in (0, 0x48, 0x90))
        self.sections = [
            (address, data[offset : offset + size], i < 7)
            for i, (offset, address, size) in enumerate(zip(offsets, addresses, sizes))
            if size
        ]

    def read(self, start, end):
        for address, body, _ in self.sections:
            if address <= start and end <= address + len(body):
                return body[start - address : end - address]
        sys.exit(f"leftover_data: {start:#x}..{end:#x} is not in main.dol")

    def reads(self, ranges):
        """[(where, address)] of the code and data that refer to an address inside ranges."""
        low, high = min(r[0] for r in ranges), max(r[1] for r in ranges)
        found = []

        def refer(where, address):
            if low <= address < high and any(start <= address < end for start, end in ranges):
                found.append((where, address))

        for base, body, is_code in self.sections:
            words = struct.unpack(f">{len(body) // 4}I", body[: len(body) // 4 * 4])
            if not is_code:
                for i, word in enumerate(words):
                    refer(base + 4 * i, word)
                continue
            # register: the address, or the high half of one, that it holds. It is kept past branches
            # and returns: a value that no longer holds can only report a read too many.
            known = {}
            for i, word in enumerate(words):
                op, d, a = word >> 26, word >> 21 & 31, word >> 16 & 31
                imm = (word & 0xFFFF) - (word << 1 & 0x10000)
                if op == 15:  # lis, addis
                    value = 0 if a == 0 else known.get(a)
                    known[d] = None if value is None else value + (imm << 16) & 0xFFFFFFFF
                elif op == 14:  # li, addi
                    value = None if a == 0 else known.get(a)
                    known[d] = None if value is None else value + imm & 0xFFFFFFFF
                    if value is not None:
                        refer(base + 4 * i, known[d])
                elif 32 <= op <= 55:  # loads and stores
                    if a and known.get(a) is not None:
                        refer(base + 4 * i, known[a] + imm & 0xFFFFFFFF)
                    if op in (32, 34, 40, 42):
                        known[d] = None
                elif op == 24 and word & 0xFFFF:  # ori: the other way to finish an address
                    value = known.get(d)
                    known[a] = None if value is None else value | word & 0xFFFF
                    if value is not None:
                        refer(base + 4 * i, known[a])
                elif op == 31 and word >> 1 & 0x3FF == 444 and d == word >> 11 & 31:  # mr
                    known[a] = known.get(d)
                elif op in (18, 19) and word & 1:  # bl, blrl and bctrl: the callee may change these
                    for r in (0, *range(3, 13)):
                        known[r] = None
        return found


def objects(section):
    """{address: (name, end)} of the section's symbols in symbols.txt."""
    pattern = re.compile(rf"^(\S+) = {re.escape(section)}:0x([0-9A-Fa-f]+);(?:.*size:0x([0-9A-Fa-f]+))?")
    found = {}
    with open(os.path.join(CONFIG, "symbols.txt")) as f:
        for match in filter(None, map(pattern.match, f)):
            address = int(match[2], 16)
            end = address + int(match[3] or "0", 16)
            if address not in found or found[address][1] < end:
                found[address] = match[1], end
    return found


def split_object(edges, known, extent):
    """What is wrong with the edges of a row: each must be the start of an object, or the end of the
    unit's range, with no object running across it."""
    for edge in edges:
        for start, (name, end) in known.items():
            if start < edge < end:
                return f"{edge:#x} is inside {name} ({start:#x}..{end:#x})"
        if edge not in known and edge != extent[1]:
            return f"no object of symbols.txt starts at {edge:#x}"
    return None


def load():
    """{unit: {section: [(kind, start, end)]}}, checked."""
    problems = []
    rows = {}
    known = {}
    with open(LIST, newline="") as f:
        reader = csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE)
        if next(reader, None) != COLUMNS:
            sys.exit(f"leftover_data: {LIST}: the header is not {COLUMNS}")
        for line, row in enumerate(reader, 2):
            where = f"line {line}: "
            if len(row) != len(COLUMNS) or not all(cell.strip() for cell in row):
                problems.append(where + "needs six filled columns")
                continue
            unit, section, kind = row[:3]
            try:
                start, end = int(row[3], 16), int(row[4], 16)
            except ValueError:
                problems.append(where + "start and end are not addresses")
                continue
            if kind not in (COPIED, DROPPED, MOVED) or (end == start) != (kind == DROPPED) or end < start:
                problems.append(where + "a leftover or shared text needs start < end, a filler start = end")
            extents = (unit_ranges(unit) or {}).get(section, [])
            if len(extents) != 1 or not extents[0][0] <= start <= end <= extents[0][1]:
                problems.append(where + f"not inside {unit}'s one {section} range in splits.txt")
                continue
            if section not in known:
                known[section] = objects(section)
            wrong = split_object((start, end), known[section], extents[0])
            if wrong:
                problems.append(where + wrong)
            previous = rows.setdefault(unit, {}).setdefault(section, [])
            if previous and start < previous[-1][2]:
                problems.append(where + "out of address order, or overlaps the row before")
            previous.append((kind, start, end))
    if problems:
        sys.exit("\n".join("leftover_data: " + p for p in problems))
    return rows


def check_unread(dol, sections):
    ranges = [(s, e) for rows in sections.values() for kind, s, e in rows if kind == COPIED]
    found = dol.reads(ranges) if ranges else []
    if found:
        sys.exit("\n".join(f"leftover_data: {address:#x} is read at {where:#x}" for where, address in found))
    return len(ranges), sum(end - start for start, end in ranges)


def is_text(data):
    """Whether these bytes are one text: its ending zero, then zeros up to the next word."""
    text = data.rstrip(b"\0")
    printable = all(32 <= c < 127 or c in b"\t\n\r" for c in text)
    return printable and len(data) == (len(text) // 4 + 1) * 4


def find_shared(elf, index, start, end, dol, ranges):
    """Where our object has the shared text start..end: the offset that every instruction points to
    whose twin in main.dol reads the text."""
    wanted = dol.read(start, end)
    if not is_text(wanted):
        sys.exit(f"leftover_data: {start:#x}..{end:#x} is not one text, which a shared row needs")
    symtab = elf.contents[elf.index(".symtab")]
    ours = {}  # offset in this section: the addresses in main.dol of what points to it
    for header, body in zip(elf.sections, elf.contents):
        if header[1] != SHT_RELA:
            continue
        extents = ranges.get(elf.names[header[7]])
        if not extents:  # a function the compiler wrote itself: the game links another copy
            continue
        for at in range(0, len(body), 12):
            offset, info, addend = struct.unpack_from(">IIi", body, at)
            value, _, _, _, shndx = struct.unpack_from(">IIBBH", symtab, (info >> 8) * 16 + 4)
            if shndx != index:
                continue
            if info & 0xFF not in HIGH_HALVES:
                ours.setdefault(value + addend, set()).add(extents[0][0] + (offset & ~3))
    reads = {where for where, _ in dol.reads([(start, end)])}
    places = [offset for offset, users in ours.items() if users & reads]
    if len(places) != 1 or ours[places[0]] != reads:
        sys.exit(f"leftover_data: our object does not read the shared text {start:#x} where main.dol does")
    if elf.contents[index][places[0] : places[0] + end - start] != wanted:
        sys.exit(f"leftover_data: our object has another text than {start:#x}")
    return places[0]


def fill(elf, section, rows, ranges, dol):
    """Put the rows into one section of the object and move what points into it."""
    index = elf.index(section)
    extent = ranges[section][0]
    shared = []  # (offset in our object, size, offset in the game's section)
    for kind, start, end in rows:
        if kind == MOVED:
            place = find_shared(elf, index, start, end, dol, ranges)
            shared.append((place, end - start, start - extent[0]))
    old, new = bytearray(elf.contents[index]), bytearray()
    for place, size, _ in sorted(shared, reverse=True):
        del old[place : place + size]
    moves = []  # (old offset, how far everything from it on has moved)
    dropped = []
    position = 0
    for kind, start, end in rows:
        size = start - extent[0] - len(new)
        if size < 0 or position + size > len(old):
            sys.exit(f"leftover_data: {section} of our object has no place for {start:#x}")
        new += old[position : position + size]
        position += size
        if kind != DROPPED:  # a shared text is the same bytes as ours (find_shared)
            new += dol.read(start, end)
        else:
            if start % 8 or any(old[position : position + FILLER]) or len(old) < position + FILLER:
                sys.exit(f"leftover_data: our object has no filler before {start:#x}")
            dropped.append(position)
            position += FILLER
        moves.append((position, len(new) - position))
    new += old[position:]
    if len(new) != extent[1] - extent[0]:
        sys.exit(f"leftover_data: {section} is {len(new):#x} bytes, splits.txt has {extent[1] - extent[0]:#x}")
    elf.contents[index] = new

    def moved(offset):
        for place, size, target in shared:
            if place <= offset < place + size:
                return target + offset - place
        offset -= sum(size for place, size, _ in shared if place < offset)
        if any(at <= offset < at + FILLER for at in dropped):
            sys.exit(f"leftover_data: something points at the filler at {section}+{offset:#x}")
        return offset + next((by for at, by in reversed(moves) if at <= offset), 0)

    symtab = elf.contents[elf.index(".symtab")]
    points_here = set()
    for number, at in enumerate(range(0, len(symtab), 16)):
        value, _, info, _, shndx = struct.unpack_from(">IIBBH", symtab, at + 4)
        if shndx != index:
            continue
        if info & 0xF == STT_SECTION:
            points_here.add(number)
        else:
            struct.pack_into(">I", symtab, at + 4, moved(value))
    for header, body in zip(elf.sections, elf.contents):
        if header[1] != SHT_RELA:
            continue
        for at in range(0, len(body), 12):
            offset, info, addend = struct.unpack_from(">IIi", body, at)
            if header[7] == index:
                offset = moved(offset)
            if info >> 8 in points_here:
                addend = moved(addend)
            struct.pack_into(">IIi", body, at, offset, info, addend)


def main():
    if sys.argv[1:] == ["check"]:
        rows = load()
        dol = Dol(DOL)
        for unit, sections in rows.items():
            count, size = check_unread(dol, sections)
            print(f"leftover_data: {unit}: {count} leftovers, {size} bytes, none read")
        return
    parser = argparse.ArgumentParser()
    parser.add_argument("--unit", required=True)
    parser.add_argument("object")
    args = parser.parse_args()
    sections = load().get(args.unit)
    if not sections:
        return
    dol = Dol(DOL)
    check_unread(dol, sections)
    with open(args.object, "rb") as f:
        elf = Elf(f.read())
    for section, rows in sections.items():
        fill(elf, section, rows, unit_ranges(args.unit), dol)
    elf.write(args.object)


if __name__ == "__main__":
    main()
