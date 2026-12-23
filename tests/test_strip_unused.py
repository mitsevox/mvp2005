"""The copies of inline functions and tables in -fno-weak objects (tools/strip_unused.py)."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import strip_unused
from strip_unused import STB_GLOBAL, STB_LOCAL, Elf
from test_literal_check import code, elf

BLR = 0x4E800020
ADDR16_LO = 4
SPLITS = """first.cpp:
	.text       start:0x80010000 end:0x80010008
	.rodata     start:0x80300000 end:0x80300008

later.cpp:
	.text       start:0x80010008 end:0x80010010
	.rodata     start:0x80300008 end:0x80300010

"""
SYMBOLS = """Get__3Box = .text:0x80010000; // type:function size:0x4
Use__Fv = .text:0x80010004; // type:function size:0x4
UseToo__Fv = .text:0x80010008; // type:function size:0x4
Twice__Fv = .text:0x8001000C; // type:function size:0x4
Twice__Fv = .text:0x80020000; // type:function size:0x4
_vt.3Box = .rodata:0x80300000; // type:object size:0x8
_vt.4Lens = .data:0x80400000; // type:object size:0x8
"""


class Copies(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp())
        config = self.root / "config" / strip_unused.VER
        config.mkdir(parents=True)
        (config / "splits.txt").write_text(SPLITS)
        (config / "symbols.txt").write_text(SYMBOLS)

    def strip(self, unit, functions, table):
        """Run the tool on an object with these functions (name, binding), the last of which reads the
        file's own copy of the table. Returns {name: (binding, section)} and what is read."""
        path = self.root / "a.o"
        symbols = sorted(
            [(name, 4 * i, 4, bind, 2, 1) for i, (name, bind) in enumerate(functions)] + [(table, 0, 8, 0, 1, 2)],
            key=lambda s: s[3])
        index = 1 + [s[0] for s in symbols].index(table)
        elf(path, [(".text", 1, code(*[BLR] * len(functions))), (".rodata", 1, b"\0" * 8)], symbols,
            {1: [(4 * len(functions) - 2, ADDR16_LO, index, 0)]})
        with mock.patch.object(strip_unused, "ROOT", str(self.root)), \
                mock.patch.object(sys, "argv", ["strip_unused.py", "--gcc", "--unit", unit, str(path)]):
            strip_unused.main()
        obj = Elf(path.read_bytes())
        syms, names = obj.symbols()
        (_, info, _), = struct.iter_unpack(">IIi", bytes(obj.contents[obj.index(".rela.text")]))
        return {n: (s[3] >> 4, s[5]) for n, s in zip(names, syms) if n}, names[info >> 8]

    def test_first_copies_are_seen_by_the_other_objects(self):
        found, read = self.strip("first.cpp", [("Get__3Box", 0), ("Use__Fv", 1)], "_vt.3Box")
        self.assertEqual(found["Get__3Box"], (STB_GLOBAL, 1))
        self.assertEqual(found["_vt.3Box"], (STB_GLOBAL, 2))
        self.assertEqual(read, "_vt.3Box")

    def test_later_copies_give_way(self):
        found, read = self.strip("later.cpp", [("Get__3Box", 0), ("UseToo__Fv", 1)], "_vt.3Box")
        self.assertNotIn(1, [section for name, (_, section) in found.items() if name == "Get__3Box"])
        self.assertEqual((found["_vt.3Box"], read), ((STB_GLOBAL, 0), "_vt.3Box"))

    def test_first_copy_of_a_table_in_a_section_the_unit_has_no_range_for(self):
        # Nothing is removed here, so only the read changes.
        found, read = self.strip("later.cpp", [("UseToo__Fv", 1)], "_vt.4Lens")
        self.assertEqual((found["_vt.4Lens"], read), ((STB_GLOBAL, 0), "_vt.4Lens"))

    def test_a_name_two_files_have_stays_static(self):
        found, _ = self.strip("later.cpp", [("Twice__Fv", 0), ("UseToo__Fv", 1)], "_vt.3Box")
        self.assertEqual(found["Twice__Fv"][0], STB_LOCAL)


if __name__ == "__main__":
    unittest.main()
