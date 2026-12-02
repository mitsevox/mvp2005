# cBullpenPair::CanBeginPitch (0x80177654)

The target tests the pitcher's state word, horizontal squared distance below 144.0,
and animation code 7. It copies the full position and difference records through
temporary stack slots before testing X and Z.

| Form | Measured result |
| --- | --- |
| Aggregate initialization of a 3D difference after a position copy | 38.814816% objdiff, with an extra zero-fill call |
| Individually assigned COORD3 difference components | 27.7% instruction similarity, with stack and load-order differences |
| Horizontal component differences with a named pitcher pointer | 59.148148% objdiff |

The horizontal source is retained as a partial. The missing full-vector temporaries
remain a source-form question.
