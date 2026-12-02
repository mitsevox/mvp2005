# unpacksizez

GV4E69-rev0, `src/realcore/realcodec/unpack.cpp`, 0x804017D0.
ProDG 3.9.3 with the existing realcore flags.

- The tagged size switch with separate 24- and 32-bit big-endian lengths gives 98.766235% in objdiff (77 instructions against 77). The whole decision tree and the read order agree. The result and byte cursor use different allocated registers.
- Changing only the result integer type or moving the cursor declaration left the best raw instruction comparison at 83.12%. Moving the cursor advance into the input variable or ahead of the switch changed the scheduling and did not improve it.
