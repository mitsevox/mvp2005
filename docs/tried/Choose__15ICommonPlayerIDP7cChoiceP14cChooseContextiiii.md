# ICommonPlayerID::Choose (0x80270BA0)

**83.5% (trial.py; report 99.2%), 2026-12-01, animation lane.** Same instructions and count (79).
Only two registers differ: the target keeps `this` in r29 and the choice in r28, and ours has
them the other way round.

**Tried (trial.py with `--src`):**
- the list read through `mIDs` directly instead of a `cPlayerIDList*` local (83.5; the local
  matches the target's early `addi r3,r29,4` and is kept);
- in the empty case, `playerID` set before `asset` (81.0) and after it (83.5);
- `choice->mAssetCount = 1` right after the local (69.6);
- `playerID` declared before `asset` (83.5); `mWeights[0]` stored before `mAssets[0]` (83.5).
