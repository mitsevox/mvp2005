# LoadResourceIntoBuffer

`GV4E69-rev0`, 0x802B94EC, unit `assetmanager_all`, the unit's flags.

The source in `assetmanager_all.cpp` gives 75 instructions of 76, 80.8% in `tools/match/trial.py`. The one difference is
at the start: the target takes two zeros, r9 for `mode` and `image` and r0 for `size`, and stores `size` first. The
compile has one zero for the three. Everything after the call of `ResolveResourceArchive` is the target's, with each
branch one instruction nearer.

| Source form | Instructions | Trial similarity |
| --- | ---: | ---: |
| `case RESOURCE_READ_NOTHING` with a `break` (kept; `LoadResource` and `ReleaseResourceArchiveBuffer` need it) | 75 | 80.8% |
| No case for mode 0, or an empty `default` | 76 | 92.1% |
| `offset` set to 0 too | 76 | 96.1% |
| `return size`, `return 0` or `size = 0` in the case for mode 0 | 77 to 80 | 79.7%, 78.2%, 78.2% |
| The four locals in other orders, or assigned after their declarations | 75 | 79.5% to 80.8% |
| `size` set from another local that is 0, set twice, or an array or a struct of one | 75 | 80.8% |
| `image` and `mode` in a struct | 78 | 64.9% |
| `offset` and `size` in a struct | 76 | 52.6% |
| `volatile int size` | 75 | 53.0% |
| `size` cleared by an inline that takes a pointer or a reference to it | 76 | 65.8% |
| `image` and `mode` cleared by an inline, alone or with the call of `ResolveResourceArchive` in it | 75 | 79.5% |
| `size` set from a `bool` that is false | 75 | 80.8% |
| `size` used or returned through a reference | 76 to 82 | 35.4%, 65.8% |

The second and third don't do what the target does. Without a case for mode 0 the tests of the mode come in another
order, and the target stores nothing in `offset` before the call.
