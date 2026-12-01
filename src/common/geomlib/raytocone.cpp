// raytocone.cpp: the test between a ray and a cone.
// Name: EA's path string "/mvp2004/source/common/geomlib/raytocone.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from ConeToRay at 0x802EBA64, after obbtoobb.cpp's ObbToObb (the swapped test sits next to the
// test it calls, as in findintersection.cpp), to raytomesh.cpp.
// In progress: only ConeToRay is written; RayToCone (0x802EBA90) and the function after it are
// not.
#include "common/geomlib/geomlib.h"

// A cone against a ray is the ray against the cone.
GeomIntersection* ConeToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToCone(b, a, results);
}
