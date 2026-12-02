# RefPack byte decode

Target `GV4E69-rev0`, `REF_decode__FPvPCvPi` at `0x80401924`. The retained form scores 84.37952% in objdiff with the existing ProDG 3.9.3 object profile.

- The first spelling used pointer subtraction for the optional consumed count even for null input, and gave 84.650604%. The retained null-input guard makes the zero result explicit at 84.37952%. The three back-reference paths and final literal stream preserve their observed lengths and overlap. Cursor updates, register allocation and loop layout still differ.
