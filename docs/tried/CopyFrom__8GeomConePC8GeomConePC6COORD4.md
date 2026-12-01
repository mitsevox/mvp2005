# GeomCone::CopyFrom (0x802E22EC), and GeomCone::SetScaled (0x802E247C)

**Committed (2026-12-01, geomlib lane): 95.9% / 95.7%** (objdiff 95.88 / 95.73).
`const COORD4& base = src->mLocalBase; v4copy(&mLocalBase, GeomVec4(v4scale3(base, scale->x),
base.w));`, with a second GeomVec4 constructor `(const COORD3&, float)` in place of `v4set3`. The
temporary built in the full expression frees its stack slot at the end of the statement, so the
radii's temporaries reuse sp+8 and sp+16 as the target's do. A named local `COORD4 t` keeps its
slot (95.8, #11 below).

**What is left: the copy's order.** The target loads all four floats of the temporary before it
stores any. Ours interleaves them. The RTL dumps (`-dS`) show why: the sched pass gives each load a
memory dependence on the store through the `&mLocalBase` pointer, but none on the store through
`this`.

**Rejected as a fake match (#86 review, Hostile REDO and Accuracy FIX):** naming the destination,
as in `COORD4& base = mLocalBase; v4copy(&base, ...)` (or `COORD4* base = &mLocalBase`), gives 100 /
100. The review measured that removing only that line returns 96.0 / 95.9 (trial.py; objdiff 95.88 / 95.73). So the reference exists
only to order loads and stores, which is the same mechanism as the `dst` alias removed earlier the
same day (fidelity rule 4). Two other forms were rejected with it. Reference accessors
(`LocalBase()`, after Geom's `Parent()` and others), suggested by the Accuracy review, also reach
100. They were not taken: nothing shows GeomCone reading its own fields through accessors, so they
would be the same alias in another form. The pairing argument for keeping `base` failed too,
because the next line copies mLocalAxis directly.

**Ruled out on the way** (trial.py, CopyFrom; all 96.0 or worse): `-fno-strict-aliasing` and
`-fstrict-aliasing` (82.0), `-fargument-noalias` (90.0), a `const` temporary, v4copy by reference,
by pointer and by value (39.2), loading into four float locals first (82.7), a struct assignment
(75.0), a `SetLocalBase(const COORD4&)` member, mLocalBase as a class with `operator=`, and a helper
taking the destination and the scale (44.8: its float parameter gets a home).

**Not exact again (2026-12-01): 95.8% / 95.7%** (objdiff), form #11 in `realmath-COORD4.md`: a
COORD3 scale into a 12-byte temporary, `v4set3` into a local `t`, then `v4copy(&mLocalBase, t)`.
The 2026-09-30 exact form (#22) copied through a `COORD4& dst` alias inside a bare block, which
only ordered the loads and stores: a fake match, removed under the owner's 2026-12-01 rule
(docs/fidelity.md). Measured on this date: #11 95.8 / 95.7; the same with `t` copied field by
field (`mLocalBase.x = t.x` ...) 96.7 / 97.8, not used because the unit copies with `v4copy`
everywhere else (rule 5); plain `v4set3(&mLocalBase, ...)` 79.1 / 81.8. What is left: through
`v4copy(&mLocalBase, t)` the four loads and stores interleave, where the target does all four
loads first. What follows is the history before 2026-09-30.

Both have the same miss, so this entry covers both.

**Committed now** (2026-09-30, after the COORD4 layout check): `mLocalBase = COORD4(base.x *
scale->x, base.y * scale->x, base.z * scale->x, base.w);`, 78.7% (CopyFrom) and 78.2% (SetScaled),
objdiff. It is one stage short of the target (no COORD3 temporary, no home for scale->x), and the
source says so.

**Why not 95.9%.** Both 95.9% / 95.7% forms read COORD4's x, y, z as a COORD3 in place:
- `(const COORD3&)base`: a cast to a type the value is not, banned by `docs/fidelity.md`.
- COORD4 derived from COORD3 plus `const COORD3& point = base; COORD4(point * s, base.w)`: the
  same code with no cast (committed in #53), undone after the check: the nfsmw decomp
  (dbalatoni13/nfsmw @ 9ca26bc) declares COORD4 as a typedef of UMath::Vector4, a standalone
  x, y, z, w struct with no base (`UVectorMath.h`, `UTypes.h`). No EA build shows a COORD4 built
  on COORD3. That is NFS's math layer rather than realmath, so it is support, not proof; the
  derivation had no evidence of its own beyond the codegen.
A match now needs a form that fits a standalone COORD4 and still gives the COORD3-shaped stage.

**Other cast-free forms scored** (objdiff, CopyFrom / SetScaled):
- The four components straight into `COORD4(x, y, z, w)` through the `base` reference: 78.7 / 78.2
  (committed). Without the reference, `src->mLocalBase.x` etc.: 79.4 / 79.5.
- The same with `float s = scale->x;` first: 83.8 / 84.8 (s homes like the operator's float
  parameter); 83.1 / 82.2 when mLength uses s too. Not committed: a local that is there only to
  get the home back is an unexplained forced shape (checklist item 6).
- `COORD4(COORD3(base.x * s, base.y * s, base.z * s), base.w)`: 78.8 / 81.9 (a COORD3 built only
  to feed the constructor).
- `COORD4(COORD3(base.x, base.y, base.z) * s, base.w)`: 71.6 / 73.5 (an extra copy stage).
- `mLocalBase = src->mLocalBase * s; mLocalBase.w = src->mLocalBase.w;`: 87.9 / 88.5, but it
  multiplies w too, which the target never does: not the game's operations, so not committed.
- Component-wise `mLocalBase.x *= s` after a copy: trial.py 40.4% (CopyFrom). Four separate
  assignments `mLocalBase.x = src->mLocalBase.x * s` ...: trial.py 48.0%.

**Before the fix.** Best was 95.9% (CopyFrom), 95.7% (SetScaled), objdiff; 6 and 7 instructions
differ, all in one copy.

**What is left.** `mLocalBase = <scaled COORD4 temp>` copies the temp at sp+8 into this+0x378. The
target loads all four floats first (y, x, w, z) and then stores x, w, y, z; ours stores x and y
before loading z and w. Everything before and after is identical, including the stack slots.

**Source shape that got this far** (geomcone lane, 2026-09-30):
`const COORD4& base = src->mLocalBase; mLocalBase = COORD4((const COORD3&)base * scale->x, base.w);`
with `COORD3 operator*(const COORD3&, float)` and `COORD4(const COORD3&, float)`. The slot order
(COORD3 temp 0x18, the float parameter's home 0x28, the product homes 0x30..0x38, w's home 0x40)
proves the float parameter belongs to a COORD3 operator, and w is read through the same pointer
as x, y, z (hence the reference). The cast is the weak part; a COORD4 that derives from COORD3
gives the same code.

**Tried, no better:**
- COORD4(x*s, y*s, z*s, w) directly (one stage too few).
- A ScalePoint(const COORD4&, float) inline (float home lands before the COORD3 temp).
- COORD4 derived from COORD3, with COORD3 copy constructor; COORD3 operator= only (the implicit
  COORD4 operator= is then called out of line).
- COORD4 operator= taking its argument by value; returning void; all 24 statement orders
  (xyzw is best; the others also break Transform and PointOnAxis).
- A named local COORD4 then `mLocalBase = local` (slots move).
- A SetBase(const COORD4&) inline; an inline helper writing through a COORD4& out parameter.
- `cone` declared before the assert; no `base` reference (w then loads from cone+0x384).
- Implicit (no user) operator=: gives exactly the target's load/store order but with lwz/stw.
  So the target's copy behaves like a block copy done in float registers; the next idea is
  whatever makes GCC 2.95 treat the temp and the member as unrelated memory (alias sets).
- -O2 / -O1 variants of the flags: worse everywhere.
