// geomspheregroup.cpp: GeomSphereGroup, the collision shape made of a fixed set of spheres.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomspheregroup.cpp" (the asserts'
// __FILE__). The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp
// (geomlib is one unit). Its place there (the map's edges are open): from the constructor at
// 0x802E869C, after geomsphere.cpp's Prepare, to Prepare at 0x802E8FA4 (vtable slot 1), the
// highest-addressed function the class's vtable (0x80664C58) holds; geomspheremesh.cpp's asserts
// start in the function after it.
#include "common/geomlib/geomspheregroup.h"

// Builds an empty group.
GeomSphereGroup::GeomSphereGroup() {
    mType = GEOM_SPHERE_GROUP;
    mSet = 0;
    mNumSpheres = 0;
    mSpheres = 0;
}

// Frees the spheres with the group.
GeomSphereGroup::~GeomSphereGroup() {
    Release();
}

// Frees the spheres and lets go of the set.
void GeomSphereGroup::Release() {
    FreeSpheres();
    if (mSet != 0) {
        mSet->mRefCount--;
        mSet = 0;
    }
}

// Makes this group a copy of src at scale, built from the same set.
void GeomSphereGroup::CopyFrom(const GeomSphereGroup* src, const COORD4* scale) {
    CopyProperties(src);
    Set(src->mSet, true, scale);
}

// Returns a new group from the same set at scale.
Geom* GeomSphereGroup::Clone(const COORD4* scale) {
    GeomSphereGroup* copy = new GeomSphereGroup;
#line 87 "/mvp2004/source/common/geomlib/geomspheregroup.cpp"
    GEOM_ASSERT(copy != 0);
    copy->CopyFrom(this, scale);
    return copy;
}

// Makes count new spheres (count must be at least 1). Does not free old ones.
void GeomSphereGroup::AllocSpheres(int count) {
#line 102
    GEOM_ASSERT(count > 0);
    mNumSpheres = count;
    mSpheres = new GeomSphere[count];
}

// Frees the spheres, leaving none.
void GeomSphereGroup::FreeSpheres() {
    delete[] mSpheres;
    mNumSpheres = 0;
    mSpheres = 0;
}

// Rebuilds the group from set: one sphere for each of the set's, its centre and radius scaled by
// scale (the radius by scale x), in the group's own user value and material.
void GeomSphereGroup::Set(GeomSphereSet* set, bool canTransform, const COORD4* scale) {
#line 130
    GEOM_ASSERT(set != 0);
    Release();
    mSet = set;
    set->mRefCount++;
    mCanTransform = canTransform;
    int count = set->mNumSpheres;
    AllocSpheres(count);
    GeomSphere* sphere = mSpheres;
    for (int i = 0; i < count; i++, sphere++) {
        const GeomSphereDef& def = set->mSpheres[i];
        COORD4 center;
        v4copy(&center, v4mul(def.mCenter, *scale));
        v4copy(&sphere->mLocalCenter, center);
        sphere->SetRadius(def.mRadius * scale->x);
        sphere->UserValue() = UserValue();
        sphere->Material() = Material();
    }
}

// A sphere group cannot be set from another: it asserts.
void GeomSphereGroup::SetScaled(const Geom* src, const COORD4* scale) {
#line 170
    GEOM_ASSERT(src->mType == GEOM_SPHERE_GROUP);
    GEOM_ASSERT(0);
}

// Moves every sphere by matrix; the group's bounds take in all of them.
void GeomSphereGroup::Transform(const MATRIX4* matrix, bool keepPrevious) {
#line 183
    GEOM_ASSERT(mCanTransform);
    v4copy(&mBounds.mMin, GeomVec4(1000000.0f, 1000000.0f, 1000000.0f, 1.0f));
    v4copy(&mBounds.mMax, GeomVec4(-1000000.0f, -1000000.0f, -1000000.0f, 1.0f));
    GeomSphere* sphere = mSpheres;
    for (int i = mNumSpheres; i > 0; i--, sphere++) {
        sphere->Transform(matrix, keepPrevious);
        mBounds.Enclose(sphere->mBounds);
    }
    mPrepared = 0;
}

// A sphere group has nothing of its own to prepare (the same body as Geom's).
void GeomSphereGroup::Prepare() {
    mPrepared = 1;
}
