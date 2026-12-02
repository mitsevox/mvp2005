# cDefStrategyMgr::ResetCoverageOverride

At 0x801AB470 the reset clears both mode values, the override flag and the timestamp. Both base indices become -1.

| Source form | Result |
| --- | --- |
| Reset the pending mode and current base, then timestamp and active override | 98.63636% in objdiff, 72.7% instruction similarity in trial.py. |
| Group the two override values, then the effective and pending state | 81.8% instruction similarity, with 11 instructions as in retail. The first two retail stores still move. |
| Group the zero assignments before the sentinel assignments | 63.6% instruction similarity, with 11 instructions as in retail. The constant setup changes registers and store order also differs. |

All forms write the same fields. The retained first form has the measured objdiff score above. Retail begins the stores at +0x78 and +0x6C and schedules +0x70 and +0x74 last.
