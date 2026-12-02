# XA raw blocks (GV4E69-rev0)

| Form | Measurement |
| --- | --- |
| Read each unaligned signed big-endian sample with a two-byte union and advance the packet pointers explicitly | 63.323944% objdiff. The target schedules the two predictor reads with distinct pointer advances, uses a stack halfword, then hoists the integer-to-float conversion constants for the sample loop. |

The packet advances past the marker, two predictor seeds and 28 samples. The retail body remains linked.
