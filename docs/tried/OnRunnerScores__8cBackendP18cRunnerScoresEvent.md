# cBackend::OnRunnerScores (0x8006D05C)

GV4E69-rev0, `src/common/database/ingamedata/backend.cpp`. Scores a run: charges it to the pitcher who
let the runner on, changes the pitchers of record and credits the batter. The submitted form gives
99.2%, 237 instructions against 237. Two places differ:

- The target copies the loop's starting base from the register that holds `found`, cleared just before
  (`mr r23,r19`). Ours loads a new zero.
- When the runner is not on a base, the target stores the winner's ID and then the loser's. Ours stores
  them the other way round. The same two stores inside the loop agree.

Tried without a change to the loop start: `found` as bool, unsigned int and unsigned char; the base as
int, unsigned int and FieldBase; while and do loops; the two tests in either order; both variables set
in the for; a break on `found`; the base set from `found`.

Tried for the two stores: separate setters for the winner and the loser (86.0%), and the IDs passed as
nested arguments instead of locals (95.8% to 99.2%). The pitcher's counts through
`fielding.AddPitchingStat` instead of the helper that reads the state again give 225 instructions, 58.0%.
