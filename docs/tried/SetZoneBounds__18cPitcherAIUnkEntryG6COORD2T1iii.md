# Set one pitch aim zone's bounds

GV4E69-rev0 `0x80236ABC`. Store the two passed points, derive the other two corners, and save
the zone group, index and flag word before calling the setup hook.

- Assigning the components of two mixed corners directly emitted 47 of 52 target instructions
  with 34.34% instruction similarity and fewer saved registers.
- The submitted form reuses the pitcher's corner construction inline and retains the component
  copies. It gives 54 instructions and 89.32692% in objdiff. The argument copies and final store
  schedule still differ.

Exact (100% objdiff) with the two derived corners built in the assignments.
