# cBatterAI::ReadSwingModeInput (0x801C4A54)

Control `0xB8` takes priority. Only the `0xB9` path can set the second output,
when ball state 2 passes the check against 0.08 seconds. A failed input check
leaves both outputs untouched.

| Form | GV4E69-rev0 result |
| --- | --- |
| Direct controller and ball branches | 89.041664% objdiff. |
| Set the result before reading the ball timing | 80.0% alike in the instruction trial, 47 instructions against 48. |
| Select the mode first and use early returns for the two output stores | 49.4845% alike in the instruction trial, 49 instructions against 48. |
| Check the default alternate case before the timed case | 61.0526% alike in the instruction trial, 47 instructions against 48. |

The target shares the final mode-only store between the primary control and
the default alternate case. The direct source emits that store separately.
The negated time comparison retains the target's unordered path as well.

Exact (100% objdiff) with `found = 1;` as the last statement of each arm, after the stores through the
two pointers, and one return at the end.
