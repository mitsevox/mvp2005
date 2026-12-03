# AppendActions at 0x80244BA4

Appends the chain after the retained last action. A kind-two head uses
`SetActions` instead, and a kind-two tail is detached and returned to the
pool before the append.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| Save the removed action and move the tail to its predecessor before returning the removed action (retained) | 56 / 56 | 89.29% |
| Save the predecessor and update the tail variable after returning the removed action | 56 / 56 | 71.43% |

Updating the tail after the pool call changed the allocation of the saved
player and predecessor registers. The retained form still moves the tail
pointer into a scratch register before the kind-two test. The target moves
that pointer inside the detach branch and uses a different register for the
payload test. Whole-unit objdiff for the retained form is **92.41071%**.
