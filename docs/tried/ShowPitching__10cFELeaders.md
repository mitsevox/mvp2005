# cFELeaders::ShowPitching (0x8051D298)

GV4E69-rev0, `src/common/frontend/screens/feleaders.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- The same as [ShowBatting](ShowBatting__10cFELeaders.md) for the nine pitching statistics: 466
  instructions against 472, 68.9% alike in the same measure. The same registers differ, and a test
  without an effect behind the last cell makes this one identical too. It is not in the source for
  the same reason.
- Nothing was tried here that was not tried for ShowBatting.
