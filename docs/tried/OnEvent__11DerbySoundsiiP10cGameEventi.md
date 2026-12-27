# DerbySounds::OnEvent (0x8003157C)

All 297 instructions are there. When the ruling on a ball over the wall is 4, the position of the ball is
turned into feet, from 0x8003193C, and nothing uses the result. The two words of that copy sit in other
registers than in the target, and one store moves with them.

| Form | Measured result |
| --- | --- |
| `COORD3 position = Scale(ball position, 1.0f / 12.0f)` (the best plausible form) | 98.7% of the lines, 297 instructions for 297 |
| the ball, or a reference to its position, in a local first; a const result; the result built with parentheses | the same instructions as the plausible form |
| the factor in a local | 299 for 297, 96.3% |
| the result assigned after its declaration | 304 for 297, 92.5% |
| the position copied first, then scaled into the same or another local | 310 and 304 for 297, 88.6% and 89.5% |
| the position copied, then each member multiplied | 296 for 297, 90.4% |
| a `bool isFair` made from the position, or an `if` on it with nothing inside | 297 for 297, 98.7% |
| an `if` on the position that sets a variable the function uses elsewhere, `if (position.x < 0.0f) { overWall = 0; }` (retained, a labelled fake match) | identical |
| the same with `position.x < 0.0f \|\| position.z < 0.0f` | 304 for 297, 85.5% |
| the same with `position.x >= 0.0f && position.z >= 0.0f` | 301 for 297, 86.0% |
| the same with `speed = 0` | 298 for 297, 85.4% |
| the same with `position.y > 0.0f` | 297 for 297, 98.7% |

What the target's source did with the result is unknown. The registers say that a test of the position stood
behind it, and that it set something that is also used in another place. The compiler took both out.
