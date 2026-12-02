# Lead tuning fallback index at 0x802665DC

The function selects one of seven fallback lead tuning values. Both callers use its result as the index for GetDefault. The outer condition uses the third integer operand, then the lead selector and count choose the result, with 6 for the unhandled combinations.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Nested switches with direct returns and a final fallback | 77.72% objdiff, 44 compiled instructions against 47. The compiled guard and default blocks differ from the target's early default-result initialization, shared leaves and conditional returns. |

The original remains linked through the NonMatching runner unit.
