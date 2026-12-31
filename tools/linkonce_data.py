#!/usr/bin/env python3
"""Leave a ProDG object's vtables and compiler-made functions to the DOL: link against them.

GCC 2.95 puts a class's vtable in its own `.gnu.linkonce.d._vt.<class>` section, and SN's ngcld
gathered those after every object's .data: all of MVP's vtables sit together at the end of .data
(0x806492A8..0x80686860), after the libraries' data. Functions the compiler writes itself (an
implicit constructor or destructor, an inline member it could not inline) go the same way: each
in a weak `.gnu.linkonce.t.<symbol>` section, and ngcld kept one copy of each at the end of the
game code's .text, after the last game static-init function (0x80341478..0x803414A4) and
before EA's libraries (docs/compiler.md "Compiler-made functions"). dtk splits each DOL section by
address in one link order, so a game unit (early in .text) cannot own a vtable or a pooled
function (both late, after other units) without a cycle. They have units of their own there
(linkonce/pool/ and linkonce/vtables/, one for each game object's run), named in symbols.txt
(`_vt.<class>`, or the function's mangled name), and the object links against them:

  * every .gnu.linkonce.d.* and .gnu.linkonce.t.* section loses its ALLOC flag (and WRITE), so
    the linker places nothing;
  * every symbol it defines becomes an undefined global reference, resolved by that unit's copy.

What the build checks of the dropped copies. The game links one copy of each, from the object that gave
the original its copy (tools/linkonce_vtables.py, tools/linkonce_pool.py), so main.dol: OK proves that
one, and says nothing about the copies of the other objects: a wrong class layout that only they see
would go unnoticed. This tool compares every copy of a function.
Each dropped .gnu.linkonce.t function whose name symbols.txt gives is diffed against the bytes at
that address in the original main.dol, instruction by instruction, with the fields its relocations
fill masked out: the instructions must agree, but what a call or address refers to is not compared.
Its size must also equal the size symbols.txt gives. A function symbols.txt does not name yet, or
one with a relocation type the tool has no mask for, is listed as unchecked. With --strict
(configure.py passes it for Matching units) a difference or an unchecked function fails the build;
otherwise it is printed.

A dropped function can use what is local to this object: a constant that the compiler put in its
.rodata, a static variable of the function in its .bss, or the function that destroys such a static.
The original's copy came from the first object that wrote the function, and still uses that object's.
The unit with that copy names it as dtk does, and ours has no name that other objects see. So when the address
in the original's instructions is in this unit's range (--unit, configure.py passes it for Matching
units), our place gets the asm's name for it.

This object's run in the pool (linkonce/pool/<object>.s) can have functions that this object has no copy of,
because the copy comes from another one (docs/compiler.md). They use the constants of this object too. We have
no copy here to find our place by, so a function of ours that is linked and uses the same address shows it.

usage: linkonce_data.py [--strict] [--unit <unit>] <object>
"""
import os
import re
import struct
import sys

from strip_unused import Elf, asm_name, unit_ranges

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VER = os.environ.get("MVP_VERSION", "GV4E69-rev0")

DATA_PREFIX = b".gnu.linkonce.d."
TEXT_PREFIX = b".gnu.linkonce.t."
SHF_WRITE = 0x1
SHF_ALLOC = 0x2
SHT_SYMTAB = 2
SHT_RELA = 4
STB_GLOBAL = 1
STT_NOTYPE = 0
STT_FUNC = 2
STT_SECTION = 3

R_PPC_ADDR16_LO = 4
R_PPC_ADDR16_HA = 6

# The instruction bits each PowerPC relocation type fills (ELF PPC ABI numbering).
RELOC_MASKS = {
    1: 0xFFFFFFFF,   # R_PPC_ADDR32
    4: 0x0000FFFF,   # R_PPC_ADDR16_LO
    5: 0x0000FFFF,   # R_PPC_ADDR16_HI
    6: 0x0000FFFF,   # R_PPC_ADDR16_HA
    10: 0x03FFFFFC,  # R_PPC_REL24
    11: 0x0000FFFC,  # R_PPC_REL14
    109: 0x001FFFFF, # R_PPC_EMB_SDA21
}


def symbol_addresses():
    """{name: (address, size or None)} of the .text symbols symbols.txt names."""
    addrs = {}
    with open(os.path.join(ROOT, "config", VER, "symbols.txt")) as f:
        for line in f:
            m = re.match(r"^(\S+) = \.text:0x([0-9A-Fa-f]+);(?:.*\bsize:0x([0-9A-Fa-f]+))?", line)
            if m:
                addrs[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16) if m.group(3) else None)
    return addrs


def asm_names(lines):
    """{address: name} of the symbols in these lines of symbols.txt, as another object's asm has them."""
    found = {}
    for line in lines:
        m = re.match(r"^(\S+) = \.\w+:0x([0-9A-Fa-f]+);(.*)", line)
        if m:
            address = int(m.group(2), 16)
            found[address] = asm_name(m.group(1), address, m.group(3))
    return found


def places_used(relocations, theirs, symbols, alloc):
    """{(section, offset): address} of this object's places that a dropped function uses, with the address
    that the original's copy of the function (theirs) uses there. relocations are the function's, as
    (offset in the function, type, symbol, addend); symbols[n] is (section, value); alloc has the sections
    that are linked."""
    high, low = {}, {}
    for offset, kind, symbol, addend in relocations:
        section, value = symbols[symbol]
        if section in alloc and kind in (R_PPC_ADDR16_LO, R_PPC_ADDR16_HA):
            field, = struct.unpack_from(">H", theirs, offset)
            (low if kind == R_PPC_ADDR16_LO else high)[section, value + addend] = field
    return {place: (high[place] << 16) + (field ^ 0x8000) - 0x8000
            for place, field in low.items() if place in high}


def addresses_made(code):
    """The addresses that a lis and a later instruction with the low half make in this code. A register keeps
    its high half here to the end, so there can be some that the code does not make."""
    high, found = {}, set()
    for word, in struct.iter_unpack(">I", code):
        opcode, d, a, low = word >> 26, word >> 21 & 31, word >> 16 & 31, word & 0xFFFF
        if opcode == 15 and a == 0:
            high[d] = low << 16
        elif a in high and (opcode == 14 or 32 <= opcode <= 55):
            found.add(high[a] + (low ^ 0x8000) - 0x8000)
    return found


def add_symbols(path, names):
    """Define names in the object: [(name, section, offset)]. The name of a function has the function's type
    and size, so that the report compares it. The others are labels without a type, because strip_unused.py
    takes out the data that has a placeholder name (lbl_...)."""
    with open(path, "rb") as f:
        elf = Elf(f.read())
    functions = {(s[5], s[1]): s[2] for s in elf.symbols()[0] if s[3] & 0xF == STT_FUNC}
    symtab, strtab = elf.index(".symtab"), elf.index(".strtab")
    for name, section, offset in names:
        at = len(elf.contents[strtab])
        elf.contents[strtab] += name.encode() + b"\0"
        size = functions.get((section, offset))
        kind = STT_NOTYPE if size is None else STT_FUNC
        elf.contents[symtab] += struct.pack(">IIIBBH", at, offset, size or 0, STB_GLOBAL << 4 | kind, 0, section)
    elf.write(path)


def kept_run_uses(elf, unit, dropped, addrs, read):
    """{(section, offset): address} of this object's places that the pooled functions of its run use, the ones
    that it has no copy of. A linked function of ours that uses the same address gives the place."""
    run = unit_ranges(f"linkonce/pool/{os.path.splitext(unit)[0]}.s")
    if not run:
        return {}
    symbols, names = elf.symbols()
    copies = {name for symbol, name in zip(symbols, names) if symbol[5]}
    needed = set().union(*(addresses_made(read(address, size)) for name, (address, size) in addrs.items()
                           if size and name not in copies
                           and any(start <= address < end for start, end in run[".text"])))
    places = [(s[5], s[1]) for s in symbols]
    linked = {i for i, section in enumerate(elf.sections) if section[2] & SHF_ALLOC and i not in dropped}
    used = {}
    for i, section in enumerate(elf.sections):
        if section[1] != SHT_RELA or section[7] not in linked:
            continue
        relocations = list(struct.iter_unpack(">IIi", bytes(elf.contents[i])))
        for (_, start, size, info, _, index), name in zip(symbols, names):
            address, known_size = addrs.get(name, (None, None))
            if info & 0xF != STT_FUNC or index != section[7] or known_size != size:
                continue
            found = places_used([(at - start, kind & 0xFF, kind >> 8, addend) for at, kind, addend in relocations
                                 if start <= at < start + size], read(address, size), places, linked)
            used.update({place: address for place, address in found.items() if address in needed})
    return used


def dol_reader():
    """A function reading n bytes at a virtual address of the original main.dol."""
    dol = open(os.path.join(ROOT, "orig", VER, "sys", "main.dol"), "rb").read()
    sections = []
    for i in range(18):
        off, = struct.unpack_from(">I", dol, i * 4)
        addr, = struct.unpack_from(">I", dol, 0x48 + i * 4)
        size, = struct.unpack_from(">I", dol, 0x90 + i * 4)
        if size:
            sections.append((addr, size, off))

    def read(addr, n):
        for start, size, off in sections:
            if start <= addr and addr + n <= start + size:
                return dol[off + addr - start:off + addr - start + n]
        return None

    return read


def main():
    args = sys.argv[1:]
    strict = "--strict" in args
    args = [a for a in args if a != "--strict"]
    unit = None
    if args[0] == "--unit":
        unit, args = args[1], args[2:]
    path = args[0]
    elf = bytearray(open(path, "rb").read())
    if elf[:4] != b"\x7fELF" or elf[4] != 1 or elf[5] != 2:
        sys.exit(f"{path}: not a 32-bit big-endian ELF")
    shoff, = struct.unpack_from(">I", elf, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", elf, 0x2E)

    def header(i):
        return shoff + i * shentsize

    str_off, = struct.unpack_from(">I", elf, header(shstrndx) + 0x10)

    def name(i):
        start = str_off + struct.unpack_from(">I", elf, header(i))[0]
        return bytes(elf[start:elf.index(b"\0", start)])

    def contents(i):
        off, size = struct.unpack_from(">II", elf, header(i) + 0x10)
        return elf[off:off + size]

    dropped = set()
    text = set()
    for i in range(shnum):
        if name(i).startswith((DATA_PREFIX, TEXT_PREFIX)):
            dropped.add(i)
            if name(i).startswith(TEXT_PREFIX):
                text.add(i)
    if not dropped:
        return

    symtab = next(i for i in range(shnum) if struct.unpack_from(">I", elf, header(i) + 0x04)[0] == SHT_SYMTAB)
    sym_off, sym_size = struct.unpack_from(">II", elf, header(symtab) + 0x10)
    sym_entsize, = struct.unpack_from(">I", elf, header(symtab) + 0x24)
    strtab, = struct.unpack_from(">I", elf, header(symtab) + 0x18)
    strtab_off, = struct.unpack_from(">I", elf, header(strtab) + 0x10)

    def sym_name(sym):
        start = strtab_off + struct.unpack_from(">I", elf, sym)[0]
        return elf[start:elf.index(b"\0", start)].decode()

    # What the pooled functions use of this object: {(section, offset): address in the original}.
    used = kept_run_uses(Elf(bytes(elf)), unit, dropped, symbol_addresses(), dol_reader()) if unit else {}
    # Compare each dropped function with the copy the original link kept, before dropping it.
    if text:
        masks = {i: {} for i in text}
        unknown = {i: set() for i in text}
        relocations = {i: [] for i in text}
        for i in range(shnum):
            if struct.unpack_from(">I", elf, header(i) + 0x04)[0] != SHT_RELA:
                continue
            target, = struct.unpack_from(">I", elf, header(i) + 0x1C)
            if target not in text:
                continue
            rel = contents(i)
            for o in range(0, len(rel), 12):
                r_off, r_info, r_addend = struct.unpack_from(">IIi", rel, o)
                relocations[target].append((r_off, r_info & 0xFF, r_info >> 8, r_addend))
                if r_info & 0xFF not in RELOC_MASKS:
                    unknown[target].add(r_info & 0xFF)
                    continue
                masks[target][r_off & ~3] = masks[target].get(r_off & ~3, 0) | RELOC_MASKS[r_info & 0xFF]
        addrs = symbol_addresses()
        read = dol_reader()
        problems = []
        places = [(struct.unpack_from(">H", elf, sym + 14)[0], struct.unpack_from(">I", elf, sym + 4)[0])
                  for sym in range(sym_off, sym_off + sym_size, sym_entsize)]
        linked = {i for i in range(shnum) if i not in dropped
                  and struct.unpack_from(">I", elf, header(i) + 0x08)[0] & SHF_ALLOC}
        for sym in range(sym_off, sym_off + sym_size, sym_entsize):
            value, size = struct.unpack_from(">II", elf, sym + 4)
            info = elf[sym + 12]
            shndx, = struct.unpack_from(">H", elf, sym + 14)
            if shndx not in text or info & 0xF != STT_FUNC:
                continue
            fname = sym_name(sym)
            ours = contents(shndx)[value:value + size]
            if fname not in addrs:
                problems.append(f"{fname}: not checked, symbols.txt does not name its pooled copy")
                continue
            if unknown[shndx]:
                types = ", ".join(str(r) for r in sorted(unknown[shndx]))
                problems.append(f"{fname}: not checked, relocation type {types} is not in RELOC_MASKS")
                continue
            addr, orig_size = addrs[fname]
            if orig_size is not None and orig_size != size:
                problems.append(f"{fname}: 0x{size:X} bytes, the pooled copy at 0x{addr:08X} is 0x{orig_size:X}")
                continue
            theirs = read(addr, size)
            diffs = []
            for k in range(0, size, 4):
                mask = ~masks[shndx].get(value + k, 0) & 0xFFFFFFFF
                a, = struct.unpack_from(">I", ours, k)
                b, = struct.unpack_from(">I", theirs, k) if theirs else (None,)
                if b is None or a & mask != b & mask:
                    diffs.append(k)
            if diffs:
                problems.append(f"{fname}: differs from the pooled copy at 0x{addr:08X} "
                                f"({len(diffs)} of {size // 4} instructions, first at +0x{diffs[0]:X})")
                continue
            used.update(places_used(
                [(at - value, *rest) for at, *rest in relocations[shndx] if value <= at < value + size],
                theirs, places, linked))
        for p in problems:
            print(f"linkonce_data: {path}: {p}", file=sys.stderr)
        if strict and problems:
            sys.exit(1)

    for i in dropped:
        flags, = struct.unpack_from(">I", elf, header(i) + 0x08)
        struct.pack_into(">I", elf, header(i) + 0x08, flags & ~(SHF_WRITE | SHF_ALLOC))
    for sym in range(sym_off, sym_off + sym_size, sym_entsize):
        info = elf[sym + 12]
        shndx, = struct.unpack_from(">H", elf, sym + 14)
        if shndx in dropped and info & 0xF != STT_SECTION:
            struct.pack_into(">II", elf, sym + 4, 0, 0)  # value, size
            elf[sym + 12] = (STB_GLOBAL << 4) | (info & 0xF)
            struct.pack_into(">H", elf, sym + 14, 0)  # SHN_UNDEF
    open(path, "wb").write(elf)
    if unit:
        ranges = [r for of_section in unit_ranges(unit).values() for r in of_section]
        used = {place: address for place, address in used.items()
                if any(start <= address < end for start, end in ranges)}
    if unit and used:
        with open(os.path.join(ROOT, "config", VER, "symbols.txt")) as f:
            known = asm_names(f)
        unnamed = [address for address in used.values() if address not in known]
        if unnamed:
            sys.exit("\n".join(f"linkonce_data: {path}: a pooled function uses {address:#x}, which "
                               f"symbols.txt does not name" for address in unnamed))
        add_symbols(path, sorted({(known[address], *place) for place, address in used.items()}))


if __name__ == "__main__":
    main()
