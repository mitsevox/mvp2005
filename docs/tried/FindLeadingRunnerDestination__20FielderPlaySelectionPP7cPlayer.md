# `FindLeadingRunnerDestination__20FielderPlaySelectionPP7cPlayer`

GV4E69-rev0, pinned ProDG 3.9.3 with the existing `fielder_all` profile.
The retained comparison source scores 93.93617% in objdiff.

| Source form | Instruction similarity |
| --- | ---: |
| Return the known target base plus one when the target base is at most 2 | 92.47% (46 instructions, target 47) |
| Return -1 above base 2 and increment in the else branch | 92.47% (46 instructions) |
| Increment the local base in the qualifying branch and return it | 92.47% (46 instructions) |
| Update a local base with either -1 or the increment, then return it | 91.49% (47 instructions) |
| Use the state member directly for the test and returned expression | 92.47% (46 instructions) |

The runner walk, player output, and alternate destination call agree. The
retained form calculates the increment before its conditional branch.
Retail branches first and calculates the increment in the valid-base arm.
