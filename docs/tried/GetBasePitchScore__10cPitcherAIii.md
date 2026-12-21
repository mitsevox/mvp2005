# Read the base selection score for a pitch

The direct `PitchEntry` local scores 75.09091% in the GV4E69-rev0 objdiff report. It calls the same constructor and entry lookup and returns the same `+0x20` float. The compiler saves the parameters and addresses the result differently from the target, which keeps the local's address in a saved register for both calls and the final load.

A pointer alias of the local scored 86.36364% in the report. That alias had no independent use, so the direct object remains in source.

Exact (100% objdiff) with the entry's constructor calling an inline `Reset` that is defined after the class, and the score read through `GetBaseScore()`.
