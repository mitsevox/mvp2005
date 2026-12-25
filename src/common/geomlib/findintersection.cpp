// findintersection.cpp: the table of intersection tests, and the tests for groups, skeletons and
// a ray against a sphere.
// Name: EA's path string "/mvp2004/source/common/geomlib/findintersection.cpp" (the asserts'
// __FILE__). Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges
// are open): from the first function that asserts with this path (0x802E0658), after
// constraintgroup.cpp, to the table setter's end (0x802E21FC), before Geom::CopyProperties.
// The asserts' __LINE__ values are EA's, set with #line.
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geomray.h"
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

// Finds where a thick ray first touches a sphere.
GeomIntersection* RayToSphere(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 228
    GEOM_ASSERT(a->mType == GEOM_RAY);
    GEOM_ASSERT(b->mType == GEOM_SPHERE);
    GeomRay* ray = (GeomRay*)a;
    GeomSphere* sphere = (GeomSphere*)b;
    // Never set: the test for a ray that starts inside is the overlap below.
    bool inside = false;
    float distSq, missSq, along, alongSq, half, radiusSq, radius, tFar;
    COORD4 point;
    float t;
    COORD4 start = ray->Start();
    COORD4 dir = ray->Dir();
    GeomVec4 toCenter = v4sub(sphere->Center(), start);
    radius = sphere->mRadius + ray->Radius();
    radiusSq = radius * radius;
    distSq = v4dot(toCenter, toCenter);
    if (distSq < radiusSq) {
        // The ray starts touching the sphere: push out along the line between them.
        GeomIntersectionRecord* result = gGeomLib->AllocResult();
        t = v4length(toCenter);
        v4scaleby(&toCenter, 1.0f / t);
        v4copy(&result->mPoint,
               v4copy(&point, v4sub(sphere->Center(), v4scale(toCenter, sphere->mRadius))));
        v4copy(&result->mPoints[0], v4add(ray->End(), v4scale(toCenter, ray->Radius())));
        result->Plane() = PlaneThrough(v4neg(toCenter), point);
        result->Depth() = radius - t;
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        result->Distance() = 0.0f;
        results->Add(result);
        return result;
    }

    // Where the ray's middle line crosses a sphere with both radii.
    along = v4dot(toCenter, dir);
    if (along < 0.0f && distSq > radiusSq)
        return 0;
    alongSq = along * along;
    missSq = distSq - alongSq;
    if (missSq > radiusSq)
        return 0;
    half = sqrtf(radiusSq - missSq);
    if (distSq > radiusSq) {
        t = along - half;
        tFar = along + half;
    } else {
        tFar = along - half;
        t = along + half;
    }
    if (t <= tFar) {
        if (t > ray->MaxLength())
            return 0;
        v4copy(&point, v4add(start, v4scale(dir, t)));
    } else {
        if (tFar > ray->MaxLength())
            return 0;
        v4copy(&point, v4add(start, v4scale(dir, tFar)));
        t = tFar;
    }
    GeomIntersectionRecord* result = gGeomLib->AllocResult();
    if (inside)
        result->Distance() = -t * ray->mInvMaxLength;
    else
        result->Distance() = t * ray->mInvMaxLength;
    // The way out of the sphere at the touch, and the ray's surface on that side.
    v4copy(&toCenter, v4sub(point, sphere->Center()));
    v4normalize(&toCenter);
    GeomVec4 offset = v4scale(toCenter, -ray->Radius());
    v4addto(&point, offset);
    v4copy(&result->mPoint, point);
    v4copy(&result->mPoints[0], v4add(ray->End(), offset));
    result->Plane() = PlaneThrough(toCenter, point);
    result->Depth() = -PlaneDistance(result->Plane(), result->mPoints[0]);
    result->ShapeA() = a;
    result->ShapeB() = b;
    result->MaterialA() = a->Material();
    result->MaterialB() = b->Material();
    results->Add(result);
    return result;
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

// GeomTests::sUnused's default, the same as NoTest.
GeomIntersection* UnusedTest(Geom* a, Geom* b, GeomIntersectionList* results) {
    return 0;
}

GeomTest GeomTests::sIntersection[12][12];
GeomTest GeomTests::sUnused[12][12];

// Set when InitIntersectionTests has run.
int gIntersectionTestsReady = 0;

// What a shape is called until the shape file names it.
const char* gGeomDefaultName = "unnamed";

// Fills both tables with their defaults, then reports that the library is up.
void InitIntersectionTests() {
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 12; j++) {
            GeomTests::sIntersection[i][j] = NoTest;
            GeomTests::sUnused[i][j] = UnusedTest;
        }
    }
    gIntersectionTestsReady = 1;
    gGeomLibHost->Print("GeomLib Initialised\n");
}

// Makes test the test for a shape of typeA against a shape of typeB.
void RegisterTest(int typeA, int typeB, GeomTest test) {
    GeomTests::sIntersection[typeA][typeB] = test;
}
