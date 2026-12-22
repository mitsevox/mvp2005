# cLivePlayAI::FindNearestOtherFielder (0x801EAAE0, GV4E69-rev0)

The source gives the target's 59 instructions but for one. The target clears the skip flag and then copies it into the
inner loop's counter (`mr r10,r8` at 0x801EAB40); the source clears the counter with a second `li`. Scores are instruction
similarity against the target, from compiling the whole unit with each form on 2026-12-22.

| Form | Score |
| --- | --- |
| A bool flag, then the loop (in the source) | 98.3% |
| The flag as an int, with 0 and 1 | 98.3% |
| The counter declared before the flag, or both declared outside the outer loop | 98.3% |
| The counter started from the flag, or both set in one chained assignment | 98.3% |
| `continue` when the flag is set | 98.3% |
| The two slots compared the other way round | 96.6% |
| No flag: the counter compared with the count after the loop | 84.7% |
| The rank's slot in a local, or the search in an inline that returns the flag | 77.6% |
| The flag tested in the loop's condition, no `break` | 57.1% |
| The search in an inline that returns from the loop | 53.4% |
