# VP6 motion vector probability updates

Target `GV4E69-rev0`, `VP6_ConfigureMvEntropyDecoder` at `0x8039CE88`, 116 instructions. The retained source has 116 as well, with 62.9% of them in place. It reads the two flags of each component first, then the short trees and the long bits in passes of their own. Unchanged probabilities stay in the playback state.

What is left: the original keeps every instruction in its own basic block (nothing moves across the calls and branches) and forms the odds' address as (component * 17 + table) + 2. The compiler moves the pointer step and the address of the probability across the branch, which also changes the registers of the two counters.

| Form | Instructions | Alike |
| --- | --- | --- |
| Doubled probability in an unsigned int, stored, then its low byte tested against zero (retained) | 116 | 62.9% |
| Stored first and the field tested | 116 | 62.9% |
| Row pointer to the component's odds, or the bit number after the constant in the index | 116 | 62.9% or less |
| `++` or `+= 1` on a zero probability | 117 | 69.5% |
| Conditional expression for the zero case | 125 | 54.8% |
| Inline helper that updates one probability, by value or through a pointer | - | below 53% |
| Probability held in an unsigned byte | - | the store masks it first and compares separately |

The zero test wrapped in `do { } while (0)` reaches 85.3%, because the loop note stops the moves. That is a trick and not a reading of the code, so it is not used. It does show that something in EA's source had the same effect on the compiler.
