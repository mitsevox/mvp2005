# cBallActor::CheckPlayable (0x8018AD80)

431 instructions of 431, 99.8% alike, 99.54% in objdiff. The two arguments of the last
`FindNextEventTime(0.0f, FLIGHT_GROUND)` are set in the other order: the target loads the kind
before it moves the zero, which it keeps in a saved register. The earlier calls in the function
have the same source and agree.

- The result set after it is declared, the zero written as an int, the test turned around, and the
  peak set inside its test: no change, 99.8%.
- The result put in `groundTime`: 97.9%.
- The zero in a const local: 432 instructions, 89.5%.
