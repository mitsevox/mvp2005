# FilteringVert_12_C

Retail GV4E69-rev0, 0x8039FD38. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Applying the same indexed signed magnitude fold across twelve samples emits 53 instructions to the retail 54. The exact signed absolute-value and cursor schedules remain unresolved in both vertical kernels.

The target objdiff report scores this reconstruction at 82.96296%.
