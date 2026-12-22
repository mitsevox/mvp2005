# CrowdDatabaseReader::ReadReaction (0x8003641C)

The target reads the seven values of a reaction and packs them into four bytes at the end. All 71
instructions are there; the last six of the packing work with the two registers swapped, and the byte
at +1 is stored before the one at +3.

| Form | Measured result |
| --- | --- |
| `CrowdReaction::Set` with bytes as its parameters (retained) | 99.0% objdiff, 71 instructions for 71, 88.7% instruction similarity |
| the other 23 orders of the four stores in `Set` | 71 for 71, 88.7% or 83.1% |
| `combine << 6` first in the sum of `mSound` | 71 for 71, 90.1%, the stores still the wrong way round |
| `kind` first in the sum of `mSound` | 72 for 71, 72.7% |
| no mask for the strength, or one for the other strength too | the same instructions as the retained form |
| `otherKind` first in the sum of `mOtherSound` | the same instructions as the retained form |
| ints as the parameters of `Set` | 69 for 71, 58.6% |

What gives the byte at +1 the register that the compiler hands out first is unknown.
