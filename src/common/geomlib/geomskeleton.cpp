// geomskeleton.cpp: GeomSkeleton, the collision shape whose parts follow a skeleton's joints.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomskeleton.cpp" (the asserts'
// __FILE__). The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp
// (geomlib is one unit). Its place there (the map's edges are open): from the constructor at
// 0x802E78EC, after GeomRay::Prepare, to UpdateBounds at 0x802E7E60, which Transform calls and
// which asserts through this file's path; geomsphere.cpp's SetScaled follows at 0x802E7FA8.
#include "common/geomlib/geomskeleton.h"

// Builds a skeleton with no bones.
GeomSkeleton::GeomSkeleton() {
    mType = GEOM_SKELETON;
    mNumBones = 0;
    mBones = 0;
    mOwnsBones = 0;
}

// Frees the bones with the skeleton.
GeomSkeleton::~GeomSkeleton() {
    Release();
}

// Frees each bone's shape, and the bone array when the skeleton allocated it.
void GeomSkeleton::Release() {
    if (mBones != 0) {
        for (int i = 0; i < mNumBones; i++)
            delete mBones[i].mGeom;
        if (mOwnsBones) {
            delete[] mBones;
            mOwnsBones = 0;
        }
        mNumBones = 0;
        mBones = 0;
    }
}

// Gives the skeleton count bones.
void GeomSkeleton::SetBones(GeomBone* bones, int count) {
    mBones = bones;
    mNumBones = count;
}

// Makes this empty skeleton a copy of src at scale: its own bone array, with clones of src's
// shapes on the same joints.
void GeomSkeleton::CopyFrom(const GeomSkeleton* src, const COORD4* scale) {
    CopyProperties(src);
    mOwnsBones = 1;
    GeomBone* bones = new GeomBone[src->mNumBones];
#line 99 "/mvp2004/source/common/geomlib/geomskeleton.cpp"
    GEOM_ASSERT(bones != 0);
    for (int i = 0; i < src->mNumBones; i++) {
        bones[i].mGeom = src->Bone(i).mGeom->Clone(scale);
        bones[i].mGeom->Parent() = this;
        bones[i].mJoint = src->Bone(i).mJoint;
    }
    SetBones(bones, src->mNumBones);
}

// Sets each bone's shape to src's (a skeleton) matching one at scale.
void GeomSkeleton::SetScaled(const Geom* src, const COORD4* scale) {
#line 121
    GEOM_ASSERT(src->mType == GEOM_SKELETON);
    const GeomSkeleton* skeleton = (const GeomSkeleton*)src;
    for (int i = 0; i < skeleton->mNumBones; i++)
        mBones[i].mGeom->SetScaled(skeleton->Bone(i).mGeom, scale);
}

// Returns a new skeleton whose shapes are clones of these at scale.
Geom* GeomSkeleton::Clone(const COORD4* scale) {
    GeomSkeleton* copy = new GeomSkeleton;
#line 139
    GEOM_ASSERT(copy != 0);
    copy->CopyFrom(this, scale);
    return copy;
}

// Moves each bone's shape by its joint's matrix, each keeping its previous place.
void GeomSkeleton::Transform(const MATRIX4* matrices, bool keepPrevious) {
#line 156
    GEOM_ASSERT(matrices != 0);
    for (int i = 0; i < mNumBones; i++)
        mBones[i].mGeom->Transform(&matrices[mBones[i].mJoint], true);
    UpdateBounds();
    mPrepared = 1;
}

// Fits mBounds around the bones' shapes. Needs at least one bone.
void GeomSkeleton::UpdateBounds() {
#line 179
    GEOM_ASSERT(mNumBones > 0);
    mBounds = mBones[0].mGeom->mBounds;
    for (int i = 1; i < mNumBones; i++)
        mBounds.Enclose(mBones[i].mGeom->mBounds);
}
