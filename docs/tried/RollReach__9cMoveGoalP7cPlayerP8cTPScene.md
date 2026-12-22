# RollReach__9cMoveGoalP7cPlayerP8cTPScene (0x8028D0EC)

Retail converts the ball's holder to its player context, derives an affine threshold from the
returned player's +0x540 float, then compares an unsigned random draw normalized by 1,000,000.
The existing +0xA8 flag records that the roll has been considered even when the ball has no holder.

The first direct expression used the same 69 instructions as retail but put the 1.0f scale before the
scene accessor and differed in the threshold expression's scheduling (69.6% normalized instruction
sequence similarity). Saving the generator before setting the scale raises that sequence comparison
to 81.2%. The submitted form still chooses a 0x28-byte frame instead of 0x30, with the scale at
+0xC instead of +0x10 and different scheduling of the random call arguments. The captured path,
line, float values and unsigned conversion are retained.

The submitted source measures 93.840576% in GV4E69-rev0 objdiff and remains in the
NonMatching `animation_all` object.
