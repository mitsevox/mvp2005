# Command-list reset at 0x8025933C

The reset stores the private owner and clears one command for each active slot
from 9 through 12. Each entry discards the previous action and target, drops
the player pointer and restores the initial movement states.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Loop with explicit state and field assignments, and copy of the common zero coordinate | 51.363636% objdiff, 44 instructions against 44. Retail interleaves the two state immediates with the early stores and writes the leading word last. The recovered body schedules those stores differently. |

The unit remains `NonMatching` and the verified build uses the original body.

Exact (100% objdiff) with the clearing moved to an inline `cRunnerCommand::Clear`, its last three stores in the order runner, leading word, last word.
