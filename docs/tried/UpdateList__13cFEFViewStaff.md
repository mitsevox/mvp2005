# cFEFViewStaff::UpdateList (0x804C7ACC)

GV4E69-rev0, `src/common/frontend/screens/fefviewstaff.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`.

- Lists the ten jobs of the user's club. 280 instructions against 280, 98.3% alike: the target sets
  the first position with a `li r0,0` of its own; ours copies a zero that it already keeps.
- Tried without a change: the position declared before the loop.
- Further away, alike with ours: an int for the position 79.0%; a while loop 86.7%; `salary`
  declared where it is set 97.3%; `staffList` declared behind the organization 95.7%.
- Nothing uses `staffList`, but the target builds and destroys it: without it 250 instructions.
- The target has the call for the last column in both branches. Written once behind them: 268
  instructions, 92.3% alike.
