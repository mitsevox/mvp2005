# cRunnerAI::GetAdvanceBase at 0x80258740

The target reads the two base words of the player's runner part at +0x30 and +0x38.
If the first is more than one above the target, it returns the target plus one when
the first exceeds the target. Otherwise it returns the first value when their
difference is nonnegative and the target when it is negative. The original remains
linked through the `NonMatching` runner unit.

| C++ form | GV4E69-rev0 result |
| --- | --- |
| Member loads from the player and conditional returns | 67.9%. Loads use the player's full offsets and the first conditional return uses `mfcr`. |
| Pointer conversion to the runner part and nested returns | 71.2%. Conversion checks for a null player pointer before adjusting to the runner part. |
| Reference to the runner part and a common return for the target | 79.2%. Offsets within the part agree. The loads occur in the opposite order and the first return uses a branch to the common path instead of `bgtlr`. |

All forms used the pinned ProDG runner unit flags and objdiff. The reference form
preserves the subobject access seen in the target and stays in the source.

Exact (100% objdiff) with the next base computed first and limited to the target, then a common return of the base. Returning target + 1 directly gives 12 instructions against 15, 81.5% in trial.py.
