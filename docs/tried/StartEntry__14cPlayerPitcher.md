# cPlayerPitcher::StartEntry (0x802531FC)

Saves the inning a pitcher comes in. Exact since 2026-12-27 through one labelled fake match, a value
that nothing reads. EA's own form is still open. The plain forms give the same nine instructions in
the same order, but the zero for the counter is in r10 in the target and in r11 there: 77.8% in the
trial comparison, 98.89% in the report.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| the inning first, then the counter | 9 / 9 | 77.8% |
| the inning in an int or unsigned char local, then the counter, then the store | 9 / 9 | 77.8%, same code |
| the inning through a GetInning or GetState inline, or a SetEntryInning setter | 9 / 9 | 77.8%, same code |
| more locals and orders of the statements | 9 / 9 | at most 77.8%, same register |
| the inning through an inline of the back end, by value, reference or pointer; both stores in one setter; the counter cleared by an inline | 9 / 9 | 77.8%, same code |
| the player or the inning tested first | 12 to 13 / 9 | at most 54.5% |
| the counter first | 9 / 9 | 77.8%, but the zero and its store move to the top |
| a local for the scene, game, roster or roster state, counter first | 9 / 9 | 77.8%, the zero in r0 and its store too early |
| a copy of the roster state | 35 / 9 | 31.8% |
| the inning capped by `Min(inning, 0)`, read twice, for the counter | 9 / 9 | 77.8% |
| SetEntryInning by reference | 12 / 9 | 66.7% |
| removed checks, macros in a `do while`, conditions and helpers around the two stores, about 5,000 forms | 9 / 9 | 77.8% |
| both stores through inlines that take the value by `const int&` | 12 / 9 | 66.7% |
| an unread value from one of the two fields after the stores, or `Max` of the two | 9 / 9 | 77.8% |
| an unread value from both fields after the stores: the larger of the two (used, `// FAKEMATCH:`), or `bool b = mEntryInning - mEntryLead > 0;` | 9 / 9 | identical |
| their difference in an int, and a bool that tests the int | 9 / 9 | 77.8% |

Nothing in the binary shows that EA's function works such a value out.
