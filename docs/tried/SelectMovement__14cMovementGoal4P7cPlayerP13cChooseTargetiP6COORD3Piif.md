# SelectMovement__14cMovementGoal4P7cPlayerP13cChooseTargetiP6COORD3Piif (0x8028F178)

The dispatcher's skip path marks the otherwise unmodified target. The other path adjusts the
special selector, copies the three setup words, and forwards the player's movement selection
inputs/outputs to the child. The straightforward if/else and direct member copies produce 32
instructions, the same count as retail, at 87.5% normalized instruction sequence similarity.
The float save and word copy pairs are scheduled differently.

The submitted source measures 86.375% in GV4E69-rev0 objdiff and remains in the
NonMatching `animation_all` object.
