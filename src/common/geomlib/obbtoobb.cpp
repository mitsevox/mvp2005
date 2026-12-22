// obbtoobb.cpp: the test between two boxes.
// Name: EA's path string "/mvp2004/source/common/geomlib/obbtoobb.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// ObbToObb alone, 0x802E93E8 to ConeToRay at 0x802EBA64 (raytocone.cpp), after geomspheremesh.cpp.
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geomobb.h"

// Tries one of the nine directions that are square to an edge of each box, worked out in A's space.
// The boxes are apart along it when the gap between their middles is more than their two reaches.
// The numbers given are for the direction before it has unit length: it is left out when the edges
// are nearly parallel, and else kept as the normal if the boxes overlap less along it than along
// the best one so far.
#define TEST_EDGES(reachA, reachB, gap, lengthSq, nx, ny, nz, edges)                               \
    radiusA = reachA;                                                                              \
    radiusB = reachB;                                                                              \
    dist = gap;                                                                                    \
    separation = fabsval(dist) - (radiusA + radiusB);                                              \
    if (separation > 0.0f)                                                                         \
        return 0;                                                                                  \
    scale = lengthSq;                                                                              \
    if (scale >= 0.00001f) {                                                                       \
        scale = 1.0f / fsqrt(scale);                                                               \
        separation *= scale;                                                                       \
        if (separation > best) {                                                                   \
            best = separation;                                                                     \
            if (dist > 0.0f)                                                                       \
                scale = -scale;                                                                    \
            normal.x = nx;                                                                         \
            normal.y = ny;                                                                         \
            normal.z = nz;                                                                         \
            normal.w = 0.0f;                                                                       \
            code = edges;                                                                          \
        }                                                                                          \
    }

// Finds whether two boxes overlap. They are apart if any of 15 directions separates them: the three
// axes of each box, and the nine that are square to an axis of each. If none does, the direction
// they overlap least along is the normal of the contact.
GeomIntersection* ObbToObb(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 49 "/mvp2004/source/common/geomlib/obbtoobb.cpp"
    GEOM_ASSERT(a->mType == GEOM_OBB);
    GEOM_ASSERT(b->mType == GEOM_OBB);
    GeomObb* obbA = (GeomObb*)a;
    GeomObb* obbB = (GeomObb*)b;
    const MATRIX4& matrixA = obbA->Matrix();
    const COORD4& halfA = obbA->HalfSize();
    const MATRIX4& matrixB = obbB->Matrix();
    const COORD4& halfB = obbB->HalfSize();
    // B as A sees it: rot's rows are B's axes and middle in A's space. absRot has the axes without
    // their signs, for how far a box reaches along a direction.
    GeomVec4 toB = v4sub(m4row(matrixB, 3), m4row(matrixA, 3));
    GeomVec4 offset(v4dot(toB, m4row(matrixA, 0)), v4dot(toB, m4row(matrixA, 1)),
                    v4dot(toB, m4row(matrixA, 2)), 1.0f);
    MATRIX4 rot;
    MATRIX4 absRot;
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            v4comp(m4row(rot, j), i) = v4dot(m4row(matrixA, i), m4row(matrixB, j));
            v4comp(m4row(absRot, j), i) = fabsval(v4comp(m4row(rot, j), i));
        }
    }
    m4row(rot, 0).w = 0.0f;
    m4row(rot, 1).w = 0.0f;
    m4row(rot, 2).w = 0.0f;
    v4copy(&m4row(rot, 3), offset);

    // The normal, from B towards A. It is in A's space, but for one of A's own axes in the world's.
    COORD4 normal;
    float radiusA, radiusB, absDist, dist, separation;
    float best = -1e7f;
    // Which direction is the best: 0x13 to 0x15 for B's axes, 0x10 to 0x12 for A's, and for two
    // edges A's axis times 4 plus B's.
    int code = 0;
    // B's axes.
    for (j = 0; j < 3; j++) {
        radiusA = v4dot3(halfA, m4row(absRot, j));
        radiusB = v4comp(halfB, j);
        dist = offset.x * v4comp(m4row(rot, j), 0) + offset.y * v4comp(m4row(rot, j), 1) +
               offset.z * v4comp(m4row(rot, j), 2);
        absDist = fabsval(dist);
        separation = absDist - (radiusA + radiusB);
        if (separation > 0.0f)
            return 0;
        if (separation > best) {
            best = separation;
            v4copy(&normal, dist <= 0.0f ? (const GeomVec4&)m4row(rot, j) : v4neg(m4row(rot, j)));
            code = 0x13 + j;
        }
    }
    // A's axes.
    for (i = 0; i < 3; i++) {
        radiusA = v4comp(halfA, i);
        radiusB = halfB.x * v4comp(m4row(absRot, 0), i) + halfB.y * v4comp(m4row(absRot, 1), i) +
                  halfB.z * v4comp(m4row(absRot, 2), i);
        dist = v4comp(offset, i);
        absDist = fabsval(dist);
        separation = absDist - (radiusA + radiusB);
        if (separation > 0.0f)
            return 0;
        if (separation > best) {
            best = separation;
            v4copy(&normal,
                   dist <= 0.0f ? (const GeomVec4&)m4row(matrixA, i) : v4neg(m4row(matrixA, i)));
            code = 0x10 + i;
        }
    }
    // A's axes against B's, edge to edge.
    float scale;
    // A's x axis with each of B's.
    TEST_EDGES(halfA.y * m4row(absRot, 0).z + halfA.z * m4row(absRot, 0).y,
               halfB.y * m4row(absRot, 2).x + halfB.z * m4row(absRot, 1).x,
               m4row(rot, 3).z * m4row(rot, 0).y - m4row(rot, 3).y * m4row(rot, 0).z,
               -m4row(rot, 0).z * -m4row(rot, 0).z + m4row(rot, 0).y * m4row(rot, 0).y,
               0.0f,
               -m4row(rot, 0).z * scale,
               m4row(rot, 0).y * scale,
               0)
    TEST_EDGES(halfA.y * m4row(absRot, 1).z + halfA.z * m4row(absRot, 1).y,
               halfB.x * m4row(absRot, 2).x + halfB.z * m4row(absRot, 0).x,
               m4row(rot, 3).z * m4row(rot, 1).y - m4row(rot, 3).y * m4row(rot, 1).z,
               -m4row(rot, 1).z * -m4row(rot, 1).z + m4row(rot, 1).y * m4row(rot, 1).y,
               0.0f,
               -m4row(rot, 1).z * scale,
               m4row(rot, 1).y * scale,
               1)
    TEST_EDGES(halfA.y * m4row(absRot, 2).z + halfA.z * m4row(absRot, 2).y,
               halfB.x * m4row(absRot, 1).x + halfB.y * m4row(absRot, 0).x,
               m4row(rot, 3).z * m4row(rot, 2).y - m4row(rot, 3).y * m4row(rot, 2).z,
               -m4row(rot, 2).z * -m4row(rot, 2).z + m4row(rot, 2).y * m4row(rot, 2).y,
               0.0f,
               -m4row(rot, 2).z * scale,
               m4row(rot, 2).y * scale,
               2)
    // A's y axis with each of B's.
    TEST_EDGES(halfA.x * absRot.m44[0][2] + halfA.z * absRot.m44[0][0],
               halfB.y * absRot.m44[2][1] + halfB.z * absRot.m44[1][1],
               offset.x * rot.m44[0][2] - offset.z * rot.m44[0][0],
               m4row(rot, 0).z * m4row(rot, 0).z + -m4row(rot, 0).x * -m4row(rot, 0).x,
               m4row(rot, 0).z * scale,
               0.0f,
               -m4row(rot, 0).x * scale,
               4 + 0)
    TEST_EDGES(halfA.x * absRot.m44[1][2] + halfA.z * absRot.m44[1][0],
               halfB.x * absRot.m44[2][1] + halfB.z * absRot.m44[0][1],
               offset.x * rot.m44[1][2] - offset.z * rot.m44[1][0],
               m4row(rot, 1).z * m4row(rot, 1).z + -m4row(rot, 1).x * -m4row(rot, 1).x,
               m4row(rot, 1).z * scale,
               0.0f,
               -m4row(rot, 1).x * scale,
               4 + 1)
    TEST_EDGES(halfA.x * absRot.m44[2][2] + halfA.z * absRot.m44[2][0],
               halfB.x * absRot.m44[1][1] + halfB.y * absRot.m44[0][1],
               offset.x * rot.m44[2][2] - offset.z * rot.m44[2][0],
               m4row(rot, 2).z * m4row(rot, 2).z + -m4row(rot, 2).x * -m4row(rot, 2).x,
               m4row(rot, 2).z * scale,
               0.0f,
               -m4row(rot, 2).x * scale,
               4 + 2)
    // A's z axis with each of B's.
    TEST_EDGES(halfA.x * absRot.m44[0][1] + halfA.y * absRot.m44[0][0],
               halfB.y * absRot.m44[2][2] + halfB.z * absRot.m44[1][2],
               offset.y * rot.m44[0][0] - offset.x * rot.m44[0][1],
               -m4row(rot, 0).y * -m4row(rot, 0).y + m4row(rot, 0).x * m4row(rot, 0).x,
               -m4row(rot, 0).y * scale,
               m4row(rot, 0).x * scale,
               0.0f,
               8 + 0)
    TEST_EDGES(halfA.x * absRot.m44[1][1] + halfA.y * absRot.m44[1][0],
               halfB.x * absRot.m44[2][2] + halfB.z * absRot.m44[0][2],
               offset.y * rot.m44[1][0] - offset.x * rot.m44[1][1],
               -m4row(rot, 1).y * -m4row(rot, 1).y + m4row(rot, 1).x * m4row(rot, 1).x,
               -m4row(rot, 1).y * scale,
               m4row(rot, 1).x * scale,
               0.0f,
               8 + 1)
    TEST_EDGES(halfA.x * absRot.m44[2][1] + halfA.y * absRot.m44[2][0],
               halfB.x * absRot.m44[1][2] + halfB.y * absRot.m44[0][2],
               offset.y * rot.m44[2][0] - offset.x * rot.m44[2][1],
               -m4row(rot, 2).y * -m4row(rot, 2).y + m4row(rot, 2).x * m4row(rot, 2).x,
               -m4row(rot, 2).y * scale,
               m4row(rot, 2).x * scale,
               0.0f,
               8 + 2)

    GeomIntersectionRecord* result = gGeomLib->AllocResult();
    result->ShapeA() = a;
    result->ShapeB() = b;
    result->MaterialA() = a->Material();
    result->MaterialB() = b->Material();
    result->Distance() = 0.0f;
    result->Depth() = -best;
    // Where they touch: a point on each box, and the middle of the two.
    COORD4 middle, pointA, pointB;
    if (code >= 0x13) {
        // A face of B: A's corner deepest in B, and the point of B's face over it.
        v3copy(&v4xyz(normal), v3mult(v4xyz(normal), matrixA));
        v4copy(&pointA, m4row(matrixA, 3));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixA, 0))) > 0.0f ? -halfA.x : halfA.x;
        v4addto(&pointA, v4scale(m4row(matrixA, 0), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixA, 1))) > 0.0f ? -halfA.y : halfA.y;
        v4addto(&pointA, v4scale(m4row(matrixA, 1), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixA, 2))) > 0.0f ? -halfA.z : halfA.z;
        v4addto(&pointA, v4scale(m4row(matrixA, 2), scale));
        v4copy(&pointB,
               v4add(pointA,
                     v4scale(normal, v4comp(halfB, code - 0x13) -
                                         v4dot3(normal, v4sub(pointA, m4row(matrixB, 3))))));
        v4copy(&middle, v4scale(v4add(pointA, pointB), 0.5f));
    } else if (code >= 0x10) {
        // A face of A: B's corner deepest in A, and the point of A's face over it.
        v4copy(&pointB, m4row(matrixB, 3));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixB, 0))) < 0.0f ? -halfB.x : halfB.x;
        v4addto(&pointB, v4scale(m4row(matrixB, 0), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixB, 1))) < 0.0f ? -halfB.y : halfB.y;
        v4addto(&pointB, v4scale(m4row(matrixB, 1), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixB, 2))) < 0.0f ? -halfB.z : halfB.z;
        v4addto(&pointB, v4scale(m4row(matrixB, 2), scale));
        v4copy(&pointA,
               v4add(pointB,
                     v4scale(normal, v4comp(halfA, code - 0x10) -
                                         v4dot3(normal, v4sub(pointB, m4row(matrixA, 3))))));
        v4copy(&middle, v4scale(v4add(pointA, pointB), 0.5f));
    } else {
        // Two edges: a corner on each, then the points where the edges come closest.
        COORD4 edgeA, edgeB;
        v4copy(&normal, v4rotate(normal, matrixA));
        v4copy(&pointA, m4row(matrixA, 3));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixA, 0))) > 0.0f ? -halfA.x : halfA.x;
        v4addto(&pointA, v4scale(m4row(matrixA, 0), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixA, 1))) > 0.0f ? -halfA.y : halfA.y;
        v4addto(&pointA, v4scale(m4row(matrixA, 1), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixA, 2))) > 0.0f ? -halfA.z : halfA.z;
        v4addto(&pointA, v4scale(m4row(matrixA, 2), scale));
        v4copy(&edgeA, m4row(matrixA, code >> 2));
        v4copy(&pointB, m4row(matrixB, 3));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixB, 0))) < 0.0f ? -halfB.x : halfB.x;
        v4addto(&pointB, v4scale(m4row(matrixB, 0), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixB, 1))) < 0.0f ? -halfB.y : halfB.y;
        v4addto(&pointB, v4scale(m4row(matrixB, 1), scale));
        scale = v3dot(v4xyz(normal), v4xyz(m4row(matrixB, 2))) < 0.0f ? -halfB.z : halfB.z;
        v4addto(&pointB, v4scale(m4row(matrixB, 2), scale));
        v4copy(&edgeB, m4row(matrixB, code & 3));
        ClosestPointsOnLines(&pointA, &edgeA, &pointB, &edgeB, &pointA, &pointB);
        v4copy(&middle, v4scale(v4add(pointA, pointB), 0.5f));
    }
    v4copy(&result->mPoint, middle);
    v4copy(&result->mPoints[0], pointA);
    v4copy(&result->mPoints[1], pointB);
    result->Plane() = PlaneThrough(normal, pointB);
    results->Add(result);
    return result;
}
