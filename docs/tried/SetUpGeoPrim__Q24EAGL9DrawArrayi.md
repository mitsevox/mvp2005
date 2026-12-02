# DrawArray::SetUpGeoPrim

GV4E69-rev0, ProDG 3.9.3 with `-O3 -G0`.

- Binding each strided field to the batch's array window and using the current batch size
  for count `-1` gives 90.169495% in objdiff. GCC moves the limit load before the first store
  to the batch-size word and keeps the word in a register across the loop.
- Making the batch-size word translation-unit-local and expressing the explicit-count
  branch first each give 58 of 59 instructions and 82.05% in the trial instruction diff.
  Neither restores the original loads or changes the best source form.
