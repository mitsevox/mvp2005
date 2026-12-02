# FilteringHoriz_8_C

Retail GV4E69-rev0, 0x8039FB00. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

A signed ternary for the bounded delta generated 44 instructions with 38.64% normalized similarity. The signed magnitude fold emits 43 instructions. Arithmetic layout and register choice still differ, including which absolute-magnitude calculation uses a subtract after XOR.

The target objdiff report scores this reconstruction at 78.86364%.
