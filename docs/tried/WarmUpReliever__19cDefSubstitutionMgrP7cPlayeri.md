# cDefSubstitutionMgr::WarmUpReliever (0x801AC258)

Decides who joins the bullpen and who has to leave it. The target tests flags that are never
set and keeps the code behind them: a call to Random with line 673 that no path reaches. GCC
drops one test of a flag that is known to be false, so EA's code hid it better than a plain
debug switch does.

| Form | GV4E69-rev0 result |
| --- | --- |
| `canVisit`, one flag that is never set | 66.38% objdiff, 200 instructions of 207. |
| `if (false && ...)` | 41.9% in the trial compare, 146 of 207 alike. |
| Four flags, each set only when the one before it is | 100%, but nobody would write it. Not used. |

Open: what fed the flags. The code after them is a chance roll on the pitch count, as for a mound visit.
