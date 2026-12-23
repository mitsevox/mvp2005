"""Copying the data of dropped functions into a unit's object (tools/leftover_data.py)."""
import contextlib
import io
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import leftover_data
from strip_unused import Elf
from test_literal_check import code, elf

BASE = 0x80300000
LEFTOVER = b"dead"
EXTENT = (BASE, BASE + 16)
# The original: a float, the leftover, then a double, which needs no padding at BASE + 8.
ORIGINAL = b"\x3f\x80\0\0" + LEFTOVER + b"\x3f\xf0" + b"\0" * 6
# Ours: the same without the leftover, so 4 bytes of padding take its place.
OURS = b"\x3f\x80\0\0" + b"\0" * 4 + b"\x3f\xf0" + b"\0" * 6
ROWS = [("leftover", BASE + 4, BASE + 8), ("filler", BASE + 8, BASE + 8)]

LIS_R9 = 0x3D208030  # lis r9,0x8030
ADDI_R4 = 0x38890000  # addi r4,r9,...
LWZ_R4 = 0x80890000  # lwz r4,...(r9)
BLR = 0x4E800020
BLRL = 0x4E800021
BCTRL = 0x4E800421


def dol(path, text, data):
    """A DOL with one code section at 0x80010000 and one data section at BASE."""
    offsets, addresses, sizes = [0] * 18, [0] * 18, [0] * 18
    offsets[0], addresses[0], sizes[0] = 0x100, 0x80010000, len(text)
    offsets[7], addresses[7], sizes[7] = 0x100 + len(text), BASE, len(data)
    head = struct.pack(">18I18I18I", *offsets, *addresses, *sizes)
    Path(path).write_bytes(head.ljust(0x100, b"\0") + text + data)
    return leftover_data.Dol(path)


class Leftover(unittest.TestCase):
    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())

    def object(self, rodata=OURS, addends=(0, 8)):
        """An object whose code points at the given offsets of .rodata."""
        path = self.dir / "a.o"
        elf(path, [(".text", 1, code(*[ADDI_R4] * len(addends))), (".rodata", 1, rodata)],
            [("", 0, 0, 0, 3, 2), ("literal", 8, 8, 0, 1, 2)],
            {1: [(4 * i + 2, 4, 1, addend) for i, addend in enumerate(addends)]})
        return Elf(path.read_bytes())

    def fill(self, obj, rows=ROWS, extent=EXTENT, text=(BLR,), original=ORIGINAL):
        ranges = {".text": [(0x80010000, 0x80010000 + 4 * len(text))], ".rodata": [extent]}
        leftover_data.fill(obj, ".rodata", rows, ranges, dol(self.dir / "main.dol", code(*text), original))

    def fails(self, call, *args, **kwargs):
        with self.assertRaises(SystemExit) as raised:
            call(*args, **kwargs)
        return str(raised.exception)

    def reads(self, *words, data=ORIGINAL):
        return leftover_data.Dol.reads(dol(self.dir / "main.dol", code(*words), data), [(BASE + 4, BASE + 8)])

    def rows(self, *rows, symbols=((0, 4), (4, 4), (8, 8))):
        path = self.dir / "leftover_data.tsv"
        (self.dir / "symbols.txt").write_text("".join(
            f"lbl_{BASE + at:X} = .rodata:0x{BASE + at:X}; // type:object size:0x{size:X} data:float\n"
            for at, size in symbols))
        path.write_text("\n".join("\t".join(r) for r in (leftover_data.COLUMNS, *rows)) + "\n")
        with mock.patch.object(leftover_data, "LIST", path), mock.patch.object(
            leftover_data, "unit_ranges", lambda unit: {".rodata": [EXTENT]} if unit == "a.cpp" else None
        ), mock.patch.object(leftover_data, "CONFIG", str(self.dir)):
            return leftover_data.load()

    def test_the_bytes_go_in_and_references_follow(self):
        obj = self.object()
        self.fill(obj)
        self.assertEqual(bytes(obj.contents[obj.index(".rodata")]), ORIGINAL)
        relocations = obj.contents[obj.index(".rela.text")]
        self.assertEqual([struct.unpack_from(">i", relocations, at + 8)[0] for at in (0, 12)], [0, 8])

    def test_without_filler_what_follows_moves(self):
        obj = self.object(rodata=OURS[:4] + OURS[8:12], addends=(0, 4))
        self.fill(obj, rows=ROWS[:1], extent=(BASE, BASE + 12))
        relocations = obj.contents[obj.index(".rela.text")]
        self.assertEqual([struct.unpack_from(">i", relocations, at + 8)[0] for at in (0, 12)], [0, 8])

    def test_our_own_bytes_are_never_replaced(self):
        obj = self.object(rodata=b"\x40" + OURS[1:])
        self.fill(obj)
        self.assertEqual(bytes(obj.contents[obj.index(".rodata")]), b"\x40" + ORIGINAL[1:])

    def test_a_wrong_size_fails(self):
        self.assertIn("splits.txt has", self.fails(self.fill, self.object(rodata=OURS + b"\0" * 4)))

    def test_a_filler_that_holds_data_fails(self):
        self.assertIn("no filler", self.fails(self.fill, self.object(rodata=OURS[:4] + b"data" + OURS[8:])))

    def test_a_reference_to_the_filler_fails(self):
        self.assertIn("points at the filler", self.fails(self.fill, self.object(addends=(4,))))

    # A shared text: the original has "0" first, ours has it behind the float, where our code first uses it.
    SHARED = [("shared", BASE, BASE + 4)]
    TEXT_FIRST = b"0\0\0\0" + b"\x3f\x80\0\0" + b"end\0"
    TEXT_LATER = b"\x3f\x80\0\0" + b"0\0\0\0" + b"end\0"
    READS_BOTH = (LIS_R9, ADDI_R4 | 4, ADDI_R4, ADDI_R4 | 8)  # the float, "0" and "end"

    def fill_shared(self, rodata=TEXT_LATER, addends=(0, 0, 4, 8), text=READS_BOTH, original=TEXT_FIRST):
        obj = self.object(rodata=rodata, addends=addends)
        self.fill(obj, rows=self.SHARED, extent=(BASE, BASE + 12), text=text, original=original)
        relocations = obj.contents[obj.index(".rela.text")]
        return bytes(obj.contents[obj.index(".rodata")]), [
            struct.unpack_from(">i", relocations, 12 * i + 8)[0] for i in range(len(addends))]

    def test_a_shared_text_moves_to_the_first_place(self):
        self.assertEqual(self.fill_shared(), (self.TEXT_FIRST, [4, 4, 0, 8]))

    def test_a_shared_text_must_be_ours(self):
        self.assertIn("another text", self.fails(self.fill_shared, rodata=self.TEXT_LATER.replace(b"0", b"1")))

    def test_a_shared_text_must_be_read_by_the_same_code(self):
        # the original reads it at one more place, or our object does, or nothing of ours does
        self.assertIn("where main.dol does", self.fails(self.fill_shared, addends=(0, 0, 4, 0), text=(
            LIS_R9, ADDI_R4 | 4, ADDI_R4, ADDI_R4)))
        self.assertIn("where main.dol does", self.fails(self.fill_shared, addends=(0, 0, 4, 4)))
        self.assertIn("where main.dol does", self.fails(self.fill_shared, text=(BLR,) * 4))

    def test_only_a_text_can_be_shared(self):
        self.assertIn("not one text", self.fails(self.fill_shared, original=b"\x3f\x80\0\0" + self.TEXT_FIRST[4:]))
        self.assertTrue(leftover_data.is_text(b"\0\0\0\0"))  # the empty text
        self.assertFalse(leftover_data.is_text(b"a\0b\0"))

    def test_a_shared_text_may_be_read(self):
        read = dol(self.dir / "main.dol", code(LIS_R9, LWZ_R4), self.TEXT_FIRST)
        self.assertEqual(leftover_data.check_unread(read, {".rodata": self.SHARED}), (0, 0))

    def test_reads_are_found(self):
        self.assertEqual(self.reads(LIS_R9, ADDI_R4 | 4), [(0x80010004, BASE + 4)])
        self.assertEqual(self.reads(LIS_R9, LWZ_R4 | 4), [(0x80010004, BASE + 4)])
        # through a register that holds the start of the section
        self.assertEqual(self.reads(LIS_R9, 0x39290000, LWZ_R4 | 4), [(0x80010008, BASE + 4)])

    def test_a_call_through_a_register_ends_an_address(self):
        # The callee may change r9, so the load behind the call does not read the leftover.
        for call in (BLRL, BCTRL):
            self.assertEqual(self.reads(LIS_R9, call, LWZ_R4 | 4), [])

    def test_a_pointer_in_data_is_found(self):
        self.assertEqual(self.reads(BLR, data=ORIGINAL + struct.pack(">I", BASE + 4)), [(BASE + 16, BASE + 4)])

    def test_reads_beside_the_leftover_are_not(self):
        self.assertEqual(self.reads(LIS_R9, LWZ_R4, LWZ_R4 | 8), [])

    def test_the_list_is_checked(self):
        good = ["a.cpp", ".rodata", "leftover", "0x80300004", "0x80300008", "why"]
        self.assertEqual(self.rows(good), {"a.cpp": {".rodata": [ROWS[0]]}})
        for bad, message in [
            (["a.cpp", ".rodata", "leftover", "0x80300004", "0x80300004", "why"], "start < end"),
            (["a.cpp", ".rodata", "filler", "0x80300004", "0x80300008", "why"], "start < end"),
            (["a.cpp", ".rodata", "shared", "0x80300004", "0x80300004", "why"], "start < end"),
            (["a.cpp", ".rodata", "leftover", "0x80300004", "0x80300014", "why"], "splits.txt"),
            (["b.cpp", ".rodata", "leftover", "0x80300004", "0x80300008", "why"], "splits.txt"),
            (["a.cpp", ".rodata", "leftover", "0x80300004", "0x80300008", ""], "six filled columns"),
        ]:
            self.assertIn(message, self.fails(self.rows, bad))
        self.assertIn("out of address order", self.fails(self.rows, good, good))

    def test_a_row_covers_whole_objects(self):
        row = ["a.cpp", ".rodata", "leftover", "0x80300004", "0x80300008", "why"]
        # the tail of a table: code that indexes it only makes the address of its start
        self.assertIn("0x80300004 is inside lbl_80300000", self.fails(self.rows, row, symbols=((0, 8), (8, 8))))
        # the head of a table
        self.assertIn("0x80300008 is inside lbl_80300004", self.fails(self.rows, row, symbols=((0, 4), (4, 12))))
        # bytes symbols.txt has no object for
        self.assertIn("no object", self.fails(self.rows, row, symbols=((0, 4), (8, 8))))
        # a string and the alignment after it are one piece, and a row may end with the unit
        self.rows(row, symbols=((0, 4), (4, 2), (8, 8)))
        self.rows(row[:4] + ["0x80300010", "why"])

    def test_a_table_that_is_indexed_is_read(self):
        # lis r9; addi r4,r9,4; lfsx f1,r4,r5: a row that covers the table holds the address of its start
        self.assertEqual(self.reads(LIS_R9, ADDI_R4 | 4, 0x7C242C2E), [(0x80010004, BASE + 4)])

    def test_a_listed_byte_that_is_read_fails(self):
        read = dol(self.dir / "main.dol", code(LIS_R9, LWZ_R4 | 4), ORIGINAL)
        self.assertIn("is read at", self.fails(leftover_data.check_unread, read, {".rodata": ROWS}))
        with contextlib.redirect_stdout(io.StringIO()):
            unread = dol(self.dir / "main.dol", code(BLR), ORIGINAL)
            self.assertEqual(leftover_data.check_unread(unread, {".rodata": ROWS}), (1, 4))


if __name__ == "__main__":
    unittest.main()
