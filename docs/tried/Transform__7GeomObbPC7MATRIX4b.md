# GeomObb::Transform (0x802E66DC)

**Not written; best form 61.3% in trial.py, 2026-12-01, geomlib lane.** 672 instructions.

**What it does.** Three ways in, then one tail:
- byte +2 set (a shape that has not moved yet): `mMatrix = mLocalMatrix * matrix`, `mPrevMatrix =
  mMatrix`, `mPrevInverse` = the inverse of `mPrevMatrix`, byte +2 cleared;
- else, `keepPrevious` set: `mPrevMatrix = mMatrix`, `mPrevInverse` = its inverse, then `mMatrix =
  mLocalMatrix * matrix`;
- else only `mMatrix = mLocalMatrix * matrix`.

Then mPrepared = 0. The box in the shape's own space (+0x10..+0x2F) is set to minus and plus
`mHalfSize`, and mBounds (+0x30) is the box around that box under `mMatrix`: it starts at the
translation row and each axis adds the smaller and larger of `m[j][i] * min[j]` and
`m[j][i] * max[j]`.

Each product goes through a 0x40-byte local built by an out-of-line empty constructor
(0x8035F4E8), then through a second stack copy into `mMatrix` (word copies). The inverse is the
3x3 transposed, with translation row `-(t . row i)`, and 0, 0, 0, 1 in the last column. All 16
values are stored to the stack and loaded back before they go into `mPrevInverse` one float at a
time: that is an inline with 16 float parameters under -ffloat-store.

**Matched, as far as it was taken:**
- The bounds loop matches inside an inline that takes the result box, the local box and the
  matrix. Its three floats share stack slots with the earlier inlines' parameters. Written
  directly in Transform, they take fresh slots: 48.4 against 55.5 at the time.
- The inverse matches as an inline with 16 float parameters.
- The multiply's arithmetic matches when the row of the left matrix is read as a
  `const COORD4& v` (v.x..v.w). Reading `a.m44[i][k]` reloads all four values after each store
  (26.3); the target reloads only three.

**What is left.** The multiply loop's output address. The target keeps an offset (`r10 += 16`)
and recomputes the base, `addi r11,r1,72`, inside the loop: the row's x goes through
`stfsx r11,r10` and y, z, w through `r9 = r11 + r10`. Ours either turns the output row into a
pointer it steps by 16, or folds the element offsets into separate bases. The register
allocation differences that follow from this are most of the remaining diff.

**Tried for the multiply's output (trial.py on geomlib_all.cpp with `--src`, whole function):**
- a local `GeomMatrix r` written as `r.mat.m44[i][j]` (55.5, with an extra saved register and a
  176-byte frame where the target has 168);
- `float* out = r.mat.m44[i]`, `COORD4& o = *(COORD4*)r.mat.m44[i]`, or a `COORD4 row[4]` matrix
  class (57.2, the same frame problem);
- the loop in an inline that writes through a `MATRIX4*` (or a member function of the matrix
  class), output as `r->m44[i][j]` (60.3), or through a `float*`, `COORD4&` or `COORD4*` row
  (61.3, frame 168 as in the target);
- `r->m[i * 4 + j]`, a loop over `i += 4` up to 16, `((COORD4*)r)[i]`: 61.3 or 60.3;
- a per-row inline `v4multto(COORD4* r, const COORD4& v, const MATRIX4& m)`: 61.3 (through a
  pointer) or 57.2 (on a local);
- a `MATRIX4*` or `MATRIX4&` local pointing at the local matrix: 60.3 or 61.3.

**Bounds loop note.** `float b, a, e;` declared together and assigned e, then b, then a gives
61.3. The same three declared at their first assignment give 60.4. That steers stack slots, so
it needs a reason before it goes in the source.
