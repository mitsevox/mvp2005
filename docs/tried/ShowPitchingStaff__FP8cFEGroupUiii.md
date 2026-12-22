# ShowPitchingStaff (0x800E3418)

GV4E69-rev0, `src/common/frontend/feutil.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Shows a club's pitching staff. 97.1% in objdiff, 587 instructions against 589.
- Choosing the club: the original has the move to the club's register in both arms and a branch
  between them, reads the away club's key at +0xFFC of the state and has worked out the address of
  the home club before the test. Ours has one arm in front of the test and a single move.
- Tried, about 30 ways: `if` and `else` in both orders; the conditional expression, both ways round;
  one or two locals for the two clubs, as pointers and as references; the test as a bool; two nested
  `if`s; an inline function that returns the club, with one or two returns. A local for the home
  club with a conditional expression gives the original's registers with the two arms swapped.
- The sum of the starters and the long relievers: ours keeps it in a register from the first test to
  the third, which costs one more saved register. The original adds the two again each time.
- Tried: the count built up with `+=`; the sums in other orders; a running end for each kind; the
  five counts read in the sum itself.
