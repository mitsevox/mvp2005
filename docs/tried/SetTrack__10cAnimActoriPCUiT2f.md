# cAnimActor::SetTrack (0x8026CC04)

**96.7% (trial.py), 2026-12-01, animation lane.** Two instructions are scheduled differently:
the reload of the weight from its stack home (`lfs f1,8(r1)`) and the insert of the noPose bit
(`rlwimi r0,r10,31,0,0`) come after the frame's `srawi` in the target, before it in ours.

**Tried (trial.py with `--src`):**
- the headers read through `const cPoseHeader*` instead of copied (52.8);
- the track's fields in the order noPose, frame, mode (80.3), frame, noPose, mode (80.3), mode,
  noPose, frame (80.3), frame, mode, noPose (80.3); noPose, mode, frame is the best (93.4 with an
  unsigned mode field, 96.7 with a signed one);
- the weight stored first, after the frame, or between noPose and mode (all 96.7);
- `int noPose` instead of bool (80.3 at the time, unsigned mode); headerB read first (80.3);
  the stream pointers past the headers formed after the headers (80.3);
- `bool noPose = false; if (...) noPose = true;` (80.3).
