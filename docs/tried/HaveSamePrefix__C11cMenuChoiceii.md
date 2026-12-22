# cMenuChoice::HaveSamePrefix (0x8032F684)

Tells whether two names of a list begin alike. 38 instructions, as in the target, 97.4% alike
in trial.py and 99.87% in the report. After `mr r5,r30` the target compares r5, the copy that
becomes the shorter length, with the second length. Ours compares r30, the first length
itself.

Tried for the shorter length (trial.py):

- `if (firstLength > secondLength) length = secondLength; else length = firstLength;`: 97.4%,
  the form kept; the same with `!(firstLength <= secondLength)`
- the two branches the other way round, `firstLength <= secondLength`: 73.7%
- `secondLength < firstLength` and `secondLength >= firstLength`: 64.9%, 39 instructions
- `length = firstLength;` and then an `if` that compares `length` or `firstLength` with
  `secondLength`: 83.1%, 39 instructions
- the same `if` with `length = firstLength` as its else: 83.1%, 39 instructions
- `length = secondLength;` first: 53.8%, 40 instructions
- `?:` in each direction: 83.1%, 39 instructions
