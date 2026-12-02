# OPVALID

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803F93F4.
ProDG 3.9.3 with the existing realcore flags.

- Reading a typed token union and returning its generation comparison gives 35.3125% in objdiff. The compiler extracts the subfields in registers, whereas the target materializes the word on the stack and reads its byte and halfword there.
- A pointer view of the input word kept the stack, but its best instruction comparison was 72.73% and it still disagreed on result flow. The typed token remains the measured source.
