# Hermite curve derivatives and segment selection

Target GV4E69-rev0, native object `unk/unk_80328234.cpp`. Measured against
`5d479e6a0f5e58e4dc130f1ffec7ff01414d3128` with pinned ProDG 3.9.3 and
`-Os -G0 -ffloat-store -ffast-math`.

| Entry | Evidence and checked forms | Result |
| --- | --- | --- |
| `8033D2C4` | Differentiated endpoint polynomial. Tried exchanging the two multiplication operands in each polynomial term, reversing the final addition, and writing the doubled parameter as either addition or multiplication. | The committed natural form has the retail 28 instructions, including the rounded parameter square and result, with different scheduling and register allocation. The stock report score is 67.07143%. |
| `8033D334` | Differentiated the same polynomial a second time. Tried switching addition order and commuting the operands of the cubic scale, parameter product and quadratic scale. | The committed form has the retail 27 instructions with a different product association, scheduling and register allocation. The stock report score is 84.44444%. |
| `8033D79C` | Truncate the input, clamp the index, subtract it from the original parameter, and clamp the remainder using the curve's point count. Tried a separate truncated-index local, initializing the destination from the upper bound, and ordinary conditional assignments in place of the integer ternary. | The committed form emits 48 instructions against 49 in retail. Retail copies the upper index into the return register before comparing, changing register choices around the same clamp. The stock report score is 97.44898%. |
| `8033E2A4` | Evaluate both derivative vectors, divide acceleration magnitude by squared speed, and multiply by a sign selected from the cross product's Y component when the caller requests it. Tried aggregate initialization and component assignments, with the sign expression inline and in a float local. | All six forms compiled. None reproduced the retail aggregate stack copies or final sign-multiply sequence. Left in the original object. |

The first- and second-derivative vector wrappers and curve append reach
100% in the stock report and pass the relocation/literal check. The existing
position wrapper remains exact with the same segment-selection call address.
