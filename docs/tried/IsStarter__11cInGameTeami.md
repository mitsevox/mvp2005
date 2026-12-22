# cInGameTeam::IsStarter

GV4E69-rev0, 0x80097318, pinned ProDG profile for `database_all.cpp`. IsLongReliever, IsMiddleReliever,
IsSetupMan and IsCloser are the same code on the four other lists.

Retail runs the first comparison before the loop, reads the count and the list's address again on
every pass, and sets the result to 0 at the top and to 1 after the loop. ProDG moves those reads out
of the loop in every form below. The best form is the last but one, and it does worse on the other
four lists. Scores are instruction likeness, IsStarter then IsLongReliever; retail has 26 instructions
in both.

| Form | Result |
| --- | --- |
| `IsInList` with a return in the loop (committed) | 40.0%, 19 instructions; 34.8%, 20 |
| `found = 1; break;` | 12.8%, 21; 24.5%, 23 |
| `found` in the loop's condition, before or after the count | 51.1%, 21; 29.2%, 22 |
| `found` assigned the comparison | 8.3%, 22; 16.0%, 24 |
| An endless loop with two returns | 45.5%, 18; 40.0%, 19 |
| A `while` that skips the others, then a test of the index | 32.0%, 24; 26.9%, 26 |
| A `do` loop with the count tested at its top | 46.5%, 17; 40.9%, 18 |
| `unsigned char` index with a return | 26.7%, 19; 21.7%, 20 |
| `unsigned char` index with `found` | 12.8%, 21; 16.3%, 23 |
| `found = 1` and the index moved to the end | 59.6%, 21; 25.0%, 22 |
| `goto` past the loop, only as a test | 52.2%, 20; 29.8%, 21 |
