#!/usr/bin/env python3
"""Remove the symbols from a compiled library object that the game's linker dead-stripped.

The game was linked with SN Systems' ngcld, which links whole library archives and then
dead-strips them at symbol granularity, keeping the remaining symbols in their original order:
  * functions (static or global) nobody references are dropped from .text entirely;
  * global data objects nobody references are removed in 8-byte units (the last size % 8 bytes
    stay, unnamed, and lose their relocations);
  * local data is kept whole when anything references it, or when its section is addressed through
    a -O4,p pool symbol (...data.0 / ...bss.0); local data nobody references is stripped like
    global data. An archive member whose every function was stripped still leaves its kept
    locals in the DOL;
  * a library built with -fno-weak has a copy of each inline function and virtual table in every
    object that uses it. The first copy of a function stays and the calls in the later objects go
    to it. The later copies of a table stay, but the code reads the first one. GCC makes each copy
    static, so the object with the first one has to let the others see it.
So the DOL holds a subset of each library object. This tool reproduces that: it keeps the symbols
that config/<ver>/symbols.txt names inside the unit's ranges in config/<ver>/splits.txt, and
deletes every other function and global, fixing up section contents, relocations, symbols and
the Metrowerks .comment section. Local data follows the rules above.

Adapted from emoose/re4 tools/strip_unused.py (CC0-1.0), which found these rules; that version
reads its keep list from a symbol map the RE4 debug build shipped. MVP has no such map, so the
keep list is our own symbols.txt.

usage: strip_unused.py --unit dolphin/os/OS.c build/GV4E69-rev0/src/dolphin/os/OS.o
       strip_unused.py --gcc --unit <unit> <object>   (ProDG objects)
"""
import argparse
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VER = os.environ.get("MVP_VERSION", "GV4E69-rev0")

SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_RELA = 4
SHT_NOBITS = 8
SHF_WRITE = 1
SHF_ALLOC = 2
STT_OBJECT = 1
STT_FUNC = 2
STT_SECTION = 3
STB_LOCAL = 0
STB_GLOBAL = 1
DATA_GRANULE = 8  # the linker strips global data in 8-byte units (the remainder stays)


def unit_ranges(unit, common=True):
    """{section: [(start, end)]} of the unit in splits.txt, or None if the unit is not split. Without common,
    not the ranges in the common block, which are no part of a section of the object."""
    ranges = None
    cur = None
    with open(os.path.join(ROOT, "config", VER, "splits.txt")) as f:
        for line in f:
            m = re.match(r"^(\S+):\s*$", line)
            if m:
                cur = m.group(1)
                continue
            m = re.match(r"^\s+(\.\w+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)", line)
            if m and cur == unit and (common or not line.split()[-1] == "common"):
                ranges = ranges or {}
                ranges.setdefault(m.group(1), []).append((int(m.group(2), 16), int(m.group(3), 16)))
    return ranges


def asm_name(name, address, attributes):
    """What another object's asm calls a symbol of symbols.txt. dtk puts the address behind the name of a
    scope:local symbol that another object uses."""
    return f"{name}_{address:08X}" if "scope:local" in attributes.split() else name


def target_symbols(unit):
    """({section: set(names)}, {section: set(names)}, set(names), set(names)): the symbols symbols.txt
    names inside the unit's split ranges, all those it names in the sections the unit has no range for,
    the functions and virtual tables it names in other units, and the names other objects may use: those
    it gives once and does not mark scope:local.
    A name counts as asm_name has it too, for what linkonce_data.py names so.
    Placeholder names (fn_/lbl_/...) are not kept: a symbol the DOL keeps must carry its real name."""
    ranges = unit_ranges(unit)
    if ranges is None:
        return None, None, None, None
    names = {sec: set() for sec in ranges}
    unsplit = {}
    elsewhere = set()
    seen, shared = set(), set()
    with open(os.path.join(ROOT, "config", VER, "symbols.txt")) as f:
        for line in f:
            m = re.match(r"^(\S+) = (\.\w+):0x([0-9A-Fa-f]+);", line)
            if not m:
                continue
            name, sec, addr = m.group(1), m.group(2), int(m.group(3), 16)
            if re.match(r"^(fn|lbl|jumptable|gap)_", name):
                continue
            if name in seen or "scope:local" in line:
                shared.discard(name)
            else:
                shared.add(name)
            seen.add(name)
            if sec not in ranges:
                unsplit.setdefault(sec, set()).add(name)
                if name.startswith("_vt."):
                    elsewhere.add(name)
            elif any(start <= addr < end for start, end in ranges[sec]):
                names[sec].update((name, asm_name(name, addr, line)))
            elif sec == ".text" or name.startswith("_vt."):
                elsewhere.add(name)
    return names, unsplit, elsewhere, shared


class Elf:
    def __init__(self, data):
        self.data = bytearray(data)
        (self.shoff,) = struct.unpack(">I", data[0x20:0x24])
        (self.shentsize, self.shnum, self.shstrndx) = struct.unpack(">HHH", data[0x2E:0x34])
        self.sections = []
        for i in range(self.shnum):
            off = self.shoff + i * self.shentsize
            self.sections.append(list(struct.unpack(">IIIIIIIIII", data[off : off + 40])))
        shstr = self.sec_bytes(self.shstrndx)
        self.names = []
        for sh in self.sections:
            end = shstr.index(b"\0", sh[0])
            self.names.append(shstr[sh[0] : end].decode())
        self.contents = [bytearray(self.sec_bytes(i)) for i in range(self.shnum)]

    def sec_bytes(self, i):
        sh = self.sections[i]
        if sh[1] == SHT_NOBITS:
            return b"\0" * sh[5]
        return self.data[sh[4] : sh[4] + sh[5]]

    def index(self, name):
        return self.names.index(name)

    def rename_section(self, old, new):
        """Give the section called old the name new (the name goes at the end of the name table)."""
        i = self.index(old)
        self.sections[i][0] = len(self.contents[self.shstrndx])
        self.contents[self.shstrndx] += new.encode() + b"\0"
        self.names[i] = new

    def add_section(self, name, align):
        """Add an empty data section behind the others, and return its index."""
        names = self.contents[self.shstrndx]
        flags = SHF_ALLOC if name == ".rodata" else SHF_ALLOC | SHF_WRITE
        self.sections.append(
            [len(names), SHT_NOBITS if name in (".bss", ".sbss") else SHT_PROGBITS, flags, 0, 0, 0, 0, 0, align, 0])
        names += name.encode() + b"\0"
        self.names.append(name)
        self.contents.append(bytearray())
        self.shnum += 1
        struct.pack_into(">H", self.data, 0x30, self.shnum)
        return self.shnum - 1

    def symbols(self):
        """The entries of the symbol table, and their names."""
        table = self.index(".symtab")
        data = self.contents[table]
        syms = [list(struct.unpack(">IIIBBH", data[o : o + 16])) for o in range(0, len(data), 16)]
        strings = self.contents[self.sections[table][6]]
        return syms, [strings[s[0] : strings.index(b"\0", s[0])].decode() for s in syms]

    def make_global(self, indexes):
        """Give these local symbols global binding. A symbol table holds its local symbols first, so they
        move behind those and the relocations take the new numbers."""
        syms, _ = self.symbols()
        for i in indexes:
            syms[i][3] = STB_GLOBAL << 4 | syms[i][3] & 0xF
        order = sorted(range(len(syms)), key=lambda i: syms[i][3] >> 4 != STB_LOCAL)
        number = {old: new for new, old in enumerate(order)}
        table = self.index(".symtab")
        self.contents[table] = bytearray().join(struct.pack(">IIIBBH", *syms[i]) for i in order)
        self.sections[table][7] = sum(s[3] >> 4 == STB_LOCAL for s in syms)
        for i, header in enumerate(self.sections):
            if header[1] == SHT_RELA:
                self.contents[i] = bytearray().join(
                    struct.pack(">IIi", place, number[info >> 8] << 8 | info & 0xFF, addend)
                    for place, info, addend in struct.iter_unpack(">IIi", bytes(self.contents[i]))
                )

    def add_objects(self, objects, binding=STB_LOCAL):
        """Add data symbols, [(name, section index, offset, size)]. A symbol table holds its local symbols
        first, so the new ones go between those and the global ones, and the relocations take the new numbers."""
        table = self.index(".symtab")
        strings, first_global = self.contents[self.sections[table][6]], self.sections[table][7]
        entries = bytearray()
        for name, section, offset, size in objects:
            entries += struct.pack(">IIIBBH", len(strings), offset, size, binding << 4 | STT_OBJECT, 0, section)
            strings += name.encode() + b"\0"
        at = first_global * 16
        self.contents[table][at:at] = entries
        if binding == STB_LOCAL:
            self.sections[table][7] += len(objects)
        for i, header in enumerate(self.sections):
            if header[1] == SHT_RELA:
                self.contents[i] = bytearray().join(
                    struct.pack(">IIi", place, info + (len(objects) << 8 if info >> 8 >= first_global else 0), addend)
                    for place, info, addend in struct.iter_unpack(">IIi", bytes(self.contents[i]))
                )

    def write(self, path):
        out = bytearray(self.data[:0x34])
        pos = 0x34
        for i in range(1, self.shnum):
            sh = self.sections[i]
            body = self.contents[i]
            align = max(sh[8], 1)
            pos = (pos + align - 1) // align * align
            sh[4] = pos
            sh[5] = len(body)
            if sh[1] != SHT_NOBITS:
                out += b"\0" * (pos - len(out))
                out += body
                pos += len(body)
        pos = (pos + 3) // 4 * 4
        out += b"\0" * (pos - len(out))
        struct.pack_into(">I", out, 0x20, pos)
        for sh in self.sections:
            out += struct.pack(">IIIIIIIIII", *sh)
        with open(path, "wb") as f:
            f.write(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit", required=True)
    ap.add_argument(
        "--gcc",
        action="store_true",
        help="ProDG (gcc 2.95) object: .lcomm statics are untyped symbols, data only referenced from "
        "stripped functions is stripped too, and surviving pointers to stripped functions become 0",
    )
    ap.add_argument("object")
    args = ap.parse_args()

    keep, unsplit, elsewhere, shared = target_symbols(args.unit)
    if keep is None:
        sys.exit(f"strip_unused: unit {args.unit} not in splits.txt")

    with open(args.object, "rb") as f:
        elf = Elf(f.read())
    first_copies = args.gcc and [
        i
        for i, (s, name) in enumerate(zip(*elf.symbols()))
        if s[3] >> 4 == STB_LOCAL
        and (s[3] & 0xF == STT_FUNC or name.startswith("_vt."))
        and 0 < s[5] < elf.shnum
        and name in shared
        and name in keep.get(elf.names[s[5]], ())
    ]
    if first_copies:
        elf.make_global(first_copies)
    symtab = elf.index(".symtab")
    strtab = elf.sections[symtab][6]
    syms = [
        list(struct.unpack(">IIIBBH", elf.contents[symtab][o : o + 16]))
        for o in range(0, len(elf.contents[symtab]), 16)
    ]
    strs = elf.contents[strtab]

    def sym_name(s):
        end = strs.index(b"\0", s[0])
        return strs[s[0] : end].decode()

    # Reference counts per symbol and "pooled" sections: with -O4,p MWCC addresses local data through
    # a per-section pool symbol (...data.0 / ...bss.0, NOTYPE at offset 0), so the linker could not
    # attribute those references to individual local objects and kept every local in such a section.
    # Local data with no reference at all (e.g. axartlfo's unused wave tables) was stripped.
    # References from functions that are themselves stripped do not count (gcc's libgcc statics
    # that only the dropped exception runtime used are gone from the DOL).
    dead_funcs = {}
    for s in syms:
        shndx, stype = s[5], s[3] & 0xF
        if shndx == 0 or shndx >= elf.shnum or stype != STT_FUNC:
            continue
        nm = sym_name(s)
        ks = keep.get(elf.names[shndx], ())
        if nm not in ks:
            dead_funcs.setdefault(shndx, []).append((s[1], s[1] + s[2]))

    def in_dead_func(shndx, off):
        return args.gcc and any(start <= off < end for start, end in dead_funcs.get(shndx, ()))

    refcount = [0] * len(syms)
    pooled_sections = set()
    for i, sh in enumerate(elf.sections):
        if sh[1] != SHT_RELA:
            continue
        for o in range(0, len(elf.contents[i]), 12):
            r_off, r_info = struct.unpack(">II", elf.contents[i][o : o + 8])
            sym = r_info >> 8
            if in_dead_func(sh[7], r_off):
                continue
            refcount[sym] += 1
            s = syms[sym]
            if (s[3] & 0xF) in (STT_SECTION, 0) and s[5] != 0:
                pooled_sections.add(s[5])

    # Byte ranges to delete, per section: {shndx: [(start, end), ...]}; symbols to drop; original
    # extents of dropped symbols (relocations inside them are dropped too, e.g. a stripped pointer
    # variable's initializer ends up as zero in the DOL).
    removed = {}
    dead = {}
    removed_idx = set()
    merged = {}  # {(section, offset): symbol} of the inline copies whose references go to another unit
    for i, s in enumerate(syms):
        shndx, stype, bind = s[5], s[3] & 0xF, s[3] >> 4
        if shndx == 0 or shndx >= elf.shnum:
            continue
        if args.gcc and stype == 0 and s[2] and not (elf.sections[shndx][2] & 0x4):
            stype = STT_OBJECT  # gcc .lcomm statics are untyped
        if stype not in (STT_FUNC, STT_OBJECT):
            continue
        secname = elf.names[shndx]
        name = sym_name(s)
        if name in keep.get(secname, ()):
            continue
        if args.gcc and bind == STB_LOCAL and name in elsewhere and name not in unsplit.get(secname, ()):
            merged[shndx, s[1]] = i
            if stype != STT_FUNC:
                continue
        # A unit without a range for one of its data sections: data that symbols.txt names and a kept
        # function uses stays.
        if args.gcc and stype != STT_FUNC and refcount[i] and name in unsplit.get(secname, ()):
            continue
        if stype == STT_FUNC:
            removed.setdefault(shndx, []).append((s[1], s[1] + s[2]))
        elif bind != STB_LOCAL or (refcount[i] == 0 and shndx not in pooled_sections):
            # unreferenced data: the linker removed it in 8-byte units, leaving the last
            # size % 8 bytes (unnamed, relocations dropped). Exception (seen in RE4): an
            # unreferenced *global* in a gcc object is dropped whole, while function-local statics
            # of a dead function keep their remainder.
            cut = s[2] if (args.gcc and bind != STB_LOCAL) else s[2] - s[2] % DATA_GRANULE
            if cut:
                removed.setdefault(shndx, []).append((s[1], s[1] + cut))
        else:
            continue
        dead.setdefault(shndx, []).append((s[1], s[1] + s[2]))
        removed_idx.add(i)
    if not removed_idx and not merged:
        if first_copies:
            elf.write(args.object)
        return
    for r in removed.values():
        r.sort()

    def in_dead(shndx, off):
        return any(start <= off < end for start, end in dead.get(shndx, ()))

    def shift(shndx, off):
        """New offset for an old offset in a section (must not be inside a removed range)."""
        d = 0
        for start, end in removed.get(shndx, ()):
            if start <= off < end:
                raise ValueError(f"offset {off:#x} in {elf.names[shndx]} lies inside a removed range")
            if end <= off:
                d += end - start
        return off - d

    # Section contents
    for shndx, ranges in removed.items():
        old = elf.contents[shndx]
        new = bytearray()
        pos = 0
        for start, end in ranges:
            new += old[pos:start]
            pos = end
        new += old[pos:]
        elf.contents[shndx] = new

    # Symbols: drop removed, shift values, renumber.
    remap = {}
    new_syms = []
    for i, s in enumerate(syms):
        if i in removed_idx:
            continue
        if i != 0 and s[5] in removed and (s[3] & 0xF) != STT_SECTION:
            try:
                s[1] = shift(s[5], s[1])
            except ValueError as e:
                if (s[3] & 0xF) in (STT_FUNC, STT_OBJECT):
                    sys.exit(f"strip_unused: symbol {sym_name(s)}: {e}")
                # untyped label (gcc2_compiled., .LC*) inside a stripped function: keep it at
                # the point where the removed range collapsed to
                d = 0
                for start, end in removed[s[5]]:
                    if end <= s[1]:
                        d += end - start
                    elif start <= s[1]:
                        d += s[1] - start
                s[1] -= d
        remap[i] = len(new_syms)
        new_syms.append(s)
    # The copy that the references go to is an undefined global here.
    external = {}
    for i in merged.values():
        external[i] = len(new_syms)
        new_syms.append([syms[i][0], 0, 0, STB_GLOBAL << 4, 0, 0])
    elf.contents[symtab] = bytearray().join(struct.pack(">IIIBBH", *s) for s in new_syms)
    first_global = next((k for k, s in enumerate(new_syms) if (s[3] >> 4) != 0), len(new_syms))
    elf.sections[symtab][7] = first_global

    # Relocations
    for i, sh in enumerate(elf.sections):
        if sh[1] != SHT_RELA:
            continue
        target = sh[7]
        out = bytearray()
        for o in range(0, len(elf.contents[i]), 12):
            r_off, r_info, r_add = struct.unpack(">IIi", elf.contents[i][o : o + 12])
            sym, rtype = r_info >> 8, r_info & 0xFF
            if in_dead(target, r_off):
                continue  # relocation inside a stripped symbol
            if target in removed:
                r_off = shift(target, r_off)
            if sym in external:
                out += struct.pack(">IIi", r_off, (external[sym] << 8) | rtype, r_add)
                continue
            if sym in removed_idx:
                if not args.gcc or elf.sections[target][2] & 0x4:  # SHF_EXECINSTR
                    sys.exit(
                        f"strip_unused: {elf.names[target]} still references removed symbol "
                        f"{sym_name(syms[sym])} (unit {args.unit})"
                    )
                # a surviving pointer to a stripped function: the linker left it zero
                elf.contents[target][r_off : r_off + 4] = b"\0\0\0\0"
                continue
            s = syms[sym]
            if (s[3] & 0xF) == STT_SECTION and (s[5], r_add) in merged:
                out += struct.pack(">IIi", r_off, (external[merged[s[5], r_add]] << 8) | rtype, 0)
                continue
            if (s[3] & 0xF) == STT_SECTION and s[5] in removed:
                try:
                    r_add = shift(s[5], r_add)
                except ValueError as e:
                    sys.exit(f"strip_unused: {elf.names[target]} relocation: {e}")
            out += struct.pack(">IIi", r_off, (remap[sym] << 8) | rtype, r_add)
        elf.contents[i] = out

    # Metrowerks .comment: fixed header followed by one 8-byte record per symbol.
    if ".comment" in elf.names:
        ci = elf.index(".comment")
        body = elf.contents[ci]
        hdr = len(body) - 8 * len(syms)
        if hdr >= 0:
            recs = [body[hdr + 8 * k : hdr + 8 * k + 8] for k in range(len(syms))]
            elf.contents[ci] = bytearray(body[:hdr]) + bytearray().join(
                r for k, r in enumerate(recs) if k not in removed_idx
            )

    elf.write(args.object)


if __name__ == "__main__":
    main()
