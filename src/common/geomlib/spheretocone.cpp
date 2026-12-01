// spheretocone.cpp: the test between a sphere and a cone.
// Name: EA's path string "/mvp2004/source/common/geomlib/spheretocone.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from ConeToSphere at 0x802F3330, after raytoobb.cpp, to the material setup that follows
// SphereToCone.
// In progress: only ConeToSphere is written; SphereToCone (0x802F335C) is not.
#include "common/geomlib/geomlib.h"

// A cone against a sphere is the sphere against the cone.
GeomIntersection* ConeToSphere(Geom* a, Geom* b, GeomIntersectionList* results) {
    return SphereToCone(b, a, results);
}
