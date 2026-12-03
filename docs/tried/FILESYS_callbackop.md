# FILESYS_callbackop

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803F96B0.
ProDG 3.9.3 with the existing realcore flags.

- Reading the slot through the typed token and testing its prior status gives 81.354836% in objdiff. GCC extracts the slot number in a register and uses a shorter frame. The target materializes the token on the stack and loads the callback arguments in the other order.
- Reading the last byte of the native FILEOP object representation gives 99.6129% in the configured report, with 31 instructions on both sides. The two loads for the completion status and callback context still appear in the opposite order. Naming the loaded values separately or reusing the status local produces the same order. Calling through the installed callback member instead gives 87.1% in the raw instruction comparison.
