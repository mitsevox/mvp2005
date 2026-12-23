# cFEFDisabledList::MoveToList (0x8045D71C)

GV4E69-rev0, `src/common/frontend/screens/fefdisabledlist.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`.

- Puts a player on one of the two disabled lists. 128 instructions against 129, 99.2% alike: the
  target has the same `bne` twice in a row behind `cmpwi i,0`, where ours has it once.
- Tried without a change: two nested ifs, a switch over `i` around the test of `list`, and `i`
  passed for the list.
- `list` tested before `i`: 98.4% alike with ours. A third test, `i != list`: 130 instructions,
  83.7%.
