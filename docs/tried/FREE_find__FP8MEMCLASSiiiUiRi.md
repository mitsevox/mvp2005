# FREE_find

GV4E69-rev0, `src/realcore/realmem/memlist.cpp`, 0x803EDD8C.
ProDG 3.9.3 with the existing RealMem flags.

- Negating the start address and then masking produces 95.74074% in objdiff. The compiler emits a separate complement instruction in the forward arm.
- Taking the complement of the address within the alignment mask before adding one gives 97.96296% in objdiff, with 27 instructions against 27. The forward arm now emits the combined mask and complement. Register allocation around the candidate's size and computed padding still differs.
