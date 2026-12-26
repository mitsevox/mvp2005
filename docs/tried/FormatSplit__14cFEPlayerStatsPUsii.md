# cFEPlayerStats::FormatSplit (0x805051F8)

GV4E69-rev0, `src/common/frontend/screens/feplayerstats.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Picks the text for the batters or pitchers that the numbers are against. 35 instructions against
  36; the target copies `isPitching` to a second register before it goes into the switch.
- Measured with a script that compares the instructions without their addresses: 76.1% alike as it
  stands. The case for right-handers first: 36 instructions, 77.8%. A second bool for the side:
  36 instructions, 86.1%, but the copy is not the same one. `kind == KIND_PITCHING` written in each
  case: 66.7%.
- Tried without a change: int, char and short for `isPitching`, two bools, a copy of it, ifs in
  place of the switch, a switch inside each side, the cases turned round, `id` declared first, no
  case for ALL_STAT_SPLITS.
