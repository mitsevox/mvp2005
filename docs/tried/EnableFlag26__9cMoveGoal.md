# cMoveGoal::EnableFlag26 (0x8028B308)

Sets bit 26 of the movement goal's +0xA8 word. Retail first copies the incoming goal pointer into
r9. The direct word update emits the same load, mask and store with r3 and measures 78.0% in objdiff
(four instructions against five).

A trial assigning 1 to a one-bit field at the same position also emits those four instructions.
The integer mask keeps the rest of the flags intact and remains the submitted form.
