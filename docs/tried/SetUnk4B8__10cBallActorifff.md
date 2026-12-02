# cBallActor::SetUnk4B8 (GV4E69-rev0)

Retail inserts the low bit of the integer input into flag bit 23 and stores
the three float components. The callers at 0x801CF35C and 0x801CFBAC use 0
and 1 respectively. The three values use the normal COORD3 fields.

- Explicit low-bit mask and ordinary component stores use 17 instructions
  against 15, 62.5% alike in `trial.py` and 68.6% in objdiff.
- A Boolean argument and component stores also used 17 instructions
  (62.5% alike). The integer already leaves the retail low-bit operation
  explicit, including for values outside the two observed caller cases.

The target uses one bit-insert instruction and stores z, x, then y. The
reconstruction retains the established flag word representation and uses
separate Boolean-mask operations and a different store schedule.
