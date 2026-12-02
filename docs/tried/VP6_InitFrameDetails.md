# VP6_InitFrameDetails

Retail GV4E69-rev0, 0x8039F3A8, using the pinned VP6 ProDG 3.9.3 `-O2` profile.

The retained source derives the luma and chroma dimensions from the same configuration, computes the twelve relative motion-neighbor offsets, and allocates fragment and picture storage in the observed order. Objdiff scores it at 86.66165%. The initial compilation emitted all 133 retail instructions by count, with 65.41% normalized similarity. The local allocation changes register allocation throughout the geometry setup, and the individual geometry store order remains unresolved.
