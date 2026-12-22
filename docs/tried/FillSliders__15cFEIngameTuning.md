# cFEIngameTuning::FillSliders (0x80106A14)

GV4E69-rev0, `src/common/frontend/screens/feingametuning.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- 98.3% in objdiff, 294 instructions against 294.
- The one difference is an order: before the call of `SetRange` the original loads the middle of its
  three constants first and takes the vtable into r11, ours loads it second and takes r10.
- Tried without a change: the numbers as int constants, with a cast, or in an int local, the list
  and the settings in locals, the lines in one comma expression.
- Further off (percentages of a word by word comparison, where the committed form has 97.2%): the
  number in a float local (90.4), the three numbers in float locals (91.1 to 91.8), 50 taken off
  before the call (96.2), a test of the list (92.3), the subtraction in float (81.8).
- Both loops use one `i`. With one each: 85.5% (293 instructions) in `tools/match/trial.py`, where the
  committed form has 97.3%.
