// raytoobb.cpp: the test between a ray and a box.
// Name: EA's path string "/mvp2004/source/common/geomlib/raytoobb.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from ObbToRay at 0x802F1E80, after raytomesh.cpp, to spheretocone.cpp.
// In progress: only ObbToRay is written; RayToObb (0x802F1EAC) is not.
#include "common/geomlib/geomlib.h"

// A box against a ray is the ray against the box.
GeomIntersection* ObbToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToObb(b, a, results);
}
