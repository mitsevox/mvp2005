# RestoreBatter at 0x80180A34

The target moves the side and the player ID into the argument registers of `GetPlayerByID`
before it tests the ID; ours moves them after the test. Everything after the call agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Side and batter set to 0 and then changed by a test (in the source) | 73 / 73 | 91.8% |
| Side and ID copied to locals before the test | 73 / 73 | 91.8% |
| Side as a `TeamSide` | 73 / 73 | 91.8% |
| ID tested with `> 0` | 73 / 73 | 91.8% |
| Side from the roster's `GetBattingSide()`, after the batter | 73 / 73 | 91.8% |
| Side from the roster's `GetBattingSide()`, before the batter | 73 / 73 | 90.4% |
| Batter declared after the side | 73 / 73 | 90.4% |
| Early return when there is no ID | 73 / 73 | 90.4% |
| Lookup in an inline helper that returns one local | 73 / 73 | 90.4% |
| Side from a conditional expression | 73 / 73 | 89.0% |
| Side as a `bool` | 73 / 73 | 89.0% |
| Lookup in an inline helper with two returns | 74 / 73 | 81.6% |
| The same, called after the batter is set to 0 | 73 / 73 | 91.8% |
| Batter from a conditional expression | 74 / 73 | 81.6% |
| Batter set to 0 in an else | 74 / 73 | 81.6% |
| One test for no batter or the same batter | 72 / 73 | 81.4% |

`ai_all.cpp` remains `NonMatching` and links the original code.
