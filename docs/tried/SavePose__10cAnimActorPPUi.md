# cAnimActor::SavePose (0x8026CA8C)

**58.5% (trial.py), 2026-12-01, animation lane.** Same instructions in a different order. The
target loads +0x264 first, forms the address of the local stream pointer (`addi r30,r1,8`) before
the header is built, accumulates the header in r10, and sets the hasQuat bit with `li r7,0` then
`li r7,1` when +0x6C is nonzero; ours builds the header in r0, sets the bit with `li r7,1` then
`li r7,0`, and forms the local's address only before the SavePosition call.

**Tried, none better (trial.py with `--src`):**
- the hasQuat assignment first (57.8, one more instruction); the frame assignment last (61.0);
- `hasQuat` as a bool local set by `if (mUseQuat)` (62.7, one more instruction);
- `mUseQuat ? 1 : 0`, `mUseQuat != 0 ? 1 : 0` (58.5), an inline `bool HasQuat() const` (58.5);
- the stream pointer read after the header is built (56.1); the header stored through a
  `cPoseHeader*` local (58.5) or with a post-increment cast (58.5);
- the header's mode as unsigned (58.5).

**What is left.** The early `addi r30,r1,8` suggests the local's address is taken for something
before the header (an inline writer taking `unsigned int**`?). Not found yet.
