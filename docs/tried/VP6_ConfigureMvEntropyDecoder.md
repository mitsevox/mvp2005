# VP6 motion-vector probability updates

Target `GV4E69-rev0`, `VP6_ConfigureMvEntropyDecoder` at `0x8039CE88`. The retained implementation scores 80.75862% in objdiff with the existing ProDG object profile. It consumes the two component flags first and then reads the short-tree and long-bit updates in their own passes. Unchanged probabilities stay in the playback state.

- Keeping each doubled probability in an unsigned byte emitted a rotate-and-mask before the byte store and a separate compare. With the existing decoder prototypes included and the probability held as an unsigned int, the store narrows it and the zero test produces the retail `andi.`. The current 116-instruction body still schedules the probability table pointer increment and conditional calls differently and assigns different registers to the component and bit loop counters.
