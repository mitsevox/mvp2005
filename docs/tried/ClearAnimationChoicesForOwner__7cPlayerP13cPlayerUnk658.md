# ClearAnimationChoicesForOwner at 0x8024140C

Clears the recorded owner when it equals the supplied pointer. For each
occupied slot it clears the choice texture and slot and removes one
reference from the choice record.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| Put the clear and loop inside the owner equality test | 32 / 32 | 93.75% |
| Return early on owner inequality, then clear the owner and loop (retained) | 32 / 32 | 93.75% |

Both forms compile to the same loop. They load zero into a scratch register
after the owner comparison. The target loads zero before the comparison and
reuses the saved register for the loop count after clearing the owner.
Whole-unit objdiff for the retained form is **87.15625%**.
