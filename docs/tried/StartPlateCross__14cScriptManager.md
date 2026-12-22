# cScriptManager::StartPlateCross

Target `0x801609EC`, 256 instructions. The function shows the hitter of a home run crossing the
plate. As committed, objdiff gives 99.92%: the first of the two sums of runs has its inning in r0
and the address of the line score in r9, where the target has them in r9 and r11. The second sum
is identical, and so is everything else.

The target's first form appears wherever `GetRuns` is called on a team the expression itself finds
(`IsGameOver`, `GetCloseGameTier`), and ours wherever it is called on a team in a local
(`cBackend::OnNewPitcher`, `cAIManager::ShouldCPUArgue`). Here the team is used again after the
sums, for its key.

Scores are the share of identical instructions, over the whole function.

| Source form | Instructions | Alike |
| --- | --- | --- |
| Team in a local, from the game's state (committed) | 256 | 98.83% |
| Team in a local, state in a local too | 256 | 98.83% |
| Team as a reference, a const pointer or a pointer assigned after its declaration | 256 | 98.83% |
| Team in a local from an inline `cBackend::GetTeam`, or one more inline layer | 256 | 98.83% |
| Both teams in locals | 256 | 90.23% |
| Team written out each time | 257 | 84.60% |
| Team in a local declared after the sums | 257 | 84.60% |
| The key read before the second sum | 257 | 85.38% |
| One local for the difference of the scores | 255 | 84.93% |
| `cInGameState::GetRuns(side)` for both sums | 256 | 90.23% |
| The test in an inline helper that takes the team and the scores | 260 | 87.21% |
| `int score = (team = game->GetTeam(side))->GetRuns();` with the inline `cBackend::GetTeam` | 256 | 100% |

The last form is not used: nothing but the bytes speaks for an assignment inside that expression.
