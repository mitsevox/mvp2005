"""What objdiff gets to see of an object's data (tools/comparable_data.py)."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import comparable_data
import strip_unused
from comparable_data import compared_size, make_comparable, named_ends
from strip_unused import Elf
from test_literal_check import code, elf

BLR = 0x4E800020
ADDR16_LO, ADDR32 = 4, 1
ALLOC, EXECINSTR = 0x2, 0x4
SPLITS = """a.cpp:
	.text       start:0x80010000 end:0x80010004
	.rodata     start:0x80300000 end:0x80300010
	.data       start:0x80400000 end:0x80400008

"""
SYMBOLS = """Get__Fv = .text:0x80010000; // type:function size:0x4
lbl_80300000 = .rodata:0x80300000; // type:object size:0x4 data:float
lbl_80300004 = .rodata:0x80300004; // type:object size:0x9 data:string
kNext = .rodata:0x80300010; // type:object size:0x20
sTable = .data:0x80400000; // type:object size:0x8
"""


class ComparableData(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp())

    def object(self, rodata, data, addend=4):
        """An object with a function that reads .rodata, and a pointer in .data to rodata+addend."""
        path = self.root / "a.o"
        elf(path, [(".text", 1, code(BLR)), (".rodata", 1, rodata), (".data", 1, data)],
            [("", 0, 0, 0, 3, 2), ("Get__Fv", 0, 4, 1, 2, 1)],
            {1: [(2, ADDR16_LO, 1, 0)], 3: [(4, ADDR32, 1, addend), (0, ADDR32, 2, 0)]})
        obj = Elf(path.read_bytes())
        for name, flags in ((".text", ALLOC | EXECINSTR), (".rodata", ALLOC), (".data", ALLOC)):
            obj.sections[obj.index(name)][2] = flags
        obj.sections[obj.index(".symtab")][7] = 2  # the null symbol and the section's
        return obj

    def ends(self, obj):
        syms, names = obj.symbols()
        return {obj.names[s[5]]: (s[1], s[2], s[3]) for s, n in zip(syms, names) if n == comparable_data.END}

    def test_last_byte_of_each_data_section_is_named(self):
        obj = self.object(b"\x3f\x80\0\0text\0\0\0\0", code(0, 4))
        self.assertTrue(make_comparable(obj, {}))
        self.assertEqual(self.ends(obj), {".rodata": (11, 1, 1), ".data": (7, 1, 1)})

    def test_relocations_keep_their_symbols_and_addends(self):
        obj = self.object(b"\x3f\x80\0\0text\0\0\0\0", code(0, 4))
        make_comparable(obj, {})
        syms, names = obj.symbols()
        self.assertEqual(obj.sections[obj.index(".symtab")][7], 4)
        self.assertTrue(all(s[3] >> 4 == 0 for s in syms[:4]) and syms[4][3] >> 4 == 1)
        got = [(place, names[info >> 8], syms[info >> 8][5], info & 0xFF, addend)
               for place, info, addend in struct.iter_unpack(">IIi", bytes(obj.contents[obj.index(".rela.data")]))]
        self.assertEqual(got, [(4, "", 2, ADDR32, 4), (0, "Get__Fv", 1, ADDR32, 0)])

    def test_only_the_word_under_a_relocation_is_cleared(self):
        obj = self.object(b"\x3f\x80\0\0text\0\0\0\0", code(0, 4, 0x12345678))
        make_comparable(obj, {})
        self.assertEqual(bytes(obj.contents[obj.index(".data")]), code(0, 0, 0x12345678))
        self.assertEqual(bytes(obj.contents[obj.index(".rodata")]), b"\x3f\x80\0\0text\0\0\0\0")
        self.assertEqual(bytes(obj.contents[obj.index(".text")]), code(BLR))

    def test_zeros_between_files_are_left_out(self):
        self.assertEqual(compared_size(b"\x01" * 13 + bytes(3), 13, 16), 13)

    def test_other_ends_are_compared_whole(self):
        for content, named, size in (
            (b"\x01" * 16, 13, 16),  # a byte that is not zero
            (b"\x01" * 12 + bytes(4), 12, 12),  # a zero too many
            (b"\x01" * 9, 13, 16),  # a constant too few
            (b"\x01" * 8 + bytes(8), 8, 16),  # more zeros than a gap has
            (bytes(16), 0, 0),  # no name or range in the original
        ):
            self.assertEqual(compared_size(content, named, size), len(content))

    def test_named_ends_come_from_the_unit_alone(self):
        config = self.root / "config" / strip_unused.VER
        config.mkdir(parents=True)
        (config / "splits.txt").write_text(SPLITS)
        (config / "symbols.txt").write_text(SYMBOLS)
        with mock.patch.object(strip_unused, "ROOT", str(self.root)), \
                mock.patch.object(comparable_data, "ROOT", str(self.root)):
            self.assertEqual(named_ends("a.cpp"), {".rodata": (13, 16), ".data": (8, 8)})
            self.assertEqual(named_ends("b.cpp"), {})


if __name__ == "__main__":
    unittest.main()
