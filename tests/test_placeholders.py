"""Which names count as placeholders (tools/placeholders.py)."""
import unittest

from tools.placeholders import (CLASS_DEF, DECLARATION, SLOT_NAME, class_spans, is_placeholder,
                                is_placeholder_member, is_placeholder_unit, mangled_class, owner_at,
                                own_name, split_units)


class OwnName(unittest.TestCase):
    def test_method(self):
        self.assertEqual(own_name("GetUnk28__10cPitcherAI"), "GetUnk28")
        self.assertEqual(own_name("Unk801D7FCC__14cBatterAIUnkE0"), "Unk801D7FCC")

    def test_class_members_belong_to_the_class(self):
        self.assertIsNone(own_name("__16cPitcherAIUnk440P15cPitcherAIStateP10cPitcherAIP8cTPScene"))
        self.assertIsNone(own_name("_._16cPitcherAIUnk440"))
        self.assertIsNone(own_name("_vt.16cPitcherAIUnk440"))

    def test_static_member_and_global(self):
        self.assertEqual(own_name("_7cPlayer.sActionPool"), "sActionPool")
        self.assertEqual(own_name("gPlayerCount"), "gPlayerCount")

    def test_operator(self):
        self.assertNotIn("Unk", own_name("__ml__5cQuatRC5cQuat") or "")


class IsPlaceholder(unittest.TestCase):
    def test_placeholders(self):
        for name in ("cPitcherAIUnk440", "cPitcherAIUnkList", "cPlayerPart580",
                     "cPlayerRecord734", "cSub5F4", "cPlayerNode618", "Unk801D7FCC", "GetUnk28"):
            self.assertTrue(is_placeholder(name), name)

    def test_real_names(self):
        for name in ("cPlayer", "UnknownHandler", "cPlayerPitcher", "Reset", "cPartList",
                     "cLibNode", "cChoice", "GeomVec3", "GeomSphereDef", "cAttributeOverride"):
            self.assertFalse(is_placeholder(name), name)

    def test_format_names_that_end_like_an_offset(self):
        for name in ("DeltaF1", "DeltaF3", "StatelessF3", "FnDeltaF1", "FnDeltaF3", "FnStatelessF3"):
            self.assertFalse(is_placeholder(name), name)
        self.assertTrue(is_placeholder("cDeltaF3"))

    def test_slots(self):
        for name in ("Slot8", "ChooserSlot13", "ClipSlot17", "SceneSlot4"):
            self.assertTrue(SLOT_NAME.match(name), name)
        for name in ("SlotCount", "GetSlot", "mSlot"):
            self.assertFalse(SLOT_NAME.match(name), name)

    def test_unused_names_with_a_number(self):
        for name in ("UnusedQuery7", "GetUnusedNumber1", "gUnusedLoopWord1", "sUnused8061F84C",
                     "sUnreadRanges2", "GetUnk28", "Slot8"):
            self.assertTrue(is_placeholder_member(name), name)
        for name in ("gUnusedList", "DrawUnusedDebugText", "SetUnreadState", "gAptSettings1",
                     "OnNext2", "OnR3"):
            self.assertFalse(is_placeholder_member(name), name)

    def test_mangled_class(self):
        self.assertEqual(mangled_class("SceneSlot4__10cAnimActor"), "cAnimActor")
        self.assertEqual(mangled_class("Slot8__14cBatterTunable"), "cBatterTunable")
        self.assertIsNone(mangled_class("gPlayerCount"))


class Declarations(unittest.TestCase):
    SOURCE = """class GeomIntersection {
public:
    GeomIntersection() : mUnk68(1) {}
    virtual int Unk08(const COORD4* a) = 0;
    virtual void Unk10();
    void* Unk18(int i) const { return mUnk68 ? Unk08(0) : 0; }
    int mUnk68;
};
void cPlayer::Init()
{
    return Unk801C0478();
}
"""

    def test_declarations_only(self):
        names = [m.group(1) for m in DECLARATION.finditer(self.SOURCE)]
        self.assertEqual([n for n in names if "Unk" in n], ["Unk08", "Unk10", "Unk18"])

    def test_class_keys(self):
        source = "struct cSub5F4 {\n};\nclass cPlayerPart580 : public cPart {\n};\nunion cPlayerValue734 {\n    int i;\n};\n"
        self.assertEqual([m.group(1) for m in CLASS_DEF.finditer(source)],
                         ["cSub5F4", "cPlayerPart580", "cPlayerValue734"])

    def test_owner(self):
        spans = class_spans(self.SOURCE)
        self.assertEqual(owner_at(spans, self.SOURCE.index("Unk10")), "GeomIntersection")
        self.assertIsNone(owner_at(spans, self.SOURCE.index("Unk801C0478")))


if __name__ == "__main__":
    unittest.main()


class SplitUnits(unittest.TestCase):
    def test_placeholder_units(self):
        for unit in ("snd/Unk803A9450.c", "eagl/Unk803D7868.cpp", "unk/unk_800034a0.cpp",
                     "common/unk_8016FF40.cpp", "unk/frontend_all.cpp"):
            self.assertTrue(is_placeholder_unit(unit), unit)

    def test_named_units(self):
        for unit in ("snd/saemsstr.c", "rendermethods/Texture_Skin.cpp", "libsn/proview.c",
                     "common/ai/ai_all.cpp", "realcore/realsystem/timer.cpp", "junk/funky.cpp"):
            self.assertFalse(is_placeholder_unit(unit), unit)

    def test_split_units_reads_text_ranges(self):
        text = ("Sections:\n\t.text       type:code align:4\n\n"
                "snd/Unk803A9450.c:\n\t.text       start:0x803a9450 end:0x803A97DC\n\n"
                "unk/unk_800034a0.cpp:\n\t.text       start:0x800034A0 end:0x80004000\n\n"
                "snd/saemsstr.c:\n\t.text       start:0x803A6D80 end:0x803A7B74\n")
        self.assertEqual(split_units(text), [("unit", "snd/Unk803A9450.c", "0x803A9450"),
                                             ("unit", "unk/unk_800034a0.cpp", "0x800034A0")])
