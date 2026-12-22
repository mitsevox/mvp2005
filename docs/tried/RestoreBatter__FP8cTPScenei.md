# RestoreBatter at 0x80180A34

The target moves the side and the player ID into the argument registers of `GetPlayerByID`
before it tests the ID; ours moves them after the test. Everything after the call agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Side and batter set to 0 and then changed by a test (in the source) | 73 / 73 | 91.8% |
| Side copied to a second local before the test | 73 / 73 | 91.8% |
| Batter declared after the side | 73 / 73 | 90.4% |
| Early return when there is no ID | 73 / 73 | 90.4% |
| Side from a conditional expression | 73 / 73 | 89.0% |
| Side as a `bool` | 73 / 73 | 89.0% |
| Batter from a conditional expression | 74 / 73 | 81.6% |
| Batter set to 0 in an else | 74 / 73 | 81.6% |
| One test for no batter or the same batter | 72 / 73 | 81.4% |

`ai_all.cpp` remains `NonMatching` and links the original code.
