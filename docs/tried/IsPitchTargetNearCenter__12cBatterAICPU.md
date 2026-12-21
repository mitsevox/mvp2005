# cBatterAICPU::IsPitchTargetNearCenter (0x801D251C)

The predicate compares the absolute components of the pitcher AI's target with 1.0.
The target's x comparison rejects at or above the threshold, then its y comparison accepts
strictly below. Both components pass through the same temporary stack location before fabs.

| Form | GV4E69-rev0 result |
| --- | --- |
| Direct fabsf of each component | 32 instructions against 36, 38.2% alike. |
| Reuse one component local, then test both limits in one conditional | 91.0833% objdiff. |
| Reuse one component local, then test each limit with a separate return | 89.4167% objdiff. |

Exact (100% objdiff) with `abs(float)` on each component, then a joined test with separate true and false returns.
