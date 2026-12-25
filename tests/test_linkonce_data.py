"""Naming what a dropped pooled function uses of its object (tools/linkonce_data.py)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import linkonce_data
from strip_unused import Elf
from test_literal_check import code, elf

LO, HA = linkonce_data.R_PPC_ADDR16_LO, linkonce_data.R_PPC_ADDR16_HA
RODATA, UNDEFINED = 5, 0
SYMBOLS = [(RODATA, 0x10), (UNDEFINED, 0)]


class PlacesUsed(unittest.TestCase):
    def test_address_of_the_original(self):
        # lis r9,0x805A; lfs f1,0x3AD8(r9): our constant is 4 bytes into the symbol.
        theirs = code(0x3D20805A, 0xC0293AD8)
        found = linkonce_data.places_used([(2, HA, 0, 4), (6, LO, 0, 4)], theirs, SYMBOLS, {RODATA})
        self.assertEqual(found, {(RODATA, 0x14): 0x805A3AD8})

    def test_low_half_is_signed(self):
        theirs = code(0x3D20805B, 0xC029FFF8)
        found = linkonce_data.places_used([(2, HA, 0, 0), (6, LO, 0, 0)], theirs, SYMBOLS, {RODATA})
        self.assertEqual(found, {(RODATA, 0x10): 0x805AFFF8})

    def test_other_objects_are_left_out(self):
        theirs = code(0x3D20805A, 0xC0293AD8)
        self.assertEqual(linkonce_data.places_used([(2, HA, 1, 0), (6, LO, 1, 0)], theirs, SYMBOLS, {RODATA}), {})


class AsmNames(unittest.TestCase):
    def test_global(self):
        lines = ["lbl_8068B87C = .bss:0x8068B87C; // type:object size:0x4\n"]
        self.assertEqual(linkonce_data.asm_names(lines), {0x8068B87C: "lbl_8068B87C"})

    def test_local_has_its_address(self):
        lines = ["__tcf_0 = .text:0x8017045C; // type:function size:0x2C scope:local\n",
                 "sCount = .data:0x8061C66C; // type:object size:0x4 scope:local data:4byte\n"]
        self.assertEqual(linkonce_data.asm_names(lines),
                         {0x8017045C: "__tcf_0_8017045C", 0x8061C66C: "sCount_8061C66C"})

    def test_other_lines(self):
        self.assertEqual(linkonce_data.asm_names(["\n", "// a comment\n"]), {})


class AddSymbols(unittest.TestCase):
    def test_function_has_its_type_and_size(self):
        path = str(Path(tempfile.mkdtemp()) / "a.o")
        elf(path, [(".text", 1, code(0x4E800020, 0x38600000, 0x4E800020))], [("__tcf_0", 4, 8, 0, 2, 1)], {})
        linkonce_data.add_symbols(path, [("__tcf_0_8017045C", 1, 4)])
        symbols, names = Elf(Path(path).read_bytes()).symbols()
        self.assertEqual(names[-2:], ["__tcf_0", "__tcf_0_8017045C"])
        self.assertEqual(symbols[-1][1:], [4, 8, 0x12, 0, 1])

    def test_label(self):
        path = str(Path(tempfile.mkdtemp()) / "a.o")
        elf(path, [(".rodata", 1, code(0, 0x3F800000))], [("", 0, 0, 0, 3, 1)], {})
        linkonce_data.add_symbols(path, [("lbl_805A3AD8", 1, 4)])
        obj = Elf(Path(path).read_bytes())
        names = obj.contents[obj.index(".strtab")]
        last = obj.contents[obj.index(".symtab")][-16:]
        at = int.from_bytes(last[:4], "big")
        self.assertEqual(bytes(names[at:names.index(b"\0", at)]), b"lbl_805A3AD8")
        self.assertEqual((int.from_bytes(last[4:8], "big"), last[12], int.from_bytes(last[14:], "big")), (4, 0x10, 1))


if __name__ == "__main__":
    unittest.main()
