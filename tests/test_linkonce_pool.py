"""Taking one game object's pooled functions into an object of their own (tools/linkonce_pool.py)."""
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
RODATA, DATA, BSS = 0x805A0000, 0x80610000, 0x80690000
LIS_R9 = 0x3D200000  # lis r9,...
LI_R3 = 0x38600000  # li r3,...
LFS_F1 = 0xC0290000  # lfs f1,...(r9)
BLR = 0x4E800020
BL = 0x48000001
REL24, ADDR16_LO, ADDR16_HA = 10, 4, 6
UNIT = "linkonce/pool/game.s"


def bl(at, to):
    return BL | (to - at) & 0x01FFFFFC


def load(address):
    """What the original has for a load of the float at an address."""
    return LIS_R9 | (address + 0x8000) >> 16, LFS_F1 | address & 0xFFFF


class Pool(unittest.TestCase):
    """Two functions in the original's run: First calls Helper or reads something, Second returns 7."""

    ADDRESSES = {"First": (BASE, 12), "Second": (BASE + 12, 8), "Helper": (HELPER, 4), "Other": (HELPER + 4, 4)}
    PLACES = {RODATA: "lbl_805A0000", RODATA + 4: "lbl_805A0004", DATA: "gLimit", BSS: "gCount", BSS + 4: "lbl_80690004"}
    RANGES = {".text": [(HELPER, HELPER + 16)], ".rodata": [(RODATA, RODATA + 8)], ".bss": [(BSS, BSS + 8)]}
    CALL = (bl(BASE, HELPER), BLR, BLR)
    SECOND = ([LI_R3 | 7, BLR], [])

    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        self.objects = []

    def object(self, functions, rodata=b"", data=b"", symbols=(), local=()):
        """Add an object. functions: {name: (instructions, [(offset, type, symbol name, addend)])};
        a relocation's symbol is one of symbols, which other objects have, one of local, (name, section
        name, offset), or .rodata's start for ""."""
        sections = [(".gnu.linkonce.t." + name, 1, code(*words)) for name, (words, _) in functions.items()]
        sections += [(".rodata", 1, rodata), (".data", 1, data), (".bss", 8, 16), (".text", 1, bytes(16))]
        at = {name: i + 1 for i, (name, _, _) in enumerate(sections)}
        table = [("", 0, 0, 0, 3, at[".rodata"])] + [(name, offset, 4, 0, 1, at[section]) for name, section, offset in local]
        table += [(s, 0, 0, 1, 0, 0) for s in symbols]
        table += [(name, 0, 0, 2, 2, i + 1) for i, name in enumerate(functions)]
        number = {row[0]: i + 1 for i, row in enumerate(table)}
        relocs = {i + 1: [(off, typ, number[sym], addend) for off, typ, sym, addend in rows]
                  for i, (_, rows) in enumerate(functions.values()) if rows}
        path = self.dir / f"{len(self.objects)}.o"
        elf(path, sections, table, relocs)
        self.objects.append(str(path))

    def gather(self, *flags, first=CALL):
        """Run the tool on the objects, with these instructions for the original's First:
        (the object it wrote, what it printed, its exit status)."""
        original = code(*first, LI_R3 | 7, BLR)
        listing, out = self.dir / "objects.rsp", self.dir / "out" / "pool.o"
        listing.write_text("\n".join(self.objects))
        printed, status = io.StringIO(), 0
        ranges = lambda unit: {".text": [(BASE, BASE + 32)]} if unit == UNIT else self.RANGES
        names = {name: [address] for name, (address, _) in self.ADDRESSES.items()}
        names |= {"_vt.Named": [BASE + 0x100], "__tcf_0": [HELPER]}
        names |= {name: [address] for address, name in self.PLACES.items()}
        known = mock.Mock(by_name=names, size=lambda address: 4)
        values = {RODATA: struct.pack(">f", 1), RODATA + 4: struct.pack(">f", 2), DATA: struct.pack(">I", 5)}

        def read(address, size):
            return values.get(address) or original[address - BASE:address - BASE + size]

        with mock.patch.object(linkonce_pool, "unit_ranges", ranges), \
                mock.patch.object(linkonce_pool, "symbol_addresses", lambda: self.ADDRESSES), \
                mock.patch.object(linkonce_pool, "dol_reader", lambda: read), \
                mock.patch.object(linkonce_pool, "Symbols", lambda path: known), \
                mock.patch.object(linkonce_pool, "asm_names", lambda lines: self.PLACES | {HELPER: "__tcf_0_80342000"}), \
                mock.patch.object(sys, "argv", ["linkonce_pool.py", "--unit", UNIT, *flags, *["--from", "game.cpp"] * len(self.objects),
                                                "--out", str(out), f"@{listing}"]), \
                contextlib.redirect_stderr(printed):
            try:
                linkonce_pool.main()
            except SystemExit as stop:
                status = stop.code
        return Elf(str(out)), printed.getvalue(), status

    def body(self, obj, name):
        section, offset, size = obj.functions[name]
        return obj.section_bytes(section)[offset:offset + size]

    def reached(self, obj):
        """The names that the object's relocations reach."""
        return {obj.symbols[sym]["name"] for relocs in obj.relocs.values() for _, _, sym, _ in relocs}

    def test_address_order_and_the_zeros_at_the_end(self):
        self.object({"Second": self.SECOND, "First": ([BL, BLR, BLR], [(0, REL24, "Helper", 0)])}, symbols=["Helper"])
        obj, printed, status = self.gather("--strict")
        self.assertEqual((printed, status), ("", 0))
        self.assertEqual({n: f[1] for n, f in obj.functions.items()}, {"First": 0, "Second": 12})
        self.assertEqual(len(obj.section_bytes(obj.functions["First"][0])), 32)

    def test_the_second_object_has_what_the_first_lacks(self):
        self.object({"Second": self.SECOND})
        self.object({"First": ([BL, BLR, BLR], [(0, REL24, "Helper", 0)]), "Second": ([LI_R3 | 8, BLR], [])},
                    symbols=["Helper"])
        obj, printed, status = self.gather("--strict")
        self.assertEqual((printed, status), ("", 0))
        self.assertEqual(self.body(obj, "Second"), code(LI_R3 | 7, BLR))

    def test_an_absent_function_fails_only_a_matching_unit(self):
        self.object({"Second": self.SECOND})
        _, printed, status = self.gather()
        self.assertEqual((printed, status),
                         (f"linkonce_pool: {UNIT}: 1 of 2 functions are absent or not right\n", 0))
        _, printed, status = self.gather("--strict")
        self.assertIn("First: absent, our object does not make it", printed)
        self.assertEqual(status, 1)

    def test_a_different_body_is_kept_for_objdiff_to_show(self):
        self.object({"Second": ([LI_R3 | 8, BLR], [])})
        obj, _, _ = self.gather()
        self.assertEqual(self.body(obj, "Second"), code(LI_R3 | 8, BLR))

    def test_only_functions_of_the_unit(self):
        self.object({"Second": self.SECOND, "Helper": ([BLR], []), "Unnamed": ([BLR], [])})
        obj, _, _ = self.gather()
        self.assertEqual(list(obj.functions), ["Second"])

    def test_call_to_another_function_is_left_out(self):
        self.object({"First": ([BL, BLR, BLR], [(0, REL24, "Other", 0)])}, symbols=["Other"])
        obj, printed, _ = self.gather("--verbose")
        self.assertNotIn("First", obj.functions)
        self.assertIn("First: left out, it calls Other at +0x0 and the original calls 0x80342000", printed)

    def test_call_to_a_function_without_an_address_is_left_out(self):
        self.object({"First": ([BL, BLR, BLR], [(0, REL24, "Unknown", 0)])}, symbols=["Unknown"])
        obj, printed, _ = self.gather("--verbose")
        self.assertNotIn("First", obj.functions)
        self.assertIn("it calls Unknown", printed)

    def test_a_table_without_a_name_leaves_its_function_out(self):
        self.object({"First": ([LFS_F1, BLR, BLR], [(2, ADDR16_LO, "_vt.Named", 0)]),
                     "Second": ([LFS_F1, BLR], [(2, ADDR16_LO, "_vt.Unnamed", 0)])},
                    symbols=["_vt.Named", "_vt.Unnamed"])
        obj, printed, _ = self.gather("--verbose")
        self.assertEqual(list(obj.functions), ["First"])
        self.assertIn("Second: left out, it uses _vt.Unnamed at +0x0, which symbols.txt does not name", printed)

    def test_padding_goes_and_code_stays(self):
        self.object({"Second": ([LI_R3 | 7, BLR, 0], [])})
        self.assertEqual(len(self.body(self.gather()[0], "Second")), 8)
        self.objects.clear()
        self.object({"Second": ([LI_R3 | 7, BLR, BLR], [])})
        self.assertEqual(len(self.body(self.gather()[0], "Second")), 12)

    def reads(self, symbol, addend, address, rodata=b"", data=b"", local=()):
        """Run the tool on a First that reads symbol+addend, where the original's reads address:
        (whether it was taken, the names it reaches, what was printed)."""
        self.object({"First": ([LIS_R9, LFS_F1, BLR], [(2, ADDR16_HA, symbol, addend), (6, ADDR16_LO, symbol, addend)])},
                    rodata=rodata, data=data, local=local)
        obj, printed, _ = self.gather("--verbose", first=(*load(address), BLR))
        return "First" in obj.functions, self.reached(obj), printed

    def test_a_constant_in_its_place_gets_the_name_it_has_there(self):
        self.assertEqual(self.reads("", 4, RODATA + 4, struct.pack(">2f", 1, 2))[:2], (True, {"lbl_805A0004"}))

    def test_a_constant_elsewhere_needs_the_same_value(self):
        self.assertEqual(self.reads("", 0, RODATA + 4, struct.pack(">f", 2))[:2], (True, {"lbl_805A0004"}))
        self.objects.clear()
        taken, _, printed = self.reads("", 0, RODATA + 4, struct.pack(">f", 3))
        self.assertFalse(taken)
        self.assertIn("First: left out, it reads .rodata+0x0 at +0x4, which is not what the original reads at 0x805a0004", printed)

    def test_a_constant_in_its_place_needs_the_same_value(self):
        self.assertFalse(self.reads("", 4, RODATA + 4, struct.pack(">2f", 1, 3))[0])

    def test_a_variable_elsewhere_needs_the_name_and_the_value(self):
        for value, name, taken in ((5, "gLimit", True), (6, "gLimit", False), (5, "limit.3", False)):
            self.objects.clear()
            self.assertEqual(self.reads(name, 0, DATA, data=struct.pack(">2I", 9, value), local=[(name, ".data", 4)])[0], taken)

    def test_a_variable_without_a_value_needs_the_name(self):
        self.assertEqual(self.reads("gCount", 0, BSS, local=[("gCount", ".bss", 4)])[:2], (True, {"gCount"}))
        self.objects.clear()
        taken, _, printed = self.reads("count.12", 0, BSS, local=[("count.12", ".bss", 4)])
        self.assertFalse(taken)
        self.assertIn("it reads .bss+0x4 at +0x4, which is not what the original reads at 0x80690000", printed)

    def test_a_place_without_a_name_is_left_out(self):
        taken, _, printed = self.reads("", 0, RODATA + 8, struct.pack(">f", 1))
        self.assertFalse(taken)
        self.assertIn("symbols.txt does not name what the original reads there", printed)

    def test_the_address_of_a_function_of_its_own_object(self):
        self.assertEqual(self.reads("__tcf_0", 0, HELPER, local=[("__tcf_0", ".text", 0)])[:2],
                         (True, {"__tcf_0_80342000"}))


if __name__ == "__main__":
    unittest.main()
