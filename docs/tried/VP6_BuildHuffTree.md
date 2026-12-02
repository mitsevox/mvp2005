# VP6_BuildHuffTree

Retail GV4E69-rev0, 0x8039F654. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Using compact branch bitfields and a 64-entry sorted working list emitted 107 instructions to the retail 104. The ordering of the merged-count and output-branch stores differs, and the compiler reloads the head for the probability numerator. The list merge and decreasing tree index are retained.

The target objdiff report scores this reconstruction at 85.52885%.
