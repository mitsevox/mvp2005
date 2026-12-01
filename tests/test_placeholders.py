"""Which names count as placeholders (tools/placeholders.py)."""
import unittest

from tools.placeholders import CLASS_DEF, DECLARATION, SLOT_NAME, class_spans, is_placeholder, mangled_class, owner_at, own_name


class OwnName(unittest.TestCase):
    def test_method(self):
        self.assertEqual(own_name("GetUnk28__10cPitcherAI"), "GetUnk28")
        self.assertEqual(own_name("Unk801D7FCC__14cBatterAIUnkE0"), "Unk801D7FCC")

    def test_class_members_belong_to_the_class(self):
        self.assertIsNone(own_name("__16cPitcherAIUnk440P15cPitcherAIStateP10cPitcherAIP6cScene"))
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

    def test_slots(self):
        for name in ("Slot8", "ChooserSlot13", "ClipSlot17", "SceneSlot4"):
            self.assertTrue(SLOT_NAME.match(name), name)
        for name in ("SlotCount", "GetSlot", "mSlot"):
            self.assertFalse(SLOT_NAME.match(name), name)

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
