# Update__14cMovementGoal4P7cPlayer (0x8028F0F4)

Retail copies three setup words into the embedded request, runs its field-slot setup for unsigned
slots 0 through 8, updates the selection and copies the first result word back. Separate assignments
match the length. The compiler schedules the child load and +0x38 store ahead of the next setup
load where retail separates those operations. The normalized instruction sequence is 93.9% alike.

The submitted source measures 99.27273% in GV4E69-rev0 objdiff and remains in the
NonMatching `animation_all` object.
