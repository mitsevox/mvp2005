// geomlib.cpp: GeomLib, the collision library's setup, its pool of intersection results and its
// shape-file loader.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomlib.cpp" (the asserts' __FILE__)
// and "Initialising GeomLib". The asserts' __LINE__ values are EA's, set with #line. Built inside
// geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open): from the
// constructor at 0x802E377C, after geomgroup.cpp's Prepare, to the loader's end before
// geommesh.cpp's first function (0x802E4B98). In progress: Init is not exact yet
// (docs/tried/Init__7GeomLibP11GeomLibHosti.md); the loader (0x802E3FC4) is not written yet.
#include "common/geomlib/geomlib.h"

// The first library built is the one everything uses.
GeomLib::GeomLib() {
    if (gGeomLib == 0)
        gGeomLib = this;
    gGeomLibHost = 0;
    mNumRecords = 0;
    mRecords = 0;
    mNumUsed = 0;
    mNext = 0;
    mFreeHead = 0;
    mFreeTail = 0;
}

// The pool must have been freed (Shutdown) first.
GeomLib::~GeomLib() {
#line 62 "/mvp2004/source/common/geomlib/geomlib.cpp"
    GEOM_ASSERT(mRecords == 0);
}

// Sets up the library: the host, the table of intersection tests, a pool of numRecords results
// and the materials.
void GeomLib::Init(GeomLibHost* host, int numRecords) {
    gGeomLibHost = host;
    host->Print("Initialising GeomLib\n");
    InitIntersectionTests();
    mNumRecords = numRecords;
    mRecords = new GeomIntersectionRecord[numRecords];
    RegisterTests();
    GeomGetMaterial(0);
}

// Frees the pool, then the library itself.
void GeomLib::Shutdown() {
    delete[] mRecords;
    mNumRecords = 0;
    mRecords = 0;
    delete gGeomLib;
    gGeomLib = 0;
}

// Takes back every intersection result (the game calls it before a round of tests).
void GeomLib::Reset() {
    ResetRecords();
}

// Puts each pair of shape types' test in the table: the pairs of simple shapes first, then a
// group or a skeleton against every type (0, 2 and 9 have no shape class here yet). A pair with a
// group in it goes through the group's test, even against a skeleton.
void GeomLib::RegisterTests() {
    RegisterTest(GEOM_RAY, GEOM_SPHERE, RayToSphere);
    RegisterTest(GEOM_SPHERE, GEOM_RAY, SphereToRay);
    RegisterTest(GEOM_RAY, GEOM_CONE, RayToCone);
    RegisterTest(GEOM_CONE, GEOM_RAY, ConeToRay);
    RegisterTest(GEOM_RAY, GEOM_OBB, RayToObb);
    RegisterTest(GEOM_OBB, GEOM_RAY, ObbToRay);
    RegisterTest(GEOM_RAY, GEOM_MESH, RayToMesh);
    RegisterTest(GEOM_MESH, GEOM_RAY, MeshToRay);
    RegisterTest(GEOM_SPHERE, GEOM_OBB, SphereToObb);
    RegisterTest(GEOM_SPHERE, GEOM_CONE, SphereToCone);
    RegisterTest(GEOM_OBB, GEOM_OBB, ObbToObb);
    RegisterTest(GEOM_OBB, GEOM_SPHERE, ObbToSphere);
    RegisterTest(GEOM_OBB, GEOM_CONE, ObbToCone);
    RegisterTest(GEOM_CONE, GEOM_SPHERE, ConeToSphere);
    RegisterTest(GEOM_CONE, GEOM_CONE, ConeToCone);
    RegisterTest(GEOM_CONE, GEOM_OBB, ConeToObb);

    GeomTest groupToShape = GroupToShape;
    RegisterTest(GEOM_GROUP, 0, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_RAY, groupToShape);
    RegisterTest(GEOM_GROUP, 2, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_OBB, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_SPHERE, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_CONE, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_MESH, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_SPHERE_GROUP, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_SPHERE_MESH, groupToShape);
    RegisterTest(GEOM_GROUP, 9, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_GROUP, groupToShape);
    RegisterTest(GEOM_GROUP, GEOM_SKELETON, groupToShape);

    GeomTest shapeToGroup = ShapeToGroup;
    RegisterTest(0, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_RAY, GEOM_GROUP, shapeToGroup);
    RegisterTest(2, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_OBB, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_SPHERE, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_CONE, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_MESH, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_SPHERE_GROUP, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_SPHERE_MESH, GEOM_GROUP, shapeToGroup);
    RegisterTest(9, GEOM_GROUP, shapeToGroup);
    RegisterTest(GEOM_SKELETON, GEOM_GROUP, shapeToGroup);

    GeomTest skeletonToShape = SkeletonToShape;
    RegisterTest(GEOM_SKELETON, 0, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_RAY, skeletonToShape);
    RegisterTest(GEOM_SKELETON, 2, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_OBB, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_SPHERE, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_CONE, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_MESH, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_SPHERE_GROUP, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_SPHERE_MESH, skeletonToShape);
    RegisterTest(GEOM_SKELETON, 9, skeletonToShape);
    RegisterTest(GEOM_SKELETON, GEOM_SKELETON, skeletonToShape);

    GeomTest shapeToSkeleton = ShapeToSkeleton;
    RegisterTest(0, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(GEOM_RAY, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(2, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(GEOM_OBB, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(GEOM_SPHERE, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(GEOM_CONE, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(GEOM_MESH, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(GEOM_SPHERE_GROUP, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(GEOM_SPHERE_MESH, GEOM_SKELETON, shapeToSkeleton);
    RegisterTest(9, GEOM_SKELETON, shapeToSkeleton);
}

// Checks the file is a GeomLib shape file of this version, turns its offsets into pointers and
// makes its shape.
Geom* GeomLib::Load(GeomFileHeader* file, bool canTransform, GeomNameLookup lookup) {
#line 210
    GEOM_ASSERT(file->mMagic == 'GLIB' && file->mVersion == 0x00010100);
    file->mStrings = (char*)file + (int)file->mStrings;
    file->mShapes = (char*)file + (int)file->mShapes;
    mNameLookup = lookup;
    return LoadShape(file, file->mShapes, canTransform);
}
