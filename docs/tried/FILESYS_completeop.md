# FILESYS_completeop

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803F9A80.
ProDG 3.9.3 with the existing realcore flags.

- The typed operation token and nested status and command switches produce 90.20731% in objdiff. The inner switch and write extent update reproduce target control and fields. The compiler extracts the token slot in a register and orders the status comparisons differently from retail's stack byte load and zero-first dispatch. The object remains NonMatching.
