# FilteringHoriz_12_C

Retail GV4E69-rev0, 0x8039FC88. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Applying the same indexed signed magnitude fold to twelve scanlines emits 43 instructions to the retail 44, with the same arithmetic and register differences as the eight-row kernel. This is the same scalar edge operation over a different window.

The target objdiff report scores this reconstruction at 78.86364%.
