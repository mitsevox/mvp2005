// geomsphere.cpp: GeomSphere, the collision shape for a moving sphere.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomsphere.cpp" (the asserts' __FILE__).
// The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp (geomlib is
// one unit). Its place there (the map's edges are open): from SetScaled at 0x802E7FA8 (slot 5 of
// _vt.10GeomSphere, 0x80664C98), after the skeleton shape's code (0x802E7E60 asserts through
// geomskeleton.cpp's path), to Prepare at 0x802E84E0 (slot 1). The destructor and Clone are
// inlines in geomsphere.h; the unit writes them after its last file (0x802F3A04, 0x802F3A80).
#include "common/geomlib/geomsphere.h"

// Sets the sphere's centre to src's (a sphere) scaled by scale x, and its radius to src's.
void GeomSphere::SetScaled(const Geom* src, const COORD4* scale) {
#line 39 "/mvp2004/source/common/geomlib/geomsphere.cpp"
    GEOM_ASSERT(src->mType == GEOM_SPHERE);
    const GeomSphere* sphere = (const GeomSphere*)src;
    v4copy(&mLocalCenter, v4scale(sphere->mLocalCenter, scale->x));
    SetRadius(sphere->mRadius);
}

// Moves the sphere by matrix. With keepPrevious the old centre is kept first, so the sphere
// sweeps from there to the new one; the bounds take in the whole sweep, grown by the radius.
void GeomSphere::Transform(const MATRIX4* matrix, bool keepPrevious) {
    if (keepPrevious) {
        v4copy(&mPrevCenter, mCenter);
        v4copy(&mPrevOffset, mOffset);
    }
    v4copy(&mCenter, v4mult(mLocalCenter, *matrix));
    const COORD4& translation = *(const COORD4*)matrix->m44[3];
    v4copy(&mOffset, v4sub(mCenter, translation));
    v4copy(&mSweep, v4sub(mCenter, mPrevCenter));
    mSweepLength = v4length(mSweep);
    v4scaleby(&mSweep, 1.0f / mSweepLength);
    v4copy(&mBounds.mMin, mCenter);
    v4copy(&mBounds.mMax, mCenter);
    mBounds.EnclosePoint(mPrevCenter);
    mBounds.Grow(mRadius);
    mPrepared = 0;
}

// Brings the sphere up to date for the intersection tests: mRay along the last move (straight
// down when the sphere has not moved), in the sphere's material.
void GeomSphere::Prepare() {
    mPrepared = 1;
    if (mSweepLength < 0.001f)
        v4copy(&mSweep, GeomVec4(0.0f, -1.0f, 0.0f, 0.0f));
    mRay.Set(mPrevCenter, mSweep, mRadius, mSweepLength);
    mRay.Material() = Material();
    mRay.Transform(&gIdentityMatrix.matrix, true);
}
