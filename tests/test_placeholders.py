"""Which names count as placeholders (tools/placeholders.py)."""
import unittest

from tools.placeholders import is_placeholder, own_name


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
                     "cPlayerRecord734", "Unk801D7FCC", "GetUnk28"):
            self.assertTrue(is_placeholder(name), name)

    def test_real_names(self):
        for name in ("cPlayer", "UnknownHandler", "cPlayerPitcher", "Reset", "cPartList"):
            self.assertFalse(is_placeholder(name), name)


if __name__ == "__main__":
    unittest.main()
