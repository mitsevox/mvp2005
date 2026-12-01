// conetocone.cpp: the tests between cones, boxes and spheres.
// Name: EA's path string "/mvp2004/source/common/geomlib/conetocone.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from the first function at 0x802DE370, after the static initializer that ends the file before
// (0x802DE344), to SphereToObb's end (0x802E0400), before constraintgroup.cpp.
// In progress: only the swapped-argument tests are written; ConeToCone (0x802DF20C), ObbToCone
// (0x802DF870), ObbToSphere (0x802DFD04) and the two functions before them are not.
#include "common/geomlib/geomlib.h"

// A cone against a box is the box against the cone.
GeomIntersection* ConeToObb(Geom* a, Geom* b, GeomIntersectionList* results) {
    return ObbToCone(b, a, results);
}

// A sphere against a box is the box against the sphere.
GeomIntersection* SphereToObb(Geom* a, Geom* b, GeomIntersectionList* results) {
    return ObbToSphere(b, a, results);
}
