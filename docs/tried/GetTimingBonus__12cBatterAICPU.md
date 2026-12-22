# cBatterAICPU::GetTimingBonus (0x801D18B4)

A chance `TimeSwing` weighs in with the others; it is always 0. **Committed: 60.0% (objdiff), 3
instructions against 5.** The target opens a 24-byte stack frame, loads 0 and closes the frame
again, and never uses it.

| Form | Result |
| --- | --- |
| `return 0.0f;` | 60.0%, 3 of 5 |
| An unused `COORD3`, `COORD4` or `float[4]` local before the return | the target's five instructions |

EA's body probably left a local behind when its work was taken out. An unused local in ours would be
there for its bytes alone, and nothing says which type it had, so the plain body stays.
