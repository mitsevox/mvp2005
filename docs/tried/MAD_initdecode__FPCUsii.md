# MAD frame setup and quantization

Target `GV4E69-rev0`, `MAD_initdecode__FPCUsii` at `0x803908EC`. The retained form scores 95.0% in objdiff with the existing ProDG 3.9.3 object profile.

- The retained initializer sets the bit reservoir from two little-endian words, then applies the quantization and IDCT scales. The first DC load and store and the entry into the counted AC loop differ in register scheduling.
