# Model::VariableTable::find_first

Target GV4E69-rev0, 0x803D775C..0x803D77EC. The code walks sixteen-byte records and compares each name with the supplied prefix. It constructs an iterator with the first match or the end of the table. The target materializes a refreshed one-word end iterator at stack +0x8 and uses the same loop test before the first record and after each nonmatch.

Instruction comparisons with ProDG 3.9.3 `-O2 -G0` using `tools/match/trial.py` and the named target extent:

| Source form | Instructions | Alike |
| --- | ---: | ---: |
| Raw pointer with loop condition spelled as pointer arithmetic | 32 | 50.0% |
| Both positions represented by iterators, with an inline comparison and increment | 41 | 26.0% |
| Raw pointer against an inline end marker | 36 | 47.2% |
| Raw pointer with a separate end pointer refreshed after each step | 35 | 56.3% |
| Raw pointer and end iterator with a shared return on hit and miss | 35 | 59.2% |
| Return the matching position on hit and the refreshed end iterator on miss | 38 | 67.6% |

The last form in that table measures 86.638885% in pinned objdiff. Its loop and result construction are scheduled differently.

The guarded do loop in the current source captures the record name before computing the prefix length and returns the final position once. It emits all 36 instructions and measures 92.611115% in pinned objdiff. The frame size, end-iterator spill and branch placement still differ. The unit links the original code.
