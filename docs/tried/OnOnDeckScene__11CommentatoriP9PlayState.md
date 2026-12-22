# Commentator::OnOnDeckScene (0x80053220)

The scripts show the batter on deck. The announcer says why that batter matters, and what the game needs from
them.

| Form | Measured result |
| --- | --- |
| cases 13 and 14 share one `break` (retained) | 97.41% objdiff, 94 instructions for 96, 73.7% |
| a `break` of its own for each of them, the cases in other orders, and stores of 0 in one of them | at most 76.3% |

The target has a separate label for 13 and for 14, so the two cases differed in something that the compiler
removed. What it was is unknown.
