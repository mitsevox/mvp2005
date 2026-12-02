# Screen BeginFrame (GV4E69-rev0)

At `0x803D92D4`, the screen begins a frame by incrementing the frame nesting level, invalidating the GX caches, selecting the current target, applying the draw settings, and clearing the first viewport marker. The source builds at the EAGL `-O2 -G0` profile and scores **90.756096%** in objdiff against the retail unit.

The target preserves `this` in `r30` and computes the private subobject address in `r31` before the first GX call. The compiled source preserves `this` in `r31` and addresses the members from the complete object. The direct member accesses express the observed operations and leave the unit `NonMatching`.
