# DrawGouraud::Init

GV4E69-rev0, ProDG 3.9.3 with `-O3 -G0`.

- The shared size-prefixed stream allocator and the existing DrawArray methods reach 96.718216% in the target report. The allocator's live register and part of the inlined primitive switch differ.
- Allocating each stream directly with separately named constant sizes scored 93.3986% in the raw object comparison, against 95.189% for the helper form in the same comparison. Non-const sizes gave 95.189%. Both forms use the same size prefix.
