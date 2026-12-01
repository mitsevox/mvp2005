# GeomSphere::Prepare (0x802E84E0)

**99.9% (objdiff; trial.py 99.1), 2026-12-01, geomlib lane.** One instruction differs: the inlined
`GeomRay::Set` stores the radius into `mRay.mRadius` through the sphere's `this` in the target
(`stfs f13,272(r31)`, 0x60 + 0xB0), and through Set's own `this` (r28 = r31 + 0x60) in ours
(`stfs f13,176(r28)`). Everything else lines up, including the float homes of Set's radius and
reach (sp+8, sp+12), the copies of start and dir (through r31 + 0xC0 / 0xD0), and the reach
stores in the branch (through r28).

**Tried, none better (trial.py on geomlib_all.cpp with `--src`):**
- the radius store moved before the copies (90.1), before the assert (80.2), after the reach
  branch (90.1);
- an inline `GeomRay::SetRadius(float)` called from Set (96.4, two more instructions);
- Set without the radius, with `mRay.mRadius = mRadius` after the call (87.3) or before it
  (80.9);
- the radius by `const float&` (88.2), the reach by `const float&` (86.9);
- a local `float radius = mRadius` in Prepare (80.4); `this->mRadius` in Prepare or in Set (same
  99.1);
- `maxLength > 0.00001f` in place of `!(maxLength <= 0.00001f)` (96.8 without `-ffast-math`;
  with it, the plain form is what the source uses, and the radius store is unchanged, still 99.9).

**What is left.** In the target, the address of the radius store folds into the sphere's pointer
the way the `v4copy` destinations (`&mLocalStart`, `&mLocalDir`) do, so in EA's form the store
probably goes through an address expression, not a plain member assignment. No plausible form
for that has been found yet.
