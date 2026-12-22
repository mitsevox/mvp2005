// geomray.h: GeomRay, the collision shape for a thick ray (a line from a start point, with a
// radius). The folder is geomray.cpp's (EA's path string); this header's own path is not in the
// binary.
#ifndef GEOMRAY_H
#define GEOMRAY_H

#include "common/geomlib/geom.h"

// A ray with a radius, from a start point along a direction for up to mMaxLength.
class GeomRay : public Geom {
public:
    COORD4 mLocalStart;  // 0x60 the start point before Transform
    COORD4 mLocalDir;    // 0x70 the direction before Transform
    COORD4 mStart;       // 0x80 the start point, from Transform
    COORD4 mDir;         // 0x90 the direction, from Transform, made unit length
    COORD4 mEnd;         // 0xA0 mStart + mDir * mMaxLength
    float mRadius;       // 0xB0 0 when built; SetScaled scales it by scale x
    float mRadiusSq;     // 0xB4 mRadius squared, set by Prepare
    float mMaxLength;    // 0xB8 1e7 when built
    float mInvMaxLength; // 0xBC 1 / mMaxLength

    GeomRay() {
        mType = GEOM_RAY;
        mRadius = 0.0f;
        mMaxLength = 1e7f;
        mInvMaxLength = 1.0f / mMaxLength;
    }

    virtual void Prepare();
    virtual ~GeomRay();
    virtual Geom* Clone(const COORD4* scale);
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious);

    void CopyFrom(const GeomRay* src, const COORD4* scale);

    float& Radius() { return mRadius; }
    COORD4& Start() { return mStart; }
    COORD4& End() { return mEnd; }
    COORD4& Dir() { return mDir; }
    float& MaxLength() { return mMaxLength; }
    float& InvMaxLength() { return mInvMaxLength; }

    // Sets the untransformed ray: from start along dir (w must be 0), radius thick, reaching
    // maxLength (a ray of no length reaches nowhere).
    void Set(const COORD4& start, const COORD4& dir, float radius, float maxLength) {
#line 145 "/mvp2004/source/common/geomlib/geomray.h"
        GEOM_ASSERT(dir.w == 0.0f);
        v4copy(&mLocalStart, start);
        v4copy(&mLocalDir, dir);
        Radius() = radius;
        if (maxLength > 0.00001f) {
            mMaxLength = maxLength;
            mInvMaxLength = 1.0f / maxLength;
        } else {
            mInvMaxLength = mMaxLength = 0.0f;
        }
    }
};

#endif
