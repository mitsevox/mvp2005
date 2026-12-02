# MAD row inverse transform

Target `GV4E69-rev0`, `IdctRow` at `0x80391060`. The retained form scores 69.31169% in objdiff with the existing ProDG 3.9.3 object profile.

- The retained expression groups the even and odd parts with the target's five fixed-point multiplications. The arithmetic schedule and temporary registers differ.
