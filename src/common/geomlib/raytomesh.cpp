// raytomesh.cpp: the test between a ray and a mesh.
// Name: EA's path string "/mvp2004/source/common/geomlib/raytomesh.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from MeshToRay at 0x802EFF28, after raytocone.cpp, to raytoobb.cpp.
// The asserts' __LINE__ values are EA's, set with #line.
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geommesh.h"
#include "common/geomlib/geomray.h"

GeomIntersectionRecord* RayToFace(GeomRay* ray, Geom* a, Geom* b, const GeomMeshFace* face,
                                  const GeomPlane* planes, const GeomVec4* points,
                                  GeomIntersectionList* results);

// A mesh against a ray is the ray against the mesh.
GeomIntersection* MeshToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToMesh(b, a, results);
}

// A ray against a mesh: the ray is moved into the mesh's own space, tested against each face whose
// box it reaches, and each result is moved back out. Returns the nearest result in results. For a
// scaled mesh EA works out the two points at the mesh's scale and drops them, so the points a
// scaled mesh gives are too near its origin.
GeomIntersection* RayToMesh(Geom* a, Geom* b, GeomIntersectionList* results) {
    GeomRay localRay;
#line 87 "/mvp2004/source/common/geomlib/raytomesh.cpp"
    GEOM_ASSERT(a->mType == GEOM_RAY);
    GEOM_ASSERT(b->mType == GEOM_MESH);
    GeomRay* ray = (GeomRay*)a;
    GeomMesh* mesh = (GeomMesh*)b;
    const MATRIX4& matrix = mesh->mMatrix;
    const COORD4& scale = mesh->mScale;
    int numHits = 0;
    GeomMeshData* data = mesh->mData;
    const GeomVec4* points = mesh->mPoints;
    const GeomPlane* planes = mesh->mPlanes;
    if (mesh->mUniformScale) {
        float invScale = 1.0f / mesh->mScale.x;
        localRay.Set(ray->Start(), ray->Dir(), ray->Radius() * invScale,
                     ray->MaxLength() * invScale);
    } else {
        localRay.Set(ray->Start(), ray->Dir(), ray->Radius(), ray->MaxLength());
    }
    localRay.Transform(&mesh->mInverse, true);
    const GeomMeshFace* face = data->mFaces;
    for (int i = data->mNumFaces; i > 0; i--, face++) {
        if (face->mBounds.Overlaps(localRay.Bounds())) {
            GeomIntersectionRecord* result =
                RayToFace(&localRay, a, b, face, planes, points, results);
            if (result != 0) {
                result->Plane() = TransformPlane(result->Plane(), matrix);
                v4copy(&result->mPoint, v4mult(result->mPoint, matrix));
                v4copy(&result->mPoints[0], v4mult(result->mPoints[0], matrix));
                if (mesh->mUniformScale) {
                    result->mPlane.d *= scale.x;
                    v4mul(result->mPoint, scale);
                    v4mul(result->mPoints[0], scale);
                }
                numHits++;
            }
        }
    }
    if (numHits > 0)
        return results->mHead;
    return 0;
}

// Puts in out the point of the segment from start to end that is closest to point.
void ClosestPointOnSegment(const COORD4* point, const COORD4* start, const COORD4* end,
                           COORD4* out) {
    float t, lengthSq;
    GeomVec4 along = v4sub(*end, *start);
    GeomVec4 toPoint = v4sub(*point, *start);
    t = v4dot3(toPoint, along);
    if (t <= 0.0f) {
        v4copy(out, *start);
    } else {
        lengthSq = v4dot(along, along);
        if (t >= lengthSq) {
            v4copy(out, *end);
        } else {
            t /= lengthSq;
            v4copy(out, v4add(*start, v4scale(along, t)));
        }
    }
}

// Puts in out the point closest to point on two edges that meet at corner, one to end0 and one to
// end1. An edge is used when point lies ahead of the corner along it, the first edge before the
// second; when it lies ahead on neither, the corner is closest.
void ClosestPointOnCorner(const COORD4* point, const COORD4* end0, const COORD4* corner,
                          const COORD4* end1, COORD4* out) {
    GeomVec4 edges[2];
    float lengthSq;
    float along[2];
    GeomVec4 toPoint = v4sub(*point, *corner);
    v4copy(&edges[0], v4sub(*end0, *corner));
    v4copy(&edges[1], v4sub(*end1, *corner));
    along[0] = v4dot(toPoint, edges[0]);
    along[1] = v4dot(toPoint, edges[1]);
    if (along[0] <= 0.0f && along[1] <= 0.0f) {
        v4copy(out, *corner);
    } else if (along[0] >= 0.0f) {
        lengthSq = v4dot(edges[0], edges[0]);
        if (along[0] >= lengthSq)
            v4copy(out, *end0);
        else
            v4copy(out, v4add(*corner, v4scale(edges[0], along[0] / lengthSq)));
    } else {
        lengthSq = v4dot(edges[1], edges[1]);
        if (along[1] >= lengthSq)
            v4copy(out, *end1);
        else
            v4copy(out, v4add(*corner, v4scale(edges[1], along[1] / lengthSq)));
    }
}

// Finds where a ray from start along direction (unit length) crosses a sphere: 0 when it misses or
// the sphere is behind it, 1 from outside, 2 from inside. From inside the ray is turned round.
// *out gets the crossing closest to start and *t how far along the ray it is.
int CrossRaySphere(const COORD4* start, const COORD4* direction, const COORD4* center,
                   float radius, float radiusSq, COORD4* out, float* t) {
    int found = 1;
    float distSq, missSq, along, alongSq, half;
    COORD4 dir = *direction;
    GeomVec4 toCenter = v4sub(*center, *start);
    distSq = v4dot(toCenter, toCenter);
    if (distSq < radiusSq) {
        found = 2;
        v4copy(&dir, v4neg(dir));
    }
    along = v4dot(toCenter, dir);
    if (along < 0.0f && distSq > radiusSq)
        return 0;
    alongSq = along * along;
    missSq = distSq - alongSq;
    if (missSq > radiusSq)
        return 0;
    half = fsqrt(radiusSq - missSq);
    float far;
    if (distSq > radiusSq) {
        *t = along - half;
        far = along + half;
    } else {
        far = along - half;
        *t = along + half;
    }
    v4copy(out, v4add(*start, v4scale(dir, *t)));
    v4copy(&toCenter, v4add(*start, v4scale(dir, far)));
    GeomVec4 toNear = v4sub(*out, *start);
    GeomVec4 toFar = v4sub(toCenter, *start);
    if (v4dot(toNear, toNear) > v4dot(toFar, toFar)) {
        v4copy(out, toCenter);
        *t = far;
    }
    return found;
}

// The test between a ray and one face of a mesh, both in the mesh's own space. a and b are the ray
// and the mesh the result names. The ray is treated as a ball that rolls from its start to its end:
// where it reaches the face's plane it is checked against the planes through the face's edges. Off
// the face, the point of the nearest edge or corner is found and the ball's path is tested against
// that point instead.
GeomIntersectionRecord* RayToFace(GeomRay* ray, Geom* a, Geom* b, const GeomMeshFace* face,
                                  const GeomPlane* planes, const GeomVec4* points,
                                  GeomIntersectionList* results) {
    float startDist, endDist, dist, t;
    float edgeDists[17];
    const GeomPlane& plane = planes[face->mPlane];
    startDist = PlaneDistance(plane, ray->Start());
    if (startDist <= -ray->Radius())
        return 0;
    endDist = PlaneDistance(plane, ray->End()) - ray->Radius();
    if (endDist <= 0.0001f) {
        startDist -= ray->Radius();
        dist = endDist;
        t = startDist - endDist;
        if (t != 0.0f) {
            t = startDist / t;
            if (t > 1.0f)
                t = 1.0f;
            else if (t < 0.0f)
                t = 0.0f;
        }
        GeomVec4 point = v4add(ray->Start(), v4scale(v4scale(ray->Dir(), ray->MaxLength()), t));
        v3subfrom(&v4xyz(point), v3scale(plane.Normal(), ray->Radius()));
        bool inside = true;
        int i;
        for (i = 0; i < face->NumEdges(); i++) {
            const GeomPlane* edge = &planes[face->EdgePlane(i)];
            edgeDists[i] = PlaneDistance(*edge, point);
            if (edgeDists[i] > 0.0001f) {
                if (i == face->NumEdges() - 1) {
                    edgeDists[face->NumEdges()] = -1e7f;
                } else {
                    const GeomPlane* nextEdge = &planes[face->EdgePlane(i + 1)];
                    edgeDists[i + 1] = PlaneDistance(*nextEdge, point);
                }
                inside = false;
                break;
            }
        }
        GeomIntersectionRecord* result;
        if (inside) {
            result = gGeomLib->AllocResult();
            result->Plane() = plane;
            v4copy(&result->mPoint, point);
            v4copy(&result->mPoints[0],
                   v4sub(ray->End(), GeomVec4(v3scale(plane.Normal(), ray->Radius()), 0.0f)));
            result->Distance() = t;
        } else {
            COORD4 closest;
            COORD4 hit;
            COORD4 normal;
            float hitDist;
            if (edgeDists[i + 1] < 0.0001f) {
                const COORD4* corners[3];
                corners[0] = &points[face->Point(i)];
                if (i == face->NumEdges() - 1)
                    corners[1] = &points[face->Point(0)];
                else
                    corners[1] = &points[face->Point(i + 1)];
                ClosestPointOnSegment(&point, corners[0], corners[1], &closest);
            } else {
                const COORD4* corners[3];
                corners[0] = &points[face->Point(i)];
                corners[1] = &points[face->Point(i + 1)];
                i += 2;
                if (i == face->NumEdges())
                    i = 0;
                corners[2] = &points[face->Point(i)];
                ClosestPointOnCorner(&point, corners[0], corners[1], corners[2], &closest);
            }
            int found =
                CrossRaySphere(&closest, &v4neg(ray->Dir()), &ray->Start(), ray->Radius(),
                               ray->Radius() * ray->Radius(), &hit, &hitDist);
            if (found == 0 || (hitDist >= ray->MaxLength() && found == 1))
                return 0;
            result = gGeomLib->AllocResult();
            v4copy(&normal, v4sub(ray->Start(), hit));
            v4normalize(&normal);
            result->Plane() = PlaneThrough(normal, closest);
            v4copy(&result->mPoint, closest);
            v4copy(&result->mPoints[0], hit);
            dist = PlaneDistance(result->Plane(), closest);
            result->Distance() = hitDist / ray->MaxLength();
        }
        result->Depth() = -dist;
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = face->mMaterial;
        results->Add(result);
        return result;
    }
    return 0;
}
