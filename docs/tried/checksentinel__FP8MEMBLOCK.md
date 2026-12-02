# checksentinel

GV4E69-rev0, `src/realcore/realmem/memvalid.cpp`, 0x803EE4B8.
ProDG 3.9.3 with the existing RealMem flags.

- Returning early for each valid case and combining the free-neighbor checks with `&&` gives 77.01724% in objdiff and 64 instructions against 58. The compiler normalizes the two status calls to a fresh boolean.
- Keeping one status from the first neighbor and replacing it with the second neighbor's status only when valid removes the extra boolean normalization. Reading the byte marker at the header-sized offset from the end gives 92.206894% in objdiff and 58 instructions against 58. The target puts the first byte read in an update-form instruction and interleaves the remaining byte loads and shifts differently.
