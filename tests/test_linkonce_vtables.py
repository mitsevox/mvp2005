"""Taking one game object's vtables into an object of their own (tools/linkonce_vtables.py)."""
import contextlib
import io
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import linkonce_vtables
from literal_check import Elf
from test_literal_check import elf

BASE = 0x80649000
DRAW, UPDATE = 0x80010000, 0x80010040
ADDR32, REL24 = 1, 10


class Vtables(unittest.TestCase):
    """Two tables in the original: First points at Draw, Second at Update with a receiver offset of 8."""

    TABLES = {BASE: ("_vt.5First", 8), BASE + 8: ("_vt.6Second", 8), BASE + 16: ("_vt.5Third", 8)}
    NAMES = {"Draw": [DRAW], "Update": [UPDATE]}
    ORIGINAL = struct.pack(">6I", 0, DRAW, 0xFFF80000, UPDATE, 0, DRAW)

    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())

    def object(self, tables, file, kind=ADDR32):
        """Write an object with these tables, {name: (words, {offset: function})}, and return its path."""
        functions = sorted({f for _, pointers in tables.values() for f in pointers.values()})
        sections = [(".gnu.linkonce.d." + name, 1, struct.pack(f">{len(words)}I", *words))
                    for name, (words, _) in tables.items()]
        symbols = [("", 0, 0, 0, 0, 0)] + [(f, 0, 0, 1, 0, 0) for f in functions]
        relocs = {i + 1: [(off, kind, functions.index(f) + 1, 0) for off, f in pointers.items()]
                  for i, (_, pointers) in enumerate(tables.values()) if pointers}
        elf(self.dir / file, sections, symbols[1:], relocs)
        return self.dir / file

    def gather(self, tables, *flags, kind=ADDR32, also=None):
        """Run the tool on an object with these tables, and on a second one with those of also:
        (the object it wrote, what it printed, its exit status)."""
        listing, out = self.dir / "game.rsp", self.dir / "out" / "tables.o"
        paths = [self.object(tables, "game.o", kind), *([self.object(also, "also.o")] if also else [])]
        listing.write_text("".join(f"{path}\n" for path in paths))
        printed, status = io.StringIO(), 0
        read = lambda address, size: self.ORIGINAL[address - BASE:address - BASE + size]
        known = mock.Mock(by_name=self.NAMES, by_address=self.TABLES)
        with mock.patch.object(linkonce_vtables, "unit_ranges", lambda unit: {".data": [(BASE, BASE + 16)]}), \
                mock.patch.object(linkonce_vtables, "Symbols", lambda path: known), \
                mock.patch.object(linkonce_vtables, "dol_reader", lambda: read), \
                mock.patch.object(sys, "argv", ["linkonce_vtables.py", "--unit", "linkonce/vtables/game.s", *flags,
                                                "--out", str(out), f"@{listing}"]), \
                contextlib.redirect_stderr(printed):
            try:
                linkonce_vtables.main()
            except SystemExit as stop:
                status = stop.code
        return (Elf(str(out)) if out.exists() else None), printed.getvalue(), status

    def tables(self, obj):
        return {s["name"]: s["value"] for s in obj.symbols if s["name"].startswith("_vt.")}

    FIRST = ([0, 0], {4: "Draw"})
    SECOND = ([0xFFF80000, 0], {4: "Update"})

    def test_tables_in_address_order_with_their_pointers(self):
        obj, printed, status = self.gather({"_vt.6Second": self.SECOND, "_vt.5First": self.FIRST}, "--strict")
        self.assertEqual((printed, status), ("", 0))
        self.assertEqual(self.tables(obj), {"_vt.5First": 0, "_vt.6Second": 8})
        (index, relocs), = obj.relocs.items()
        self.assertEqual(obj.section_bytes(index), struct.pack(">4I", 0, 0, 0xFFF80000, 0))
        self.assertEqual([(off, typ, obj.symbols[sym]["name"]) for off, typ, sym, _ in relocs],
                         [(4, ADDR32, "Draw"), (12, ADDR32, "Update")])

    def test_the_number_under_a_pointer_goes(self):
        obj, _, _ = self.gather({"_vt.5First": ([0, 0x1234], {4: "Draw"})})
        self.assertEqual(obj.section_bytes(next(iter(obj.relocs))), bytes(8))

    def test_a_wrong_number_leaves_the_table_out(self):
        obj, printed, _ = self.gather({"_vt.5First": self.FIRST, "_vt.6Second": ([4, 0], {4: "Update"})}, "--verbose")
        self.assertEqual(list(self.tables(obj)), ["_vt.5First"])
        self.assertIn("_vt.6Second: left out, it has the number 0x4 at +0x0 and the original has 0xfff80000", printed)

    def test_a_missing_pointer_leaves_the_table_out(self):
        obj, printed, status = self.gather({"_vt.5First": ([0, 0], {}), "_vt.6Second": self.SECOND}, "--strict")
        self.assertEqual(list(self.tables(obj)), ["_vt.6Second"])
        self.assertIn("_vt.5First: left out, it has the number 0x0 at +0x4 and the original has 0x80010000", printed)
        self.assertEqual(status, 1)

    def test_a_short_table_is_left_out(self):
        obj, printed, status = self.gather({"_vt.5First": ([0], {}), "_vt.6Second": self.SECOND}, "--strict")
        self.assertEqual(list(self.tables(obj)), ["_vt.6Second"])
        self.assertIn("_vt.5First: left out, it is 4 bytes and the original is 8", printed)
        self.assertEqual(status, 1)

    def test_a_table_outside_the_range_is_not_taken(self):
        obj, _, _ = self.gather({"_vt.5First": self.FIRST, "_vt.5Third": self.FIRST})
        self.assertEqual(list(self.tables(obj)), ["_vt.5First"])

    def test_a_pointer_to_another_function_leaves_the_table_out(self):
        obj, printed, status = self.gather({"_vt.5First": ([0, 0], {4: "Update"}), "_vt.6Second": self.SECOND}, "--strict")
        self.assertEqual(list(self.tables(obj)), ["_vt.6Second"])
        self.assertIn("1 of 2 tables are absent or not right", printed)
        self.assertIn("_vt.5First: left out, it has Update at +0x4 and the original has 0x80010000", printed)
        self.assertEqual(status, 1)

    def test_a_pointer_to_a_function_without_a_name_leaves_the_table_out(self):
        _, printed, _ = self.gather({"_vt.5First": ([0, 0], {4: "Unknown"})}, "--verbose")
        self.assertIn("_vt.5First: left out, it has Unknown at +0x4, which symbols.txt does not name", printed)

    def test_an_absent_table_fails_only_a_matching_unit(self):
        _, printed, status = self.gather({"_vt.5First": self.FIRST})
        self.assertEqual((printed, status), ("linkonce_vtables: linkonce/vtables/game.s: 1 of 2 tables are absent or not right\n", 0))
        _, printed, status = self.gather({"_vt.5First": self.FIRST}, "--strict")
        self.assertIn("_vt.6Second: absent, our object does not make it", printed)
        self.assertEqual(status, 1)

    def test_the_second_object_has_what_the_first_lacks(self):
        obj, printed, status = self.gather({"_vt.5First": self.FIRST}, "--strict",
                                           also={"_vt.5First": ([0, 0], {4: "Update"}), "_vt.6Second": self.SECOND})
        self.assertEqual((printed, status), ("", 0))
        self.assertEqual(self.tables(obj), {"_vt.5First": 0, "_vt.6Second": 8})

    def test_any_other_relocation_stops_the_tool(self):
        _, _, status = self.gather({"_vt.5First": self.FIRST}, kind=REL24)
        self.assertIn("is not a pointer to a function", status)


if __name__ == "__main__":
    unittest.main()
