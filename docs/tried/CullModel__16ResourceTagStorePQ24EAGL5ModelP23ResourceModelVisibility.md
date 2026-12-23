# ResourceTagStore::CullModel

`GV4E69-rev0`, 0x802B2268, unit `assetmanager_all`, the unit's flags.

The source in `assetmanager.cpp` gives 97 instructions of 97, 91.8% in `tools/match/trial.py`. All of the difference
is in the copy of the group's box, which comes from the inline `EAGL::Model::Group::GetBounds`: for the first corner
the target keeps the offset in r0 and reads the first word with `lwzx r10,r31,r0`, the group first, but forms the
address with `add r9,r0,r31`, the offset first. The compile has the offset first in both and keeps it in r9.

Forms of the two corners in `GetBounds`:

| Source form | Instructions | Trial similarity |
| --- | ---: | ---: |
| `((const COORD4*)((const int*)this + mBoundsOffset))[0]` and `[1]` (kept) | 97 | 91.8% |
| `*p` and `*(p + 1)` of the same pointer | 97 | 91.8% |
| `&((const int*)this)[mBoundsOffset]`, the second with + 4 or with `[1]` | 97 | 91.8% |
| `(const char*)this + mBoundsOffset * 4`, and with the offset first | 97 | 91.8% |
| `(unsigned int)this + mBoundsOffset * 4` | 97 | 91.8% |
| `(unsigned int)this + (mBoundsOffset << 2)` | 97 | 90.7% |
| `(const Group*)this + mBoundsOffset` | 97 | 91.8% |
| Both corners declared first, then assigned | 97 | 91.8% |
| A struct of two corners, its members copied | 97 | 91.8% |
| An inline that returns the pointer, or a reference to each corner | 97 | 90.7% |
| An inline that returns each corner by value | 97 | 91.8% |
| An inline that returns `this` as `const int*`, then the sum | 97 | 91.8% |
| The words of the group in a local pointer or in a union, indexed with `mBoundsOffset` and with + 4 | 97 | 91.8% |
| A pointer to the first corner that is stepped to the second | 94 | 46.1% |
| The offset in a local `int`, in words or in bytes, or a reference to an array of two corners | 95 | 40.6% |
