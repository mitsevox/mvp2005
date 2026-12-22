# cBatActor::BounceEnd (0x80199AF8)

519 instructions of 519, 99.8% alike, 99.98% in objdiff. Two loads that follow the first
`v3unit` are the other way around: the target loads the vector's part and then the float it is
added to.

- The ground and the radius added the other way around in the new height: first sum, 99.6%; the sum
  in the brackets, 99.8%; both, 99.6%.
- The bounce first in the sum: 520 instructions, 98.6%, or 519, 99.8% with the sum in brackets.
- The bounce taken away instead of added: 520, 98.9%.
- The two added the other way around in the test before it: 99.4%.
