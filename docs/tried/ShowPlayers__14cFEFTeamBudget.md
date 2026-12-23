# cFEFTeamBudget::ShowPlayers (0x8049D5C8)

GV4E69-rev0, `src/common/frontend/screens/fefteambudget.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`.

- Fills the list with the players of a level or of the whole organization. 454 instructions against
  454, 99.6% alike: for the last SetCellText the row goes to r6 one place later than in the target.
- Tried without a change: the text of the format in a local, the grid in a local, `money` and `line`
  declared in front of `salary`.
- Further away, alike with ours: `line` declared before `money` 98.1%; FormatMoney in place of
  FormatMillions 97.4%.
- What the function needs, alike with ours without it: the inline GetPlayer, which returns a
  reference (`mPlayers[row]` 90.6%); the block around the three lists, so that `players` is
  destroyed before the rows are filled (80.8%); `case 4` apart from the equal default (90.8%); the
  `(int)` of GetCount (99.1%).
