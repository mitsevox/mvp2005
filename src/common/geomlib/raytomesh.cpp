// raytomesh.cpp: the test between a ray and a mesh.
// Name: EA's path string "/mvp2004/source/common/geomlib/raytomesh.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from MeshToRay at 0x802EFF28, after raytocone.cpp, to raytoobb.cpp.
// In progress: only MeshToRay is written; RayToMesh (0x802EFF54) and the functions after it are
// not.
#include "common/geomlib/geomlib.h"

// A mesh against a ray is the ray against the mesh.
GeomIntersection* MeshToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToMesh(b, a, results);
}
