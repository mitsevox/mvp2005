# cSubstitutionMgr::ShouldKeepActivePitcher (0x801B3E48)

Whether the pitcher in the game stays in. The target turns the sign of the lead after the call
that follows it, and here it happens before.

**In the source: a labelled fake match, identical.** `do { } while (0)` before the turn of the sign: the
compiler moves nothing across it. No instruction of the target speaks for it, so EA's own form is still
wanted. What else was tried:

| Form | GV4E69-rev0 result |
| --- | --- |
| One `limit` used for both limits | 97.96% objdiff, 99.0% in the trial compare. |
| A second local for the run limit, turned in the comparison | 90.3% in the trial compare, 97 instructions of 98. The sign then turns at the right place, but the early limit loses its register. |
| The same with a call for each early limit | 83.0% in the trial compare, 102 instructions of 98. |

An empty inline function in the place of the empty loop changes nothing.
