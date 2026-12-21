// spheretocone.cpp: the test between a sphere and a cone.
// Name: EA's path string "/mvp2004/source/common/geomlib/spheretocone.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from ConeToSphere at 0x802F3330, after raytoobb.cpp, to the material setup that follows
// SphereToCone.
// The asserts' __LINE__ values are EA's, set with #line.
#include "common/geomlib/geomcone.h"

// A cone against a sphere is the sphere against the cone.
GeomIntersection* ConeToSphere(Geom* a, Geom* b, GeomIntersectionList* results) {
    return SphereToCone(b, a, results);
}

// A sphere against a cone. EA never finished it: it works out how far apart the two are and then
// reports no contact on every path.
GeomIntersection* SphereToCone(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 57 "/mvp2004/source/common/geomlib/spheretocone.cpp"
    GEOM_ASSERT(a->mType == GEOM_SPHERE);
    GEOM_ASSERT(b->mType == GEOM_CONE);
    GeomSphere* sphere = (GeomSphere*)a;
    GeomCone* cone = (GeomCone*)b;
    GeomVec4 toCenter = v4sub(sphere->Center(), cone->Apex());
    float radiusSq = sphere->mRadiusSq;
    float distSq = v4dot(toCenter, toCenter);
    if (distSq > radiusSq) {
        float along = v4dot(toCenter, cone->mAxis);
        float alongSq = along * along;
        if (along > 0.0f && alongSq >= distSq * cone->mCosAngleSq)
            return 0;
        float across = sqrtf(fabsf(distSq - alongSq));
        float slant = cone->mCosAngle * along + cone->mSinAngle * across;
        float disc = slant * slant - distSq + radiusSq;
        if (disc < 0.0f || slant < 0.0f)
            return 0;
        float dist = slant - sqrtf(disc);
        float scale = cone->mSinAngle / across;
        return 0;
    }
    return 0;
}
