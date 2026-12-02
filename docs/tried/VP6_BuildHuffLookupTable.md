# VP6_BuildHuffLookupTable

Retail GV4E69-rev0, 0x8039F7F4. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Counting the bit index down from five through zero emitted 37 instructions (11.76% normalized similarity). A six-to-one countdown emitted 38 instructions (8.70% normalized similarity) with a saved register. In both, the compiler represents the branch byte as separate bitfield extractions and fails to use the target’s compact CTR loop. The C keeps the capped traversal and records both the branch byte and consumed bit count.

The target objdiff report scores this reconstruction at 38.00000%.
