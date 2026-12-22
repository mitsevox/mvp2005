// raytoobb.cpp: the test between a ray and a box.
// Name: EA's path string "/mvp2004/source/common/geomlib/raytoobb.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from ObbToRay at 0x802F1E80, after raytomesh.cpp, to spheretocone.cpp.
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geomobb.h"
#include "common/geomlib/geomray.h"

// A box against a ray is the ray against the box.
GeomIntersection* ObbToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToObb(b, a, results);
}

// Finds where a thick ray first touches a box, and the way the face it hits points. A thrown or
// batted ball's path is a ray like this.
GeomIntersection* RayToObb(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 204 "/mvp2004/source/common/geomlib/raytoobb.cpp"
    GEOM_ASSERT(a->mType == GEOM_RAY);
    GEOM_ASSERT(b->mType == GEOM_OBB);
    GeomRay* ray = (GeomRay*)a;
    GeomObb* obb = (GeomObb*)b;
    const COORD4& dir = ray->Dir();
    const float& maxLength = ray->MaxLength();
    const MATRIX4& matrix = obb->Matrix();
    const COORD4& halfSize = obb->HalfSize();
    // The start carried along with the box's last move. Nothing below reads it.
    GeomVec4 start = v4mult(ray->Start(), obb->PrevInverse());
    v4copy(&start, v4mult(start, matrix));
    // The stretch of the ray inside the box grown by the radius, cut down by one pair of faces at
    // a time. axis and sign are the face it enters through.
    GeomVec4 toBox = v4sub(m4row(matrix, 3), ray->Start());
    COORD4 reach;
    int axis = 0;
    float tNear = -1e7f;
    float tFar = 1e7f;
    float radius = ray->Radius();
    float middle, rate, invRate, t1, t2;
    float sign = 1.0f;

    reach.x = halfSize.x + radius;
    middle = v4dot3(m4row(matrix, 0), toBox);
    rate = v4dot3(m4row(matrix, 0), dir);
    if (fabs(rate) > 0.00001f) {
        invRate = 1.0f / rate;
        t1 = (middle + reach.x) * invRate;
        t2 = (middle - reach.x) * invRate;
        if (t1 <= t2) {
            if (t1 > tNear) {
                tNear = t1;
                axis = 0;
                sign = 1.0f;
            }
            if (t2 < tFar)
                tFar = t2;
        } else {
            if (t2 > tNear) {
                tNear = t2;
                axis = 0;
                sign = -1.0f;
            }
            if (t1 < tFar)
                tFar = t1;
        }
        if (tNear > tFar || tFar < 0.0f)
            return 0;
    } else {
        if (-middle - reach.x > 0.0f)
            return 0;
        if (-middle + reach.x < 0.0f)
            return 0;
    }

    reach.y = halfSize.y + radius;
    middle = v4dot3(m4row(matrix, 1), toBox);
    rate = v4dot3(m4row(matrix, 1), dir);
    if (fabs(rate) > 0.00001f) {
        invRate = 1.0f / rate;
        t1 = (middle + reach.y) * invRate;
        t2 = (middle - reach.y) * invRate;
        if (t1 <= t2) {
            if (t1 > tNear) {
                tNear = t1;
                axis = 1;
                sign = 1.0f;
            }
            if (t2 < tFar)
                tFar = t2;
        } else {
            if (t2 > tNear) {
                tNear = t2;
                axis = 1;
                sign = -1.0f;
            }
            if (t1 < tFar)
                tFar = t1;
        }
        if (tNear > tFar || tFar < 0.0f)
            return 0;
    } else {
        if (-middle - reach.y > 0.0f)
            return 0;
        if (-middle + reach.y < 0.0f)
            return 0;
    }

    reach.z = halfSize.z + radius;
    middle = v4dot3(m4row(matrix, 2), toBox);
    rate = v4dot3(m4row(matrix, 2), dir);
    if (fabs(rate) > 0.00001f) {
        invRate = 1.0f / rate;
        t1 = (middle + reach.z) * invRate;
        t2 = (middle - reach.z) * invRate;
        if (t1 <= t2) {
            if (t1 > tNear) {
                tNear = t1;
                axis = 2;
                sign = 1.0f;
            }
            if (t2 < tFar)
                tFar = t2;
        } else {
            if (t2 > tNear) {
                tNear = t2;
                axis = 2;
                sign = -1.0f;
            }
            if (t1 < tFar)
                tFar = t1;
        }
        if (tNear > tFar || tFar < 0.0f)
            return 0;
    } else {
        if (-middle - reach.z > 0.0f)
            return 0;
        if (-middle + reach.z < 0.0f)
            return 0;
    }

    COORD4 normal;
    GeomIntersectionRecord* result;
    if (tNear < -radius) {
        // The ray starts inside the box.
        if (tFar < 0.0f || tFar >= 1e7f)
            return 0;
        switch (axis) {
        case 0:
            v4copy(&normal, v4scale(m4row(matrix, 0), sign));
            break;
        case 1:
            v4copy(&normal, v4scale(m4row(matrix, 1), sign));
            break;
        case 2:
            v4copy(&normal, v4scale(m4row(matrix, 2), sign));
            break;
        }

        v4scaleby(&normal, -1.0f);
        result = gGeomLib->AllocResult();
        result->Distance() = 0.0f;
        v4copy(&result->mPoint, v4sub(ray->Start(), v4scale(normal, ray->Radius())));
        v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(normal, ray->Radius())));
        result->Plane() = PlaneThrough(normal, result->mPoint);
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        results->Add(result);
        return result;
    } else {
        if (tNear < 0.0f || tNear > maxLength + radius)
            return 0;
        result = gGeomLib->AllocResult();
        // How far along the ray the touch is, 0 to 1.
        result->Distance() = tNear / (maxLength + radius);
        if (result->Distance() < 0.0f)
            result->Distance() = 0.0f;
        switch (axis) {
        case 0:
            v4copy(&normal, v4scale(m4row(matrix, 0), sign));
            break;
        case 1:
            v4copy(&normal, v4scale(m4row(matrix, 1), sign));
            break;
        case 2:
            v4copy(&normal, v4scale(m4row(matrix, 2), sign));
            break;
        }

        v4copy(&result->mPoint, v4sub(v4add(ray->Start(), v4scale(dir, tNear)),
                                      v4scale(normal, ray->Radius())));
        v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(normal, ray->Radius())));
        result->Plane() = PlaneThrough(normal, result->mPoint);
        result->Depth() = -PlaneDistance(result->Plane(), result->mPoints[0]);
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        results->Add(result);
        return result;
    }
}
