# cFELeaders::ShowBatting (0x8051CA1C)

GV4E69-rev0, `src/common/frontend/screens/feleaders.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Writes a row for each leader with all twelve batting statistics. 536 instructions against 543. The
  target keeps the `12` of the loop over the headings in a register that it also needs later, and
  has the address of the table of columns in one of its own; ours shares both, so most registers in
  the function are other ones.
- Measured with a script that compares the instructions without their addresses: 62.7% alike as it
  stood then (68.2% now, with a counter for each loop). One more test of a statistic that has no
  effect, behind the last `sprintf`: 543 instructions, 65.4%; behind the last cell: identical. A
  test that does nothing is written only to match, so it is not in the source.
- Tried without a change: the kept flags of the columns in a local or a table of its own, `total` or
  `max` in place of the constant, the cell and the number written by an inline helper, a reference
  to the grid, a struct or a union for the text and the name, a char for the column, casts.
