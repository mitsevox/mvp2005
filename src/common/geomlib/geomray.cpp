// geomray.cpp: GeomRay, the collision shape for a thick ray.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomray.cpp" (the asserts' __FILE__).
// The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp (geomlib is
// one unit). Its place there (both edges exact): from the destructor at 0x802E71AC (slot 2 of
// _vt.7GeomRay, 0x80664CD8), right after the OBB shape's Prepare (slot 1 of its vtable,
// 0x80664B98), to Prepare at 0x802E78D4, the last function before the skeleton's constructor.
#include "common/geomlib/geomray.h"

// Frees the ray.
GeomRay::~GeomRay() {
}

// Makes this new ray a copy of src. scale is not used: Clone passes it, but the radius is copied
// as it is.
void GeomRay::CopyFrom(const GeomRay* src, const COORD4* scale) {
    CopyProperties(src);
    v4copy(&mLocalStart, src->mLocalStart);
    v4copy(&mLocalDir, src->mLocalDir);
    mRadius = src->mRadius;
    mMaxLength = src->mMaxLength;
    mInvMaxLength = src->mInvMaxLength;
}

// Sets the ray's radius to src's (a ray) scaled by scale x.
void GeomRay::SetScaled(const Geom* src, const COORD4* scale) {
#line 55 "/mvp2004/source/common/geomlib/geomray.cpp"
    GEOM_ASSERT(src->mType == GEOM_RAY);
    mRadius = ((const GeomRay*)src)->mRadius * scale->x;
}

// Returns a new ray that is a copy of this one.
Geom* GeomRay::Clone(const COORD4* scale) {
    GeomRay* copy = new GeomRay;
#line 72
    GEOM_ASSERT(copy != 0);
    copy->CopyFrom(this, scale);
    return copy;
}

// Moves the ray by matrix, makes its direction unit length and works out the end point, then
// sets the bounds to the box around both ends grown by the radius. keepPrevious is not used.
void GeomRay::Transform(const MATRIX4* matrix, bool keepPrevious) {
    v4copy(&mStart, v4mult(mLocalStart, *matrix));
    v4copy(&mDir, v4mult(mLocalDir, *matrix));
    v4normalize(&mDir);
    v4copy(&mEnd, v4add(mStart, v4scale(mDir, mMaxLength)));
    mPrepared = 0;
    mBounds.SetSphere(mStart, mRadius);
    mBounds.EncloseSphere(mEnd, mRadius);
}

// Brings the ray up to date for the intersection tests: the squared radius.
void GeomRay::Prepare() {
    mPrepared = 1;
    mRadiusSq = mRadius * mRadius;
}
