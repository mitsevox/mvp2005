# Kind-13 alternate movement

The setter at `0x80298E9C` saves the alternate player and option. It copies the
player's active request destination when present. A direct `COORD3` assignment
scores 76.45946% in GV4E69-rev0. Retail copies the same vector through its stack
frame. The focused instruction comparison emitted 31 of the target's 37
instructions with the direct assignment. A named intermediate retained the
stack copy but still scheduled the word loads and stores differently.

The predicate at `0x80299834` compares two goals for the same alternate player.
The option words must agree unless the current goal's +0x64 state is set. It
compares squared X/Z separation to 14400.0f. The version using the unity
object's existing vector helpers scores 77.5%. It produces a 56-byte frame and
57 instructions against retail's 56. The guards agree, with differences in the
aggregate copies and float scheduling.

Both bodies stay as comparison source in the `NonMatching` animation object.
