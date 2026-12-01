# cRandom::Choose (0x802704E8)

**81.5% (trial.py), 2026-12-01, animation lane.** Same instructions and count (146); register
allocation and one common subexpression differ:
- the target keeps `this` in r30, the player in r28 and the loop index in r29; ours has r28, r29
  and r30;
- after the summing loop, the target forms the weight list's address again from `this`
  (`addi r3,r30,8`) for each later Get and Find, where ours reuses the loop's pointer (r26).

**Tried (trial.py with `--src`):**
- no `weights` pointer: count and every call through `mWeights` (67.8);
- the pointer declared inside the loop only (67.8);
- a `cAssetWeightList&` instead of the pointer (81.5);
- the later Get and Find calls through `mWeights` while the loop uses the pointer (81.5).

**Committed form:** every call through the `weights` pointer (81.5), one form for all uses (accuracy review, #109).

**Not tried yet:** the summing loop as an inline cAssetWeightList or cRandom member (the
target's separate address for the later calls suggests a second scope); `same` and `first`
declared before the `mTotalWeight` test.
