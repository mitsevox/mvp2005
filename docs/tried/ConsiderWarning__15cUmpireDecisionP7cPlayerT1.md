# ConsiderWarning at 0x801B9A18

The target reads the game state from the backend again before it adds up the second team's runs, and
keeps two copies of the inning, one for the test against 5 and one for the chance. It also works out
the close game flag without a branch for the lower limit.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Nested tests, lead from an inline that takes the game's data | 145 / 145 | 93.8% |
| Nested tests, second team's runs read through a reference to the game's data | 145 / 145 | 93.1% |
| Nested tests, inning in a local for the chance and read again for the test | 144 / 145 | 87.2% |
| One condition for a close and late game (in the source) | 145 / 145 | 88.3% |
| State of the second team read through the scene, nested tests | 146 / 145 | 88.0% |
| Second local for the inning in the chance, nested tests | 144 / 145 | 87.2% |
| Nested tests: late, then close | 143 / 145 | 84.7% |
| Nested tests, lead from an inline | 143 / 145 | 84.7% |
| Nested tests, teams from `GetTeam` | 143 / 145 | 84.7% |
| Nested tests, inning as an `unsigned char` | 143 / 145 | 84.7% |
| Nested tests, no local for the inning | 144 / 145 | 84.4% |
| Flag set to the value of the test of the lead | 143 / 145 | 79.9% |
| Late and close test in an inline that returns 1 or 0 | 142 / 145 | 79.4% |
| Inning read after the lead | 144 / 145 | 78.2% |
| Flags cleared before the inning is read | 143 / 145 | 77.8% |
| Both flags set by one inline | 152 / 145 | 57.9% |

The nested tests give the target's flag without the branch, and still lack the second read and the
second copy, so the one condition stays. `ai_all.cpp` remains `NonMatching` and links the original code.
