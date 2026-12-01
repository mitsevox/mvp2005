// geomobb.cpp: GeomObb, the collision shape for an oriented box.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomobb.cpp" (the asserts' __FILE__).
// The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp (geomlib is
// one unit). Its place there (the map's edges are open): from the destructor at 0x802E6124 (vtable
// slot 2), after geommesh.cpp's last assert, to Prepare at 0x802E715C (slot 1), before GeomRay's
// destructor. Transform (0x802E66DC) is not written yet.
#include "common/geomlib/geomobb.h"

// Frees the carried shape with the box.
GeomObb::~GeomObb() {
    delete mChild;
}

// Sets the untransformed box: placed by matrix, halfSize along each axis.
void GeomObb::Set(const MATRIX4& matrix, const COORD4& halfSize) {
    mLocalMatrix = matrix;
    v4copy(&mHalfSize, halfSize);
}

// Makes this new box a copy of src at scale (the position by scale x, the size by each of
// scale's components), carrying a clone of src's shape.
void GeomObb::CopyFrom(const GeomObb* src, const COORD4* scale) {
    CopyProperties(src);
    mLocalMatrix = src->mLocalMatrix;
    COORD4& origin = *(COORD4*)mLocalMatrix.m44[3];
    v4copy3(&origin, v4scale3(origin, scale->x));
    v4copy(&mHalfSize, GeomVec4(src->mHalfSize.x * scale->x, src->mHalfSize.y * scale->y,
                                src->mHalfSize.z * scale->z, src->mHalfSize.w));
    mMatrix = mLocalMatrix;
    mChild = src->mChild->Clone(scale);
}

// Sets the box to src (a box) at scale: the position by scale x, the size's x and y by scale y and
// its z by scale x; the carried shape follows src's.
void GeomObb::SetScaled(const Geom* src, const COORD4* scale) {
#line 151 "/mvp2004/source/common/geomlib/geomobb.cpp"
    GEOM_ASSERT(src->mType == GEOM_OBB);
    const GeomObb* obb = (const GeomObb*)src;
    COORD4& origin = *(COORD4*)mLocalMatrix.m44[3];
    v4copy3(&origin, v4scale3(*(const COORD4*)obb->mLocalMatrix.m44[3], scale->x));
    v4copy((COORD4*)mMatrix.m44[3], origin);
    mHalfSize.x = obb->mHalfSize.x * scale->y;
    mHalfSize.y = obb->mHalfSize.y * scale->y;
    mHalfSize.z = obb->mHalfSize.z * scale->x;
    mHalfSize.w = obb->mHalfSize.w;
    mChild->SetScaled(obb->mChild, scale);
}

// Returns a new box like this one at scale.
Geom* GeomObb::Clone(const COORD4* scale) {
    GeomObb* copy = new GeomObb;
#line 171
    GEOM_ASSERT(copy != 0);
    copy->CopyFrom(this, scale);
    return copy;
}

// Moves the carried shape onto the box (the box itself needs nothing more).
void GeomObb::Prepare() {
    mPrepared = 1;
    if (mChild != 0)
        mChild->Transform(&mMatrix, true);
}
