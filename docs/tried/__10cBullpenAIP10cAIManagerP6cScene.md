# cBullpenAI constructor (0x80176654)

The submitted array constructor and indexed scene assignment give 90.95% in objdiff. Both loops
cover five 0x48-byte pairs. In the second loop, the original advances a pair pointer and stores
the scene at +8. The indexed source computes the first scene field address and uses `stwx` with a
separate byte offset. It emits 168 bytes against 164.

The instruction comparison gave 91.6% for the indexed source. A pointer walked until the end of
the array made ProDG use an explicit endpoint comparison and scored 82.4%. A counted pointer loop
used the original second-loop store but reused the first-loop base, adding a register and changing
the first loop's setup. It scored 89.2%. The indexed source remains in the NonMatching unit.
