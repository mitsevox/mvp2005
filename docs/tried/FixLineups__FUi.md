# FixLineups (0x80562E34)

Fills every open place in the lineups, the rotation and the bullpen of a team. Exact since 2026-12-27
through one labelled fake match, a pointer that moves to its place in `starters`. EA's own form is still open. The
loop that adds a starter copies the rotation into `starters`, calls `AddStarter`, and passes `starters` to
`RestoreRotation`. Our compiler finds that both uses have the same address and keeps it in a saved register from the
copy on. The target works it out twice, `addi r9,r1,8` in the copy loop and `addi r5,r1,8` for the call, and so it
saves r27 to r31, where ours saves r26 to r31. The percentages are from trial.py, except the first row's objdiff
figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `starters[i] = manager->GetStarter(team, i);`, the best plausible form | 97.4% objdiff; 95.4%, 195 instructions. |
| The starter in a local, then a pointer set to `starters`, moved by `i` and written through, `*(place += i) = starter` (used, `// FAKEMATCH:`) | Identical. |
| The same with the pointer set to `starters + i` at once | 95.4%, 195 instructions. |
| The same without the local, the call on the right of the pointer | 94.4%, 195 instructions. |
| The outer loop as `while (CountStarters < 5)`, or with `if (...) break;` first | 91.8%, 195 instructions. The test of the loop moves to its end, and the target has it at the start. |
| The outer loop as a goto | 95.4%, 195 instructions. |
| The outer loop as a do loop with a flag | 84.3%, 199 instructions. |
| The copy as a while loop or as a do loop | 95.4%, 195 instructions. |
| The copy as a goto | 88.9%, 194 instructions. |
| The copy with its test in the loop and an else that breaks | 89.8%, 197 instructions. |
| The copy in an inline function | 88.9%, 194 instructions. |
| The whole body in an inline function | 95.4%, 195 instructions. |
| The whole body in an inline function that returns whether there was a place to fill | 86.8%, 199 instructions. |
| `starters` declared at the top of the function, or `i` before its loop | 95.4%, 195 instructions. |
| `starters` in a struct, or `&starters[0]` for the call | 95.4%, 195 instructions. |
| A local for the next starter | 95.4%, 195 instructions. |
| The loop over the positions from the catcher on, without the test for the pitcher | 85.1%, 193 instructions. |
| `starters[i]` by a conditional expression with the same call on both sides | 90.5%, 196 instructions. The two addresses are there, and a compare is left over. |
| A flag set in the copy loop when a place is empty, which nothing reads | 95.4%, 195 instructions. The test is gone before the addresses are joined. |
| An empty `do { } while (0)`, as a removed debug macro leaves one, in the copy or behind it | 95.4%, 195 instructions; no place in the function gives more. |

A label between the copy and the call to `AddStarter` would keep the compiler from joining the two addresses. None of
the plausible forms above leaves one there. The rows below the first four were measured with the first form.
