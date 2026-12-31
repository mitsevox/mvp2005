# FnRawStateChan::EvalState (0x803BE2E0)

Finds the key at or before a time, from the key found last, and unpacks its state. Exact since 2026-12-31 through
one labelled fake match, a copy of the key in the backward search. EA's own form is still open. That search
compares the time with the bits of the key's address (stw and lfs at stack +8), so it practically always stops at
its first key. The target keeps the key in a second register from before the test to the Decode call.

The percentages are from trial.py. In the first ten rows StateKey is a class with one pointer, as in the source.

| C++ form | GV4E69-rev0 |
| --- | --- |
| GetKey makes a StateKey and returns it, no copy in the loop | 121 instructions of 120, 92.9%. |
| The state's address in a local before the test | 124 instructions, 92.6%. |
| GetKey returns the sum, no copy in the loop | 120 instructions, 90.0%. |
| The backward search adds up GetKeys() and the offset itself, in one or two statements | 120 instructions, 90.0%. |
| A StateKey declared in the loop | 120 instructions, 90.0%. |
| The key's time, or the state's address after the test, in a local | 120 instructions, 90.0%. |
| The key's own time, not its address | 118 instructions, 84.0%. |
| mKeySize read directly | 119 instructions, 82.0%. |
| A copy constructor for StateKey | 127 instructions, 41.3%. |
| `StateKey found = key;` before the test, `found` given to Decode (used, `// FAKEMATCH:`) | Identical, 120 instructions. |
| Plain pointers in place of StateKey, with or without the copy | 120 instructions, 90.0%. |
