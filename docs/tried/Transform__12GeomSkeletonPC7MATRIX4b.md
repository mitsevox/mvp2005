# GeomSkeleton::Transform (0x802E7D88)

**99.8% (objdiff; trial.py 98.1), 2026-12-01, geomlib lane.** One instruction differs: the
address of a bone's joint matrix is added as `add r4,r4,r28` (the scaled joint index first) in the
target and `add r4,r28,r4` (the matrices pointer first) in ours. Everything else lines up.

**Tried, none better (trial.py on geomlib_all.cpp with `--src`):**
- `matrices + mBones[i].mJoint` and `mBones[i].mJoint + matrices` (98.1);
- the joint in a local `int joint` first, with `&matrices[joint]` or `matrices + joint` (98.1);
- a local `const MATRIX4& matrix = matrices[...]` passed as `&matrix` (98.1); a local copy of the
  `matrices` pointer before the loop (98.1);
- the shape in a local `Geom* geom` first (98.1);
- `mJoint` as `unsigned int` (98.1);
- the address through `const char*` and `sizeof(MATRIX4)` (98.1, and not a plausible form);
- the bone through `GeomBone& bone = mBones[i]` or `GeomBone* bone = &mBones[i]` (94.4);
- `Bone(i)` (the const accessor CopyFrom and SetScaled use) for the joint (98.1), for the shape
  or for both (94.4).

**What is left.** The operand order of one add, which none of the plausible forms of the index
changes.
