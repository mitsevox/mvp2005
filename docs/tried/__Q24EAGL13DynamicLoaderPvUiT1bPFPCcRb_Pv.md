# DynamicLoader constructor with relocation data (0x803E96B8)

Compiled as `NonMatching`. It stores the caller's relocation pointer and calls Resolve
only when the defer flag is clear. The early trials differed in the order of stores
that clear the patch-table counts and pointer.

- Separate zero assignments with the pointer first scored 99.42% in objdiff.
- Chaining the two zero counts and clearing the table afterward scored 99.45%.
- Member initializers in the existing declaration order match all 33 instructions. The normal body assignments left the patch pointer's zero store ahead of the loader-state clears. The initializer form is exact in the full object report.
