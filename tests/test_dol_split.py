"""Splitting an original whose .text holds code that was linked out of order (tools/dol_split.py)."""
import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import dol_split

CUT, NAME = 0x80010020, ".modetext"
SYMBOLS = """\
Early = .text:0x80010000; // type:function size:0x20
Late = .text:0x80010020; // type:function size:0x20
sLate = .rodata:0x80300000; // type:object size:0x4
"""
SPLITS = """\
Sections:
\t.init       type:code align:4
\t.text       type:code align:4
\t.rodata     type:rodata align:4

early.cpp:
\t.text       start:0x80010000 end:0x80010020

late.cpp:
\t.text       start:0x80010020 end:0x80010040 align:32
\t.rodata     start:0x80300000 end:0x80300004
"""


def header(*sections):
    """A DOL header with the given (slot, offset, address, size) entries, and room for the data."""
    out = bytearray(0x200)
    for slot, *entry in sections:
        for table, value in zip((dol_split.OFFSETS, dol_split.ADDRESSES, dol_split.SIZES), entry):
            struct.pack_into(">I", out, table + 4 * slot, value)
    return bytes(out)


class CutHeader(unittest.TestCase):
    def test_lists_the_code_as_two_sections_and_changes_nothing_else(self):
        init, rodata = (0, 0x100, 0x80003100, 0x20), (7, 0x160, 0x80300000, 4)
        whole = header(init, (1, 0x120, 0x80010000, 0x40), rodata)
        parts = header(init, (1, 0x120, 0x80010000, 0x20), (2, 0x140, CUT, 0x20), rodata)
        self.assertEqual(dol_split.cut_header(whole, CUT), parts)

    def test_refuses_an_address_outside_the_code(self):
        with self.assertRaises(SystemExit):
            dol_split.cut_header(header((0, 0x100, 0x80010000, 0x20)), CUT)

    def test_refuses_a_section_with_code_after_it(self):
        with self.assertRaises(SystemExit):
            dol_split.cut_header(header((0, 0x100, 0x80010000, 0x40), (1, 0x140, 0x80020000, 0x20)), CUT)


class Names(unittest.TestCase):
    def test_only_code_from_the_cut_on_gets_the_second_name(self):
        text = dol_split.split_symbols(SYMBOLS, CUT, NAME)
        self.assertEqual(text, SYMBOLS.replace("Late = .text", "Late = .modetext", 1))

    def test_symbols_come_back_unchanged(self):
        self.assertEqual(dol_split.join_symbols(dol_split.split_symbols(SYMBOLS, CUT, NAME), NAME), SYMBOLS)

    def test_ranges_from_the_cut_on_keep_the_name_text_in_their_objects(self):
        text = dol_split.split_ranges(SPLITS, CUT, NAME)
        self.assertIn("\t.text       start:0x80010000 end:0x80010020\n", text)
        self.assertIn("\t.modetext       start:0x80010020 end:0x80010040 align:32 rename:.text\n", text)
        self.assertLess(text.index("\t.text       type:code"), text.index("\t.modetext type:code"))

    def test_ranges_come_back_unchanged(self):
        # dtk pads the section names to its own column when it writes the file
        text = dol_split.split_ranges(SPLITS, CUT, NAME).replace("\t.modetext       start", "\t.modetext   start")
        self.assertEqual(dol_split.join_ranges(text, NAME), SPLITS)

    def test_refuses_a_range_that_runs_over_the_cut(self):
        with self.assertRaises(SystemExit):
            dol_split.split_ranges(SPLITS, CUT + 0x10, NAME)


if __name__ == "__main__":
    unittest.main()
