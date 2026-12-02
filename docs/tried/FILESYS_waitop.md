# FILESYS_waitop

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803F99E8.
ProDG 3.9.3 with the existing realcore flags.

- A typed operation token and volatile status polling produce 84.52631% in objdiff. The worker status is loaded both for the loop condition and the returned value. The slot extraction and preservation of the token across the wait still differ from retail's token saved on the stack. The object remains NonMatching.
