# cGeneralRotationWarp::Apply (0x802A3974)

**99.7% (objdiff), 13 instructions of 13, 2026-12-22, animation lane.** Every instruction is the same
but for the size of the frame: the target takes 0x220 bytes more stack and never touches them.

**What it means:** EA's function had local objects whose use the compiler removed, up to 0x220
bytes of them. A `cChooseTarget` or a `cAnimationState` with a constructor would leave code behind, so they
were plain structures or an array.

**Not done:** an array or a structure that nothing uses gives the target's bytes, but nothing shows
which one it was, so it would only be there to match.
