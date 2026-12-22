# cFEPopup::Draw (0x801315CC)

GV4E69-rev0, `src/common/frontend/fepopup.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Notes that a visible box has been drawn. 93.5% in objdiff, 16 instructions against 17.
- The original takes the bit out with a shift and compares the result with 0. Ours tests the sign of
  the word.
- Tried without a change: the answer in a bool or an int, a test against 0 and one against 1 of the
  member, a return on the opposite, a switch. Compared with true: further off.
