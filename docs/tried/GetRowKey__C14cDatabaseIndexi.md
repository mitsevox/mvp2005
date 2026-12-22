# cDatabaseIndex::GetRowKey (0x80071784)

GV4E69-rev0, `src/common/database/databaseload.cpp`. Finds the key of a row of a table by going through
the lookup table. The kept form gives 82.5% in objdiff and 77.8% in trial.py, 36 instructions of 36.
The order of the instructions agrees. One of them differs: the target copies the start of the counter
from the register that holds the key, cleared just before (`mr r30,r28`), and ours loads a new zero. The
key, the count and the row then get other registers.

The percentages are from trial.py's measure on the whole unit.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `for (int i = 0, count = mLookup->GetCount(); i < count; ++i)` with a break | 77.8% |
| `int i = key`, `i = key = 0`, `key = i = 0` | 77.8% each: the compiler turns the copy into a zero. |
| The key as `int` | 77.8% |
| `i` and `count` declared before the loop, `count` const, a while loop | 77.8% |
| The lookup table in a local | 77.8% |
| `second` declared before `first` | 72.2% |
| A flag for the row found | 57.1%, 41 instructions |
| The key returned from the loop, 0 after it | 54.8%, 37 instructions |
