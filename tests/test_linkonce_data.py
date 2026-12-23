"""Naming the constants that a dropped pooled function reads (tools/linkonce_data.py)."""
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


class ConstantsRead(unittest.TestCase):
    def test_address_of_the_original(self):
        # lis r9,0x805A; lfs f1,0x3AD8(r9): our constant is 4 bytes into the symbol.
        theirs = code(0x3D20805A, 0xC0293AD8)
        found = linkonce_data.constants_read([(2, HA, 0, 4), (6, LO, 0, 4)], theirs, SYMBOLS, {RODATA})
        self.assertEqual(found, {(RODATA, 0x14): 0x805A3AD8})

    def test_low_half_is_signed(self):
        theirs = code(0x3D20805B, 0xC029FFF8)
        found = linkonce_data.constants_read([(2, HA, 0, 0), (6, LO, 0, 0)], theirs, SYMBOLS, {RODATA})
        self.assertEqual(found, {(RODATA, 0x10): 0x805AFFF8})

    def test_other_objects_are_left_out(self):
        theirs = code(0x3D20805A, 0xC0293AD8)
        self.assertEqual(linkonce_data.constants_read([(2, HA, 1, 0), (6, LO, 1, 0)], theirs, SYMBOLS, {RODATA}), {})


class AddSymbols(unittest.TestCase):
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
