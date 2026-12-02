# FilterVert_Generic

Retail GV4E69-rev0, 0x8039FA68. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Indexing the preceding two rows through byte cursors and reloading the current row after updating the other side emits 34 instructions to the retail 38. The compile does not save the register the target uses for the centered clamp table, and it schedules the tap and stride operations differently.

The target objdiff report scores this reconstruction at 74.34210%.
