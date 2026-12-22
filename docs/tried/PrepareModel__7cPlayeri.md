# cPlayer::PrepareModel (0x80240E34)

**99.99% in the report, 2026-12-22, player lane.** All 349 instructions are there and in order. What is left is one
stack slot: the target keeps the limit of the mound test at 0x60(r1) and the first search result
(`variable`) at 0x64(r1), and the C has them the other way round.

| Source form | Result |
| --- | --- |
| `const float nearMound` declared before the test (committed) | only the two slots differ |
| the same, with an unused `float` in a closed block above `variable` | identical |
| `float nearMound` declared above `variable` and set inside the comparison | identical, but nobody writes that |
| the same, set in a statement of its own | 350 instructions, the limit is read back |
| the distance in a local as well | 352 instructions |
| the limit returned by an inline | 348 to 350 instructions |
| the test in an inline that takes the points and the limit | 346 to 353 instructions |
| the limit as the square of 219.12, by an inline or a local | 347 to 353 instructions |

**What the slot shows.** GCC gives a closed block's stack slot to a later local of the same mode. So
the target has some float between `transform` and `variable` whose block has ended by the mound test,
and it leaves no instruction. `transform` itself is filled from the camera and never read
(0x802411A4), so the code that used it was probably compiled out here, and the float with it. The
text of that code is not known.

**The limit.** 48013.57 is the square of 219.12, which is 18.26 feet in inches: in single precision
`219.12f * 219.12f` gives the target's word, 0x473B8D92.
