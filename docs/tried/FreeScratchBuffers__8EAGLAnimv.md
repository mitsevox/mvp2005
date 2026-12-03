# EAGLAnim::FreeScratchBuffers (0x803BD8BC)

This teardown releases each nonnull backing buffer in the three-record scratch table. The comparison object is NonMatching.

- The ordinary indexed loop measures 67.91% under the configured CSIS profile. A separate EAGL-profile trial emitted the target instruction sequence, so this was initially identified as an exact candidate. The configured CSIS result governs this unit.
- Traversing pointers from the first record through a conventional precondition emits 26 instructions against 23.
- The retained do/while traverses the known nonempty table and measures 92.61% in the full configured comparison. It has one extra move when loading the buffer and uses an unsigned pointer comparison instead of the target signed comparison.
