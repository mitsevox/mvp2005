# SNDAEMSI_timerupdate (GV4E69-rev0)

The body increments the skipped-tick byte while AEMS is synchronizing the stream. Otherwise it reads the next timer client before dispatching the current callback, so it can advance if the client unlinks itself. The imported AEMS declarations give the client layout and the stack head.

| Form | Measurement |
| --- | --- |
| Walk the existing CListDStack and cache each node's successor before invoking the void callback | 56.17% objdiff. `tools/match/trial.py` reports 29 versus 30 instructions and 33.9% instruction similarity. |

The target saves r20 through r31 and preserves the link register around the callback inside the loop. The C build saves the link register in its prologue and keeps the successor in r31. The function stays NonMatching.
