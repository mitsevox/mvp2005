# VP6_CreateQuantizer

Retail GV4E69-rev0, 0x80396DF0. Trials used the configured VP6 ProDG 3.9.3 `-O2` profile and normalized instruction comparison against the split retail symbol.

| Source form | Trial result |
| --- | --- |
| Initialize the pointer to null before allocation, with a nested success branch | 92.59%, 27 instructions against 27. The compiler emits a CR1 clear for the memset call and omits the target's immediate null result before the branch. |
| Initialize the pointer to null before allocation and return null early | 90.91%, 28 against 27. The target's branch and immediate null result appear, with an extra CR1 clear before memset. |
| Initialize directly from allocation and return null early | 86.79%, 26 against 27. The compiler omits the initial null store and emits the CR1 clear. |

The submitted form initializes the pointer from the allocation, cleans up if creating either aligned table fails, and returns the resulting pointer. The earlier profile measurement in `docs/compiler.md` records an exact scratch form. The checked-in source leaves the initial store and memset call sequence unresolved. The final objdiff report scores the function at 88.44444%.
