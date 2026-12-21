// raytomesh.cpp: the test between a ray and a mesh.
// Name: EA's path string "/mvp2004/source/common/geomlib/raytomesh.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from MeshToRay at 0x802EFF28, after raytocone.cpp, to raytoobb.cpp.
// In progress: RayToMesh (0x802EFF54) and the three triangle functions after ClosestPointOnSegment
// (0x802F0944..0x802F1E80) are not written yet.
#include "common/geomlib/geomlib.h"

// A mesh against a ray is the ray against the mesh.
GeomIntersection* MeshToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToMesh(b, a, results);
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
