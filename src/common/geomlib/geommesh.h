// geommesh.h: GeomMesh, a collision shape made of planes and points. The folder is geommesh.cpp's
// (EA's path string); this header's own path is not in the binary.
#ifndef GEOMMESH_H
#define GEOMMESH_H

#include "common/geomlib/geomlib.h"

// The planes and points a mesh is built from, as the shape file holds them. Meshes made from it
// count themselves in mRefCount. In progress: the members between the points and the planes are
// not read yet.
struct GeomMeshData {
    int mRefCount;        // 0x00 how many meshes use the data
    int mNumPoints;       // 0x04
    GeomVec4* mPoints;    // 0x08 mNumPoints points
    char mPad0C[0x10];    // unknown: 0x0C..0x1B, member count and types not read yet
    int mNumPlanes;       // 0x1C
    COORD4* mPlanes;      // 0x20 mNumPlanes planes: the normal in x, y, z and the distance in w
};

// A shape bounded by the planes of a GeomMeshData, scaled when the mesh is set up. A mesh scaled
// the same along every axis reads the data's planes and points directly; any other scale gives
// the mesh scaled copies of its own.
class GeomMesh : public Geom {
public:
    MATRIX4 mMatrix;      // 0x60 identity when built, the matrix of the last Transform
    MATRIX4 mInverse;     // 0xA0 the inverse of mMatrix, from Transform
    COORD4 mScale;        // 0xE0 Set's scale
    bool mUniformScale;   // 0xF0 mScale's x, y and z are equal
    GeomMeshData* mData;  // 0xF4 the data the mesh came from, or NULL
    bool mOwnsArrays;     // 0xF8 mPlanes and mPoints were allocated by the mesh
    GeomPlane* mPlanes;   // 0xFC
    int mNumPlanes;       // 0x100
    GeomVec4* mPoints;    // 0x104
    int mNumPoints;       // 0x108

    GeomMesh();
    virtual void Prepare();
    virtual ~GeomMesh();
    virtual void Release();
    virtual Geom* Clone(const COORD4* scale);
    virtual void SetScaled(const Geom* src, const COORD4* scale);
    virtual void Transform(const MATRIX4* matrix, bool keepPrevious);

    void CopyFrom(const GeomMesh* src, const COORD4* scale);
    void Set(GeomMeshData* data, bool canTransform, const COORD4* scale);
    void AllocArrays(int numPlanes, int numPoints);
    void FreeArrays();
};

#endif
