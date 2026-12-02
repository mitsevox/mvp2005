# SetDestination__13cGoalMovementG6COORD3 (0x8028F45C)

The receiver uses the same field offsets and target instruction sequence as the existing
`cMoveGoal::SetDestination` at 0x8028B194. The direct aggregate assignment emits 14 instructions
versus 23, skipping the intermediate stack transfer. Taking a const reference to the argument
has the same sequence. A named flat point copy uses 21 instructions, still forwards two registers
and reaches 31.8% sequence similarity versus 37.8% for direct assignment. The submitted form
uses standard by-value COORD3 and projects the y component before saving the destination.

The submitted source measures 46.695652% in GV4E69-rev0 objdiff and remains in the
NonMatching `animation_all` object.
