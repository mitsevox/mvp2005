// findintersection.cpp: the table of intersection tests, and the tests for groups, skeletons and
// a ray against a sphere.
// Name: EA's path string "/mvp2004/source/common/geomlib/findintersection.cpp" (the asserts'
// __FILE__). Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges
// are open): from the first function that asserts with this path (0x802E0658), after
// constraintgroup.cpp, to the table setter's end (0x802E21FC), before Geom::CopyProperties.
// The asserts' __LINE__ values are EA's, set with #line.
// In progress: RayToSphere (0x802E0E50) is not written yet.
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geomskeleton.h"
#include "common/geomlib/geomsphere.h"

// Tests each child against a in both argument orders and returns the head if the count changes.
GeomIntersection* ShapeToGroup(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 44 "/mvp2004/source/common/geomlib/findintersection.cpp"
    GEOM_ASSERT(b->mType == GEOM_GROUP);
    GeomGroup* group = (GeomGroup*)b;
    int count = results->mCount;
    for (int i = group->mNumChildren - 1; i >= 0; --i) {
        TestIntersection(group->Child(i), a, results);
        TestIntersection(a, group->Child(i), results);
    }
    if (count != results->mCount)
        return results->mHead;
    return 0;
}

// Finds contacts between each overlapping group child and b, with the child first.
GeomIntersection* GroupToShape(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 71
    GEOM_ASSERT(a->mType == GEOM_GROUP);
    GeomGroup* group = (GeomGroup*)a;
    int count = results->mCount;
    for (int i = group->mNumChildren - 1; i >= 0; --i)
        TestIntersection(group->Child(i), b, results);
    if (count != results->mCount)
        return results->mHead;
    return 0;
}

// Finds contacts between a and each overlapping bone shape, with a first.
GeomIntersection* ShapeToSkeleton(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 98
    GEOM_ASSERT(b->mType == GEOM_SKELETON);
    GeomSkeleton* skeleton = (GeomSkeleton*)b;
    int count = results->mCount;
    for (int i = skeleton->mNumBones - 1; i >= 0; --i)
        TestIntersection(a, skeleton->Bone(i).mGeom, results);
    if (count != results->mCount)
        return results->mHead;
    return 0;
}

// Finds contacts between each overlapping bone shape and b, with the bone shape first.
GeomIntersection* SkeletonToShape(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 124
    GEOM_ASSERT(a->mType == GEOM_SKELETON);
    GeomSkeleton* skeleton = (GeomSkeleton*)a;
    int count = results->mCount;
    for (int i = skeleton->mNumBones - 1; i >= 0; --i)
        TestIntersection(skeleton->Bone(i).mGeom, b, results);
    if (count != results->mCount)
        return results->mHead;
    return 0;
}

// A sphere against a ray is the ray against the sphere.
GeomIntersection* SphereToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToSphere(b, a, results);
}

// Finds where a ray from start along dir (unit length) meets a sphere: false when it misses, starts
// inside or points away. *t gets how far along the ray the first hit is, *out the point there.
bool IntersectRaySphere(const COORD4* start, const COORD4* dir, const COORD4* center, float radius,
                        COORD4* out, float* t) {
    float distSq, missSq, along, alongSq, half, radiusSq, far;
    GeomVec4 hit;
    GeomVec4 toCenter = v4sub(*center, *start);
    distSq = v4dot(toCenter, toCenter);
    radiusSq = radius * radius;
    if (distSq < radiusSq)
        return false;
    along = v4dot(toCenter, *dir);
    if (along < 0.0f && distSq > radiusSq)
        return false;
    alongSq = along * along;
    missSq = distSq - alongSq;
    if (missSq > radiusSq)
        return false;
    half = sqrtf(radiusSq - missSq);
    if (distSq > radiusSq) {
        *t = along - half;
        far = along + half;
    } else {
        far = along - half;
        *t = along + half;
    }
    if (*t <= far) {
        v4copy(&hit, v4add(*start, v4scale(*dir, *t)));
    } else {
        v4copy(&hit, v4add(*start, v4scale(*dir, far)));
        *t = far;
    }
    v4copy(out, hit);
    return true;
}

// The default test: the pair is never tested, so there is no result.
GeomIntersection* NoTest(Geom* a, Geom* b, GeomIntersectionList* results) {
    return 0;
}

// gUnusedTests' default, the same as NoTest.
GeomIntersection* UnusedTest(Geom* a, Geom* b, GeomIntersectionList* results) {
    return 0;
}

// Fills both tables with their defaults, then reports that the library is up.
void InitIntersectionTests() {
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 12; j++) {
            gIntersectionTests[i][j] = NoTest;
            gUnusedTests[i][j] = UnusedTest;
        }
    }
    gIntersectionTestsReady = 1;
    gGeomLibHost->Print("GeomLib Initialised\n");
}

// Makes test the test for a shape of typeA against a shape of typeB.
void RegisterTest(int typeA, int typeB, GeomTest test) {
    gIntersectionTests[typeA][typeB] = test;
}
