# SYNCTASK_add (GV4E69-rev0)

At `0x80400C1C`, registration chooses a matching callback or a free task slot
and sets its first run relative to the timer. The scheduler object remains
`NonMatching`.

- Using the nesting counter's postincrement result and writing all four fields
  by array index produced 51 instructions against 50 with 39.6% strict
  instruction similarity. The compiler materialized the counter address.
- Reading the old nesting count before incrementing it and keeping the first
  run time in a local produces the target's 50-instruction extent and 82.0%
  strict instruction similarity. The retained form scores 85.8% in objdiff.
  The scan agrees. GCC reorders the slot stores and allocates different
  registers for the timer sample and field writes.
- Accessing only the callback store through a local slot pointer peaked at
  86.0% strict instruction similarity in scratch. The inconsistent access
  form changes neither the layout nor the store-order discrepancy.
