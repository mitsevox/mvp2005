# cFEFTeamBudget::ShowPlayers (0x8049D5C8)

GV4E69-rev0, `src/common/frontend/screens/fefteambudget.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`.

- Fills the list with the players of a level or of the whole organization. 453 instructions against
  454, 90.4% alike. In the loop over the rows the target keeps the offset of the entry in
  `mPlayers` in a register of its own (r20, 4 more in each pass) beside the row; ours shifts the row.
- Other ways to read the player, alike with the target: `*(mPlayers + row)` and a pointer to the
  entry 97.2%; the array in a `const int*` local 95.6%; `const int& player` 93.6%.
- Closest: an inline that takes the array and the row and returns a reference, or an array class
  with such an operator[], 454 instructions, 99.8%. Then only the order of two arguments of the last
  SetCellText differs. Without other evidence for such a function or class it is not used.
- Tried without a change: `int player`; `row` declared before the loop; the text of the format in a
  local; the grid in a local; `money` and `line` declared in front of `salary`.
- Further away: `cPickListOf<int, 120>` for `players` 90.0% (the target stores the vtable of
  cPlayerList<120>); `line` declared before `money` 89.4%; FormatMoney in place of FormatMillions
  89.3%.
- What the function needs, alike without it: the block around the three lists, so that `players` is
  destroyed before the rows are filled (80.3%); `case 4` apart from the equal default (87.9%, and 87.2% with
  no case for it); the `(int)` of GetCount (89.5%).
