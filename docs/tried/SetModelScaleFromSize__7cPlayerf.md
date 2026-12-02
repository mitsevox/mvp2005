# SetModelScaleFromSize at 0x8023DA90

The player keeps the input rounded toward zero in the animation record, uses
that word as an unsigned size, and divides by the shared reference size times
12. It caches the ratio, invalidates the model transform and applies the ratio
to all three scale axes.

| Source form | Trial instructions | Trial similarity | Whole-unit objdiff |
| --- | ---: | ---: | ---: |
| Compute the ratio from the signed animation word and pass a COORD3 to the existing scale setter | 41 / 45 | 20.9% | 10.84% |
| Convert the stored word unsigned, evaluate the tuning call before its getter definition and assign the three scale components | 39 / 45 | 61.9% | 86.02% |

The retained form has the target's unsigned conversion, tuning getter call
and three float stores. The target also homes the three scale components
separately on the stack. The existing scale setter takes a COORD3 reference
and emits integer copies rather than those float homes.
