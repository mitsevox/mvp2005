# MAD coefficient table setup

Target `GV4E69-rev0`, `madinit__Fv` at `0x80390248`. The retained form scores 68.73143% in objdiff with the existing ProDG 3.9.3 object profile.

- The retained initialization expands the two retained target codebooks, fills the clipping and delta tables and sets the one-time flag. The compiler schedules the bounds, index arithmetic and replicated-prefix loops differently.
