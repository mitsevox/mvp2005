# DynamicLoader constructor with data and search callback (0x803E9640)

Compiled as `NonMatching`. The constructor records the buffer and callback, clears the
empty state, then calls Initialize, Resolve and the trailing constructor hook. All store
offsets and call edges match the retail behavior. The remaining difference is the placement
of the stores zeroing the two patch-table counts and the table pointer.

- Separate zero assignments with the pointer first scored 99.33% in objdiff.
- Chaining the two zero counts and clearing the table afterward scored 99.37%.
  This form is kept. ProDG still schedules one store before the earlier state clears.

- Member initializers in the existing declaration order match all 30 instructions. The normal body assignments left the patch pointer's zero store ahead of the loader-state clears. The initializer form is exact in the full object report.
