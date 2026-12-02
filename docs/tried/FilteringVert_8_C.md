# FilteringVert_8_C

Retail GV4E69-rev0, 0x8039FBB0. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Row cursors with the signed magnitude fold emit 53 instructions to the retail 54 (46.73% normalized similarity before normalizing the clamp table relocation). The tap positions, signed limit test and direction reversal are preserved, with differences in the absolute value and the schedule of the preceding row advances.

The target objdiff report scores this reconstruction at 82.96296%.
