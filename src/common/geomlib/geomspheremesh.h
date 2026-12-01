// geomspheremesh.h: GeomSphereMesh, a collision shape made of two other shapes. The folder is
// geomspheremesh.cpp's (EA's path string); this header's own path is not in the binary.
#ifndef GEOMSPHEREMESH_H
#define GEOMSPHEREMESH_H

#include "common/geomlib/geomlib.h"

// A shape that owns two child shapes and moves them together; its bounds enclose both. The
// library's loader builds the two children and sets their parent to the mesh.
class GeomSphereMesh : public Geom {
public:
    Geom* mFirst;   // 0x60
    Geom* mSecond;  // 0x64

    GeomSphereMesh();
    virtual void Prepare();
    virtual ~GeomSphereMesh();
    virtual void Release();
    // Returns 0: a sphere mesh has no Clone of its own.
    virtual Geom* Clone(const COORD4* scale) { return 0; }
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious);
};

#endif
