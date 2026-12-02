# `FindLastAssignedBase__22BaseFielderAssignmentsi`

GV4E69-rev0, pinned ProDG 3.9.3 and the existing fielder profile.

The index loop over the four assignment entries scores 51.86% in objdiff.
It advances the record pointer and uses a fixed-count loop. Retail keeps the
base cursor in a stack word and checks the terminal index before incrementing.
The source retains the latest matching base and returns -1 for no match.
The original base cursor type is unresolved.
