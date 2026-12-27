"""What objdiff gets to see of an object's data (tools/comparable_data.py)."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import comparable_data
import leftover_data
import strip_unused
from comparable_data import make_comparable, originals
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
        obj = self.object(b"\x01" * 13 + bytes(3), code(0, 4))
        make_comparable(obj, {".rodata": (16, 13, {}, {13: 0, 14: 0, 15: 0})})
        self.assertEqual(self.ends(obj)[".rodata"], (12, 1, 1))

    def test_a_missing_constant_is_compared(self):
        obj = self.object(b"\x01" * 12, code(0, 4))
        make_comparable(obj, {".rodata": (20, 16, {}, {16: 0, 17: 0, 18: 0, 19: 0})})
        self.assertEqual(self.ends(obj)[".rodata"], (11, 1, 1))

    def tables(self, data, first, second):
        """An object whose .data has two named tables of 4 bytes, the first a pointer."""
        path = self.root / "a.o"
        elf(path, [(".rodata", 1, bytes(4)), (".data", 1, data)],
            [("", 0, 0, 0, 3, 1), ("sFirst", first, 4, 1, 1, 2), ("sSecond", second, 4, 1, 1, 2)],
            {2: [(first, ADDR32, 1, 4)]})
        obj = Elf(path.read_bytes())
        for name in (".rodata", ".data"):
            obj.sections[obj.index(name)][2] = ALLOC
        obj.sections[obj.index(".symtab")][7] = 2
        return obj

    def test_a_section_that_can_not_be_the_originals_is_left_alone(self):
        original = {".data": (16, 8, {"sFirst": 0, "sSecond": 4}, dict.fromkeys(range(8, 16), 0))}
        obj = self.tables(code(4, 7), 0, 4)
        make_comparable(obj, original)
        self.assertEqual((bytes(obj.contents[2]), self.ends(obj)[".data"]), (code(0, 7), (7, 1, 1)))
        for data, first, second in (
            (code(4, 7, 0, 0, 0), 0, 4),  # longer than the original's
            (code(4, 7, 1), 0, 4),        # a byte behind the original's last symbol
            (code(7, 4), 4, 0),           # the two tables in the other order
            (code(4, 9, 7), 0, 8),        # something between them
        ):
            obj = self.tables(data, first, second)
            make_comparable(obj, original)
            self.assertEqual(bytes(obj.contents[2]), data)
            self.assertNotIn(".data", self.ends(obj))

    def test_bytes_that_no_symbol_covers_are_the_originals(self):
        gap = {".data": (16, 12, {"sFirst": 0, "sSecond": 8}, {4: 0, 5: 0, 6: 0, 7: 9, 12: 0, 13: 0, 14: 0, 15: 0})}
        last = {".data": (12, 8, {"sFirst": 0, "sSecond": 4}, {8: 0, 9: 0, 10: 0, 11: 9})}
        for data, second, original, changed in (
            (code(4, 9, 7), 8, gap, True),
            (code(4, 0, 7), 8, gap, False),   # another byte between two symbols
            (code(4, 7, 9), 4, last, True),
            (code(4, 7, 0), 4, last, False),  # another last constant
            (code(4, 7), 4, last, False),     # no last constant
        ):
            obj = self.tables(data, 0, second)
            make_comparable(obj, original)
            self.assertEqual(".data" in self.ends(obj), changed)

    def test_a_label_gets_the_size_of_symbols_txt(self):
        path = self.root / "a.o"
        elf(path, [(".rodata", 1, bytes(12))],
            [("", 0, 0, 0, 3, 1), ("lbl_80300004", 4, 0, 1, 0, 1), ("kOther", 8, 0, 1, 0, 1), ("sTable", 0, 4, 1, 1, 1)],
            {})
        obj = Elf(path.read_bytes())
        obj.sections[obj.index(".rodata")][2] = ALLOC
        comparable_data.size_labels(obj, {"lbl_80300004": 3, "sTable": 8})
        self.assertEqual({name: s[2] for s, name in zip(*obj.symbols()) if name},
                         {"lbl_80300004": 3, "kOther": 0, "sTable": 4})

    def test_sizes_are_those_of_the_data(self):
        config = self.root / "config" / strip_unused.VER
        config.mkdir(parents=True)
        (config / "symbols.txt").write_text(SYMBOLS)
        with mock.patch.object(comparable_data, "ROOT", str(self.root)):
            self.assertEqual(comparable_data.symbol_sizes(),
                             {"lbl_80300000": 4, "lbl_80300004": 9, "kNext": 0x20, "sTable": 8})

    def test_originals_come_from_the_unit_alone(self):
        config = self.root / "config" / strip_unused.VER
        config.mkdir(parents=True)
        (config / "splits.txt").write_text(SPLITS)
        (config / "symbols.txt").write_text(SYMBOLS)
        rodata, data = b"\x3f\x80\0\0text\0\0\0\0\0\0\0\x07", code(1, 2)
        read = lambda start, end: {0x80300000: rodata, 0x80400000: data}[start]
        with mock.patch.object(strip_unused, "ROOT", str(self.root)), \
                mock.patch.object(leftover_data, "Dol", return_value=mock.Mock(read=read)), \
                mock.patch.object(comparable_data, "ROOT", str(self.root)):
            self.assertEqual(originals("a.cpp"), {
                ".rodata": (16, 13, {"lbl_80300000": 0, "lbl_80300004": 4}, {13: 0, 14: 0, 15: 7}),
                ".data": (8, 8, {"sTable": 0}, {})})
            self.assertEqual(originals("b.cpp"), {})


if __name__ == "__main__":
    unittest.main()
