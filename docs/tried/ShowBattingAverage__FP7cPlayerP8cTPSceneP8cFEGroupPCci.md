# ShowBattingAverage (0x8011A2F4)

GV4E69-rev0, `src/common/frontend/feingame.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- 96.2% in objdiff, 54 instructions against 54.
- The one difference is an order: the original loads the length for the clearing of the text after
  it has put the name's argument away, ours before.
- Tried without a change: the split as a conditional expression in the call, the hand declared
  before the text.
- Further off: the split before the hand (55 instructions), the split from the hand directly, the
  text filled by strcpy (49).
