# cDefSubstitutionMgr::HasToughBatterComingUp (0x801ADDFC)

Looks through the next batters for one the pitcher should not face. The target sets the
constant argument of the second call before it copies the other one. Here the two are the other
way round.

| Form | GV4E69-rev0 result |
| --- | --- |
| A loop over the coming batters | 97.53% objdiff, 98.8% in the trial compare. |
| `!isBatting` written in six other ways in either call, or in a local | At most 98.8% in the trial compare. |

An emptied message, `do { } while (0)`, after the first `GetUpcomingBatter` is identical: the compiler
moves nothing across it. It was not taken (Hostile review of #503): no instruction of the target is its own. An empty
inline function there changes nothing.
