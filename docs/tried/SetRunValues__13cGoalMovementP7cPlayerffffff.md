# cGoalMovement::SetRunValues (0x80296030)

**168 of 168 instructions, 99.4% alike (trial.py), 98.8% in the report, 2026-12-22, animation lane.**
The load of the second heading for `AngleBetween` from the stack (`lfs f13,20(r1)`) stands before the
`addi r9,r9,8` next to it in ours and after it in the target.

No change:

- `turn` declared and then set, or const.

Worse:

- `rate` at the top: 168, 63.7%; before `turn`: 168, 91.7%; declared before `turn` and set after it:
  168, 94.6%; set to -1 in an else: 168, 94.0%; an early return of -1: 168, 95.8%.
- `turn` at the top: 171, 63.7%; worked out first of all: 169, 51.0%; before the speed is stored:
  168, 85.7%; without the local: 166, 76.6%.
- The two headings of `AngleBetween` the other way round: 168, 98.8%.
- Without `run`: 166, 89.8%. Without `slowRate`: 166, 94.0%.
- MIN of MAX for `CLAMP`: 170, 96.4%.
