# DrawArray::SetPrimitiveType

GV4E69-rev0, ProDG 3.9.3 with `-O3 -G0`.

- A switch with explicit primitive cases and the two batch limits assigned together
  reaches 98.375% in objdiff. GCC merges the zero-overlap store with the strip and
  unsupported-mode stores. The original stores the zero-overlap path separately.
- Separate early returns and assigning the result flag on both paths each emitted
  41 instructions against 40 and scored 51.85% to 69.14% in the trial instruction diff.
- Reusing the failed result flag as the zero-overlap count can also recover the store
  shape. This variant is unsuitable because the result and overlap represent different
  quantities.
