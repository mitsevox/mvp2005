# cRunnerAIPrivate::Update (0x802649B4)

The runners' part of a frame. Exact since 2026-12-27: one variable for both loops in UpdateLeads and in
UpdateFoulBall (its `source-form` row), and one labelled fake match in UpdateReturn, the phase through a
reference. EA's own form of that comparison is still open. The switch and the part after a pitch both compare
the phase with ENDPITCH. The plain forms take the second answer from the first, and the target compares again.

The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| One inline per case, the phase handed to two of them, and empty cases for NONE and COUNT. | 98.735330% objdiff; 64.3%, 938 instructions of 937. |
| The phase in a local before the switch | 64.3%, 938 instructions of 937. |
| `mPhase` read again in UpdateReturn | 64.3%, 938 instructions of 937. |
| `phase != RUNPHASE_ENDPLAY` in UpdateReturn | 64.3%, 938 instructions of 937. |
| The phase in UpdateReturn from a const local, a member function or a switch, about 350 forms | 938 instructions of 937, with `mfcr` and `mtcrf` in each. |
| No case for COUNT | 64.5%, 934 instructions of 937. |
| No case for NONE or COUNT | 64.1%, 932 instructions of 937. |
| The first form, with one `i` for both loops of UpdateLeads and one `runner` for both of UpdateFoulBall | 87.5%, 936 instructions of 937. |
| The same with `const int& now = phase;` in front of the comparison in UpdateReturn (used, `// FAKEMATCH:`) | Identical, 937 instructions. |
| The same with `const int now = phase;` or `int now = phase;` | 87.5%, 936 instructions. |
| The same with a setter `SetUnk0(const int&)` for `mUnk0 = phase` in UpdateReturn, or with `phase == ` a `const int&` | Identical, 937 instructions. |
| That setter in UpdateLeads as well | 85.3%, 938 instructions. |

The two empty cases give the target's order of comparisons.
