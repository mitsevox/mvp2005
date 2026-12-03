# GetHeadingVector at 0x8023F29C

Returns the horizontal direction of the primary animation node's heading as
`{ sinf(heading), 0, cosf(heading) }`.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| Initialize the result with the sine and cosine calls in the aggregate initializer | 37 / 37 | 32.43% |
| Store the three components separately in the result, then return it (retained) | 30 / 37 | 35.82% |
| Name the three float components before using them in the aggregate initializer | 46 / 37 | 28.92% |

The aggregate initializer with calls introduced a clearing call. Separate
component stores kept the same computation and removed that call, but the
compiler used a smaller stack frame and copied the components directly to
the result. The target has distinct stack slots for a second copy of the
heading and an intermediate coordinate. Whole-unit objdiff for the retained
form is **78.89189%**.
