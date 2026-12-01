// geomspheremesh.cpp: GeomSphereMesh, the collision shape made of two other shapes.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomspheremesh.cpp" (the asserts'
// __FILE__). The asserts' __LINE__ values are EA's, set with #line. Built inside geomlib_all.cpp
// (geomlib is one unit). Its place there (the map's edges are open): from the constructor at
// 0x802E8FB0, after geomspheregroup.cpp's Prepare, to Prepare at 0x802E9380 (vtable slot 1), the
// highest-addressed function the class's vtable (0x80664C18) holds in this file. Clone is an
// inline in geomspheremesh.h; the unit writes it after its last file (0x802F3A88).
#include "common/geomlib/geomspheremesh.h"

// Builds a mesh with no shapes yet.
GeomSphereMesh::GeomSphereMesh() {
    mType = GEOM_SPHERE_MESH;
    mFirst = 0;
    mSecond = 0;
}

// Frees both shapes with the mesh.
GeomSphereMesh::~GeomSphereMesh() {
    Release();
}

// Frees both shapes.
void GeomSphereMesh::Release() {
    if (mFirst != 0) {
        delete mFirst;
        mFirst = 0;
    }
    if (mSecond != 0) {
        delete mSecond;
        mSecond = 0;
    }
}

// A sphere mesh cannot be set from another: it asserts.
void GeomSphereMesh::SetScaled(const Geom* src, const COORD4* scale) {
#line 74 "/mvp2004/source/common/geomlib/geomspheremesh.cpp"
    GEOM_ASSERT(src->mType == GEOM_SPHERE_MESH);
    GEOM_ASSERT(0);
}

// Moves both shapes by matrix, each keeping its previous place; the mesh's bounds take in both.
void GeomSphereMesh::Transform(const MATRIX4* matrix, bool keepPrevious) {
#line 84
    GEOM_ASSERT(mFirst != 0);
    GEOM_ASSERT(mSecond != 0);
    mFirst->Transform(matrix, true);
    mSecond->Transform(matrix, true);
    mBounds = mSecond->mBounds;
    mBounds.Enclose(mFirst->mBounds);
    mPrepared = 0;
}

// Prepares both shapes.
void GeomSphereMesh::Prepare() {
    mFirst->Prepare();
    mSecond->Prepare();
    mPrepared = 1;
}
