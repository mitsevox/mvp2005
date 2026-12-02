# Csis::GlobalVariableHandle::SetFast

Retail GV4E69-rev0, 0x803B9BC0. Tested under the configured CSIS ProDG 3.9.3 profile.

| Source form | Normalized instruction trial |
| --- | --- |
| Shared non-inline template taking table and count member pointers | 8.3%, 13 instructions against 59. Emits a call to the out-of-line template. |
| Inline version of the shared template | 28.8%, 59 against 59. Adds saved registers for the handle fields and keeps the list-link pointer live. |
| Direct two-pass lookup with the containing record recovered from its list link | 47.5%, 59 against 59. Uses the variable table at +0x1C and a 16-byte stride. The register assignment and successful return block placement differ. |

The direct version retains the system-specific search followed by the fallback search. Objdiff scores it at 81.118645%.
