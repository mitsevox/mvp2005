// collider.h: what stops the ball and the players: the walls and surfaces of the ballpark, and the
// players themselves, who are kept apart. The file name and every name here are ours; the code is
// in collider.cpp.
#ifndef COLLIDER_H
#define COLLIDER_H

#include "common/animation/animclient.h"
#include "realcore/realmath.h"

class cPlayer;
class cTPScene;
class cSectorIterator;
struct StadiumColliders;
struct StadiumWalls;

// A wall of the ballpark, seen from above. x and y of its points are x and z of the ballpark.
struct cBallparkWall {
    COORD2 mStart;              // 0x00
    COORD2 mNormal;             // 0x08 the way it faces
    COORD2 mSide;               // 0x10 from its start to its end
    float mStartHeight;         // 0x18 how high it is at each end
    float mEndHeight;           // 0x1C
};

// What a triangle is made of.
enum eTriangleSurface {
    kTriangleOther,
    kTriangleNet,
    kTriangleFoulPole,
    kTriangleLeftWall,
    kTriangleCenterWall,
    kTriangleRightWall,
    // The rest is only in the ballpark of the batting mini game.
    kTriangleWood,
    kTriangleTarget50,          // the targets, by their points
    kTriangleTarget100,
    kTriangleTarget100B,
    kTriangleTarget200,
    kTriangleTarget400,
    kTriangleFence,
    kTriangleMetal,
    kTriangleSecondFoulPole
};

// A flat piece of the ballpark that the ball can meet.
struct cBallparkTriangle {
    COORD3 mCorner;             // 0x00
    COORD3 mSides[2];           // 0x0C from the corner to the two others
    COORD3 mNormal;             // 0x24
    eTriangleSurface mSurface;  // 0x30 what it is made of
};

// The ballpark's walls and triangles as the ball and the players run into them. The directions
// around second base are split in sixteen sectors, each with a list of what stands in it, so that
// a test only looks at what is near. The middle of the field, where nothing stands, is known too:
// a box, and strips of ground around it.
class cBallparkGeometry {
public:
    enum { kSectors = 16, kQuarters = 4, kSectorsInQuarter = 4, kBases = 3, kBaseTriangles = 10 };

    // Makes them from the triangles of the ballpark's files wall.dat and coll.dat. This and the
    // functions that cast lines are in the asset manager's object.
    cBallparkGeometry(StadiumWalls* walls, StadiumColliders* colliders);
    ~cBallparkGeometry();

    // The walls or triangles of one sector.
    struct cSector {
        cSector() : mCount(0), mItems(0) {}
        ~cSector()
        {
            delete[] mItems;
            mItems = 0;
        }

        int mCount;             // 0x0
        int* mItems;            // 0x4 their indexes
    };

    // The open ground of a strip that runs across the field.
    struct cStrip {
        float mMin;             // 0x0
        float mMax;             // 0x4
    };

    // Tests a line against the walls. Returns 1 when it runs into one, else -1. share is how much
    // of the line comes before that. When it passes over the top of a wall, isOver is set to 1 and
    // heightOver to how far above.
    int CastRayAtWalls(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                       COORD3* normal, int* isOver, float* heightOver, float radius);
    // Tests a line against the triangles. Returns what the first one it meets is made of (an
    // eBallSurface), or -1.
    int CastRayAtTriangles(const COORD3* from, const COORD3* to, float radius, float* share,
                           COORD3* hit, COORD3* normal);
    // Tests a line against the three bags. Returns 1 when it runs into one, else 0.
    int CastRayAtBases(const COORD3* from, const COORD3* to, float radius, float* share,
                       COORD3* hit, COORD3* normal);
    // Gives the point of the walls that is nearest, and how far it is.
    float FindNearestWallPoint(const COORD3* from, COORD3* nearest);

    // Tests a line against one bag: 0 is first base.
    int CastRayAtBase(int base, const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                      COORD3* normal, float radius);
    void BuildBases();
    // A sector by its number, counted on around the circle.
    cSector* GetWallSector(int sector) { return &mWallSectors[sector & (kSectors - 1)]; }
    cSector* GetTriangleSector(int sector) { return &mTriangleSectors[sector & (kSectors - 1)]; }
    void FindWalls(const COORD3& from, const COORD3& direction, cSectorIterator& iterator);
    void FindTriangles(const COORD3& from, const COORD3& direction, cSectorIterator& iterator);

    int GetSector(float x, float z);
    int GetSector(const COORD2& place) { return GetSector(place.x, place.y); }
    int GetSector(const COORD3& place) { return GetSector(place.x, place.z); }
    void Build();
    int IsOpenBetween(const COORD3* from, const COORD3* to);
    int AreInOpenGround(const COORD3* from, const COORD3* to);

    // The strip of an axis that a place along it is in.
    int GetStrip(int axis, float place)
    {
        float offset = place - mStripMin[axis];
        if (offset < 0.0f)
            return -1;
        return (int)(offset * (1.0f / 120.0f));
    }

    // The strips across x and those across z.
    float mStripMin[2];         // 0x00 where the first one starts
    float mStripMax[2];         // 0x08 where the last one ends
    int mStripCount[2];         // 0x10
    cStrip* mStrips[2];         // 0x18
    int mHasOpenGround;         // 0x20 the box and the strips are known
    COORD2 mBoxMin;             // 0x24 the open box
    COORD2 mBoxMax;             // 0x2C
    COORD2 mCentre;             // 0x34 where the sectors meet
    float mSectorSlopes[kQuarters][kSectorsInQuarter]; // 0x3C where each one starts
    int mWallCount;             // 0x7C
    int mTriangleCount;         // 0x80
    cBallparkWall* mWalls;      // 0x84
    cBallparkTriangle* mTriangles; // 0x88
    cSector mWallSectors[kSectors];     // 0x8C
    cSector mTriangleSectors[kSectors]; // 0x10C
    cBallparkTriangle* mBaseTriangles[kBases]; // 0x18C the bags of first, second and third
    COORD3 mLeftFoulPole;       // 0x198
    COORD3 mRightFoulPole;      // 0x1A4
};

// The ballpark's geometry as a scene uses it.
class cCollider {
public:
    cCollider(cTPScene* scene);
    virtual ~cCollider();

    // Casts a line between two points at the walls, as CastRayAtWalls does. normal is the way that
    // the wall faces.
    int CastRay(const COORD3* from, const COORD3* to, float* share, COORD3* hit, COORD3* normal,
                int* isOver, float* heightOver, float radius);
    // The same against walls and triangles, for the ball: 1 for a wall, or what the triangle is
    // made of. The triangles only count once the ball is over a wall, or when testsAll is set.
    int CastBallRay(const COORD3* from, const COORD3* to, float radius, int isOverWall,
                    int testsAll, float* share, COORD3* hit, COORD3* normal, int* isOver,
                    int* isNearWalls, float* heightOver);
    // The same against the three bags.
    int CastRayAtBases(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                       COORD3* normal, float radius);
    // Gives the point of the walls that is nearest, and how far it is.
    float FindNearestWallPoint(const COORD3* from, COORD3* nearest);

    // Where the foul poles stand.
    const COORD3* GetLeftFoulPole();
    const COORD3* GetRightFoulPole();

    cBallparkGeometry* mGeometry; // 0x0
    cTPScene* mScene;             // 0x4
};

// Keeps players from walking through each other: when two are too close, it moves the one that
// matters less.
class cColliderManager : public cAnimClient {
public:
    cColliderManager(cTPScene* scene);
    virtual ~cColliderManager() {}
    virtual void UpdateFrame();
    virtual void Update() {}
    virtual void RefreshClient();
    // Forgets the players.
    virtual void Clear();

    void Reset();

    struct cEntry {
        cPlayer* mPlayer;       // 0x0
        int mRank;              // 0x4 who stays: the higher of the two
        float mDistance;        // 0x8 from home plate, in inches
        int mCanOverlap;        // 0xC left alone for now
    };

    // The players in the scene, from the nearest to home plate to the farthest, for others to read.
    class cEntryList {
    public:
        cEntryList(const cEntry* entries) : mEntries(entries) {}
        cPlayer* GetPlayer(int i) const { return mEntries[i].mPlayer; }
        float GetDistance(int i) const { return mEntries[i].mDistance; }

    private:
        const cEntry* mEntries;
    };

    int GetCount() const { return mCount; }
    cEntryList GetEntries() const { return cEntryList(mEntries); }

private:
    enum { kMaxPlayers = 60 };

    void AddPlayer(cPlayer* player, int isBatting);
    void MeasurePlayers();
    void AddPlayers();
    static int CompareDistances(const void* left, const void* right);

    cTPScene* mScene;           // 0x24
    cEntry mEntries[kMaxPlayers]; // 0x28
    int mCount;                 // 0x3E8
};

#endif
