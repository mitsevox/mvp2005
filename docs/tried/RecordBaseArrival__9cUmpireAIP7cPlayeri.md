# RecordBaseArrival

Target GV4E69-rev0, 0x801BF6D4 through 0x801BF778.

- A reference to the selected record measures 86.82927% in objdiff. The trial comparison gives 42 instructions against 41, 84.3% alike.
- The retained source compares the player's saved base, computes the same frame time, and writes all three fields of the selected record. As in RecordBaseCall, the compiler uses an indexed player store and a separately formed record address where retail uses an update-form store.
