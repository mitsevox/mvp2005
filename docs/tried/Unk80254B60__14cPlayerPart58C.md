# cPlayerPart58C::Unk80254B60 (0x80254B60)

The target checks tracking eligibility, the timer or stored-base comparison,
and the -1 sentinel before asking the runner AI whether it has a base command
for this player. The eligible path returns the inverse of that result.

| Form | Measured result |
| --- | --- |
| Free function with a movement pointer | 77.8% instruction similarity. The receiver conversion adds a null check and the bool inversion uses XOR. |
| Movement member converting its receiver through a reference | 95.42857% objdiff and 34/35 instructions. The receiver adjustment matches and the bool inversion still uses XOR. |

The member remains a comparison-only partial. The established
`cRunnerAI::HasBaseCommand` declaration returns bool. The original caller
uses a two-instruction integer zero test on its return. The existing
declaration and other callers are preserved.
