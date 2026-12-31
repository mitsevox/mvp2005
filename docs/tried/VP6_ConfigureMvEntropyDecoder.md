# VP6 motion vector probability updates

Target `GV4E69-rev0`, `VP6_ConfigureMvEntropyDecoder` at `0x8039CE88`, 116 instructions. Exact since 2026-12-31 through one labelled fake match, a test at the end that is never true. EA's own form is still open. The percentages are from trial.py.

The function reads the two flags of each component first, then the short trees and the long bits in passes of their own. Unchanged probabilities stay in the playback state. The original moves nothing across the calls and branches and forms the odds' address as (component * 17 + table) + 2. In the plain forms the compiler moves the pointer step and the address of the probability across the branch, which also changes the registers of the two counters.

| Form | Instructions | Alike |
| --- | --- | --- |
| Doubled probability in an unsigned int, stored, then its low byte tested against zero | 116 | 62.9% |
| Stored first and the field tested, the odds indexed by the bit's number plus 2 or 9 | 116 | 62.9% |
| Row pointer to the component's odds, or the bit number after the constant in the index | 116 | 62.9% or less |
| `++` or `+= 1` on a zero probability | 117 | 69.5% |
| Conditional expression for the zero case | 125 | 54.8% |
| Inline helper that updates one probability, by value or through a pointer | - | below 53% |
| Probability held in an unsigned byte | - | the store masks it first and compares separately |
| Stored first and the field tested, a place in the row that counts up from 2 and from 9 | 116 | 91.4% |
| The same with `if (update * 2 & 1) update = 0;` at the end (used, `// FAKEMATCH:`) | 116 | exact |
| The first form with its zero test in `do { } while (0)` | 116 | 85.3% |
