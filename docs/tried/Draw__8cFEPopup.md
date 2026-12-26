# cFEPopup::Draw (0x801315CC)

GV4E69-rev0, `src/common/frontend/fepopup.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Notes that a visible box has been drawn. 93.5% in objdiff, 16 instructions against 17.
- The original takes the bit out with a shift and compares the result with 0. Ours tests the sign of
  the word.
- The member set from the same bit under the test, `if (mUnkBit) mDrawn = mUnkBit;` in short, gives
  the shift and the test, but stores the bit where the original loads a 1: 97.0% in trial.py (16
  of 17).
- By script, 45,360 forms, none identical: the bit declared as five types, its getter with four
  return types and twelve bodies, the answer used at once or from a local of six types, and 27 ways
  to test it and to set the member.
- Tried without a change: the answer in a bool or an int, a test against 0 and one against 1 of the
  member, a return on the opposite, a switch. Compared with true: further off.
