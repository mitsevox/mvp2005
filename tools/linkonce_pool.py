#!/usr/bin/env python3
"""Take the pooled functions that one game object gave the original into an object of their own.

GCC 2.95 puts an implicit constructor or destructor, or an inline it writes out of line, in a weak
`.gnu.linkonce.t.<symbol>` section of every object that uses it. SN's ngcld kept the first copy it met
and put them all after the game code, 0x803414A4..0x80365C10, object by object in link order
(docs/compiler.md "Compiler-made functions"). So each object has one unbroken run of them, and each run
is a unit: linkonce/pool/<path of the object>.s. `linkonce_data.py` takes those copies out of our
objects, because dtk cannot give a game object a range that far back.

This tool makes the compiled side of such a unit. For every function symbols.txt names in the unit's
range, in address order, it takes the copy of that one object. It adds no code. A run can have a function
that only a function the linker dropped made that object write; the unit then names a second object of
ours (--from, more than once), and the copy comes from the first of them that has one. A function that
none of them makes stays absent.

What a function reads from its own object's .rodata, .data or .bss (a string, a float, a static) stays
in that object, and the function here refers to it by the name symbols.txt has for the address that the
original's instructions make. In an object that the game links, `linkonce_data.py` gives our place that
name, and main.dol: OK then proves the place. For the others this tool checks what ours is: a constant
with the same value, or a variable in the same place of the range that splits.txt gives the object, or
with the name symbols.txt has there, and with the same start value. A copy that reads something else is
left out. So is one that calls another function
than the original does, or uses a vtable or variable that symbols.txt does not name: neither objdiff nor
literal_check.py would notice, and the copy would count as exact. Another difference is left for objdiff
to show.

A unit whose functions are all there is Matching in configure.py: the game then links this object, and
main.dol: OK proves every instruction of it. With --strict (configure.py passes it for those units) an
absent function, or one that was left out, fails the build.

usage: linkonce_pool.py --unit <unit> [--strict] [--verbose] --from <game object's unit>... --out <object>
                        @<file naming the objects of those units, in the same order>
"""
import argparse
import os
from pathlib import Path
import struct
import sys

from linkonce_data import ROOT, VER, asm_names, dol_reader, places_used, symbol_addresses
from literal_check import Elf, R_PPC_ADDR16_LO, R_PPC_REL14, R_PPC_REL24, Symbols, WIDTH
from strip_unused import unit_ranges

PREFIX = ".gnu.linkonce.t."
STB_GLOBAL = 1
STT_NOTYPE, STT_FUNC, STT_SECTION = 0, 2, 3
SHT_PROGBITS, SHT_SYMTAB, SHT_STRTAB, SHT_RELA = 1, 2, 3, 4
SHF_WRITE, SHF_ALLOC, SHF_EXEC = 1, 2, 4
FLAGS = {".text": SHF_ALLOC | SHF_EXEC}
ALIGN = {".text": 4}  # the functions follow each other without a gap, and so do the units


def named(path, elf, sym, addend):
    """(name, addend) for what a relocation reaches: a function, or something another object has.
    None for an object's own data, which only its place in a section identifies."""
    index = sym["shndx"]
    if not 0 < index < 0xFF00:
        return sym["name"], addend
    section = elf.sections[index]["name"]
    if section.startswith(PREFIX):
        return section[len(PREFIX):], addend + sym["value"]
    if section.startswith(".gnu.linkonce."):
        return section.split(".", 4)[4], addend + sym["value"]
    if section.startswith(".text"):
        if sym["type"] == STT_SECTION:
            found = elf.symbol_at(index, sym["value"] + addend)
            if not found:
                sys.exit(f"linkonce_pool: {path}: nothing named at {section}+{addend:#x}")
            sym, addend = found
        return sym["name"], addend
    return None


class Section:
    def __init__(self, name):
        self.name = name
        self.data = bytearray()
        self.relocs = []  # (offset, type, symbol key, addend)

    def add(self, body, align):
        """Append a piece and return where it starts."""
        self.data += b"\0" * (-len(self.data) % align)
        start = len(self.data)
        self.data += body
        return start


class Pool:
    def __init__(self):
        self.sections = {".text": Section(".text")}
        self.symbols = {}  # key: (name, value, size, bind, type, section name or None)

    def external(self, name):
        self.symbols.setdefault(("", name), (name, 0, 0, STB_GLOBAL, STT_NOTYPE, None))
        return "", name

    def function(self, name, path, elf, index, size, own_data):
        """Add a function of one of our objects. own_data: {(section, offset): name} of what it reads
        from that object."""
        text, body = self.sections[".text"], bytearray(elf.section_bytes(index))
        # The section can end in padding; the original's size tells it from code, if it is only that.
        if size and len(body) > size and not any(body[size:]):
            del body[size:]
        start = text.add(body, 4)
        self.symbols["", name] = (name, start, len(body), STB_GLOBAL, STT_FUNC, ".text")
        for off, typ, sym, addend in elf.relocs.get(index, []):
            sym = elf.symbols[sym]
            inside = sym["shndx"] == index or sym["name"] == name
            if inside and typ in (R_PPC_REL14, R_PPC_REL24):
                # a branch inside the function: write it into the instruction, as the original has it
                mask = 0xFFFC if typ == R_PPC_REL14 else 0x03FFFFFC
                at = off & ~3
                insn, = struct.unpack_from(">I", body, at)
                struct.pack_into(">I", text.data, start + at, insn & ~mask | sym["value"] + addend - at & mask)
                continue
            place = sym["shndx"], sym["value"] + addend
            target = (own_data[place], 0) if place in own_data else named(path, elf, sym, addend)
            text.relocs.append((start + off, typ, self.external(target[0]), target[1]))

    def write(self, path):
        keys = list(self.symbols)  # all global
        number = {k: i + 1 for i, k in enumerate(keys)}
        sections = list(self.sections.values())
        index = {s.name: i + 1 for i, s in enumerate(sections)}

        def strings(names):
            table, where = bytearray(b"\0"), {"": 0}
            for n in names:
                if n not in where:
                    where[n] = len(table)
                    table.extend(n.encode() + b"\0")
            return table, where

        strtab, name_at = strings(self.symbols[k][0] for k in keys)
        symtab = bytearray(16)
        for k in keys:
            name, value, size, bind, typ, section = self.symbols[k]
            symtab += struct.pack(">IIIBBH", name_at[name], value, size, bind << 4 | typ, 0, index.get(section, 0))

        out = [(s.name, SHT_PROGBITS, FLAGS.get(s.name, SHF_ALLOC | SHF_WRITE),
                s.data, 0, 0, ALIGN.get(s.name, 8), 0) for s in sections]
        symtab_index = len(out) + 1
        out.append((".symtab", SHT_SYMTAB, 0, symtab, symtab_index + 1, 1, 4, 16))
        out.append((".strtab", SHT_STRTAB, 0, strtab, 0, 0, 1, 0))
        for s in sections:
            if s.relocs:
                body = b"".join(struct.pack(">IIi", off, number[key] << 8 | typ, addend)
                                for off, typ, key, addend in sorted(s.relocs, key=lambda r: r[0]))
                out.append((".rela" + s.name, SHT_RELA, 0, body, symtab_index, index[s.name], 4, 12))
        names, section_name_at = strings([s[0] for s in out] + [".shstrtab"])
        out.append((".shstrtab", SHT_STRTAB, 0, names, 0, 0, 1, 0))

        file, headers = bytearray(52), bytearray(40)
        for name, typ, flags, body, link, info, align, entry in out:
            file += b"\0" * (-len(file) % align)
            headers += struct.pack(">10I", section_name_at[name], typ, flags, 0, len(file), len(body),
                                   link, info, align, entry)
            file += body
        file += b"\0" * (-len(file) % 4)
        ident = b"\x7fELF\x01\x02\x01" + bytes(9)
        file[:52] = ident + struct.pack(">HHIIIIIHHHHHH", 1, 20, 1, 0, 0, len(file), 0, 52, 0, 0, 40,
                                        len(out) + 1, len(out))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        Path(path).write_bytes(file + headers)


def wrong_target(name, path, elf, index, addresses, names, read):
    """What is wrong with the first thing the copy reaches that is not known to be the original's: a
    call that goes elsewhere, or something symbols.txt does not name. None when all of it is known."""
    for off, typ, sym, addend in elf.relocs.get(index, []):
        sym = elf.symbols[sym]
        if sym["shndx"] == index or sym["name"] == name:
            continue
        target = named(path, elf, sym, addend)
        if not target:
            continue
        what, addend = target
        if typ != R_PPC_REL24:
            if what not in names:
                return f"it uses {what} at +{off & ~3:#x}, which symbols.txt does not name"
            continue
        at = addresses[name][0] + (off & ~3)
        insn, = struct.unpack(">I", read(at, 4))
        reached = at + (insn & 0x01FFFFFC) - (insn & 0x02000000)
        known = addresses.get(what)
        if insn >> 26 == 18 and (not known or reached != known[0] + addend):
            return f"it calls {what} at +{off & ~3:#x} and the original calls {reached:#010x}"
    return None


def same_place(elf, sym, addend, insn, ranges, address, symbols, read):
    """Whether what an instruction of ours reads from its own object is what the original has at this
    address: the place splits.txt gives it, or the variable of that name, or, in .rodata, any place. What
    lies there must have the original's value, the pointers in it aside."""
    index, offset = sym["shndx"], sym["value"] + addend
    section = elf.sections[index]["name"]
    if section != ".rodata":
        placed = section in ranges and ranges[section][0][0] + offset == address
        if not placed and (addend or not sym["name"] or symbols.by_name.get(sym["name"]) != [address]):
            return False
        if section not in (".data", ".sdata"):
            return True
    size = WIDTH.get(insn >> 26) or symbols.size(address)
    ours, theirs = bytearray(elf.section_bytes(index)[offset:offset + size]), bytearray(read(address, size) or b"")
    for at, *_ in elf.relocs.get(index, []):
        if offset <= at < offset + size:
            ours[at - offset:at - offset + 4] = theirs[at - offset:at - offset + 4]
    return bool(size) and ours == theirs


def read_from_own(name, elf, index, ranges, addresses, symbols, names, read):
    """What a pooled function reads from its own object, the address of a static's destructor included:
    ({(section, offset): the asm's name for it}, the first thing wrong with it or None). ranges are the
    object's in splits.txt."""
    body, relocs = elf.section_bytes(index), elf.relocs.get(index, [])
    places = [(s["shndx"], s["value"]) for s in elf.symbols]
    own = {i for i, s in enumerate(elf.sections) if i and not s["name"].startswith(".gnu.linkonce.")}
    used = places_used(relocs, read(addresses[name][0], len(body)), places, own)
    found = {}
    for off, typ, number, addend in relocs:
        sym = elf.symbols[number]
        if sym["shndx"] not in own or typ == R_PPC_REL24:
            continue  # wrong_target looks at the calls
        place = sym["shndx"], sym["value"] + addend
        what = f"{elf.sections[place[0]]['name']}+{place[1]:#x} at +{off & ~3:#x}"
        address = used.get(place)
        if address not in names:
            return found, f"it reads {what}, and symbols.txt does not name what the original reads there"
        insn, = struct.unpack_from(">I", body, off & ~3)
        if typ == R_PPC_ADDR16_LO and not same_place(elf, sym, addend, insn, ranges, address, symbols, read):
            return found, f"it reads {what}, which is not what the original reads at {address:#010x}"
        found[place] = names[address]
    return found, None


def main():
    parser = argparse.ArgumentParser(description="Take one game object's pooled functions into an object of their own.")
    parser.add_argument("--unit", required=True)
    parser.add_argument("--strict", action="store_true")
    parser.add_argument("--verbose", action="store_true")
    parser.add_argument("--from", dest="sources", action="append", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("objects", help="@file with the objects' paths")
    args = parser.parse_args()
    (start, end), = unit_ranges(args.unit)[".text"]
    config = os.path.join(ROOT, "config", VER, "symbols.txt")
    addresses, read, symbols = symbol_addresses(), dol_reader(), Symbols(config)
    with open(config) as f:
        names = asm_names(f)
    paths = Path(args.objects.lstrip("@")).read_text().split()
    objects = []
    for source, path in zip(args.sources, paths, strict=True):
        elf = Elf(path)
        objects.append((path, elf, unit_ranges(source), {
            s["name"][len(PREFIX):]: i for i, s in enumerate(elf.sections)
            if s["name"].startswith(PREFIX) and s["type"] == SHT_PROGBITS}))
    pool, absent, kept = Pool(), [], 0
    for address, name, size in sorted((a, n, s) for n, (a, s) in addresses.items() if start <= a < end):
        having = next((o for o in objects if name in o[3]), None)
        if not having:
            absent.append(f"{name}: absent, our object does not make it")
            continue
        path, elf, ranges, functions = having
        index = functions[name]
        wrong = wrong_target(name, path, elf, index, addresses, symbols.by_name, read)
        own_data = {}
        if not wrong:
            own_data, wrong = read_from_own(name, elf, index, ranges, addresses, symbols, names, read)
        if wrong:
            absent.append(f"{name}: left out, {wrong}")
            continue
        pool.function(name, path, elf, index, size, own_data)
        kept += 1
    if not absent:
        # The last run ends in zeros: the render methods after it start at a multiple of 16.
        pool.sections[".text"].data += bytes(max(end - start - len(pool.sections[".text"].data), 0))
    pool.write(args.out)
    if absent:
        print(f"linkonce_pool: {args.unit}: {len(absent)} of {len(absent) + kept} functions are absent or not right",
              file=sys.stderr)
    if args.verbose or args.strict:
        for line in absent:
            print(f"  {line}", file=sys.stderr)
    if absent and args.strict:
        sys.exit(1)


if __name__ == "__main__":
    main()
