# GeomMesh::Set (0x802E4F8C)

**99.1% in trial.py's exact score, 98.1% (objdiff), 2026-12-21, geomlib lane.** 483 instructions
against 482. Both loops index the data's array from the last element down, the matrix rows go
through `m3row`, the plane through `PlaneThrough` with its `v4xyz` dot product, and the local box
through `LocalBounds()` with a local `points` pointer. That settles every point under "What is left"
below except these two:

1. **The points loop's counter.** The target counts it down (`subic. r27`); ours drops it and
   compares the source pointer with the array's start (`cmpw r10,r7`). With a counter of its own
   and `while (--i >= 0)` the count comes back, but in r10, not in the r27 the planes loop uses.
2. **PlaneThrough(normal, point).** The target loads `point.x` before it takes the plane's
   address; ours the other way round.
The empty mesh's box, written through `Min()` and `Max()`, now matches.

Tried before the empty mesh matched (trial score, against 98.7 then): one `i` for all three loops
94.6; a counter for each loop 96.8 to 97.8; one `points` for both uses 98.4; `points = data->mPoints`
98.3; `v4mul(points[i], mScale)` 96.0; mMax through `mLocalBounds` 96.1; box members through
`Min()`/`Max()` accessors 97.8; a `SetPoint` member on the box 98.7 (no change); the dot product with
its operands swapped 98.0, or on the COORD3 views passed to PlaneThrough 98.2; accessors for the
arrays' elements 98.7 (no change).

Tried on the 99.1 form for the counter: GCC drops a loop's counter when a pointer declared in the
function can stand in for it, and keeps it when the array's address is an inline's parameter or an
expression. The points loop moved into an inline that takes the array gives 97.5 (the count comes
back, in r7); both loops in one inline 90.2, or 92.3 with the inverse taken by reference; `while
(--i >= 0)` loops 93 to 95.5; every array read through accessors 84 to 89.4. The missing form has
one counter for both loops and no pointer declared for the points.

**90.32% (full report), 90.22% (direct objdiff), 70.42% in trial.py, 2026-12-03.** The target
walks the record's point and plane arrays backward through separate source registers while
indexing the owned destination arrays. The source now starts each cursor at the end of its
record array and decrements it before use. A positive-count check keeps the cursor at the
base when the array is empty, including for an empty record's null pointer. Source and
destination visit the same indices in the same order as before.

On the same pinned compiler, the previous indexing measured 88.32% in the full report and
67.50% in trial.py. An unguarded one-past cursor measured 90.26% direct objdiff and would do
pointer arithmetic even for a negative count. Moving each entire loop inside a positive-count
branch measured 88.08%. Keeping the start-index loop with a guarded cursor setup measured 89.01%.
Guarding the start and using a decrementing `do` loop measured 88.57%.

The target computes each source address at the last element and steps down after the loads.
The source starts one past the last element and steps down before the loads, which produces an
update-form load in the point loop. The compiler also keeps the address of `mScale` in a saved
register, and the inverse matrix and plane temporaries still use different loads and addresses.
There are 478 emitted instructions against 482 in the target.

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
