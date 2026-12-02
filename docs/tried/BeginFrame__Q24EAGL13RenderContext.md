# Screen BeginFrame (GV4E69-rev0)

At `0x803D92D4`, the screen begins a frame by incrementing the frame nesting level, invalidating the GX caches, selecting the current target, applying the draw settings, and clearing the first viewport marker. The source builds at the EAGL `-O2 -G0` profile and scores **90.756096%** in objdiff against the retail unit.

The direct-member version preserved `this` in `r31` and addressed members from the complete object. A local private-state reference gave a separate saved pointer for the subobject. With depth writes listed first, the trial scored 85.4% instruction similarity because GCC scheduled culling first. Listing culling and depth writes in the same order as the sibling state method produces all 41 target instructions and 100% objdiff.
