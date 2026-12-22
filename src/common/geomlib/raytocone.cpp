// raytocone.cpp: the test between a ray and a cone.
// Name: EA's path string "/mvp2004/source/common/geomlib/raytocone.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from ConeToRay at 0x802EBA64, after obbtoobb.cpp's ObbToObb (the swapped test sits next to the
// test it calls, as in findintersection.cpp), to raytomesh.cpp.
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomcone.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geomray.h"

// A cone against a ray is the ray against the cone.
GeomIntersection* ConeToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToCone(b, a, results);
}

// Finds where a thick ray first touches a cone that is cut off at both ends: on its base, on its
// top or on its side. An end is either flat or rounded off with the sphere kept for it.
GeomIntersection* RayToCone(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 63 "/mvp2004/source/common/geomlib/raytocone.cpp"
    GEOM_ASSERT(a->mType == GEOM_RAY);
    GEOM_ASSERT(b->mType == GEOM_CONE);
    GeomRay* ray = (GeomRay*)a;
    GeomCone* cone = (GeomCone*)b;
    // How far in front of the two end planes the ray starts, and how fast it moves up the axis.
    float rate, radius, baseDist, topDist, t;
    GeomIntersectionRecord* result;
    baseDist = PlaneDistance(cone->BasePlane(), ray->Start());
    radius = ray->Radius();
    rate = v4dot3(cone->Axis(), ray->Dir());

    // A ray that starts beyond an end and moves away from the cone can only touch the rounding.
    bool beforeBase = baseDist >= radius;
    if (beforeBase && rate <= 0.0f) {
        if (cone->mEndType[0] != 2)
            return 0;
        if (baseDist > cone->Radius(0) + radius)
            return 0;
        result = (GeomIntersectionRecord*)RayToSphere(ray, &cone->mSpheres[0], results);
        if (result != 0) {
            result->mShapeB = cone;
            return result;
        }
        return 0;
    }
    topDist = -baseDist - cone->Length();
    bool pastTop = baseDist <= -(cone->Length() + radius);
    if (pastTop && rate >= 0.0f) {
        if (cone->mEndType[1] != 2)
            return 0;
        if (topDist > cone->Radius(1) + radius)
            return 0;
        result = (GeomIntersectionRecord*)RayToSphere(ray, &cone->mSpheres[1], results);
        if (result != 0) {
            result->mShapeB = cone;
            return result;
        }
        return 0;
    }

    // The base. A hit on its sphere counts only on the part that sticks out of the cone.
    if (cone->mEndType[0] == 2) {
        result = (GeomIntersectionRecord*)RayToSphere(ray, &cone->mSpheres[0], results);
        if (result != 0) {
            if (PlaneDistance(cone->BasePlane(), result->mPoint) > 0.0f) {
                result->mShapeB = cone;
                return result;
            }
            results->Discard(result);
        }
    } else if (beforeBase) {
        t = (baseDist - radius) / rate;
        if (t <= ray->MaxLength()) {
            GeomVec4 point = v4add(ray->Start(), v4scale(ray->Dir(), t));
            GeomVec4 toPoint = v4sub(point, cone->Base());
            float dist = v4dot(toPoint, toPoint);
            // Inside the disc: the ray lands flat on the base.
            if (dist <= cone->RadiusSq(0)) {
                result = gGeomLib->AllocResult();
                result->ShapeA() = a;
                result->ShapeB() = b;
                result->MaterialA() = a->Material();
                result->MaterialB() = b->Material();
                v4copy(&result->mPoint, point);
                v4copy(&result->mPoints[0],
                       v4add(ray->End(),
                             GeomVec4(v3scale(cone->BasePlane().Normal(), -ray->Radius()), 0.0f)));
                result->Plane() = cone->BasePlane();
                result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), ray->Start());
                result->Distance() = t * ray->InvMaxLength();
                results->Add(result);
                return result;
            }
            // Outside it: the ray can still clip the rim. The nearest rim point sent back along
            // the ray meets the sphere around the ray's start when it does.
            COORD4 hit;
            float hitT;
            dist = fsqrt(dist);
            GeomVec4 edge = v4add(cone->Base(), v4scale(toPoint, cone->Radius(0) / dist));
            if (IntersectRaySphere(&edge, &v4neg(ray->Dir()), &ray->Start(), ray->Radius(), &hit,
                                   &hitT)) {
                result = gGeomLib->AllocResult();
                result->ShapeA() = a;
                result->ShapeB() = b;
                result->MaterialA() = a->Material();
                result->MaterialB() = b->Material();
                v4copy(&toPoint, v4sub(ray->Start(), hit));
                v4copy(&result->mPoint, v4add(edge, toPoint));
                v4copy(&result->mPoints[0], v4add(ray->End(), toPoint));
                result->Distance() = hitT * ray->InvMaxLength();
                v4scaleby(&toPoint, 1.0f / v4length(toPoint));
                result->Plane() = PlaneThrough(toPoint, edge);
                result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), ray->Start());
                results->Add(result);
                return result;
            }
        }
    }

    // The top, in the same way.
    if (cone->mEndType[1] == 2) {
        result = (GeomIntersectionRecord*)RayToSphere(ray, &cone->mSpheres[1], results);
        if (result != 0) {
            if (PlaneDistance(cone->TopPlane(), result->mPoint) > 0.0f) {
                result->mShapeB = cone;
                return result;
            }
            results->Discard(result);
        }
    } else if (pastTop) {
        t = (topDist - radius) / -rate;
        if (t <= ray->MaxLength()) {
            GeomVec4 point = v4add(ray->Start(), v4scale(ray->Dir(), t));
            GeomVec4 toPoint = v4sub(point, v4scale(cone->Axis(), radius));
            GeomVec4 top = v4add(cone->Base(), v4scale(cone->Axis(), cone->Length()));
            v4copy(&toPoint, v4sub(toPoint, top));
            float dist = v4dot(toPoint, toPoint);
            if (dist <= cone->RadiusSq(1)) {
                result = gGeomLib->AllocResult();
                result->ShapeA() = a;
                result->ShapeB() = b;
                result->MaterialA() = a->Material();
                result->MaterialB() = b->Material();
                v4copy(&result->mPoint, point);
                v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(cone->Axis(), radius)));
                result->Plane() = cone->TopPlane();
                result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), ray->End());
                result->Distance() = t * ray->InvMaxLength();
                results->Add(result);
                return result;
            }
            COORD4 hit;
            float hitT;
            dist = fsqrt(dist);
            GeomVec4 edge = v4add(top, v4scale(toPoint, cone->Radius(1) / dist));
            if (IntersectRaySphere(&edge, &v4neg(ray->Dir()), &ray->Start(), ray->Radius(), &hit,
                                   &hitT)) {
                result = gGeomLib->AllocResult();
                result->ShapeA() = a;
                result->ShapeB() = b;
                result->MaterialA() = a->Material();
                result->MaterialB() = b->Material();
                v4copy(&toPoint, v4sub(ray->Start(), hit));
                v4copy(&result->mPoint, v4add(edge, toPoint));
                v4copy(&result->mPoints[0], v4add(ray->End(), toPoint));
                result->Distance() = hitT * ray->InvMaxLength();
                v4scaleby(&toPoint, 1.0f / v4length(toPoint));
                result->Plane() = PlaneThrough(toPoint, edge);
                result->Depth() = PlaneDistance(result->Plane(), result->mPoints[0]);
                results->Add(result);
                return result;
            }
        }
    }

    // The side. Its test knows nothing of the ends, so a hit beyond one of them is dropped.
    result = (GeomIntersectionRecord*)RayToConeSide(a, b, results);
    if (result != 0) {
        baseDist = PlaneDistance(cone->BasePlane(), result->mPoint);
        if (baseDist <= radius && baseDist >= -(cone->Length() + radius))
            return result;
        results->Discard(result);
    }
    return 0;
}

// Finds where a thick ray first touches the side of a cone, the ends left out. The ray is taken as
// a thin one and the cone's tip moved back along the axis, so that its side lies the ray's radius
// farther out.
GeomIntersection* RayToConeSide(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 355
    GEOM_ASSERT(a->mType == GEOM_RAY);
    GEOM_ASSERT(b->mType == GEOM_CONE);
    GeomRay* ray = (GeomRay*)a;
    GeomCone* cone = (GeomCone*)b;
    const COORD4& dir = ray->Dir();
    COORD4 tip;
    cone->PointOnAxis(ray->Radius(), &tip);
    // A point p is on the side when dot(axis, p - tip) is the cosine of the cone's half angle times
    // the length of p - tip. Squared, with p on the ray at t, that is
    // quadA * t * t + 2 * quadB * t + quadC == 0.
    float axisDotDir = v4dot(cone->Axis(), dir);
    float dirDotDir = v4dot(dir, dir);
    float cosSq = cone->CosAngleSq();
    GeomVec4 toStart = v4sub(ray->Start(), tip);
    float startAlong = v4dot(cone->Axis(), toStart);
    float startAlongSq = startAlong * startAlong;
    float dirDotStart = v4dot(dir, toStart);
    float startSq = v4dot(toStart, toStart);
    float quadA = axisDotDir * axisDotDir - cosSq * dirDotDir;
    float quadB = axisDotDir * startAlong - cosSq * dirDotStart;
    float quadC = startAlongSq - cosSq * startSq;
    // Where the ray passes the tip. The equation holds for the cone's mirror image behind the tip
    // too, and the hits there do not count.
    float tipT;
    if (startAlong < 0.0f && axisDotDir <= 0.0f)
        return 0;

    // The ray starts inside: the hit is at its start, pushed out to the side.
    if (startAlong > 0.0f && startAlongSq >= startSq * cosSq) {
        GeomIntersectionRecord* result = gGeomLib->AllocResult();
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        GeomVec4 surface = v4add(tip, v4scale(cone->Axis(), startAlong));
        GeomVec4 outward = v4sub(ray->Start(), surface);
        v4scaleby(&outward, 1.0f / v4length(outward));
        v4addto(&surface, v4scale(outward, startAlong * cone->Slope() - ray->Radius()));
        GeomVec4 slant = v4sub(surface, tip);
        COORD4 across, normal;
        v4copy(&across, v4cross(cone->Axis(), slant));
        v4copy(&normal, v4cross(across, slant));
        v4scaleby(&normal, 1.0f / v4length(normal));
        v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(normal, ray->Radius())));
        result->Plane() = PlaneThrough(normal, surface);
        result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), surface);
        result->Distance() = 0.0f;
        v4copy(&result->mPoint, surface);
        results->Add(result);
        return result;
    }

    float disc, root, invA;
    float t[2];
    if (fabsval(quadA) >= 0.00001f) {
        disc = quadB * quadB - quadC * quadA;
        if (disc < 0.0f)
            return 0;
        // The ray goes through the side twice: the first of the two on this side of the tip counts.
        if (disc > 0.0f) {
            root = sqrtf(disc);
            invA = 1.0f / quadA;
            int near, far;
            t[0] = (-quadB - root) * invA;
            t[1] = (-quadB + root) * invA;
            if (t[0] <= t[1]) {
                near = 0;
                far = 1;
            } else {
                if (t[1] < 0.0f)
                    return 0;
                near = 1;
                far = 0;
            }
            tipT = -(startAlong / axisDotDir);
            if (axisDotDir >= 0.0f) {
                if (t[near] < tipT) {
                    if (t[far] < tipT)
                        return 0;
                    near = far;
                }
            } else if (t[near] > tipT) {
                return 0;
            }
            if (t[near] > ray->MaxLength())
                return 0;
            GeomIntersectionRecord* result = gGeomLib->AllocResult();
            result->ShapeA() = a;
            result->ShapeB() = b;
            result->MaterialA() = a->Material();
            result->MaterialB() = b->Material();
            result->Distance() = t[near] * ray->InvMaxLength();
            if (result->Distance() < 0.0f)
                result->Distance() = 0.0f;
            v4copy(&result->mPoint, v4add(ray->Start(), v4scale(dir, t[near])));
            GeomVec4 slant = v4sub(result->mPoint, tip);
            COORD4 across, normal;
            v4copy(&across, v4cross(cone->Axis(), slant));
            v4copy(&normal, v4cross(across, slant));
            v4scaleby(&normal, 1.0f / v4length(normal));
            v4subfrom(&result->mPoint, v4scale(normal, ray->Radius()));
            v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(normal, ray->Radius())));
            result->Plane() = PlaneThrough(normal, result->mPoint);
            result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), result->mPoint);
            results->Add(result);
            return result;
        }
        // It only grazes the side.
        t[0] = -(quadB / quadA);
        tipT = -(startAlong / axisDotDir);
        if (axisDotDir >= 0.0f && t[0] < tipT)
            return 0;
        if (axisDotDir < 0.0f && t[0] > tipT)
            return 0;
        if (t[0] > ray->MaxLength())
            return 0;
        GeomIntersectionRecord* result = gGeomLib->AllocResult();
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        result->Distance() = t[0] * ray->InvMaxLength();
        v4copy(&result->mPoint, v4add(ray->Start(), v4scale(dir, t[0])));
        GeomVec4 slant = v4sub(result->mPoint, tip);
        COORD4 across, normal;
        v4copy(&across, v4cross(cone->Axis(), slant));
        v4copy(&normal, v4cross(across, slant));
        v4scaleby(&normal, 1.0f / v4length(normal));
        v4subfrom(&result->mPoint, v4scale(normal, ray->Radius()));
        v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(normal, ray->Radius())));
        result->Plane() = PlaneThrough(normal, result->mPoint);
        result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), ray->Start());
        results->Add(result);
        return result;
    } else if (fabsval(quadB) >= 0.00001f) {
        // The ray runs along the slant of the side, so it meets the side once.
        t[0] = quadC * -0.5f / quadB;
        tipT = -(startAlong / axisDotDir);
        if (axisDotDir >= 0.0f && t[0] < tipT)
            return 0;
        if (axisDotDir < 0.0f && t[0] > tipT)
            return 0;
        if (t[0] > ray->MaxLength())
            return 0;
        GeomIntersectionRecord* result = gGeomLib->AllocResult();
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        result->Distance() = t[0] * ray->InvMaxLength();
        v4copy(&result->mPoint, v4add(ray->Start(), v4scale(dir, t[0])));
        GeomVec4 slant = v4sub(result->mPoint, tip);
        COORD4 across, normal;
        v4copy(&across, v4cross(cone->Axis(), slant));
        v4copy(&normal, v4cross(across, slant));
        v4scaleby(&normal, 1.0f / v4length(normal));
        v4subfrom(&result->mPoint, v4scale(normal, ray->Radius()));
        v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(normal, ray->Radius())));
        result->Plane() = PlaneThrough(normal, result->mPoint);
        result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), ray->Start());
        results->Add(result);
        return result;
    } else if (fabsval(quadC) >= 0.00001f) {
        return 0;
    } else {
        // The ray lies in the side itself: the hit is at its start, facing back down the axis.
        GeomIntersectionRecord* result = gGeomLib->AllocResult();
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        result->Distance() = 0.0f;
        GeomVec4 normal = v4neg(cone->Axis());
        v4copy(&result->mPoint, v4sub(ray->Start(), v4scale(normal, ray->Radius())));
        v4copy(&result->mPoints[0], v4sub(ray->End(), v4scale(normal, ray->Radius())));
        result->Plane() = PlaneThrough(normal, result->mPoint);
        result->Depth() = ray->Radius() - PlaneDistance(result->Plane(), ray->Start());
        results->Add(result);
        return result;
    }
}
