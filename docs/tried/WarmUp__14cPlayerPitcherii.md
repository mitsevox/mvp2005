# cPlayerPitcher::WarmUp (0x80253244)

**97.6% (trial comparison; report 95.81%), 2026-12-21, player lane.** Same 124 instructions. What is
left is the order of three of them near the top: the scaling of the role's index, the setting's
number and the read of the pitches the role needs.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| GetRoleIndex inside GetWarmUpPitches, scale and grace locals (committed) | 124 / 124 | 97.6% |
| the index worked out inside GetWarmUpPitches | not kept | 91.9% |
