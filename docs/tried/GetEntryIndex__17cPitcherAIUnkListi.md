# CPU pitch-code entry index

Retail GV4E69-rev0 at 0x80236F34. The call at 0x80237060 supplies the pitch code and uses the result to select a CPU pitch-table entry. All nine cases and the out-of-range default have been read from the retail branches.

| Source form | Objdiff | Instruction comparison |
| --- | ---: | --- |
| Return each literal from its case | 86.59% | 42 versus 41 instructions. The code-6 branch targets a separate zero return. |
| Initialize an index to zero and return it for code 6 | 86.59% | The generated body is unchanged from the direct literal returns. |
| Break for code 6 and return zero after the switch | 87.56% | 42 versus 41. The emitted case tree still branches to a separate zero return. |

The submitted form retains the explicit zero for code 6 and the fallback for other unrecognized codes. Retail sets r3 to zero before the initial test of code 6, so a conditional return can handle that case without jumping. The compiler does not emit that instruction order for the tested forms. The unit remains NonMatching.
