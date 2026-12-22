# Commentator::RecapTaggedOut (0x8004ECAC)

A runner was tagged out. The announcer adds a word about the rundown or about the steal that failed.

| Form | Measured result |
| --- | --- |
| `why` starts at 0 and takes `thrower is not the catcher ? 2 : 0` (retained) | 97.88% objdiff, 131 instructions for 132, 88.2% |
| an `if` with `why = 2`; the two values the other way round; the comparison times 2 | the same instructions as the retained form |

The instruction that is missing is in the part that works out `why`. What EA wrote there is unknown.
