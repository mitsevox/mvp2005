# cSpeechPivot::Load for the virtual events (0x80343B44) and for the triggers (0x80343DE4)

One template fills all six pivots of the speech database. Four of its copies are exact. The two that have
`VirtualSpeechEvent` for their rows or their values are not: there the target enters the loop over the lines by a
jump to its test and steps the values with a shift, where the other four copies have the test twice and a second
counter. 162 instructions against our 168. The counts and percentages are trial.py's, for the first of the two.

| Variant | trial.py | Result |
|---|---:|---|
| The template that matches the other four | 168 of 162, 75.8% | Kept. |
| The test inside a `while (true)` | 168 of 162, 75.8% | The four others get worse, 90.5%. |
| The test inside a `for (;;)` | 168 of 162, 75.8% | As above. |
| `VirtualSpeechEvent` with a negative enumerator, so that it is signed | 168 of 162 | No change. |
| 4,000 functions with loops before it in the unit | 168 of 162 | No change, so its place in the unit is not the cause. |

What is different about these two is not known. A template of its own for them would be a guess that nothing
else in the pool supports: their constructors, destructors, Unload and IsLoaded are the same as the others'.
