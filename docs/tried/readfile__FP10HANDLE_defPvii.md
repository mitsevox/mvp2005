# readfile

GV4E69-rev0, `src/realcore/realfile/filedev.cpp`, 0x803FF714.
ProDG 3.9.3 with the existing realcore flags.

- Publishing the request through the read state and then sending its queue notification gives 85.68421% in objdiff (19 instructions against 19). The queue address and blocking argument are scheduled earlier than in the target.
- Reordering the four independent request stores reached 84.21% in the best raw instruction comparisons. None reproduced the queue setup and the source retains the named request fields.
