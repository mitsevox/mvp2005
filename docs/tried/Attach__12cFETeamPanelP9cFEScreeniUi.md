# cFETeamPanel::Attach (0x804D4790)

GV4E69-rev0, `src/common/frontend/screens/feteampanel.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.

- Looks up the parts of one side of the layout. 415 instructions against 415; the panel and the
  screen have each other's register (r31 and r29), and nothing else differs.
- `mScreen->FindAnim("ENTER")` in place of the argument puts the registers right, but reads the
  member once where the target uses the argument (99.5% alike in trial.py).
- The flag of the stamp in the assignment itself, in an int, as `?:` or as an if: no better.
- Tried without a change: the team in a local before it is stored, SetTeam, the result of Find in
  a local, `isHome` for `isHome == 1`.
- The test on `mIsHome`: 93.7% alike in trial.py, the target tests the argument.
- The comparisons with 1: without them 78.1% alike in trial.py, against 81.4% as it stands.
