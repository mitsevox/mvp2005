# MAD run-level block decode

Target `GV4E69-rev0`, `madvlcdecode` at `0x80390D54`. The retained form scores 77.83517% in objdiff with the existing ProDG 3.9.3 object profile.

- The retained coefficient clear uses memset over the 63 AC entries. The target clears the same span with a loop of seven consecutive stores per iteration. The destination pointer, code-prefix branch scheduling and table-base register allocation differ.
