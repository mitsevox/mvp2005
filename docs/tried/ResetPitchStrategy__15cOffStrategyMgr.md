# cOffStrategyMgr::ResetPitchStrategy (GV4E69-rev0)

Before a pitch, the offense discards its previous action and rolls a floating
percentage and an integer from 0 to 99. The random generator receives the retail
path and lines 99 and 100.

- Keeping the float percentage maximum in a local emits 44 instructions against
  45. This is 74.2% alike in normalized disassembly and scores 88.56% in objdiff.
  Both retail multiplications remain, and GCC loads and stores the 100.0f maximum
  before the first draw.
- Writing the maximum inline or precomputing the combined scale emits 39
  instructions, 45.2% alike in normalized disassembly. Each loses one multiply
  and the early float load.

The remaining differences are how the compiler keeps the file path across calls
and schedules the two callee argument registers.
