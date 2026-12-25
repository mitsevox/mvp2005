// geomlib.h: GeomLib, EA's collision geometry library, and its table of intersection tests.
// Name: EA's path string "C:/mvp2004/source/common/geomlib/geomlib.h" and "Initialising GeomLib".
// The asserts' __LINE__ values are EA's, set with #line.
// In progress: only what the matched units use is declared; the rest is filled in as units match.
#ifndef GEOMLIB_H
#define GEOMLIB_H

#include "common/geomlib/geom.h"

// This header's path in the asserts below: with the drive in the game's code, without it in the
// library's own (geomray.h).
#ifndef GEOMLIB_PATH
#define GEOMLIB_PATH "C:/mvp2004/source/common/geomlib/geomlib.h"
#endif

// The header of a shape file GeomLib loads: "GLIB", version 0x00010100, then the offsets of the
// file's two tables from the start of the file. Load turns the offsets into pointers.
struct GeomFileHeader {
    int mMagic;      // 0x00 'GLIB'
    int mVersion;    // 0x04 0x00010100
    char* mStrings;  // 0x08 the names the shapes use (an offset from the header until Load)
    char* mShapes;   // 0x0C the first shape (an offset from the header until Load)
};

// What a name in a shape file is the name of.
enum GeomNameKind {
    GEOM_NAME_BONE,     // a bone of a skeleton: its number goes into *a
    GEOM_NAME_MATERIAL, // a material: its address goes into *b
    GEOM_NAME_PART,     // a shape: the game's own number for it goes into *a
};

// The game's answer to a name a shape file uses. kind says what the name is; the game fills in what
// it knows into *a and *b.
typedef bool (*GeomNameLookup)(int kind, const char* name, int* a, int* b);

// The library itself: one is made by the game, which then calls Init and loads its shape files
// through it. It keeps the pool of intersection results the tests hand out.
class GeomLib {
public:
    GeomIntersectionRecord* mRecords;  // 0x00 the pool, mNumRecords long (allocated by Init)
    int mNumRecords;               // 0x04
    GeomIntersectionRecord* mNext;     // 0x08 the first record never handed out
    int mNumUsed;                  // 0x0C records handed out and not yet returned
    GeomIntersection* mFreeHead;  // 0x10 returned records, handed out again first
    GeomIntersection* mFreeTail;  // 0x14 end of the returned records
    char mPad18[0xC];              // unknown: 0x18..0x23, not read by matched code yet
    GeomNameLookup mNameLookup;    // 0x24 set by Load for the loader

    GeomLib();
    ~GeomLib();
    // Sets up the library: the host, the intersection tests, a pool of numRecords results and
    // the materials.
    void Init(GeomLibHost* host, int numRecords);
    // Frees the pool and the library.
    void Shutdown();
    // Makes the shape a shape file describes. canTransform goes to the sphere groups it makes
    // (GeomSphereGroup::Set); lookup answers the names it uses.
    Geom* Load(GeomFileHeader* file, bool canTransform, GeomNameLookup lookup);
    // Makes the shape at shape in file, and the shapes inside it.
    Geom* LoadShape(GeomFileHeader* file, char* shape, bool canTransform);
    // Takes back every intersection result.
    void Reset();
    // Puts each pair of shape types' test in the table.
    void RegisterTests();

    // Takes every record back. They must all have been returned.
    void ResetRecords() {
#line 206 GEOMLIB_PATH
        GEOM_ASSERT(mNumUsed == 0);
        mNext = mRecords;
        mNumUsed = 0;
        mFreeHead = 0;
        mFreeTail = 0;
    }

    // Hands out a record: a returned one if there is any, else the next one never used.
    GeomIntersectionRecord* AllocResult() {
        GeomIntersection* result;
#line 219
        GEOM_ASSERT(mNumUsed < mNumRecords);
        if (mFreeHead != 0) {
            result = mFreeHead;
            mFreeHead = result->mNext;
            if (mFreeHead != 0)
                mFreeHead->mPrev = 0;
            else
                mFreeTail = 0;
        } else {
            result = mNext;
#line 242
            GEOM_ASSERT(result < mRecords + mNumRecords);
            ++mNext;
        }
        ++mNumUsed;
        result->mUnk18 = 0;
        result->mUnk1C = 0;
        result->mMaterialA = 0;
        result->mMaterialB = 0;
        ((GeomIntersectionRecord*)result)->Depth() = GEOM_UNSET;
        return (GeomIntersectionRecord*)result;
    }

    // Returns a single record to the front of the free list for reuse.
    void ReturnResult(GeomIntersection* result) {
#line 268
        GEOM_ASSERT(result != 0);
        result->mPrev = 0;
        result->mNext = mFreeHead;
        if (mFreeHead != 0)
            mFreeHead->mPrev = result;
        else
            mFreeTail = result;
        mFreeHead = result;
        --mNumUsed;
    }

    // Returns a whole list of records at the back of the free list.
    void ReturnResults(GeomIntersection* head, GeomIntersection* tail, int count) {
#line 300
        GEOM_ASSERT(head != 0);
        head->mPrev = mFreeTail;
        if (mFreeTail != 0)
            mFreeTail->mNext = head;
        else
            mFreeHead = head;
        mFreeTail = tail;
#line 319
        GEOM_ASSERT(tail->mNext == 0);
        mNumUsed -= count;
    }
};

struct GeomIntersectionList;

// The test for one pair of shape types: adds what a and b's intersection gives to results and
// returns the first result, or NULL when a test adds nothing.
typedef GeomIntersection* (*GeomTest)(Geom* a, Geom* b, GeomIntersectionList* results);

// The tables of intersection tests.
struct GeomTests {
    // The test for each pair of shape types, by a's type then b's (RegisterTests fills it).
    static GeomTest sIntersection[12][12];
    // A second table of the same size, which only InitIntersectionTests fills (with UnusedTest).
    static GeomTest sUnused[12][12];
};
// Set when InitIntersectionTests has run.
extern int gIntersectionTestsReady;

// Runs the ordered pair's contact test only when the world-space bounds overlap.
inline GeomIntersection* TestIntersection(Geom* a, Geom* b, GeomIntersectionList* results) {
    if (a->Bounds().Overlaps(b->Bounds())) {
        if (!a->mPrepared)
            a->Prepare();
        if (!b->mPrepared)
            b->Prepare();
        return GeomTests::sIntersection[a->mType][b->mType](a, b, results);
    }
    return 0;
}

// Fills both tables with their defaults (findintersection.cpp).
void InitIntersectionTests();
// Makes test the test for a shape of typeA against a shape of typeB.
void RegisterTest(int typeA, int typeB, GeomTest test);
// The defaults: no test for the pair, so no result.
GeomIntersection* NoTest(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* UnusedTest(Geom* a, Geom* b, GeomIntersectionList* results);

// The tests RegisterTests puts in the table, one per pair of shape types. For simple pairs
// defined in an XToY file (raytocone.cpp, for instance), YToX calls XToY with a and b swapped.
GeomIntersection* ShapeToGroup(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* GroupToShape(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ShapeToSkeleton(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SkeletonToShape(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToSphere(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SphereToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToCone(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* RayToMesh(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* MeshToRay(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToSphere(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SphereToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* SphereToCone(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToSphere(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ObbToCone(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToObb(Geom* a, Geom* b, GeomIntersectionList* results);
GeomIntersection* ConeToCone(Geom* a, Geom* b, GeomIntersectionList* results);

// The parts of a test that have functions of their own.
// Where a ray meets a cone's side, as if the cone had no ends (raytocone.cpp).
GeomIntersection* RayToConeSide(Geom* a, Geom* b, GeomIntersectionList* results);
// Where a thin ray from start along dir meets a sphere (findintersection.cpp).
bool IntersectRaySphere(const COORD4* start, const COORD4* dir, const COORD4* center, float radius,
                        COORD4* out, float* t);

// Copies a material (0 the default, 1 glass, 2 rubber) into *material.
void GeomGetMaterial(GeomMaterial* material, int index);

// The scale that leaves a shape its own size.
extern GeomVec4 gUnitScale;

// The library the game made (the first GeomLib built).
extern GeomLib* gGeomLib;

#endif
