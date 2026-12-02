# cBallFlight::SamplePosition (0x80196AC0)

The prediction interpolates the position between the two poses returned by
`GetSamplePair`. The submitted source keeps the position difference, its
fractional step and the final position as separate vectors. Combined objdiff
measures **67.88%**. The compiled code has fewer vector result copies and
different register scheduling from the retail routine.

- A single aggregate initializer with one difference, scale and add per
  component emitted 78 instructions against 100 and measured 36.0% in the
  instruction trial. It fused the scale and add where retail rounds and stores
  each intermediate vector.
- The staged arithmetic emitted 83 instructions against 100 and measured
  44.8% in the instruction trial before symbol and relocation reconciliation.
  The target retains extra vector-sized return temporaries at stack offsets
  0x68, 0x80 and 0x90.
