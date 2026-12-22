# cFELineupPanel::OnNavBar (0x804DBC5C)

GV4E69-rev0, `src/common/frontend/screens/felineuppanel.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Trades two players of the batting order, or their positions in the field. 305 instructions against
  307 and one saved register too many (r27).
- The light of the picked row, `mPicked = -1` and FillList come up several times. The target and this
  form share the repeated code between the branches in different places. In the target the row is
  computed (`GetRowOf`) before the function table is loaded, here after it.
- Not tried yet: the end of the trade in an inline method, the two cases in functions of their own.
