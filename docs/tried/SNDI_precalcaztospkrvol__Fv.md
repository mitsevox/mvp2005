# SNDI_precalcaztospkrvol (GV4E69-rev0)

Fills the table with the level of each speaker for each of 256 angles.

The committed form scores 91.86% in objdiff and 85.9% in trial.py: 268 instructions for the target's 258. Only the last
loop, which looks for the two speakers beside the angle, is different. GCC keeps the offset of the first speaker and a part of
the rounding of its level from one round to the next, and the target works both out again.

A `while` loop, a local for the next speaker, `continue` for the speakers that do not fit, an inline function for one pair and
locals for the two angles did not change that.
