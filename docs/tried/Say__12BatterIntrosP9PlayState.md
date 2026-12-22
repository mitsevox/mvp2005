# BatterIntros::Say (0x800653F8)

Introduces the batter who is up, with one of the things that they have done in this game when there is one.

| Form | Measured result |
| --- | --- |
| `mBatter = index; mFact = FACT_HITS;` after the line about the hits (retained) | 99.94% objdiff, 193 instructions for 193, 99.0% |
| `mFact = fact` or `mFact = isDone` there; `hasFact` in place of 1 | 193 for 193, 99.0% |
| `fact == FACT_HITS` as a flag of its own, negated, or as a difference; an unsigned `fact` | 193 for 193, 99.0% |
| `isDone` set in another place, `hasFact` declared after it | 193 for 193, 98.4% |
| the two flags declared outside the `if` | 193 for 193, 97.9% |
| the times at bat tested first | 193 for 193, 96.9% |
| the second pick kept in a local of its own | 81.3% |

Three instructions differ. The target stores `mFact` after `mBatter`, from the register that holds `hasFact`,
which is 1 there as `FACT_HITS` is. The retained form stores the register of `fact`, which GCC knows to be 1
too, and stores it first.
