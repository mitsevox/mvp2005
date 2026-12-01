# GeomCone::Precompute (0x802E2C50)

Committed: 89.0% (objdiff), `PlaneThrough` calling GeomPlane's constructor directly. The best
score, 97.6%, needed the `MakePlane` pass-through, a fake match removed on 2026-12-01 (below).

**What is left.** For `mBasePlane` the target reads the negated axis temp (sp+0x20) two ways:
n.x from 0x20(r1), n.y and n.z through a register holding sp+0x20 (for the dot product), and n.y,
n.z again from 0x24(r1)/0x28(r1) for the four float homes (0x30..0x3C) that feed the out-of-line
GeomPlane(float, float, float, float). Ours folds every access to a frame offset, so it loads each
component once; the register allocation then differs (r27/r28 swap) through the function.

**Source shape that got this far** (geomcone lane, 2026-09-30):
`mBasePlane = PlaneThrough(v4neg(mAxis), mBase); mTopPlane = PlaneThrough(mAxis, mTop);` (before
the plain-COORD4 rework, `-mAxis` through a COORD4 operator; same score) with
`PlaneThrough(const COORD4& n, const COORD4& p) { return MakePlane(n.x, n.y, n.z, -dot); }` and
`MakePlane(float, float, float, float) { return GeomPlane(a, b, c, d); }`. The second plane then
matches exactly. The end-type tail needs if/else (a `?:` lets the scheduler hoist the second load).

**Tried, no better:** the dot as a separate inline (by reference, by pointer, as a COORD4 member,
either operand order); n as a named local (function scope or its own block); n by value in
PlaneThrough; a PlaneBehind(dir, p) wrapper doing the negation; d as a local; SetPlane(GeomPlane&,
n, p) writing the member; unary minus as a COORD4 member; a loop over the two end types.

**Fidelity fix (2026-09-30).** Both helpers moved from the .cpp to `geomlib.h` beside GeomPlane
(helpers never live in a .cpp); `MakePlane` now carries a `// fake match:` label, since nothing
shows EA had a pass-through, and `PlaneThrough` a `// MATCH:` note. Score unchanged, 97.6%.
Scored without them (objdiff):
- `PlaneThrough` calling `GeomPlane(n.x, n.y, n.z, -dot)` directly, no MakePlane: 89.0%.
- Both planes written out in Precompute (`COORD4 down = -mAxis;` then
  `GeomPlane(down.x, down.y, down.z, -(dot))` and the same with mAxis/mTop): 86.7%.
- `PlaneThrough` building a named `GeomPlane plane(...)` and returning it: 81.3%.
- C-style pointer helper `SetPlane(GeomPlane* r, const COORD4& n, const COORD4& p)` doing
  `*r = GeomPlane(n.x, n.y, n.z, -(dot));`, called for both planes: 86.3% (on the plain COORD4).
- Without MakePlane on the plain COORD4: still 89.0%.

Every form rule 3 required then lost by more than 5 points, so MakePlane's fake match stood.

**Fake match removed (2026-12-01).** The owner's rule (docs/fidelity.md): no fake matches, and
the test is whether an EA dev could have written it. A pass-through around a constructor that
can be called directly fails that test, so `MakePlane` is gone and `PlaneThrough` calls
`GeomPlane(...)` itself: 89.0% (objdiff, measured again on this date). The 97.6% analysis above
is the next thing to explain: something in EA's form homes the four plane values, and it is not
found yet.
