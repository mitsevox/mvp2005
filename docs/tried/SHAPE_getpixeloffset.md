# SHAPE_getpixeloffset (GV4E69-rev0)

- The initial shared linear and tiled bit-offset calculation with a counted for loop scored 82.67088% in objdiff. GCC converted the mip loop to a count-register branch and merged the type tests.
- Testing the dimension reduction with a guarded do loop and reading the type at both points reproduces the target's integer compare loop and preserves the block-coordinate branch. The current source scores 93.11392% in objdiff. The remaining differences are in preserved coordinate registers and the join of the within-level calculation and the mip offset.
