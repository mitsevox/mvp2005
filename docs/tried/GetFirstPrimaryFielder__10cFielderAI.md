# `GetFirstPrimaryFielder__10cFielderAI`

GV4E69-rev0, pinned ProDG 3.9.3 and the existing fielder profile.

| Shape | Objdiff |
| --- | ---: |
| Test the count in the positive arm and return null at the end | 82.5% |
| Guard empty count first and retain the private state and scene locally | 82.5% |

The body uses the observed primary list and lineup lookup. The compiler
preloads the zero result and keeps the private state in a temporary register
where retail loads it into the call receiver and places zero in a separate
branch. The count test accepts any nonzero value, as in retail.
