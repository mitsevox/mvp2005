# calcFIRCoeffs (GV4E69-rev0)

Works out the five weights of the FIR filter for a low, high or band pass, with a Hamming window over them.

Exact through a labelled fake match. Percentages are from `tools/match/trial.py`; the target has 234 instructions.

| Form | Result |
| --- | --- |
| Committed: a test of the taps that is always true, and an empty loop before the change of sign, both labelled | identical |
| The change of sign in a `do { } while (0)` macro in the place of the empty loop | identical, but the macro is invented |
| Committed form without the empty loop, or with it behind the change of sign | 97.9%, 234 instructions |
| `taps & 1` as the test | 98.1%, 239 instructions |
| The test without its `else` | 98.5%, 233 instructions |
| Without the test | 67.8%, 235 instructions |
| Without the test and without the empty loop, the best plain form | 66.1%, 235 instructions |
| The first version: also pi / 4 written in both calls of `SNDI_cos`, and the odd weights in the first arm | 61.5%, 234 instructions |

The target makes the address of the middle weight in each case of the switch and again behind the loops. In the plain forms
GCC makes a part of it before the switch and carries it into the loops, so the saved registers move by one. Compiling the file
with -fno-gcse did not give the target's code either, so it is not a flag that the file needs.
