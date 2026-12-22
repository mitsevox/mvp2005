#!/usr/bin/env python3
"""Gather the functions GCC wrote by itself into one object, as EA's linker did.

GCC 2.95 puts an implicit constructor or destructor, or an inline it writes out of line, in a weak
`.gnu.linkonce.t.<symbol>` section of every object that uses it. SN's ngcld kept the first copy it met
and put them all after the game code, 0x803414A4..0x80365C10 (docs/compiler.md "Compiler-made
functions"). `linkonce_data.py` takes those copies out of our objects, because the game links the
original's, so objdiff has nothing of ours to compare with them.

This tool makes that something. For every function symbols.txt names in the pool, in address order, it
takes the copy from the first of our objects, in link order, that has one, and writes them as one
object: the compiled side of the unit linkonce/pool.s. It adds no code and picks no better copy: when
the first one differs from the original's, objdiff shows the difference. Functions none of our objects
makes stay absent. So does a copy that calls another function than the original does, or uses a vtable
or variable that symbols.txt does not name: neither objdiff nor literal_check.py would notice, and the
copy would count as exact.

A function's relocations keep their targets. What it reads from its own object's .rodata, .data or
.bss (a string, a float) comes along, so tools/literal_check.py can compare the values.

usage: linkonce_pool.py --out <object> @<file listing the objects in link order>
"""
import argparse
import os
from pathlib import Path
import struct
import sys

from linkonce_data import ROOT, VER, dol_reader, symbol_addresses
from literal_check import Elf, R_PPC_REL14, R_PPC_REL24, Symbols
from strip_unused import unit_ranges

UNIT = "linkonce/pool.s"
PREFIX = ".gnu.linkonce.t."
STB_LOCAL, STB_GLOBAL = 0, 1
STT_NOTYPE, STT_FUNC, STT_SECTION = 0, 2, 3
SHT_PROGBITS, SHT_SYMTAB, SHT_STRTAB, SHT_RELA, SHT_NOBITS = 1, 2, 3, 4, 8
SHF_WRITE, SHF_ALLOC, SHF_EXEC = 1, 2, 4
FLAGS = {".text": SHF_ALLOC | SHF_EXEC, ".rodata": SHF_ALLOC}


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
    def __init__(self, name, bss):
        self.name = name
        self.bss = bss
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
        self.sections = {".text": Section(".text", False)}
        self.symbols = {}  # key: (name, value, size, bind, type, section name or None)
        self.pieces = {}  # (object path, section index): start in our section of the same name

    def external(self, name):
        self.symbols.setdefault(("", name), (name, 0, 0, STB_GLOBAL, STT_NOTYPE, None))
        return "", name

    def section_symbol(self, name):
        self.symbols.setdefault(("section", name), ("", 0, 0, STB_LOCAL, STT_SECTION, name))
        return "section", name

    def piece(self, path, elf, index):
        """Bring one of an object's data sections along, whole, the first time something reads it."""
        name, body = elf.sections[index]["name"], elf.section_bytes(index)
        if (path, index) not in self.pieces:
            ours = self.sections.setdefault(name, Section(name, body is None))
            start = ours.add(body if body is not None else bytes(elf.sections[index]["size"]), 8)
            self.pieces[path, index] = start
            for s in elf.symbols:
                if s["shndx"] == index and s["type"] != STT_SECTION and s["name"]:
                    self.symbols[path, s["name"], s["value"]] = (
                        s["name"], start + s["value"], s["size"], STB_LOCAL, s["type"], name)
            for off, typ, sym, addend in elf.relocs.get(index, []):
                ours.relocs.append((start + off, typ, *self.target(path, elf, elf.symbols[sym], addend)))
        return self.pieces[path, index]

    def target(self, path, elf, sym, addend):
        """(symbol key, addend) in our object for what a relocation of theirs reaches."""
        known = named(path, elf, sym, addend)
        if known:
            return self.external(known[0]), known[1]
        index = sym["shndx"]
        section = elf.sections[index]["name"]
        start = self.piece(path, elf, index)
        if sym["type"] == STT_SECTION:
            return self.section_symbol(section), start + addend
        return (path, sym["name"], sym["value"]), addend

    def function(self, name, path, elf, index, size):
        text, body = self.sections[".text"], bytearray(elf.section_bytes(index))
        # The section can end in padding; the original's size tells it from code, if it is only that.
        if size and len(body) > size and not any(body[size:]):
            del body[size:]
        start = text.add(body, 4)
        self.symbols["", name] = (name, start, len(body), STB_GLOBAL, STT_FUNC, ".text")
        for off, typ, sym, addend in elf.relocs.get(index, []):
            sym = elf.symbols[sym]
            own = sym["shndx"] == index or sym["name"] == name
            if own and typ in (R_PPC_REL14, R_PPC_REL24):
                # a branch inside the function: write it into the instruction, as the original has it
                mask = 0xFFFC if typ == R_PPC_REL14 else 0x03FFFFFC
                at = off & ~3
                insn, = struct.unpack_from(">I", body, at)
                struct.pack_into(">I", text.data, start + at, insn & ~mask | sym["value"] + addend - at & mask)
                continue
            text.relocs.append((start + off, typ, *self.target(path, elf, sym, addend)))

    def write(self, path):
        keys = sorted(self.symbols, key=lambda k: self.symbols[k][3])  # local symbols come first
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
        first_global = 1 + sum(self.symbols[k][3] == STB_LOCAL for k in keys)

        out = [(s.name, SHT_NOBITS if s.bss else SHT_PROGBITS, FLAGS.get(s.name, SHF_ALLOC | SHF_WRITE),
                s.data, 0, 0, 8, 0) for s in sections]
        symtab_index = len(out) + 1
        out.append((".symtab", SHT_SYMTAB, 0, symtab, symtab_index + 1, first_global, 4, 16))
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
            if typ != SHT_NOBITS:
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


def main():
    parser = argparse.ArgumentParser(description="Gather our copies of the pooled compiler-made functions.")
    parser.add_argument("--out", required=True)
    parser.add_argument("objects", help="@file with the objects' paths, in link order")
    args = parser.parse_args()
    (start, end), = unit_ranges(UNIT)[".text"]
    addresses, read = symbol_addresses(), dol_reader()
    names = Symbols(os.path.join(ROOT, "config", VER, "symbols.txt")).by_name
    wanted = {name: (addr, size) for name, (addr, size) in addresses.items() if start <= addr < end}
    first = {}
    for path in Path(args.objects.lstrip("@")).read_text().split():
        elf = Elf(path)
        for index, section in enumerate(elf.sections):
            name = section["name"][len(PREFIX):]
            if section["name"].startswith(PREFIX) and section["type"] == SHT_PROGBITS and name in wanted:
                first.setdefault(name, (path, elf, index))
    pool = Pool()
    for name in sorted(first, key=lambda n: wanted[n][0]):
        path, elf, index = first[name]
        wrong = wrong_target(name, path, elf, index, addresses, names, read)
        if wrong:
            print(f"linkonce_pool: {name}: left out, {wrong}", file=sys.stderr)
            continue
        pool.function(name, path, elf, index, wanted[name][1])
    pool.write(args.out)


if __name__ == "__main__":
    main()
