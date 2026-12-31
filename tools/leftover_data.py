#!/usr/bin/env python3
"""Put the data EA's linker left behind into a unit's object, so its data section is whole.

SN's ngcld dropped the functions the game never uses but kept their strings and constants. No code
is left to say what those functions did, so our C cannot make this data and does not pretend to
(docs/fidelity.md rule 4); without it, though, everything after it in the section would move.
config/<ver>/leftover_data.tsv lists each piece, one row each, and this tool copies its bytes from
the original main.dol into the object (owner, 2026-12-22). They are put in between our bytes and never
over them: every other byte of the section is what our C compiled to.

A Matching unit links from its object, so main.dol: OK holds only if those other bytes are right. A unit
that is not Matching may have rows too (owner, 2026-12-25), so that its finished section counts, but only
once every other byte of the section is right. The game still links the original there, so this tool makes
the comparison itself (--unfinished): each byte that is not a leftover must be the original's, and each
pointer must lead to the same address. In .bss each variable must stand at its address in symbols.txt.

The rows, in address order for each section:
  leftover  the bytes start..end that no code reads, copied from main.dol. They are whole objects of
            symbols.txt, each with the alignment after it.
  filler    (start = end) the 4 zero bytes our object has before the 8-byte constant at start, only
            because the leftovers before it are missing. They are dropped.
  shared    a text start..end that our code does read, but that our object has later on. GCC writes
            each text once, where the file first has it. The first place was an inline function of a
            header that the game never uses, so it is lost with the leftovers around it. Our own text
            moves there from the place of its first use, and no byte is copied.
  room      variables start..end of .bss or .sbss that no code reads. These have no bytes in main.dol, so
            nothing is copied: our object only leaves the room (owner, 2026-12-26). The variables get their
            names of symbols.txt there, because objdiff compares .bss by its symbols, and they must fill it.
            In a range of the common block they are common symbols, in front of the file's own.

The build fails when a listed leftover is read. The tool looks through all of main.dol's code for
instructions that make or use an address in it, and through the data for pointers to it. Code that
indexes a table makes only the address of its start, so a row may not start or end inside an object:
the start of every object a row covers is a listed byte, and is searched for with the rest. It fails
too when the instructions of main.dol that read a shared text are not the same ones as our object's.

It also fails when a row lies outside the unit's range in splits.txt, when a filler is not 4 zero
bytes, when something in the object points at one, or when the section does not end up at the size in
splits.txt. Up to 3 zero bytes in front of a multiple of 4, and up to 7 in front of a multiple of 8,
may be missing in front of a row or at the end: they are the linker's fill.

usage: leftover_data.py [--unfinished] --unit <unit> <object>   (configure.py runs it for units with rows)
       leftover_data.py check     (the list's form and the reads; for each unit the bytes that are
                                  copied, and the functions that its built object does not have)
"""
import argparse
from bisect import bisect_left
import csv
import os
import re
import struct
import sys

from linkonce_data import RELOC_MASKS
from strip_unused import ROOT, SHT_RELA, STB_GLOBAL, STT_FUNC, STT_SECTION, VER, Elf, unit_ranges

CONFIG = os.path.join(ROOT, "config", VER)
LIST = os.path.join(CONFIG, "leftover_data.tsv")
DOL = os.path.join(ROOT, "orig", VER, "sys", "main.dol")
COLUMNS = ["unit", "section", "kind", "start", "end", "reason"]
ADDR32 = 1  # R_PPC_ADDR32: a pointer in data
HIGH_HALVES = (5, 6)  # R_PPC_ADDR16_HI and _HA: the lis before the instruction that reads
COPIED, DROPPED, MOVED, EMPTY = "leftover", "filler", "shared", "room"
NO_BYTES = (".bss", ".sbss")
COMMON, SHN_COMMON = "common", 0xFFF2  # the common block, which is no section of an object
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

    def functions(self):
        """The code in pieces: [(address, words)], cut at the starts of symbols.txt's functions."""
        starts, reached = [], 0
        for start, (_, end) in sorted(objects(".text").items()):
            if start >= reached:  # and not at a label inside a function
                starts.append(start)
            reached = max(reached, end)
        pieces = []
        for base, body, is_code in self.sections:
            if is_code:
                words = struct.unpack(f">{len(body) // 4}I", body[: len(body) // 4 * 4])
                cuts = [base, *(s for s in starts if base < s < base + len(body)), base + len(body)]
                pieces += [(s, words[(s - base) // 4 : (e - base) // 4]) for s, e in zip(cuts, cuts[1:])]
        return pieces

    def reads(self, ranges):
        """[(where, address)] of the code and data that refer to an address inside ranges."""
        low, high = min(r[0] for r in ranges), max(r[1] for r in ranges)
        found = set()

        def refer(where, address):
            if low <= address < high and any(start <= address < end for start, end in ranges):
                found.add((where, address))

        entries = []  # the words of the data, sorted: the targets of jump tables are among them
        for base, body, is_code in self.sections:
            if not is_code:
                for i, (word,) in enumerate(struct.iter_unpack(">I", body[: len(body) // 4 * 4])):
                    refer(base + 4 * i, word)
                    entries.append(word)
        entries.sort()
        # An address begins with a lis of its high half: only the functions that have one are followed.
        halves = range((low >> 16) - 1, (high >> 16) + 3)
        # Small data is reached from a register that no function changes, up to 32 KB to either side.
        bases = {register: base for register, base in small_data_bases().items()
                 if any(start < base + 0x8000 and end > base - 0x8000 for start, end in ranges)}
        for start, words in self.functions():
            if any(word >> 26 == 15 and word & 0xFFFF in halves or
                   (word >> 26 == 14 or 32 <= word >> 26 <= 55) and word >> 16 & 31 in bases for word in words):
                into = entries[bisect_left(entries, start) : bisect_left(entries, start + 4 * len(words))]
                follow(start, words, set(into), halves, refer, bases)
        return sorted(found)


# What an instruction that is no load, store or addi leaves in a register is not an address any more.
# By opcode, or for opcode 31 by the extended one: the instructions that write their rD, and their rA.
WRITES_D = {7, 8, 12, 13, 32, 33, 34, 35, 40, 41, 42, 43}
WRITES_A = {20, 21, 23, 25, 26, 27, 28, 29}
WRITES_D_31 = {11, 19, 23, 55, 75, 87, 119, 279, 311, 343, 371, 375, 534, 790}
WRITES_D_31 |= {code + o for code in (8, 10, 40, 104, 136, 138, 200, 202, 232, 234, 235, 459, 491) for o in (0, 512)}
WRITES_A_31 = {24, 26, 28, 60, 124, 284, 316, 412, 444, 476, 536, 792, 824, 922, 954}
VOLATILE = (0, *range(3, 13), ("spr", 8), ("spr", 9))  # what a function may change: lr and ctr too


def small_data_bases():
    """{register: address} of the two registers that small data is reached from, as the link script sets them."""
    script = os.path.join(CONFIG, "ldscript.tpl")
    if not os.path.exists(script):
        return {}
    with open(script) as f:
        text = f.read()
    found = {register: re.search(rf"\b{name} = 0x([0-9A-Fa-f]+);", text)
             for register, name in ((13, "_SDA_BASE_"), (2, "_SDA2_BASE_"))}
    if None in found.values():
        sys.exit(f"leftover_data: {script} does not set _SDA_BASE_ and _SDA2_BASE_")
    return {register: int(match[1], 16) for register, match in found.items()}


def follow(start, words, entries, halves, refer, bases={}):
    """Report each address that a function makes or uses to refer(where, address). A register holds the
    addresses, or high halves of one, that any way through the function can leave in it. Each value comes
    with the instructions that added to it, so that a loop adds only once. entries are the addresses in the
    function that the data has: a jump through a table goes to each of them. bases are the registers that hold
    an address from the start, {register: address}."""
    states = {}  # number of an instruction: {register: values} when it runs
    waiting = []

    def arrive(number, state):
        if not 0 <= number < len(words):
            return
        old = states.get(number)
        if old is None:
            states[number] = {r: set(values) for r, values in state.items()}
        else:
            more = {r: values - old.get(r, set()) for r, values in state.items()}
            if not any(more.values()):
                return
            for r, values in more.items():
                old.setdefault(r, set()).update(values)
        waiting.append(number)

    arrive(0, {register: {(address, frozenset())} for register, address in bases.items()})
    while waiting:
        number = waiting.pop()
        word, state, where = words[number], dict(states[number]), start + 4 * number
        op, d, a, b = word >> 26, word >> 21 & 31, word >> 16 & 31, word >> 11 & 31
        imm = (word & 0xFFFF) - (word << 1 & 0x10000)

        def add(register, amount):
            return {((value + amount) & 0xFFFFFFFF, by | {number})
                    for value, by in state.get(register, ()) if number not in by}

        falls, jump = True, None
        if op == 15:  # lis, addis
            if a:
                state[d] = add(a, imm << 16)
            else:
                state[d] = {(imm << 16 & 0xFFFFFFFF, frozenset())} if word & 0xFFFF in halves else set()
        elif op == 14:  # li, addi
            state[d] = add(a, imm) if a else set()
            for value, _ in state[d]:
                refer(where, value)
        elif op == 24:  # ori: the other way to finish an address, or without a number to move one
            state[a] = {(value | word & 0xFFFF, by) for value, by in state.get(d, ())}
            for value, _ in state[a] if word & 0xFFFF else ():
                refer(where, value)
        elif 32 <= op <= 55:  # loads and stores
            used = add(a, imm) if a else set()
            for value, _ in used:
                refer(where, value)
            if op == 46:  # lmw
                for r in range(d, 32):
                    state[r] = set()
            elif op in WRITES_D:
                state[d] = set()
            if op & 1 and op != 47:  # not stmw: the forms that keep the address in the base register
                state[a] = used
        elif op == 31:
            extended = word >> 1 & 0x3FF
            if extended == 444 and d == b:  # mr
                state[a] = state.get(d, set())
            elif extended in (339, 467):  # the moves from and to lr and ctr, where a long function keeps values
                special = "spr", a
                source, target = (d, special) if extended == 467 else (special, d)
                state[target] = state.get(source, set())
            elif extended in (266, 778):  # add: a table's address and the place in it
                state[d] = state.get(a, set()) | state.get(b, set())
            elif extended in WRITES_D_31:
                state[d] = set()
            elif extended in WRITES_A_31:
                state[a] = set()
        elif op in WRITES_D:
            state[d] = set()
        elif op in WRITES_A:
            state[a] = set()
        elif op in (16, 18):  # bc, b
            offset = (word & 0xFFFC) - (word << 1 & 0x10000) if op == 16 else (
                (word & 0x3FFFFFC) - (word << 1 & 0x4000000))
            if not word & 1:
                jump = number + offset // 4
                falls = op == 16 and d & 0x14 != 0x14
        elif op == 19 and word >> 1 & 0x3FF in (16, 528) and not word & 1:  # blr, bctr
            falls = d & 0x14 != 0x14
            if word >> 1 & 0x3FF == 528:
                for entry in entries:
                    arrive((entry - start) // 4, state)
        if jump is not None:
            arrive(jump, state)
        if falls:
            if op in (16, 18, 19) and word & 1:  # a call: the callee may change these
                state = {r: values for r, values in state.items() if r not in VOLATILE}
            arrive(number + 1, state)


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
    unit's range, with no object running across it. The end may also be that of the last object, in front of
    the alignment."""
    for edge in edges:
        for start, (name, end) in known.items():
            if start < edge < end:
                return f"{edge:#x} is inside {name} ({start:#x}..{end:#x})"
        if edge not in known and edge != extent[1] and not (
                edge == edges[1] and any(end == edge for _, end in known.values())):
            return f"no object of symbols.txt starts at {edge:#x}"
    return None


def unfilled(start, end, known):
    """What is wrong with a room: objects must fill it from its start to its end. Nothing else says what the
    bytes are, for .bss has none to look at."""
    while start < end:
        if start not in known or known[start][1] <= start:
            return f"no object of symbols.txt has the bytes from {start:#x}"
        start = known[start][1]
    return None


def load(only=None):
    """{unit: {section: [(kind, start, end)]}}, checked. With only, the rows of that unit."""
    problems = []
    rows = {}
    known = {}
    splits = {}  # {unit: (its ranges without the common block, all of them)}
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
            if only not in (None, unit):
                continue
            try:
                start, end = int(row[3], 16), int(row[4], 16)
            except ValueError:
                problems.append(where + "start and end are not addresses")
                continue
            if (kind not in (COPIED, DROPPED, MOVED, EMPTY) or (end == start) != (kind == DROPPED)
                    or end < start):
                problems.append(where + "a leftover, shared text or room needs start < end, a filler start = end")
            if (kind == EMPTY) != (section in NO_BYTES):
                problems.append(where + "room is for .bss and .sbss, which have no other rows")
            if unit not in splits:
                splits[unit] = unit_ranges(unit, common=False) or {}, unit_ranges(unit) or {}
            extents, place = splits[unit][0].get(section, []), section
            for extent in splits[unit][1].get(section, []):
                if extent not in extents and extent[0] <= start <= end <= extent[1]:
                    extents, place = [extent], COMMON
            if len(extents) != 1 or not extents[0][0] <= start <= end <= extents[0][1]:
                problems.append(where + f"not inside {unit}'s one {section} range in splits.txt")
                continue
            if section not in known:
                known[section] = objects(section)
            wrong = split_object((start, end), known[section], extents[0])
            if kind == EMPTY:
                wrong = wrong or unfilled(start, end, known[section])
            if wrong:
                problems.append(where + wrong)
            previous = rows.setdefault(unit, {}).setdefault(place, [])
            if previous and start < previous[-1][2]:
                problems.append(where + "out of address order, or overlaps the row before")
            previous.append((kind, start, end))
    if problems:
        sys.exit("\n".join("leftover_data: " + p for p in problems))
    return rows


def leftovers(sections, kinds=(COPIED, EMPTY)):
    """The ranges that no code may read."""
    return [(s, e) for rows in sections.values() for kind, s, e in rows if kind in kinds]


def check_unread(dol, ranges):
    found = dol.reads(ranges) if ranges else []
    if found:
        sys.exit("\n".join(f"leftover_data: {address:#x} is read at {where:#x}" for where, address in found))


def is_text(data):
    """Whether these bytes are one text: its ending zero, then zeros up to the next word."""
    text = data.rstrip(b"\0")
    printable = all(32 <= c < 127 or c in b"\t\n\r" for c in text)
    return printable and len(data) == (len(text) // 4 + 1) * 4


def symbol_places():
    """{name: [(address, size, whether it is local)]} of symbols.txt. A static's name can stand there more
    than once, beside a global's too."""
    pattern = re.compile(r"^(\S+) = \.\w+:0x([0-9A-Fa-f]+);(?:.*size:0x([0-9A-Fa-f]+))?")
    found = {}
    with open(os.path.join(CONFIG, "symbols.txt")) as f:
        for match in filter(None, map(pattern.match, f)):
            found.setdefault(match[1], []).append(
                (int(match[2], 16), int(match[3] or "0", 16), "scope:local" in match.string))
    return found


class Places:
    """Where the parts of an unfinished unit's object stand in the game. One of its functions can still be
    too long or too short, so a place is found from the symbol around it and not from the section's start."""

    def __init__(self, elf, ranges, known):
        self.elf, self.ranges, self.known = elf, ranges, known
        self.syms, self.names = elf.symbols()

    def game(self, name, index):
        """[(address, size)] of a name in the unit's range of this section, or anywhere without a range."""
        extents = self.ranges.get(self.elf.names[index]) or [(0, 1 << 32)]
        return [(a, size) for a, size, _ in self.known.get(name, ()) if any(s <= a < e for s, e in extents)]

    def around(self, index, offset):
        """The number of the symbol, also in symbols.txt, that this offset of a section is in, or None."""
        for number, (_, value, size, _, _, section) in enumerate(self.syms):
            if section == index and value <= offset < value + size and self.game(self.names[number], index):
                return number
        return None

    def target(self, number, addend):
        """{addresses} in the game of what a relocation points to."""
        _, value, _, info, _, index = self.syms[number]
        if index == 0:  # another object's, which is never a static
            return {address + addend for address, _, local in self.known.get(self.names[number], ()) if not local}
        if info & 0xF == STT_SECTION or not self.game(self.names[number], index):
            value += addend
            addend, number = 0, self.around(index, value)
            if number is None:  # a text or a constant: they have no names in our object
                extents = self.ranges.get(self.elf.names[index], ())
                return {extents[0][0] + value} if len(extents) == 1 else set()
            addend = value - self.syms[number][1]
        return {address + addend for address, _ in self.game(self.names[number], index)}

    def exact(self, number, dol):
        """Whether our function is the original's, but for what its relocations fill in."""
        _, value, size, _, _, index = self.syms[number]
        address, wanted = self.game(self.names[number], index)[0]
        ours, theirs = self.elf.contents[index][value : value + size], bytearray(dol.read(address, address + wanted))
        if size != wanted:
            return False
        for header, body in zip(self.elf.sections, self.elf.contents):
            if header[1] != SHT_RELA or header[7] != index:
                continue
            for offset, info, _ in struct.iter_unpack(">IIi", bytes(body)):
                if value <= offset < value + size:
                    at = (offset & ~3) - value
                    keep = ~RELOC_MASKS.get(info & 0xFF, 0) & 0xFFFFFFFF
                    for code in (ours, theirs):
                        struct.pack_into(">I", code, at, struct.unpack_from(">I", code, at)[0] & keep)
        return ours == theirs

    def read_alike(self, ours, theirs, dol, filled):
        """Whether our object reads a text where the original does: in the same functions, and with the
        same instructions in each that is exact. ours: {(section, offset)}; theirs: {addresses}. A pointer in
        the section that is being filled can stand in a table without a name, the start values of a local
        array. Here it only has to be there: check_ours holds its place and where it leads afterwards."""
        found = {}  # our function: the offsets in it of the instructions that read the text
        unnamed = 0
        for index, offset in ours:
            number = self.around(index, offset)
            if number is None:
                if index != filled:
                    return False
                unnamed += 1
                continue
            found.setdefault(number, set()).add(offset - self.syms[number][1])
        for number, offsets in found.items():
            address, size = self.game(self.names[number], self.syms[number][5])[0]
            here = {where for where in theirs if address <= where < address + size}
            theirs = theirs - here
            if not here or here != {address + at for at in offsets} and self.exact(number, dol):
                return False
        extents = self.ranges.get(self.elf.names[filled], ())
        return len(theirs) == unnamed and all(any(s <= where < e for s, e in extents) for where in theirs)


def check_variables(elf, section, places):
    """The section has the variables of symbols.txt, each at its address: ours, and those of the room."""
    index, (start, end) = elf.index(section), places.ranges[section][0]
    ours = {(name, start + value, size)
            for (_, value, size, info, _, shndx), name in zip(*elf.symbols())
            if shndx == index and info & 0xF != STT_SECTION}
    theirs = {(name, address, size) for name, found in places.known.items() for address, size, _ in found
              if start <= address < end}
    if ours != theirs:
        wrong = min(ours ^ theirs, key=lambda variable: variable[1])
        sys.exit(f"leftover_data: {section} is not finished, so it may not have rows yet: {wrong[0]} with {wrong[2]} "
                 f"bytes at {wrong[1]:#x} is only in {'our object' if wrong in ours else 'symbols.txt'}")


def check_ours(elf, section, rows, dol, places):
    """Every byte of the section that is not a leftover is our own and the same as the original's."""
    if section == COMMON:
        return
    if section in NO_BYTES:
        return check_variables(elf, section, places)
    index, (start, end) = elf.index(section), places.ranges[section][0]
    ours, theirs = elf.contents[index], dol.read(start, end)
    done = set()  # the offsets whose bytes need no comparison
    for kind, s, e in rows:
        if kind == COPIED:
            done.update(range(s - start, e - start))
    wrong = []
    for header, body in zip(elf.sections, elf.contents):
        if header[1] != SHT_RELA or header[7] != index:
            continue
        for offset, info, addend in struct.iter_unpack(">IIi", bytes(body)):
            if info & 0xFF != ADDR32 or offset in done:
                sys.exit(f"leftover_data: {section}+{offset:#x} has a relocation that is not a pointer of ours")
            done.update(range(offset, offset + 4))
            pointed, = struct.unpack_from(">I", theirs, offset)
            if pointed not in places.target(info >> 8, addend):
                wrong.append(f"{start + offset:#x} points elsewhere than main.dol's {pointed:#x}")
    ours = ours + bytes(len(theirs) - len(ours))  # only fill may be missing at the end (fill)
    differ = [at for at in range(len(theirs)) if at not in done and ours[at] != theirs[at]]
    if differ:
        wrong.append(f"{len(differ)} bytes differ from main.dol's, the first at {start + differ[0]:#x}")
    if wrong:
        sys.exit("\n".join(
            f"leftover_data: {section} is not finished, so it may not have rows yet: {w}" for w in wrong))


def find_shared(elf, index, start, end, dol, ranges, places=None):
    """Where our object has the shared text start..end: the offset that every instruction points to
    whose twin in main.dol reads the text. places is given for an unfinished unit. A pointer in the
    section that is being filled does not stand at its address yet, so of those only the number is
    compared here; the check of main.dol holds their places."""
    wanted = dol.read(start, end)
    if not is_text(wanted):
        sys.exit(f"leftover_data: {start:#x}..{end:#x} is not one text, which a shared row needs")
    symtab = elf.contents[elf.index(".symtab")]
    ours = {}  # offset in this section: the (section, offset) of what points to it
    for header, body in zip(elf.sections, elf.contents):
        # a function the compiler wrote itself has a section of its own: the game links another copy
        if header[1] != SHT_RELA or elf.names[header[7]] not in ranges:
            continue
        for at in range(0, len(body), 12):
            offset, info, addend = struct.unpack_from(">IIi", body, at)
            value, _, _, _, shndx = struct.unpack_from(">IIBBH", symtab, (info >> 8) * 16 + 4)
            if shndx != index:
                continue
            if info & 0xFF not in HIGH_HALVES:
                ours.setdefault(value + addend, set()).add((header[7], offset & ~3))
    reads = {where for where, _ in dol.reads([(start, end)])}

    def alike(users):
        if places:
            return places.read_alike(users, reads, dol, index)
        first, last = ranges[elf.names[index]][0]
        inside = {where for where in reads if first <= where < last}
        moving = {user for user in users if user[0] == index}
        fixed = {ranges[elf.names[section]][0][0] + offset for section, offset in users - moving}
        return fixed == reads - inside and len(moving) == len(inside)

    found = [offset for offset, users in ours.items() if alike(users)]
    if len(found) > 1:  # the other texts of a table without a name
        found = [offset for offset in found if elf.contents[index][offset : offset + end - start] == wanted]
    if len(found) != 1:
        sys.exit(f"leftover_data: our object does not read the shared text {start:#x} where main.dol does")
    if elf.contents[index][found[0] : found[0] + end - start] != wanted:
        sys.exit(f"leftover_data: our object has another text than {start:#x}")
    return found[0]


def is_fill(section, start, end, dol):
    """Whether start..end is what the linker leaves empty in front of an edge of up to 8 bytes at end."""
    return 0 < end - start < min(8, end & -end) and (section in NO_BYTES or not any(dol.read(start, end)))


def fill_common(elf, rows):
    """Add the variables of the rows to the common block. A common symbol's value is its alignment."""
    elf.add_objects([(name, SHN_COMMON, 4, after - address)
                     for section in NO_BYTES
                     for address, (name, after) in sorted(objects(section).items())
                     if any(start <= address < end for _, start, end in rows)], STB_GLOBAL)


def fill(elf, section, rows, ranges, dol, places=None):
    """Put the rows into one section of the object and move what points into it."""
    if section == COMMON:
        return fill_common(elf, rows)
    if section not in elf.names:  # nothing in it is our C's
        elf.add_section(section, 4)
    index = elf.index(section)
    extent = ranges[section][0]
    shared = []  # (offset in our object, size, offset in the game's section)
    for kind, start, end in rows:
        if kind == MOVED:
            place = find_shared(elf, index, start, end, dol, ranges, places)
            shared.append((place, end - start, start - extent[0]))
    old, new = bytearray(elf.contents[index]), bytearray()
    for place, size, _ in sorted(shared, reverse=True):
        del old[place : place + size]
    moves = []  # (old offset, how far everything from it on has moved)
    dropped = []
    position = 0
    for kind, start, end in rows:
        size = start - extent[0] - len(new)
        if size > len(old) - position and is_fill(section, extent[0] + len(new) + len(old) - position, start, dol):
            old += bytes(size - (len(old) - position))  # our section ends in front of the leftovers' edge
        if size < 0 or position + size > len(old):
            sys.exit(f"leftover_data: {section} of our object has no place for {start:#x}")
        new += old[position : position + size]
        position += size
        if kind == EMPTY:
            new += bytes(end - start)
        elif kind != DROPPED:  # a shared text is the same bytes as ours (find_shared)
            new += dol.read(start, end)
        else:
            if start % 8 or any(old[position : position + FILLER]) or len(old) < position + FILLER:
                sys.exit(f"leftover_data: our object has no filler before {start:#x}")
            dropped.append(position)
            position += FILLER
        moves.append((position, len(new) - position))
    new += old[position:]
    if len(new) != extent[1] - extent[0] and not is_fill(section, extent[0] + len(new), extent[1], dol):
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
    empty = [(start, end) for kind, start, end in rows if kind == EMPTY]
    if empty:
        elf.add_objects([(name, index, address - extent[0], after - address)
                         for address, (name, after) in sorted(objects(section).items())
                         if any(start <= address < end for start, end in empty)])


def unwritten(unit):
    """The functions of the unit in symbols.txt that its built object does not have. Data that only one of
    them would name can look like a leftover, so the pull request names them beside the rows."""
    path = os.path.join(ROOT, "build", VER, "src", os.path.splitext(unit)[0] + ".o")
    if not os.path.exists(path):
        return ["(not built)"]
    with open(path, "rb") as f:
        elf = Elf(f.read())
    ours = {name for symbol, name in zip(*elf.symbols()) if symbol[3] & 0xF == STT_FUNC and symbol[5]}
    return [name for start, end in (unit_ranges(unit) or {}).get(".text", ())
            for address, (name, _) in sorted(objects(".text").items())
            if start <= address < end and name not in ours]


def main():
    if sys.argv[1:] == ["check"]:
        rows = load()
        dol = Dol(DOL)
        check_unread(dol, [r for sections in rows.values() for r in leftovers(sections)])
        for unit, sections in rows.items():
            ranges = leftovers(sections, (COPIED,))
            size = sum(end - start for start, end in ranges)
            print(f"leftover_data: {unit}: {len(ranges)} leftovers, {size} bytes copied from main.dol, none read")
            room = sum(end - start for start, end in leftovers(sections, (EMPTY,)))
            if room:
                print(f"leftover_data: {unit}: {room} bytes of room, nothing copied, none read")
            missing = unwritten(unit)
            if missing:
                print(f"leftover_data: {unit}: functions that its object does not have: {' '.join(missing)}")
        return
    parser = argparse.ArgumentParser()
    parser.add_argument("--unit", required=True)
    parser.add_argument("--unfinished", action="store_true", help="the unit is not Matching: compare our bytes too")
    parser.add_argument("object")
    args = parser.parse_args()
    sections = load(args.unit).get(args.unit)
    if not sections:
        return
    dol = Dol(DOL)
    check_unread(dol, leftovers(sections))
    with open(args.object, "rb") as f:
        elf = Elf(f.read())
    ranges = unit_ranges(args.unit, common=False)
    known = symbol_places() if args.unfinished else None
    for section, rows in sections.items():
        fill(elf, section, rows, ranges, dol, known and Places(elf, ranges, known))
    if args.unfinished:  # after the last fill, which moves what the other sections point to
        for section, rows in sections.items():
            check_ours(elf, section, rows, dol, Places(elf, ranges, known))
    elf.write(args.object)


if __name__ == "__main__":
    main()
