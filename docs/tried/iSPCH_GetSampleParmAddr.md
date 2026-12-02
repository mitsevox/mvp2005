# Speech sample parameter lookup (GV4E69-rev0)

A packed record begins with a two-byte offset, followed by the sample's parameters.

| Form | Earlier trial measurement |
| --- | --- |
| Return zero first, then index the record | 65.417% objdiff, 13 instructions. |
| Default to a null pointer and fill it only for a valid sample | 75.000% objdiff and 41.7% trial likeness, 12 instructions. Branch placement and register allocation differ. |

The original unit remains linked.
