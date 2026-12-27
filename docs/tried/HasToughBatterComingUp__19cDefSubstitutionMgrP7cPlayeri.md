# cDefSubstitutionMgr::HasToughBatterComingUp (0x801ADDFC)

Looks through the next batters for one the pitcher should not face. The target sets the
constant argument of the second call before it copies the other one. Here the two are the other
way round.

**In the source: a labelled fake match, identical.** `do { } while (0)` after the first
`GetUpcomingBatter`: the compiler moves nothing across it. No instruction of the target speaks for it, so
EA's own form is still wanted. What else was tried:

| Form | GV4E69-rev0 result |
| --- | --- |
| A loop over the coming batters | 97.53% objdiff, 98.8% in the trial compare. |
| `!isBatting` written in six other ways in either call, or in a local | At most 98.8% in the trial compare. |

An empty inline function in the place of the empty loop changes nothing.
