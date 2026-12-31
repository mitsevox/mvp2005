"""Copying the data of dropped functions into a unit's object (tools/leftover_data.py)."""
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
        config = Path(tempfile.mkdtemp())
        (config / "symbols.txt").write_text(  # with a label inside Other
            "Read = .text:0x80010000; // type:function size:0x14\n"
            "Other = .text:0x80010014; // type:function size:0xC\nlbl_80010018 = .text:0x80010018; // type:label\n")
        patch = mock.patch.object(leftover_data, "CONFIG", str(config))
        patch.start()
        self.addCleanup(patch.stop)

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
            leftover_data, "unit_ranges", lambda unit, common=True: {".rodata": [EXTENT]} if unit == "a.cpp" else None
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

    def test_a_file_whose_constants_are_all_leftovers_gets_the_section(self):
        path = self.dir / "a.o"
        elf(path, [(".text", 1, code(BLR))], [], {})
        obj = Elf(path.read_bytes())
        self.fill(obj, [("leftover", BASE + 4, BASE + 8)], (BASE + 4, BASE + 8))
        obj.write(path)
        obj = Elf(path.read_bytes())
        self.assertEqual(obj.contents[obj.index(".rodata")], LEFTOVER)
        self.assertEqual(obj.contents[obj.index(".text")], code(BLR))

    def test_our_own_bytes_are_never_replaced(self):
        obj = self.object(rodata=b"\x40" + OURS[1:])
        self.fill(obj)
        self.assertEqual(bytes(obj.contents[obj.index(".rodata")]), b"\x40" + ORIGINAL[1:])

    def test_a_wrong_size_fails(self):
        self.assertIn("splits.txt has", self.fails(self.fill, self.object(rodata=OURS + b"\0" * 4)))

    def fill_short(self, ours, original, row, size):
        """Fill an object whose section lacks the zeros in front of the row and at the end."""
        obj = self.object(rodata=ours, addends=(0,))
        self.fill(obj, rows=[("leftover", BASE + row, BASE + row + 4)], extent=(BASE, BASE + size), original=original)
        return bytes(obj.contents[obj.index(".rodata")])

    def test_fill_in_front_of_an_edge_may_be_missing(self):
        # up to 3 bytes in front of a multiple of 4, and up to 7 in front of a multiple of 8
        self.assertEqual(self.fill_short(b"\x01", b"\x01\0\0\0" + LEFTOVER, 4, 8), b"\x01\0\0\0" + LEFTOVER)
        original = b"\x01" + b"\0" * 7 + LEFTOVER + b"\0" * 4
        self.assertEqual(self.fill_short(b"\x01", original, 8, 16), original[:12])

    def test_a_missing_variable_is_no_fill(self):
        # a whole word in front of a multiple of 4, before the row and at the end
        original = b"\x01" + b"\0" * 11 + LEFTOVER
        self.assertIn("no place", self.fails(self.fill_short, b"\x01" + b"\0" * 7, original, 12, 16))
        original = b"\x01\0\0\0" + LEFTOVER + b"\0" * 4
        self.assertIn("splits.txt has", self.fails(self.fill_short, b"\x01", original, 4, 12))
        # bytes that are not 0
        self.assertIn("no place", self.fails(self.fill_short, b"\x01", b"\x01\0\0\x02" + LEFTOVER, 4, 8))
        original = b"\x01" + b"\0" * 7 + LEFTOVER + b"\0\0\0\x02"
        self.assertIn("splits.txt has", self.fails(self.fill_short, b"\x01", original, 8, 16))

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
        leftover_data.check_unread(read, leftover_data.leftovers({".rodata": self.SHARED}))

    def test_reads_are_found(self):
        self.assertEqual(self.reads(LIS_R9, ADDI_R4 | 4), [(0x80010004, BASE + 4)])
        self.assertEqual(self.reads(LIS_R9, LWZ_R4 | 4), [(0x80010004, BASE + 4)])
        # through a register that holds the start of the section
        self.assertEqual(self.reads(LIS_R9, 0x39290000, LWZ_R4 | 4), [(0x80010008, BASE + 4)])

    def test_a_call_through_a_register_ends_an_address(self):
        # The callee may change r9, so the load behind the call does not read the leftover.
        for call in (BLRL, BCTRL):
            self.assertEqual(self.reads(LIS_R9, call, LWZ_R4 | 4), [])

    def test_a_call_on_another_way_does_not(self):
        # lis r9; beq +12; bl; b +8; addi r4,r9,4: only the way past the call reads the leftover.
        self.assertEqual(self.reads(LIS_R9, 0x4182000C, 0x48000101, 0x48000008, ADDI_R4 | 4), [(0x80010010, BASE + 4)])
        # The same behind a return, and behind the jump of a switch whose table stands in the data.
        self.assertEqual(self.reads(LIS_R9, 0x41820008, BLR, ADDI_R4 | 4), [(0x8001000C, BASE + 4)])
        table = ORIGINAL + struct.pack(">I", 0x8001000C)
        self.assertEqual(self.reads(LIS_R9, 0x4E800420, BLR, ADDI_R4 | 4, data=table), [(0x8001000C, BASE + 4)])
        self.assertEqual(self.reads(LIS_R9, 0x4E800420, BLR, ADDI_R4 | 4), [])

    def test_an_address_is_followed_from_place_to_place(self):
        # mtctr r9; li r9,0; mfctr r9, and mr r11,r9; add r9,r11,r0 for the place in a table
        self.assertEqual(self.reads(LIS_R9, 0x7D2903A6, 0x39200000, 0x7D2902A6, LWZ_R4 | 4), [(0x80010010, BASE + 4)])
        self.assertEqual(self.reads(LIS_R9, 0x7D2B4B78, 0x7D2B0214, LWZ_R4 | 4), [(0x8001000C, BASE + 4)])
        # overwritten by a load, it is gone; lfsx f9 writes no r9
        self.assertEqual(self.reads(LIS_R9, 0x81290000 - 0x90000 + 0x10000, LWZ_R4 | 4), [])
        self.assertEqual(self.reads(LIS_R9, 0x7D2BFC2E, LWZ_R4 | 4), [(0x80010008, BASE + 4)])

    def test_a_loop_adds_once(self):
        # addi r9,r9,2; bne back to it: the search ends, and a step does not run on into the leftover
        self.assertEqual(self.reads(LIS_R9, 0x39290002, 0x4082FFFC, BLR), [])

    def test_a_pointer_in_data_is_found(self):
        self.assertEqual(self.reads(BLR, data=ORIGINAL + struct.pack(">I", BASE + 4)), [(BASE + 16, BASE + 4)])

    def test_reads_beside_the_leftover_are_not(self):
        self.assertEqual(self.reads(LIS_R9, LWZ_R4, LWZ_R4 | 8), [])

    def test_room_in_bss_copies_nothing(self):
        path = self.dir / "a.o"
        elf(path, [(".text", 1, code(ADDI_R4, ADDI_R4)), (".bss", 8, 8)],
            [("", 0, 0, 0, 3, 2)], {1: [(2, 4, 1, 0), (6, 4, 1, 4)]})
        obj = Elf(path.read_bytes())
        obj.sections[obj.index(".symtab")][7] = 2  # both symbols are local
        with open(Path(leftover_data.CONFIG) / "symbols.txt", "a") as f:
            f.write(f"sLost = .bss:0x{BASE + 0x104:X}; // type:object size:0x4 scope:local\n")
        ranges = {".text": [(0x80010000, 0x80010008)], ".bss": [(BASE + 0x100, BASE + 0x10C)]}
        rows = [("room", BASE + 0x104, BASE + 0x108)]  # outside of the DOL's sections, like all .bss
        leftover_data.fill(obj, ".bss", rows, ranges, dol(self.dir / "main.dol", code(BLR), ORIGINAL))
        self.assertEqual(bytes(obj.contents[obj.index(".bss")]), bytes(12))
        symbols, names = obj.symbols()
        self.assertEqual((names[2], symbols[2][1:3], symbols[2][5]), ("sLost", [4, 4], 2))
        relocations = obj.contents[obj.index(".rela.text")]
        self.assertEqual([struct.unpack_from(">i", relocations, at + 8)[0] for at in (0, 12)], [0, 8])

    def test_room_in_the_common_block(self):
        obj = self.object()
        with open(Path(leftover_data.CONFIG) / "symbols.txt", "a") as f:
            f.write(f"sLost = .bss:0x{BASE + 0x100:X}; // type:object size:0x68\n"
                    f"sOurs = .bss:0x{BASE + 0x168:X}; // type:object size:0x8\n")
        leftover_data.fill(obj, leftover_data.COMMON, [("room", BASE + 0x100, BASE + 0x168)], {},
                           dol(self.dir / "main.dol", code(BLR), ORIGINAL))
        symbols, names = obj.symbols()
        added = [symbol for symbol, name in zip(symbols, names) if name == "sLost"]
        self.assertEqual([(s[1], s[2], s[5]) for s in added], [(4, 0x68, leftover_data.SHN_COMMON)])
        self.assertNotIn("sOurs", names)

    def test_objects_fill_a_room(self):
        def problem(*objects):
            known = {BASE + at: (f"sLost{at}", BASE + at + size) for at, size in objects}
            return leftover_data.unfilled(BASE, BASE + 12, known)

        self.assertIsNone(problem((0, 12)))
        self.assertIsNone(problem((0, 8), (8, 4)))
        self.assertIn("0x80300008", problem((0, 8)))
        self.assertIn("0x80300004", problem((0, 4), (8, 4)))
        self.assertIn("0x80300000", problem((0, 0)))  # a label without a size

    def test_room_is_checked_with_the_list(self):
        def load(size):
            path = self.dir / "leftover_data.tsv"
            (self.dir / "symbols.txt").write_text(
                f"sLost = .bss:0x{BASE:X}; // type:object size:0x{size:X}\n"
                f"sLast = .bss:0x{BASE + 12:X}; // type:object size:0x4\n")
            row = ["a.cpp", ".bss", "room", f"0x{BASE:X}", f"0x{BASE + 12:X}", "why"]
            path.write_text("\n".join("\t".join(r) for r in (leftover_data.COLUMNS, row)) + "\n")
            with mock.patch.object(leftover_data, "LIST", path), mock.patch.object(
                leftover_data, "unit_ranges", lambda unit, common=True: {".bss": [EXTENT]}
            ), mock.patch.object(leftover_data, "CONFIG", str(self.dir)):
                return leftover_data.load()

        self.assertEqual(load(12), {"a.cpp": {".bss": [("room", BASE, BASE + 12)]}})
        self.assertIn("no object of symbols.txt has the bytes from 0x80300008", self.fails(load, 8))

    def test_room_that_is_read_fails(self):
        read = dol(self.dir / "main.dol", code(LIS_R9, LWZ_R4 | 0x104), ORIGINAL)
        ranges = leftover_data.leftovers({".bss": [("room", BASE + 0x104, BASE + 0x108)]})
        self.assertIn("0x80300104 is read at", self.fails(leftover_data.check_unread, read, ranges))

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
            (["a.cpp", ".rodata", "room", "0x80300004", "0x80300008", "why"], "room is for .bss"),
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

    def test_small_data_is_read_from_its_registers(self):
        (Path(leftover_data.CONFIG) / "ldscript.tpl").write_text(
            f"_SDA_BASE_ = 0x{BASE + 0x7000:X};\n_SDA2_BASE_ = 0x{BASE + 0x17000:X};\n")
        near = 0x10000 - 0x7000 + 4  # from r13 to the leftover
        self.assertEqual(self.reads(0x808D0000 | near), [(0x80010000, BASE + 4)])  # lwz r4,...(r13)
        self.assertEqual(self.reads(0x808D0000 | near + 4), [])
        self.assertEqual(self.reads(0x80820000 | near), [])  # r2 is too far away
        # addi r9,r13,...; lwz r4,4(r9), behind a call
        self.assertEqual(self.reads(BLRL, 0x392D0000 | near - 4, LWZ_R4 | 4), [(0x80010008, BASE + 4)])

    def test_a_listed_byte_that_is_read_fails(self):
        read = dol(self.dir / "main.dol", code(LIS_R9, LWZ_R4 | 4), ORIGINAL)
        ranges = leftover_data.leftovers({".rodata": ROWS})
        self.assertEqual(ranges, [(BASE + 4, BASE + 8)])
        self.assertIn("is read at", self.fails(leftover_data.check_unread, read, ranges))
        leftover_data.check_unread(dol(self.dir / "main.dol", code(BLR), ORIGINAL), ranges)


class Unfinished(unittest.TestCase):
    """A unit that is not Matching: the tool itself holds its other bytes against the original."""
    setUp, fails = Leftover.setUp, Leftover.fails
    TEXT_FIRST, TEXT_LATER = Leftover.TEXT_FIRST, Leftover.TEXT_LATER
    READ = 0x80010000
    KNOWN = {"Read": [(READ, 20, False)], "Other": [(READ + 20, 12, False)],
             "gTable": [(BASE + 0x100, 8, False), (BASE + 0x200, 8, True)]}  # and another unit's static
    EXTENT = (BASE, BASE + 12)
    SHARED = [("shared", BASE, BASE + 4)]
    SAME = b"abc\0"

    def places(self, obj):
        return leftover_data.Places(obj, {".text": [(self.READ, self.READ + 32)], ".rodata": [self.EXTENT]}, self.KNOWN)

    def check(self, rodata, original, rows=(), relocs=()):
        """check_ours on a section whose words at relocs' offsets point to (symbol, addend)."""
        path = self.dir / "a.o"
        elf(path, [(".text", 1, code(*[BLR] * 5)), (".rodata", 1, rodata)],
            [("", 0, 0, 0, 3, 2), ("Read", 0, 20, 1, 2, 1), ("gTable", 0, 0, 1, 0, 0)],
            {2: [(at, 1, symbol, addend) for at, symbol, addend in relocs]})
        obj = Elf(path.read_bytes())
        leftover_data.check_ours(obj, ".rodata", rows, dol(self.dir / "main.dol", code(BLR), original), self.places(obj))

    def test_every_other_byte_must_be_right(self):
        rows = [("leftover", BASE + 4, BASE + 8)]
        self.check(b"ours....ours", b"oursdeadours", rows)
        self.assertIn("1 bytes differ from main.dol's, the first at 0x8030000a",
                      self.fails(self.check, b"ourslostouts", b"ourslostours", rows))
        self.assertIn("4 bytes differ", self.fails(self.check, b"ours....ours", b"oursdeadours"))
        # our section may lack the fill at its end, but not data
        self.check(b"oursdead", b"oursdead\0\0\0\0")
        self.assertIn("4 bytes differ", self.fails(self.check, b"oursdead", b"oursdeadours"))

    def test_the_variables_around_room_stand_at_their_addresses(self):
        known = {"sFirst": [(BASE, 4, True)], "sLost": [(BASE + 4, 4, True)], "sLast": [(BASE + 8, 4, True)]}

        def check(*variables):
            path = self.dir / "a.o"
            elf(path, [(".bss", 8, 12)],
                [("", 0, 0, 0, 3, 1), *((name, at, size, 0, 1, 1) for name, at, size in variables)], {})
            obj = Elf(path.read_bytes())
            leftover_data.check_ours(obj, ".bss", [], None, leftover_data.Places(obj, {".bss": [self.EXTENT]}, known))

        first, room, last = ("sFirst", 0, 4), ("sLost", 4, 4), ("sLast", 8, 4)
        check(first, room, last)
        for variables, wrong in [
            ((first, room), "sLast with 4 bytes at 0x80300008 is only in symbols.txt"),
            ((first, room, ("sLast", 4, 4)), "sLast with 4 bytes at 0x80300004 is only in our object"),
            ((("sFirst", 0, 2), room, last), "at 0x80300000 is only in"),
            ((first, room, ("sOther", 4, 4), last), "sOther with 4 bytes at 0x80300004 is only in our object"),
        ]:
            self.assertIn(wrong, self.fails(check, *variables))
        self.assertIn("sLost", self.fails(check, first, last))

    def test_a_pointer_must_lead_to_the_same_place(self):
        def original(*words):
            return struct.pack(">3I", *words)

        right = original(BASE + 8, self.READ, BASE + 0x104)  # our own text, our function, another unit's table
        relocs = [(0, 1, 8), (4, 2, 0), (8, 3, 4)]
        # the words under the relocations are the assembler's and mean nothing
        self.check(b"\1" * 12, right, relocs=relocs)
        for at, wrong in [(0, BASE + 4), (1, self.READ + 4), (2, BASE + 0x100), (2, BASE + 0x204)]:
            words = list(struct.unpack(">3I", right))
            words[at] = wrong
            self.assertIn(f"{BASE + 4 * at:#x} points elsewhere",
                          self.fails(self.check, b"\1" * 12, original(*words), relocs=relocs))
        self.assertIn("not a pointer of ours",
                      self.fails(self.check, b"\1" * 12, right, [("leftover", BASE, BASE + 4)], relocs))

    def test_a_pointer_into_the_code_follows_its_function(self):
        # Our Read stands 4 bytes too far, behind a function that is too long.
        path = self.dir / "a.o"
        elf(path, [(".text", 1, code(*[BLR] * 6)), (".rodata", 1, b"\0" * 12)],
            [("", 0, 0, 0, 3, 1), ("Read", 4, 20, 1, 2, 1)], {2: [(0, 1, 1, 12)]})
        obj = Elf(path.read_bytes())
        target = struct.pack(">I", self.READ + 8) + b"\0" * 8
        leftover_data.check_ours(obj, ".rodata", [], dol(self.dir / "main.dol", code(BLR), target), self.places(obj))

    def fill_text(self, ours, reads, text, function="Read"):
        """fill() with a shared text; our function is the words ours, those at reads point to the text."""
        path = self.dir / "a.o"
        elf(path, [(".text", 1, code(*ours)), (".rodata", 1, self.TEXT_LATER)],
            [("", 0, 0, 0, 3, 2), (function, 0, 4 * len(ours), 1, 2, 1)], {1: [(4 * i + 2, 4, 1, 4) for i in reads]})
        obj = Elf(path.read_bytes())
        places = self.places(obj)
        leftover_data.fill(obj, ".rodata", self.SHARED, places.ranges,
                           dol(self.dir / "main.dol", code(*text), self.TEXT_FIRST), places)
        return bytes(obj.contents[obj.index(".rodata")])

    def test_a_shared_text_in_a_function_that_is_not_exact(self):
        text = (LIS_R9, ADDI_R4, BLR, BLR, BLR)
        self.assertEqual(self.fill_text(text, [1], text), self.TEXT_FIRST)
        # one instruction too many before the read
        self.assertEqual(self.fill_text((BLR, *text), [2], text), self.TEXT_FIRST)
        # exact but for the place of the read, which is then another text's
        self.assertIn("where main.dol does", self.fails(
            self.fill_text, (LIS_R9, ADDI_R4, ADDI_R4, BLR, BLR), [1], (LIS_R9, ADDI_R4 | 4, ADDI_R4, BLR, BLR)))
        # the original reads it in a function that ours does not
        self.assertIn("where main.dol does", self.fails(self.fill_text, text, [1], (*text, LIS_R9, ADDI_R4)))
        self.assertIn("where main.dol does", self.fails(self.fill_text, text, [1], (BLR,) * 5 + (LIS_R9, ADDI_R4)))
        self.assertIn("where main.dol does", self.fails(self.fill_text, text, [1], text, function="Unknown"))

    def test_a_shared_text_that_a_table_without_a_name_points_to(self):
        other = b"xyz\0"

        def fill(first, second):
            """Our section is the pointers to two texts and the texts; the game's has the shared one first."""
            path = self.dir / "a.o"
            elf(path, [(".text", 1, code(BLR)), (".rodata", 1, b"\0" * 8 + other + self.SAME)],
                [("", 0, 0, 0, 3, 2)], {2: [(0, 1, 1, 12), (4, 1, 1, 8)]})
            obj = Elf(path.read_bytes())
            places = leftover_data.Places(obj, {".rodata": [(BASE, BASE + 16)]}, {})
            game = dol(self.dir / "main.dol", code(BLR), self.SAME + struct.pack(">2I", first, second) + other)
            leftover_data.fill(obj, ".rodata", self.SHARED, places.ranges, game, places)
            leftover_data.check_ours(obj, ".rodata", self.SHARED, game, places)
            return bytes(obj.contents[obj.index(".rodata")])

        self.assertEqual(fill(BASE, BASE + 12), self.SAME + b"\0" * 8 + other)
        # the original's table has the texts the other way round, or no pointer to the shared one
        self.assertIn("points elsewhere", self.fails(fill, BASE + 12, BASE))
        self.assertIn("where main.dol does", self.fails(fill, BASE + 12, BASE + 12))

    def test_a_table_points_to_a_shared_text_in_a_linked_file(self):
        def fill(readers, pointers):
            """The text is read by readers instructions of ours and pointed to by a table in front of it; the
            game's table has pointers to it."""
            path = self.dir / "a.o"
            elf(path, [(".text", 1, code(LIS_R9, ADDI_R4, LIS_R9, ADDI_R4)), (".rodata", 1, b"\0" * 8 + self.SAME)],
                [("", 0, 0, 0, 3, 2)], {1: [(8 * i + 6, 4, 1, 8) for i in range(readers)], 2: [(0, 1, 1, 8)]})
            obj = Elf(path.read_bytes())
            table = struct.pack(">2I", *([BASE] * pointers + [0] * (2 - pointers)))
            game = dol(self.dir / "main.dol", code(LIS_R9, ADDI_R4, BLR, BLR), self.SAME + table)
            ranges = {".text": [(0x80010000, 0x80010010)], ".rodata": [(BASE, BASE + 12)]}
            leftover_data.fill(obj, ".rodata", self.SHARED, ranges, game)
            return bytes(obj.contents[obj.index(".rodata")])

        self.assertEqual(fill(1, 1), self.SAME + b"\0" * 8)
        # another number of pointers in the table, or another number of instructions that read it
        self.assertIn("where main.dol does", self.fails(fill, 1, 2))
        self.assertIn("where main.dol does", self.fails(fill, 0, 1))
        self.assertIn("where main.dol does", self.fails(fill, 2, 1))


if __name__ == "__main__":
    unittest.main()
