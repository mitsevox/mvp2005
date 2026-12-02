# SyncTransfer

GV4E69-rev0, `src/realcore/realfile/syncfile.cpp`, 0x803FEB34.
ProDG 3.9.3 with the existing RealCore flags.

- An ordinary stack descriptor reached 62.7% in the raw comparison (41 instructions against 42) because the compiler kept the requested length in a register.
- The retained four mutable scalar qualifiers reached 89.14286% in objdiff and 78.6% in the raw comparison (42 instructions against 42). The helper reloads the chunk size before its first indirect call. The descriptor setup and indirect call setup still schedule differently.
- Qualifying the buffer pointer too reached 81.0% in the raw comparison and made the completion callback less close. Supplying the unchanged initial arguments through their descriptor fields reached 66.7% and added argument reloads.
- Qualifying file and priority with the four mutable scalars gave a private exact trial. The issuer publishes those two values once, so the tracked declaration uses ordinary members for them.
