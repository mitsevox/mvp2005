# GeomMesh::Set (0x802E4F8C)

**88.3% (objdiff), 67.5% in trial.py, 2026-12-01, geomlib lane.** 482 instructions in the target,
475 in ours. Both branches, the plane rebuild and the local box are in place; the stack layout
matches (the 3x3 matrix at sp+0x08, the point at +0x30, the normal at +0x40, temporaries at
+0x50..+0x78).

**Matched, as far as it was taken.**
- The matrix, point and normal are declared together at the top of the scaled branch. Declared
  where they are first used, the points loop's temporaries take sp+0x08 and the rest shifts
  (47.3 against 62.2).
- Each point is `v4copy(&mPoints[i], v4mul(...))`: the target copies the product float by float.
  `mPoints[i] = v4mul(...)` copies it with lwz/stw (45.6).

**What is left.**
- Both loops read the record's array through a pointer that steps down by 16 (r10 in the
  points loop, r29 in the planes loop) and write the mesh's array through an offset. Ours uses one
  offset for both.
- The points loop reloads mScale from the object on every pass; ours keeps mScale's address in a
  register from the copy at the top.
- The three rows of the matrix are written through row pointers (r28, r9 = sp+0x14, r11 =
  sp+0x20), and the plane loop reads the matrix through r28. Written through
  `COORD3* rows = (COORD3*)inverse.m33`, ours takes 67.5 against 62.2 for
  `(COORD3*)inverse.m33[i]`, but still writes row 0 and reads the matrix at fixed stack offsets.
- PlaneThrough reads the normal and the point through registers (r9, r11); ours at fixed
  offsets.
