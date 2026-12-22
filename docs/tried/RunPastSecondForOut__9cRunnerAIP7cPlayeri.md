# Forced runner carried past second at 0x802574DC

A runner already heading for a base goes to the dugout once their flag is set. Any other runner gets a move goal to second, a 0.2 second wait and, with the flag set, the dugout actions. Every path returns 1.

| C++ form | GV4E69-rev0 |
| --- | --- |
| A `running` flag from the animation test, then the move goal's mode, and separate `actions` and `action` pointers | 97.53077% objdiff, 129 instructions against 130. The target keeps a copy of the pooled actions in r31 beside r25, and its first branch goes to the test of the flag; here the copy is merged and the branch skips the test. |
| The flag as an int, or the two tests joined in one inline | The first branch still skips the test. |
| A store to `action` after its last use | The copy in r31 appears, but the store has no meaning, so it is not used. |
| One `actions` pointer shared by both branches | Register allocation moves closer to the target; the copy is still merged. |

Exact (100% objdiff) with one `actions` pointer above both branches, set to 0 where it is declared, and `actions = action = TakePooledActions(...)` in each arm. Without the 0 the first branch skips the flag test, 99.2% in trial.py.
