# GeomMesh::Transform (0x802E58CC)

**95.1% (objdiff), 67.8% in trial.py, 2026-12-01, geomlib lane.** 510 instructions in the target
and in ours.

**What it does.** With mUniformScale set, the mesh reads the data's unscaled arrays: mMatrix is
the matrix, mInverse is its rigid inverse with rows 0 to 2 divided by the scale, and mBounds is
the local box under the matrix with rows 0 to 2 scaled. Otherwise mMatrix and mInverse are the
matrix and its rigid inverse, and mBounds is the local box under mMatrix. mPrepared is then set
when the mesh has no arrays of its own. keepPrevious is not read.

**Matched, as far as it was taken.**
- The rigid inverse is the same 16-float-parameter inline that GeomObb::Transform's ledger
  describes (`m4invertrigid` over `m4set`), and the bounds are the same three-loop inline
  (`TransformBox`).
- TransformBox declares `lo, hi, e` together, then assigns them. Declared at their first use,
  their stack slots move (66.1 against 67.8).
- The scaled matrix's rows are written through `COORD4* rows = (COORD4*)scaled.m44`; the target
  keeps the row addresses in registers. Through `(COORD4*)scaled.m44[i]` each row is at a fixed
  offset (56.0, 508 instructions).
- The inverse's rows are divided with `v4divby`, one reciprocal per row then the scale.
  `v4scaleby(row, 1.0f / s)` at each row gives 62.7 (504 instructions).
- Both branches copy the matrix and invert it, as the target has that code twice. Hoisted
  above the `if`, it is emitted once: 22.1 (404 instructions).

**What is left.** Register allocation only: the target keeps the bounds loop's outer counter in
r0, ours in a saved register, and the two use r27 and r28 the other way round for this and
matrix.
