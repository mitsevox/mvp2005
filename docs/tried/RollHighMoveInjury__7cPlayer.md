# RollHighMoveInjury at 0x8025147C

The kept form preserves both eligibility checks, the scoped random call with
its retail path and line, and the odds multiplier and override words. The retail
body saves the base odds in f31 across the tuning getter. The trial spills that
value to a stack slot, shifting the frame and scheduling for the roll.

| Source form | Trial instructions | Trial similarity | Full-unit objdiff |
| --- | ---: | ---: | ---: |
| Named odds multiplied after the tuning getter | 73 / 74 | 66.7% | 91.47298% |
