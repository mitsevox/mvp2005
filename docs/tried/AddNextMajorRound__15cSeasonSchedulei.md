# AddNextMajorRound (0x80569228)

Adds the games of the next major league playoff round once the round before it is decided. One instruction of 259 is
missing. The function adds up where each round ends. The target copies the end of the division series to r0 before it
adds the games of the league series, `mr r0,r25` and `add r30,r0,r11`. Our compiler adds to r25 itself, so the loads
of the three lengths sit in other registers and the two halves of the start time are stored in the other order.
Everything after the sums is the same. The percentages are from trial.py, except the first row's objdiff figure.

In the table, "ends" are `divisionEnd`, `leagueEnd` and `worldEnd`, and "starts" are the first games of the second
division series, `secondSeries` and `worldSeries`.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The committed form | 97.7% objdiff; 91.7%, 258 instructions. |
| A local for the first series beside `divisionEnd`, each worked out from the member, or one from the other | 91.7%, 258 instructions. |
| The same with the starts before the ends, between them or after them (8 orders), and with either local in the calls that follow | 91.7%, 258 instructions. |
| The ends or the starts as `int` | 91.7%, 258 instructions. |
| Any of the locals `const` (19 forms) | 91.7%, 258 instructions. |
| Locals for the number of games of each round | 91.7%, 258 instructions. |
| One running sum, copied to each end | 91.7%, 258 instructions. |
| `leagueEnd = divisionEnd; leagueEnd += mLeagueSeriesGames * 2;` and `worldEnd` the same way | 93.1%, 259 instructions. The copy goes to `worldEnd`, not to `leagueEnd`. |
| The three ends set in one chain of assignments | 93.1%, 259 instructions. |
| `worldSeries` holding `divisionEnd` first | 87.9%, 260 instructions; 90.3%, 259 instructions when it is a copy of `divisionEnd`. |
| `leagueEnd` added to the local that later swaps the two teams | 94.2%, 259 instructions. The copy is there, in r4, and stays in the wrong place. No programmer would share that local. |
| `leagueEnd` as `(mDivisionSeriesGames * 2 + mLeagueSeriesGames) * 2` | 94.2%, 259 instructions. |
| An empty `do { } while (0)`, as a removed debug macro leaves one, before `worldEnd` | 92.8%, 258 instructions; no other place gives more. |
| The starts in an array | 70.6%, 271 instructions. |
| `firstDay` with `?:` instead of the if and else | 90.3%, 257 instructions. |

On 2026-12-27 fake matches were tried too, about 280,000 forms: a copy of one end or start that is set again later,
tests that do nothing, the start time or a member stored back into itself or set twice, or a pointer that nothing
reads, in every place among the sums. Plain forms were tried again too, about 50,000: inline functions for the ends
and starts, sums such as `(mDivisionSeriesGames * 2 + mLeagueSeriesGames) * 2` in each of them, and a maximum by
value or by reference for `firstDay`. None is identical. Each difference goes away in some of the fake ones, but
not all in one, and the closest already stack several such lines, which is more than docs/fidelity.md allows.
