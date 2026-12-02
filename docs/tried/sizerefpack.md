# sizerefpack (GV4E69-rev0)

At `0x80401644`, the function reads the 24-bit expanded size and optionally
walks RefPack opcodes to count the stored bytes. The unit remains `NonMatching`.

- Shifting the first header byte into a 16-bit flags word and stepping over the
  final literals in the loop gave 50 instructions against 51, 61.4% strict
  instruction similarity and 87.039215% in objdiff. GCC combined the shift and
  flag test and split the command-loop joins differently.
- Testing the original header byte and counting final literals after detecting
  the terminator gives 49 instructions against 51, 68.0% strict instruction
  similarity and 87.411766% in objdiff. This is the retained form. The target's
  header test, cursor updates and common literal-run branch remain different.
- Giving all commands a shared literal-count variable, grouping the two short
  literal cases late, or testing the terminal opcode directly each emitted
  48 to 50 instructions with 54.0% to 59.4% strict instruction similarity.
