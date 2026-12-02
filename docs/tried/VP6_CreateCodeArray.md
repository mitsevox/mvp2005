# VP6_CreateCodeArray

Retail GV4E69-rev0, 0x8039F870. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

Snapshotting the packed branch once and shifting both the code and length before testing emitted 49 instructions (32.69% normalized similarity). Reading the leaf fields from the selected branch and passing the extended values at each descent emitted 55 instructions (70.91%). The remaining differences are scheduled reloads and register allocation around the two recursive calls.

The preincrement form previously scored 87.54546% in objdiff. Passing `length + 1` to each child and leaf keeps the current depth available until both branches are handled. The resulting function matches all 55 normalized instructions and reaches 100% in objdiff.
