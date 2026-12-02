# DrawTextured::Init

GV4E69-rev0, ProDG 3.9.3 with `-O3 -G0`.

- The shared stream allocator and existing DrawArray methods reach 95.323944% in the target report. The order of allocation preparation and the inlined primitive switch differ.
- The direct allocation form with constant-size locals scored 91.5296% in the raw object comparison. The helper and non-const direct forms each scored 93.662% in the same comparison.
