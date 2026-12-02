# stretch

The candidate drains pending output, applies splices while there is a full
input block, then copies the leftover samples or retains overlap. The direct
loop scores 96.95% in objdiff. ProDG elides the target's two register copies
before the loop test and allocates the end-copy count in a different register.
