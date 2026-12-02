# FilterHoriz_Generic

Retail GV4E69-rev0, 0x8039F9F8. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Keeping a separate centered clamp pointer or referencing the centered table directly emits 28 instructions. The target uses the incoming context register for the clamp table, whereas the compile assigns another register and interleaves the tap sums differently.

The target objdiff report scores this reconstruction at 80.71429%.
