"""Gathering the pooled compiler-made functions into one object (tools/linkonce_pool.py)."""
import contextlib
import io
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import linkonce_pool
from literal_check import Elf
from test_literal_check import code, elf

BASE = 0x80341000
HELPER = 0x80342000
LI_R3 = 0x38600000  # li r3,...
LFS_F1 = 0xC0290000  # lfs f1,...(r9)
BLR = 0x4E800020
BL = 0x48000001
REL24, ADDR16_LO = 10, 4


def bl(at, to):
    return BL | (to - at) & 0x01FFFFFC


class Pool(unittest.TestCase):
    """Two functions in the original's pool: First calls Helper, Second returns 7."""

    ADDRESSES = {"First": (BASE, 8), "Second": (BASE + 8, 8), "Helper": (HELPER, 4), "Other": (HELPER + 4, 4)}
    NAMES = [*ADDRESSES, "_vt.Named"]
    ORIGINAL = code(bl(BASE, HELPER), BLR, LI_R3 | 7, BLR)

    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        self.objects = []

    def object(self, functions, rodata=b"", symbols=()):
        """Add an object. functions: {name: (instructions, [(offset, type, symbol name, addend)])};
        a relocation's symbol is one of symbols, or .rodata's start for ""."""
        sections = [(".gnu.linkonce.t." + name, 1, code(*words)) for name, (words, _) in functions.items()]
        sections.append((".rodata", 1, rodata))
        table = [("", 0, 0, 0, 3, len(sections))] + [(s, 0, 0, 1, 0, 0) for s in symbols]
        table += [(name, 0, 0, 2, 2, i + 1) for i, name in enumerate(functions)]
        number = {row[0]: i + 1 for i, row in enumerate(table)}
        relocs = {i + 1: [(off, typ, number[sym], addend) for off, typ, sym, addend in rows]
                  for i, (_, rows) in enumerate(functions.values()) if rows}
        path = self.dir / f"{len(self.objects)}.o"
        elf(path, sections, table, relocs)
        self.objects.append(str(path))

    def gather(self):
        """Run the tool: (the object it wrote, what it printed)."""
        listing, out = self.dir / "objects.rsp", self.dir / "out" / "pool.o"
        listing.write_text("\n".join(self.objects))
        printed = io.StringIO()
        read = lambda address, size: self.ORIGINAL[address - BASE:address - BASE + size]
        with mock.patch.object(linkonce_pool, "unit_ranges", lambda unit: {".text": [(BASE, BASE + 16)]}), \
                mock.patch.object(linkonce_pool, "symbol_addresses", lambda: self.ADDRESSES), \
                mock.patch.object(linkonce_pool, "dol_reader", lambda: read), \
                mock.patch.object(linkonce_pool, "Symbols", lambda path: mock.Mock(by_name=self.NAMES)), \
                mock.patch.object(sys, "argv", ["linkonce_pool.py", "--out", str(out), f"@{listing}"]), \
                contextlib.redirect_stderr(printed):
            linkonce_pool.main()
        return Elf(str(out)), printed.getvalue()

    def body(self, obj, name):
        section, offset, size = obj.functions[name]
        return obj.section_bytes(section)[offset:offset + size]

    def test_address_order_and_first_copy(self):
        self.object({"Second": ([LI_R3 | 7, BLR], [])})
        self.object({"First": ([BL, BLR], [(0, REL24, "Helper", 0)]), "Second": ([LI_R3 | 8, BLR], [])},
                    symbols=["Helper"])
        obj, printed = self.gather()
        self.assertEqual(printed, "")
        self.assertEqual({n: f[1] for n, f in obj.functions.items()}, {"First": 0, "Second": 8})
        self.assertEqual(self.body(obj, "Second"), code(LI_R3 | 7, BLR))

    def test_a_different_body_is_kept_for_objdiff_to_show(self):
        self.object({"Second": ([LI_R3 | 8, BLR], [])})
        obj, _ = self.gather()
        self.assertEqual(self.body(obj, "Second"), code(LI_R3 | 8, BLR))

    def test_only_functions_of_the_pool(self):
        self.object({"Second": ([LI_R3 | 7, BLR], []), "Helper": ([BLR], []), "Unnamed": ([BLR], [])})
        obj, _ = self.gather()
        self.assertEqual(list(obj.functions), ["Second"])

    def test_call_to_another_function_is_left_out(self):
        self.object({"First": ([BL, BLR], [(0, REL24, "Other", 0)])}, symbols=["Other"])
        obj, printed = self.gather()
        self.assertNotIn("First", obj.functions)
        self.assertIn("First: left out, it calls Other at +0x0 and the original calls 0x80342000", printed)

    def test_call_to_a_function_without_an_address_is_left_out(self):
        self.object({"First": ([BL, BLR], [(0, REL24, "Unknown", 0)])}, symbols=["Unknown"])
        obj, printed = self.gather()
        self.assertNotIn("First", obj.functions)
        self.assertIn("it calls Unknown", printed)

    def test_a_table_without_a_name_leaves_its_function_out(self):
        self.object({"First": ([LFS_F1, BLR], [(2, ADDR16_LO, "_vt.Named", 0)]),
                     "Second": ([LFS_F1, BLR], [(2, ADDR16_LO, "_vt.Unnamed", 0)])},
                    symbols=["_vt.Named", "_vt.Unnamed"])
        obj, printed = self.gather()
        self.assertEqual(list(obj.functions), ["First"])
        self.assertIn("Second: left out, it uses _vt.Unnamed at +0x0, which symbols.txt does not name", printed)

    def test_padding_goes_and_code_stays(self):
        self.object({"Second": ([LI_R3 | 7, BLR, 0], [])})
        self.assertEqual(len(self.body(self.gather()[0], "Second")), 8)
        self.objects.clear()
        self.object({"Second": ([LI_R3 | 7, BLR, BLR], [])})
        self.assertEqual(len(self.body(self.gather()[0], "Second")), 12)

    def test_constants_come_along(self):
        self.object({"First": ([LFS_F1, BLR], [(2, ADDR16_LO, "", 4)])}, rodata=struct.pack(">2f", 1, 2))
        self.object({"Second": ([LFS_F1, BLR], [(2, ADDR16_LO, "", 0)])}, rodata=struct.pack(">f", 3))
        obj, _ = self.gather()
        index = next(i for i, s in enumerate(obj.sections) if s["name"] == ".rodata")
        text = next(i for i, s in enumerate(obj.sections) if s["name"] == ".text")
        data = obj.section_bytes(index)
        read = [struct.unpack_from(">f", data, addend)[0] for _, _, _, addend in obj.relocs[text]]
        self.assertEqual(read, [2, 3])


if __name__ == "__main__":
    unittest.main()
