# FindPitcherWith (0x8011B65C)

GV4E69-rev0, `src/common/frontend/feingame.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Goes through the pitchers who have played until one has some of a statistic. 70.3% in objdiff,
  36 instructions against 39.
- The original tests the count before the loop and at its end, and leaves with a branch after it has
  set the answer. Ours has one test, in the middle, and falls out of the loop at the answer.
- The same loop with an exit the compiler does not take for the loop's own matches all 39: a goto
  behind the loop, or `if (index < count) { do { ... } while (index < count); }`. Both are left out,
  for nobody would write this loop so.
- With the pitcher's number read by an inline function of the club, the plain loop matches or does
  not by where the function stands: it matches from about the middle of feingame.cpp on, and not
  in a header or at the top of the file. So the state of the compiler decides this, and the plain
  loop may match once more of the object is there. Try it again then.
- Tried without a change: while, the place or the statistic in a local, continue on the other test.
- Further off: a reference or a pointer to the pitcher's line, return in the loop (38 instructions),
  the answer in the loop's condition (40).
