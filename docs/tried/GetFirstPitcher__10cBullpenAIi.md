# cBullpenAI::GetFirstPitcher (0x801770E8)

Returns the first active warm-up pitcher for the requested side, falling back to the second slot.
The submitted pairing predicate shares the same pointer-occupancy test as the boolean and count
queries. It gives 95.00% in objdiff. ProDG repeats the first slot's pointer load on each selected
return path, where retail moves the pointer already used by its predicate.

The instruction comparison gave 65.0% for direct pointer predicates and 91.7% for the shared
predicate. Saving the first slot in a local before the predicate added a register copy per side
and scored 44.0%. The shared predicate remains in the NonMatching unit.
