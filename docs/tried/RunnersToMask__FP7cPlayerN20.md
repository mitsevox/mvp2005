# RunnersToMask (0x80043B00)

The target tests each of the three runners for null and for the flag that marks one the play has
cleared, sets a register to 1 or 0 for each, and looks the mask up in `gRunnerMasks`. It sets the
register between loading the flags and testing them (`li r10,1` / `andis.` / `beq` / `li r10,0`).

| Form | Measured result |
| --- | --- |
| an inline `IsOnBase` that returns bool, one local for each runner (retained) | 66.67% objdiff, 31 instructions for 30; the compiler takes the flag out of the condition register (`mfcr`) instead of branching |
| the conditions written out as three bools | the same instructions as with the inline |
| the conditions as ints with `? 1 : 0` | 31 instructions for 30, 45.9% instruction similarity |
| ints set to 0 first and to 1 in an if | 30 instructions for 30, 70.0% instruction similarity; the zeros move to the top |
| the inline's result straight in the index | 31 instructions for 30, 19.7% instruction similarity |

About 110 forms were tried in all. None branches the way the target does.
