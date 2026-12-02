# FilterVert_Simple_C

Retail GV4E69-rev0, 0x80396F4C, using the pinned VP6 ProDG 3.9.3 `-O2` profile.

The retained eight-column loop with separate pointers to the two rows above the boundary emitted 66 instructions against 66, with 33.33% normalized similarity and 71.78788% in objdiff. Byte locals and direct reuse of the upper tap reached 34.85%; using the compiler's absolute-value intrinsic did not improve that best result. Register allocation and the absolute-value lowering remain distinct from the retail loop.
