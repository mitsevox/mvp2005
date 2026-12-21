# cFECheckList::Check (0x800A9E1C)

GV4E69-rev0, `src/common/frontend/fetransitionconditions.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Each chosen check is tested in turn. 97.4% in objdiff, 86 instructions against 86.
- The one difference is around the check ISDEMOMOVIE (bit 3): the original tests the bit in the
  value it already holds and then loads the checks again from +0x4 for the two last checks. Ours
  copies the held value to another register and goes on with it.
- Tried without a change there: one condition for all the failing checks, a separate `if` for each,
  the first two checks joined and the rest apart (committed, the closest), a local copy of the
  checks, a getter for them, and the last two checks as an `else` chain.
