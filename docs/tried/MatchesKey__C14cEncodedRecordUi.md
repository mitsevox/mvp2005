# Encoded record key predicate

GV4E69-rev0, 0x80170044. The first gate must be set. A nonzero key is checked against the stored key and a zero key tests the second gate.

| Source form | Pinned instruction trial |
| --- | ---: |
| Separate returns for the two nonzero gates and key match | 52.94% |
| Test the first gate positively and nest the successful returns | 76.47% |
| Test the zero key before the stored key | 66.67% |
| Use an explicit else for each early return | 77.78% |
| Assign the boolean result by arm | 83.33% |
| Test the first gate positively and return the comparisons directly | 58.82% |
| Test the two successful cases as separate conjunctions | 81.08% |
| Assign explicit true and false arms for the key equality | 83.33% |

The retained boolean result has the target's 18-instruction extent and scores **90.0%** in objdiff. The compiler turns the nonzero-key equality into an XOR and carry sequence, while retail branches on the equality. The original body remains linked.
