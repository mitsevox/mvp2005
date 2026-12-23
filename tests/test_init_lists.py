"""Fitting a file's start-up and exit entries to the original's lists (tools/init_lists.py)."""
import contextlib
import io
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import init_lists
from strip_unused import STB_GLOBAL, STB_LOCAL, Elf
from test_literal_check import code, elf

BLR = 0x4E800020
ADDR32, REL24 = 1, 10
STARTUP, EXIT, CALLER = "_GLOBAL_.I.file", "_GLOBAL_.D.file", "Caller"
ADDRESSES = {STARTUP: (0x80010000, 4), EXIT: (0x80010004, 4), "Other": (0x80020000, 4)}
RANGES = {".text": [(0x80010000, 0x8001000C)], ".ctordtor": [(0x80300004, 0x80300008)]}
EXITS = (0x80010004, 0x80030000)


class InitLists(unittest.TestCase):
    def setUp(self):
        self.path = Path(tempfile.mkdtemp()) / "a.o"

    def object(self, dtors=b"\0" * 4, entry=(0, ADDR32, 3, 0)):
        """A file with a start-up, an exit and a normal function, the entries of the first two, and a
        call of the exit function at the end of .text."""
        sections = [(".text", 1, code(BLR, BLR, BLR)), (".ctors", 1, b"\0" * 4)]
        relocs = {1: [(8, REL24, 3, 0)], 2: [(0, ADDR32, 2, 0)]}
        if dtors is not None:
            sections.append((".dtors", 1, dtors))
            relocs[3] = [entry]
        elf(self.path, sections,
            [("", 0, 0, 0, 3, 1), (STARTUP, 0, 4, 0, 2, 1), (EXIT, 4, 4, 0, 2, 1), ("local", 8, 0, 0, 0, 1),
             (CALLER, 8, 4, 1, 2, 1)], relocs)
        obj = Elf(self.path.read_bytes())
        for section in obj.sections[1:4]:
            section[2] = init_lists.SHF_ALLOC
        return obj

    def place(self, obj, ranges=RANGES, addresses=ADDRESSES, exits=EXITS):
        init_lists.place(obj, "a.cpp", ranges, addresses, exits)

    def fails(self, message, call, *args, **kwargs):
        with self.assertRaises(SystemExit) as raised:
            call(*args, **kwargs)
        self.assertIn(message, str(raised.exception))

    def test_startup_entry_goes_under_the_sections_name(self):
        obj = self.object(dtors=None)
        self.place(obj)
        self.assertIn(".ctordtor", obj.names)
        self.assertNotIn(".ctors", obj.names)

    def test_name_made_from_the_path_loses_its_random_letters(self):
        elf(self.path, [(".text", 1, code(BLR, BLR))],
            [("", 0, 0, 0, 3, 1), ("_GLOBAL_.I.src_unk_a.cppDmiaaa", 0, 4, 0, 2, 1), (STARTUP, 4, 4, 0, 2, 1)], {})
        obj = Elf(self.path.read_bytes())
        self.place(obj)
        self.assertEqual([name for name in obj.symbols()[1] if name], ["_GLOBAL_.I.src_unk_a.cpp", STARTUP])

    def test_exit_entry_is_left_to_the_original_list(self):
        obj = self.object()
        self.place(obj)
        self.assertFalse(obj.sections[obj.index(".dtors")][2] & init_lists.SHF_ALLOC)
        self.assertTrue(obj.sections[obj.index(".text")][2] & init_lists.SHF_ALLOC)

    def test_only_the_exit_function_becomes_global(self):
        obj = self.object()
        self.place(obj)
        obj.write(self.path)
        obj = Elf(self.path.read_bytes())
        syms, names = obj.symbols()
        bound = {name: s[3] >> 4 for name, s in zip(names, syms)}
        self.assertEqual((bound[EXIT], bound[STARTUP], bound["local"]), (STB_GLOBAL, STB_LOCAL, STB_LOCAL))
        bindings = [s[3] >> 4 for s in syms]
        self.assertEqual(bindings, sorted(bindings))
        self.assertEqual(obj.sections[obj.index(".symtab")][7], bindings.count(STB_LOCAL))
        # The call and both entries still reach the functions they reached before.
        for section, target in ((".text", EXIT), (".ctordtor", STARTUP), (".dtors", EXIT)):
            ((_, index, _, _),) = init_lists.relocations(obj, obj.index(section))
            self.assertEqual(names[index], target)

    def test_exit_entry_through_the_section_symbol(self):
        obj = self.object(entry=(0, ADDR32, 1, 4))
        self.place(obj)
        syms, names = obj.symbols()
        self.assertEqual(syms[names.index(EXIT)][3] >> 4, STB_GLOBAL)

    def test_exit_entry_that_is_not_one_function(self):
        self.fails("not one address", self.place, self.object(dtors=b"\0" * 8))
        self.fails("not one address", self.place, self.object(entry=(0, REL24, 3, 0)))
        self.fails("not point at a function", self.place, self.object(entry=(0, ADDR32, 3, 4)))
        self.fails("not point at a function", self.place, self.object(entry=(0, ADDR32, 1, 6)))

    def test_exit_function_the_original_does_not_list(self):
        self.fails("exit list", self.place, self.object(), exits=(0x80030000,))

    def test_exit_function_of_another_unit(self):
        self.fails("symbols.txt has no", self.place, self.object(), addresses={})
        self.fails("symbols.txt has no", self.place, self.object(), addresses={EXIT: (0x80030000, 4)})

    def test_startup_function_without_a_range(self):
        self.fails("no .ctordtor range", self.place, self.object(), ranges={".text": RANGES[".text"]})


class ExitList(unittest.TestCase):
    def read(self, words, symbol="__DTOR_LIST__ = .ctordtor:0x80300010; // type:object size:0x{:X}\n"):
        data = struct.pack(f">{len(words)}I", *words)
        text = "before = .ctordtor:0x80300000; // type:object size:0x10\n" + symbol.format(len(data))

        def dol(address, size):
            self.assertEqual((address, size), (0x80300010, len(data)))
            return data

        with mock.patch.object(init_lists, "open", lambda path: contextlib.nullcontext(io.StringIO(text)), create=True):
            return init_lists.exit_list(dol)

    def test_addresses_between_the_marks(self):
        self.assertEqual(self.read([0xFFFFFFFF, 0x80010004, 0x80030000, 0, 0]), (0x80010004, 0x80030000))

    def test_not_a_list(self):
        for words in ([0x80010004, 0], [0xFFFFFFFF, 0x80010004]):
            with self.assertRaises(SystemExit):
                self.read(words)

    def test_no_symbol(self):
        with self.assertRaises(SystemExit):
            self.read([0xFFFFFFFF, 0], symbol="")


if __name__ == "__main__":
    unittest.main()
