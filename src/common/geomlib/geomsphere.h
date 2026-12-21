// geomsphere.h: GeomSphere, the collision shape for a moving sphere. The folder is geomsphere.cpp's
// (EA's path string); this header's own path is not in the binary.
#ifndef GEOMSPHERE_H
#define GEOMSPHERE_H

#include "common/geomlib/geomray.h"

// A sphere that remembers where it was: Transform can keep the last centre, and Prepare sets up
// mRay along the move from there to the new centre, with the sphere's radius.
class GeomSphere : public Geom {
public:
    GeomRay mRay;          // 0x060 from mPrevCenter along mSweep, mSweepLength long, mRadius thick
    COORD4 mLocalCenter;   // 0x120 the centre before Transform
    COORD4 mCenter;        // 0x130 the centre, from Transform (GeomCone places its end spheres here)
    COORD4 mPrevCenter;    // 0x140 mCenter before the last Transform that kept it
    COORD4 mOffset;        // 0x150 mCenter less the transform's translation row
    COORD4 mPrevOffset;    // 0x160 mOffset before the last Transform that kept it
    COORD4 mSweep;         // 0x170 the unit direction from mPrevCenter to mCenter
    float mSweepLength;    // 0x180 how far the centre moved
    float mRadius;         // 0x184
    float mRadiusSq;       // 0x188 mRadius * mRadius

    GeomSphere() {
        mType = GEOM_SPHERE;
    }

    virtual void Prepare();
    virtual ~GeomSphere() {}
    // Returns 0: a sphere has no Clone of its own.
    virtual Geom* Clone(const COORD4* scale) { return 0; }
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious);

    const COORD4& Center() const { return mCenter; }
    float RadiusSq() const { return mRadiusSq; }
    void SetRadius(float radius) {
        mRadius = radius;
        mRadiusSq = radius * radius;
    }
};

#endif
