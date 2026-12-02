# ReadFileThreadFunc

GV4E69-rev0, `src/realcore/realfile/filedev.cpp`, 0x803FF618.
ProDG 3.9.3 with the existing realcore flags.

- Receiving one request, completing its backend operation, and waiting on the drive state gives 95.87302% in objdiff (63 instructions against 63). The request load schedule, the register holding the DVD file pointer and the final condition-register tests still differ.
