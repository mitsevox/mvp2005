# cPadInput::UpdateSamples

GV4E69-rev0, pinned ProDG 3.9.3 with the existing -Os -G0 -ffloat-store -ffast-math profile.

- The direct axis-array form reaches 94.764046% in the pinned objdiff report. The same form produces 169 of the target's 178 instructions and 81.27% normalized instruction similarity in the private comparison. The local record-reference form emits 139 instructions with 22.08% similarity. The retained code uses the same axis-indexed member access as the existing sibling sample clearer.
- The native begins by loading 1 into r26 and never changes it. Its low-age path tests that value before an unreachable pair of edge clears. The retained low-age path advances the age while preserving the existing edges. The compiler omits the unreachable pair, saves one fewer register, and shares the age-byte store with the later edge path.
