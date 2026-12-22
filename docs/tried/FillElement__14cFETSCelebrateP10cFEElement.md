# cFETSCelebrate::FillElement (0x80138128)

GV4E69-rev0, `src/common/frontend/screens/fetscelebrate.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- 99.8% in objdiff, 228 instructions against 228.
- The one difference is in the registers: the original keeps the screen in r27 and the high half of
  the address of `sHomeTeamName` in r26, ours the other way round. The name is read twice there,
  because EA compares with "NGAWAY" over the length of "NGHOME".
- The group is reached with a cast. Through `AsGroup()`: 92.6% (230 instructions) in
  `tools/match/trial.py`, where the committed form has 95.6%.
