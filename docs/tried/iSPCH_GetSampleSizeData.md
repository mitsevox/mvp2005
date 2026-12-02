# Speech sample byte range (GV4E69-rev0)

The bank stores start values as big-endian byte pairs, with a native halfword for the last end value.

| Form | Earlier trial measurement |
| --- | --- |
| Early invalid-sample return and forward next-sample test | 23.765% objdiff. |
| Keep the found result, test the end record first, and advance from the start of the record array | 61.265% objdiff. The compiler groups the byte-index calculations differently. |

The original unit remains linked.
