# cGoalMovement::StopWrongStart (0x802908FC)

**159 of 159 instructions, 99.4% alike (trial.py), 98.7% in the report, 2026-12-22, animation lane.**
The two instructions that hand the animation and 0 to `StartState` stand the other way round: the
target has the animation first (0x80290B3C), ours the 0.

No change:

- `animation` as an `int`, or declared first, before `node`, before `next` or after `found`.
- `latest` declared after `found`; `found` declared first, as a `bool` or as an `unsigned int`.
- 0 as an `int` or a `double`; the last argument as `false`; `mKindId` in a local.

Worse:

- One result variable: 159, 85.5%. The angle tested the other way with an early return: 160, 89.0%.
- `time` at the top: 161, 75.6%. `turn` at the top: 162, 80.4%.
- `found` set to 0 at the top and no default: 158, 83.9%. `animation` not set first: 158, 82.0%.
- `latest` as a number: 156, 45.7%; as a const: 160, 95.3%.
- The node read again for `StartState`: 159, 89.3%. `mUnk0C` set before it: 159, 91.2%.
- The start 0 as a local: 160, 95.9%.
- Without `heading`: 157, 69.0%; without `wayHeading`: 157, 79.7%; without `turn`: 157, 90.5%.
- The two next animations tested in the other order: 159, 96.9%.
