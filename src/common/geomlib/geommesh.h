// geommesh.h: GeomMesh, a collision shape made of planes and points. The folder is geommesh.cpp's
// (EA's path string); this header's own path is not in the binary.
#ifndef GEOMMESH_H
#define GEOMMESH_H

#include "common/geomlib/geom.h"

// One flat face of a mesh. Its corners go round in order: edge i runs from corner i to the next,
// and the last edge back to corner 0.
struct GeomMeshFace {
    GeomBox mBounds;          // 0x00 the box around the face
    GeomMaterial* mMaterial;  // 0x20
    short* mPoints;           // 0x24 the corners, by their index in the mesh's points
    short* mEdgePlanes;       // 0x28 the planes through the edges that point out of the face, by
                              //      their index in the mesh's planes
    short mPlane;             // 0x2C the face's own plane, by its index in the mesh's planes
    short mNumEdges;          // 0x2E

    int Point(int i) const { return mPoints[i]; }
    int EdgePlane(int i) const { return mEdgePlanes[i]; }
    int NumEdges() const { return mNumEdges; }
};

// The faces, planes and points a mesh is built from, as the shape file holds them. Meshes made
// from it count themselves in mRefCount. Until GeomLib::LoadShape has read the file, the pointers
// are offsets from the shape's start, and a face's are indices into the two arrays here.
struct GeomMeshData {
    int mRefCount;        // 0x00 how many meshes use the data
    int mNumPoints;       // 0x04
    GeomVec4* mPoints;    // 0x08 mNumPoints points
    int mNumFaces;        // 0x0C
    GeomMeshFace* mFaces; // 0x10 mNumFaces faces
    short* mPointIndices; // 0x14 the faces' corners
    short* mPlaneIndices; // 0x18 the faces' edge planes
    int mNumPlanes;       // 0x1C
    GeomPlane* mPlanes;   // 0x20 mNumPlanes planes

    int& RefCount() { return mRefCount; }
    GeomVec4*& Points() { return mPoints; }
    int& NumFaces() { return mNumFaces; }
    GeomMeshFace*& Faces() { return mFaces; }
    short*& PointIndices() { return mPointIndices; }
    short*& PlaneIndices() { return mPlaneIndices; }
    GeomPlane*& Planes() { return mPlanes; }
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

// Fills the mesh's own arrays at its scale: points gives the unscaled points, and the planes come
// from the data's. Each plane goes through its scaled point nearest the origin, and its normal is
// scaled by the inverse scale.
inline void ScaleMeshArrays(GeomMesh* mesh, const GeomVec4* points) {
    MATRIX3 inverse;
    COORD4 point;
    COORD4 normal;
    int i;
    for (i = mesh->mNumPoints - 1; i >= 0; i--)
        v4copy(&mesh->mPoints[i],
               GeomVec4(points[i].x * mesh->mScale.x, points[i].y * mesh->mScale.y,
                        points[i].z * mesh->mScale.z, points[i].w * mesh->mScale.w));
    v3copy(&m3row(inverse, 0), GeomVec3(1.0f / mesh->mScale.x, 0.0f, 0.0f));
    v3copy(&m3row(inverse, 1), GeomVec3(0.0f, 1.0f / mesh->mScale.y, 0.0f));
    v3copy(&m3row(inverse, 2), GeomVec3(0.0f, 0.0f, 1.0f / mesh->mScale.z));
    const GeomPlane* planes = mesh->mData->mPlanes;
    for (i = mesh->mNumPlanes - 1; i >= 0; i--) {
        const GeomPlane& plane = planes[i];
        v4copy(&point, GeomVec4(plane.a * -plane.d * mesh->mScale.x,
                                plane.b * -plane.d * mesh->mScale.y,
                                plane.c * -plane.d * mesh->mScale.z, 1.0f));
        v4copy(&normal, GeomVec4(v3mult(plane, inverse), 0.0f));
        v4normalize(&normal);
        mesh->mPlanes[i] = PlaneThrough(normal, point);
    }
}

#endif
