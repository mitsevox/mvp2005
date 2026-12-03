# cTransition constructor (0x80383B24)

The retail constructor registers its class through `cTunables`, installs the transition vtable and clears the two marker hashes and two blend selectors. The duration and destination offset use the retail zero float at `0x80605BFC`.

| Variant | Instruction similarity | Result |
|---|---:|---|
| Separate assignments in the target's field order | 92.3% | Retained. The destination offset and the destination event hash stores move ahead of the duration store. Full objdiff report gives 99.76923%. |
| Chained assignments for event hashes, floats, and blend selectors | 84.6% | Moves four independent stores from the target order. |

Both variants use the unit's configured flags and match the constructor's 26-instruction extent. The compiled stores cover the same fields and values. The object remains `NonMatching`.
