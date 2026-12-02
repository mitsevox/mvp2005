# EnableFlag13__14cMovementGoal4 (0x8028EEF4)

The action option is written at +0x60 and enables bit 13 of the embedded movement requests. The
chained bitfield assignment emits seven instructions versus eight, using `ori` where retail
reuses the constant in `rlwimi`. Incrementally setting the two values, making the enable value an
int local, and rereading the first field all retain the same operation and produce no match.

The submitted source measures 52.375% in GV4E69-rev0 objdiff and remains in the
NonMatching `animation_all` object.
