#!/usr/bin/env python3
"""Leave a ProDG object's vtables and compiler-made functions to the DOL: link against them.

GCC 2.95 puts a class's vtable in its own `.gnu.linkonce.d._vt.<class>` section, and SN's ngcld
gathered those after every object's .data: all of MVP's vtables sit together at the end of .data
(0x806492A8..0x80686800), after the libraries' data. Functions the compiler writes itself (an
implicit constructor or destructor, an inline member it could not inline) go the same way: each
in a weak `.gnu.linkonce.t.<symbol>` section, and ngcld kept one copy of each at the end of the
game code's .text, after the last game static-init function (0x80341478..0x803414A4) and
before EA's libraries (docs/compiler.md "Compiler-made functions"). dtk splits each DOL section by
address in one link order, so a game unit (early in .text) cannot own a vtable or a pooled
function (both late, after other units) without a cycle. Until they get units of their own,
they stay in dtk's asm, named in symbols.txt (`_vt.<class>`, or the function's mangled name), and
the object links against them:

  * every .gnu.linkonce.d.* and .gnu.linkonce.t.* section loses its ALLOC flag (and WRITE), so
    the linker places nothing;
  * every symbol it defines becomes an undefined global reference, resolved by the asm's copy.

What the build checks of the dropped copies. A dropped vtable is checked indirectly: the asm's
vtable points at this object's functions by name, and main.dol: OK holds only if those are right. A
dropped function is not: the linked game uses the asm's copy, so main.dol: OK says nothing about
the compiled one, and a wrong class layout in our headers would go unnoticed there. objdiff sees
only the first copy of each, which tools/linkonce_pool.py gathers. This tool compares them all.
Each dropped .gnu.linkonce.t function whose name symbols.txt gives is diffed against the bytes at
that address in the original main.dol, instruction by instruction, with the fields its relocations
fill masked out: the instructions must agree, but what a call or address refers to is not compared.
Its size must also equal the size symbols.txt gives. A function symbols.txt does not name yet, or
one with a relocation type the tool has no mask for, is listed as unchecked. With --strict
(configure.py passes it for Matching units) a difference or an unchecked function fails the build;
otherwise it is printed.

usage: linkonce_data.py [--strict] <object>
"""
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VER = os.environ.get("MVP_VERSION", "GV4E69-rev0")

DATA_PREFIX = b".gnu.linkonce.d."
TEXT_PREFIX = b".gnu.linkonce.t."
SHF_WRITE = 0x1
SHF_ALLOC = 0x2
SHT_SYMTAB = 2
SHT_RELA = 4
STB_GLOBAL = 1
STT_FUNC = 2
STT_SECTION = 3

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

    # Compare each dropped function with the copy the original link kept, before dropping it.
    if text:
        masks = {i: {} for i in text}
        unknown = {i: set() for i in text}
        for i in range(shnum):
            if struct.unpack_from(">I", elf, header(i) + 0x04)[0] != SHT_RELA:
                continue
            target, = struct.unpack_from(">I", elf, header(i) + 0x1C)
            if target not in text:
                continue
            rel = contents(i)
            for o in range(0, len(rel), 12):
                r_off, r_info = struct.unpack_from(">II", rel, o)
                if r_info & 0xFF not in RELOC_MASKS:
                    unknown[target].add(r_info & 0xFF)
                    continue
                masks[target][r_off & ~3] = masks[target].get(r_off & ~3, 0) | RELOC_MASKS[r_info & 0xFF]
        addrs = symbol_addresses()
        read = dol_reader()
        problems = []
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


if __name__ == "__main__":
    main()
