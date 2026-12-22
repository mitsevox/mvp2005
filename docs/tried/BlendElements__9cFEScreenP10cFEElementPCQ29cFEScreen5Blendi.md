# cFEScreen::BlendElements (0x800ECC9C)

GV4E69-rev0, `src/common/frontend/fescreen.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Places one element after the other between two arrangements. 99.6% in objdiff, 76 instructions
  against 76.
- The one difference: the first element found and the count of the loop have each other's register
  (r27 and r26).
- Tried without a change: the counter declared in the loop, both elements declared before they are
  set, a reference to the blend, the two tests one inside the other, the element's name in a local.
- The amount in a local of its own: 78 instructions.
