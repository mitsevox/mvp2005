# ShowMatchup (0x80118F8C)

GV4E69-rev0, `src/common/frontend/feingame.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- 98.6% in objdiff, 398 instructions against 399.
- The one difference is the copy of the three places in the batting order. The original fills three
  words at +0x130 of the stack, copies all three to +0x120 and from there to +0x110, and reads
  the first set back from memory. Ours keeps the third word in its register from the call on.
- The same words in three locals, each assigned from the one before in a block of its own, give all
  399. Nobody would write that, so it is left out.
- Tried without a change: a constructor without arguments, a copy constructor, the struct filled by a
  constructor and returned from a local, a second inline function around the first.
- Further off: the struct returned straight from a constructor, or assigned from one (394
  instructions), filled through a pointer or a reference (392), by a braced list (406) or by a loop
  (397); `next` declared where it is set (392).
