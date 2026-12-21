# cPlayerPitcher::Tire (0x80252EB8)

**97.5% (trial comparison; report 97.85%), 2026-12-21, player lane.** Same 121 instructions. What is
left is where the player's pointer is read before the last write: the target reads it before
the rating is rounded and saved, ours three instructions later.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| `const float` limits, the rate in two steps, a team local (committed) | 121 / 121 | 97.5% |
| the limits written in the call | 116 / 121 | 59.9% |
| the limits as plain float locals | 122 / 121 | 79.0% |
| the rate in one expression | 119 / 121 | 85.8% |
| a clamp with the value by reference | not kept | 78.3% |
| a clamp with the low end tested first | not kept | 91.7% |
