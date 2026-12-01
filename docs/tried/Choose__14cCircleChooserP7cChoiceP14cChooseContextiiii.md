# cCircleChooser::Choose (0x802726BC)

**64.4% (trial.py; report 92.6%), 2026-12-01, animation lane.** 275 instructions (target 281).
What is left is the record read. Every read of the player's +0x734 record builds
rec = player+0x734 (`addi r11,r31,0x734`), then `lwz 0x190(r11)`, `slwi 2`, `addi 8k`,
`lfsx f0,r11,r9`: the pair's offset folded into the index, as a keyed array read gives
(rec + (key*2 + idx)*4). With the per-member cPair layout of main, the base comes out as
player+0x734+8k and the index lacks the addi, and the frame is 16 bytes smaller.

**Exact (281/281, 100%) in trial,** on a record with `float mValues[50][2]` and an inline
`float Get(int key) { return mValues[key][mInt190]; }`, the rest of the function as committed.
The player lane is measuring a keyed record (a union or small value class, `mValues[50][2]`)
against Init; Choose switches to `Get(key)` when that lands.

**Tried with the per-member layout (trial.py):**
- `rec.mPairs.mStepDirection.m[rec.mInt190]` read directly (as committed): 64.4;
- `cPair<T>::Get(int i) { return m[i]; }`, called with mInt190: 69.8;
- a record method `float Get(cPair<float>& pair) { return pair.m[mInt190]; }`: 83.7; the same
  with a pointer parameter: 83.7;
- a record method taking a pointer to member, `(mPairs.*pair).m[mInt190]`: 77.2;
- casts of the record to a keyed array (not kept: they are not plausible EA code):
  `((float*)&mPairs)[key * 2 + mInt190]` 94.7; `((float (*)[2])this)[key][mInt190]` 77.2;
  `((cPair<float>*)&mPairs)[key].m[mInt190]` 77.2.

**Tried on the keyed layout before reaching 100% (the steps that moved it):**
- one shared `cPlayerRecord734*` local: 30.5; the accessor (record base kept): 32.0;
- the scale to turns as an inline with a parameter: 26 to 35; a declared `diff` local holding
  AngleBetween's result, scaled in the next statement: 69.3;
- the wrap (`angle < 0` add 1) after the switch with `known == 1 &&`: 69.3; in each case: 75.0;
- the list reached through a `cCircleList*` local for the last two statements: 76.6;
- the snapped rotation as its own local before adding the heading: 100.
