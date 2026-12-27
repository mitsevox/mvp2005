# CanBeOnBase (0x800F1DF4)

GV4E69-rev0, `src/common/frontend/screens/fescenariooptions.cpp`. ProDG 3.9.3, `-Os -G0
-ffloat-store -ffast-math`. Figures are `trial.py`'s, with our instructions for the original's 157.

- Exact since 2026-12-27 through one labelled fake match. A local copy of the side, `sameSide`, is
  used in a test in the loop over the bases that is never true: `if (sameSide + 1 == sameSide) side
  = sameSide;`. The test leaves no code, but the copy is alive through the loop and takes a register
  there. EA's own form is still open.
- The best plausible form is the same without the copy and the test: 93.0% (157), 99.6% in objdiff.
  With the copy alone the same.
- Four words are filled at +0x28 of the stack, copied to +0x18 and
  then to +0x8, as in ShowMatchup (0x80118F8C), which matches with the same two locals. With one local
  66.9% (151).
- What differs in it: the player at bat and the side's place in the scores have each other's register (r5
  and r7), the offset of the loop is in r12 and not in r6, and two loads and the stores of the last
  two runners are in another order.
- The four players set in all 24 orders: 94.3% at best, for first, third, second and the batter. The
  registers still differ, and nothing speaks for that order.
- About 5,000 more forms, none better: the three numbers read before, between and after the copies,
  in every order and as const; the copies made through getters, by value and by reference; one counter
  for all loops, for some of them, or one for each.
