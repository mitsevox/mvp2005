# PlayerNames::FindPlayers (0x80064594)

Makes the list of the names that the players on both teams have in the recordings, each once, in order.

| Form | Measured result |
| --- | --- |
| `teams`, `other = &teams[1]` and both ids read through them (retained) | 97.63% objdiff, 106 instructions for 106, 90.6% |
| the second id read as `teams[1].GetTeamID()` or `(teams + 1)->GetTeamID()`, with `other` set before or after it, or only in the second loop | 106 for 106, 90.6% |
| `other` taken from the game's state on its own, or a local for the first team too | 106 for 106, 90.6% |
| `numTeams` declared after the teams | 106 for 106, 90.6% |
| the row passed as an unsigned char, or the rating read without `GetPlayerRating` | 106 for 106, 90.6% |
| `GetTeam(side)` for the two teams | 106 for 106, 85.8% |
| one `int i` for all loops | 106 for 106, 83.0% |
| no `other`, `teams[1]` everywhere | 105 for 106, 74.9% |
| the two teams in an array of pointers | 108 for 106, 62.6% |

The target reads the second team's id at +0xFFC of the first team, and works out the address of the second
team (+0xE64) for the later loop only. The retained form reads the id through that address. Two registers
trade places besides.
