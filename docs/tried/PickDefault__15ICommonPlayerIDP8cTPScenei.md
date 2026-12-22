# ICommonPlayerID::PickDefault (0x80270D64)

**94.4% (trial.py; report 96.3%), 2026-12-01, animation lane.** The instructions match apart from
one pair. Before the first Random call (line 292), the target forms the `__FILE__` address
(`lis r5`) before loading the scene's generator (`lwz r3,0x554(r29)`); ours loads the generator
first. PickMatch's Random call (line 325) loads the generator first in the target too.

**Tried (trial.py with `--src`):**
- `mIDs` used directly, without the `cPlayerIDList*` local (the generator load and the list
  address diverge further);
- the generator parenthesised (94.4); the generator in a local (86.2); `playerID` declared
  before `asset` (94.4).
