// geomlib.cpp: GeomLib, the collision library's setup, its pool of intersection results and its
// shape-file loader.
// Name: EA's path string "/mvp2004/source/common/geomlib/geomlib.cpp" (the asserts' __FILE__)
// and "Initialising GeomLib". The asserts' __LINE__ values are EA's, set with #line. Built inside
// geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open): from the
// constructor at 0x802E377C, after geomgroup.cpp's Prepare, to the loader's end before
// geommesh.cpp's first function (0x802E4B98).
#include "common/geomlib/geomlib.h"

#include "common/geomlib/geomfile.h"

// The library the game uses, and the services it calls through.
GeomLib* gGeomLib = 0;
GeomLibHost* gGeomLibHost = 0;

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
    GeomMaterial material;
    GeomGetMaterial(&material, 0);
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

// Makes the shape at `shape`, and the shapes inside it, from the file. The file's own copy is
// changed as it is read: offsets become pointers, and names become the numbers mNameLookup gives.
// A mesh's faces all take the mesh's material, where a hull's faces keep their own.
Geom* GeomLib::LoadShape(GeomFileHeader* file, char* shape, bool canTransform) {
    Geom* geom = 0;
    int id;
    int material;
    int tag;
    int value;
    int* children;
    int i;
    GeomShapeHeader* header = (GeomShapeHeader*)shape;
    mNameLookup(GEOM_NAME_MATERIAL, file->mStrings + header->mMaterial, &id, &material);
    const char* name = file->mStrings + header->mName;
    mNameLookup(GEOM_NAME_PART, name, &tag, &value);
    switch (header->mKind) {
    case 'GGRP': {
        GeomGroupShape* def = (GeomGroupShape*)(shape + sizeof(GeomShapeHeader));
        GeomGroup* group;
        geom = group = new GeomGroup;
#line 283
        GEOM_ASSERT(geom != 0);
        group->AllocChildren(def->NumChildren());
        children = def->Children();
        for (i = 0; i < def->NumChildren(); i++) {
            group->Child(i) = LoadShape(file, shape + children[i], canTransform);
            group->Child(i)->mParent = group;
        }
        group->UpdateBounds();
        break;
    }
    case 'SKEL': {
        GeomSkeletonShape* def = (GeomSkeletonShape*)(shape + sizeof(GeomShapeHeader));
        GeomSkeleton* skeleton;
        geom = skeleton = new GeomSkeleton;
#line 309
        GEOM_ASSERT(geom != 0);
        skeleton->SetBones(def->Bones(), def->NumBones());
#line 315
        GEOM_ASSERT(mNameLookup != 0);
        for (i = 0; i < def->NumBones(); i++) {
            mNameLookup(GEOM_NAME_BONE, file->mStrings + def->Bone(i).mJoint, &id, &value);
            def->Bone(i).mJoint = id;
            def->Bone(i).mGeom = LoadShape(file, shape + (int)def->Bone(i).mGeom, canTransform);
            def->Bone(i).mGeom->mParent = skeleton;
        }
        skeleton->UpdateBounds();
        break;
    }
    case 'MESH': {
        GeomMeshData* data = (GeomMeshData*)(shape + sizeof(GeomShapeHeader));
        data->RefCount() = 0;
        data->Points() = (GeomVec4*)(shape + (int)data->Points());
        data->Faces() = (GeomMeshFace*)(shape + (int)data->Faces());
        data->PointIndices() = (short*)(shape + (int)data->PointIndices());
        data->PlaneIndices() = (short*)(shape + (int)data->PlaneIndices());
        data->Planes() = (GeomPlane*)(shape + (int)data->Planes());
        GeomMeshFace* face = data->Faces();
        for (int j = 0; j < data->NumFaces(); j++) {
            mNameLookup(GEOM_NAME_MATERIAL, file->mStrings + (int)face->mMaterial, &id, &value);
            face->mMaterial = (GeomMaterial*)value;
            face->mMaterial = (GeomMaterial*)material;
            face->mPoints = data->PointIndices() + (int)face->mPoints;
            face->mEdgePlanes = data->PlaneIndices() + (int)face->mEdgePlanes;
            face++;
        }
        GeomMesh* mesh = new GeomMesh;
        geom = mesh;
#line 367
        GEOM_ASSERT(mesh != 0);
        mesh->Set(data, canTransform, &gUnitScale);
        break;
    }
    case 'HULL': {
        GeomMeshData* data = (GeomMeshData*)(shape + sizeof(GeomShapeHeader));
        data->RefCount() = 0;
        data->Points() = (GeomVec4*)(shape + (int)data->Points());
        data->Faces() = (GeomMeshFace*)(shape + (int)data->Faces());
        data->PointIndices() = (short*)(shape + (int)data->PointIndices());
        data->PlaneIndices() = (short*)(shape + (int)data->PlaneIndices());
        data->Planes() = (GeomPlane*)(shape + (int)data->Planes());
        GeomMeshFace* face = data->Faces();
        for (int j = 0; j < data->NumFaces(); j++) {
            mNameLookup(GEOM_NAME_MATERIAL, file->mStrings + (int)face->mMaterial, &id, &value);
            face->mMaterial = (GeomMaterial*)value;
            face->mPoints = data->PointIndices() + (int)face->mPoints;
            face->mEdgePlanes = data->PlaneIndices() + (int)face->mEdgePlanes;
            face++;
        }
        GeomMesh* mesh = new GeomMesh;
        geom = mesh;
#line 404
        GEOM_ASSERT(mesh != 0);
        mesh->Set(data, canTransform, &gUnitScale);
        break;
    }
    case 'SPHG': {
        GeomSphereGroupShape* def = (GeomSphereGroupShape*)(shape + sizeof(GeomShapeHeader));
        GeomSphereSet* set = (GeomSphereSet*)def;
        GeomSphereGroup* spheres = new GeomSphereGroup;
        geom = spheres;
#line 417
        GEOM_ASSERT(spheres != 0);
        set->mNumSpheres = def->NumSpheres();
        set->mSpheres = def->Spheres();
        spheres->Set(set, canTransform, &gUnitScale);
        break;
    }
    case 'SPHM': {
        GeomSphereMeshShape* def = (GeomSphereMeshShape*)(shape + sizeof(GeomShapeHeader));
        GeomSphereMesh* pair = new GeomSphereMesh;
        geom = pair;
#line 435
        GEOM_ASSERT(pair != 0);
        children = def->Children();
        pair->mFirst = LoadShape(file, shape + children[0], canTransform);
        pair->mFirst->mParent = pair;
        pair->mSecond = LoadShape(file, shape + children[1], canTransform);
        pair->mSecond->mParent = pair;
        break;
    }
    case 'CONE': {
        GeomConeShape* def = (GeomConeShape*)(shape + sizeof(GeomShapeHeader));
        GeomCone* cone;
        geom = cone = new GeomCone;
#line 460
        GEOM_ASSERT(cone != 0);
        v4copy(&cone->LocalBase(), def->Base());
        v4copy(&cone->LocalAxis(), def->Axis());
        cone->mLength = def->Length();
        cone->SetRadius(0, def->Radius(0));
        cone->SetRadius(1, def->Radius(1));
        cone->mEndType[0] = 2;
        cone->mEndType[1] = 2;
        cone->mMaterial = (GeomMaterial*)material;
        cone->CopySphereProperties();
        break;
    }
    case 'OBB ': {
        GeomObbShape* def = (GeomObbShape*)(shape + sizeof(GeomShapeHeader));
        GeomObb* obb = new GeomObb;
        geom = obb;
#line 485
        GEOM_ASSERT(obb != 0);
        obb->Set(def->Matrix(), GeomVec4(def->HalfSize(), 1.0f));
        obb->mChild = LoadShape(file, def->Child(), canTransform);
        break;
    }
    default:
#line 500
        GEOM_ASSERT(false);
        break;
    }
    geom->mName = name;
    geom->mUserTag = tag;
    geom->mMaterial = (GeomMaterial*)material;
    geom->Transform(&gIdentityMatrix.matrix, true);
    geom->Transform(&gIdentityMatrix.matrix, true);
    return geom;
}
