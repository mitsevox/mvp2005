# iFILE_CommandCompleteCallback

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803FA888.
ProDG 3.9.3 with the existing realcore flags.

- Publishing status, clearing the active pointer and dispatching the callback through the device state gives 92.6875% in objdiff. The compiler uses another live pointer register and assigns status at a shared block with different scheduling.
- A separate active-pointer external gave 89.104164% and introduced an SDA access where the target uses a member of the device state.
