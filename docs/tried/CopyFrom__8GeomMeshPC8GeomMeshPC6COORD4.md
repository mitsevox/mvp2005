# GeomMesh::CopyFrom (0x802E4D50) and GeomMesh::SetScaled (0x802E4DFC)

**CopyFrom 75.4%, SetScaled 81.4% (objdiff); 48.8% and 61.4% in trial.py, 2026-12-01, geomlib
lane.** Both have the target's instruction count (43 and 57). Each multiplies src's scale (+0xE0)
by `scale` component by component and passes the product to Set.

**Matched, as far as it was taken.** The product is built by GeomVec4's four-float constructor:
its parameters go to sp+0x18..0x24 and the object is built in place at sp+0x08, whose address
(r9) is then passed to Set. `GeomVec4 s(src->mScale.x * scale->x, ...)` gives that: two stack
vectors and the frame of 0x38, as in the target.

**What is left.** The order the products are scheduled in. The target loads scale x and w first,
then src's x and w, and multiplies x and w before y and z. Ours multiplies x, y, z, w in order.

**Tried (trial.py on geomlib_all.cpp, CopyFrom):**
- `GeomVec4 s(...)` with scale's components on the left of each product (48.8);
- `const COORD4& sc = *scale` and the products through it (48.8);
- `const COORD4& m = src->mScale` and the products through it: x and w first, as in the target,
  but the reference takes a register the target does not (55.2);
- the same with both references, or `const COORD4* m` (55.2);
- `GeomVec4 s = v4mul(src->mScale, *scale)` (37.2), or with the operands swapped (37.2);
- `COORD4 s; v4copy(&s, v4mul(...))` (18.9: a third stack vector, frame 0x48);
- `GeomVec4 s; s = v4mul(...)`, `COORD4 s = v4mul(...)` (27.1: a word copy);
- the components assigned one by one into `s` (33.8: no parameter homes);
- Set taking the scale by value (39.1: the copy is made with lwz/stw).
