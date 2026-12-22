// collider.h: what stops the ball and the players: the walls and surfaces of the ballpark, and the
// players themselves, who are kept apart. The file name and every name here are ours; the code is
// in collider.cpp.
#ifndef COLLIDER_H
#define COLLIDER_H

#include "common/animation/animactor.h"
#include "realcore/realmath.h"

class cPlayer;
class cTPScene;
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

// A flat piece of the ballpark that the ball can meet.
struct cBallparkTriangle {
    COORD3 mCorner;             // 0x00
    COORD3 mSides[2];           // 0x0C from the corner to the two others
    COORD3 mNormal;             // 0x24
    int mSurface;               // 0x30 what it is made of
};

// The ballpark's walls and triangles as the ball and the players run into them. The directions
// around second base are split in sixteen sectors, each with a list of what stands in it, so that
// a test only looks at what is near. The middle of the field, where nothing stands, is known too:
// a box, and strips of ground around it.
class cBallparkGeometry {
public:
    enum { kSectors = 16, kSectorsInQuarter = 4 };

    // Makes them from the triangles of the ballpark's files wall.dat and coll.dat. In progress: the
    // constructor and the destructor are in another object.
    cBallparkGeometry(StadiumWalls* walls, StadiumColliders* colliders);
    ~cBallparkGeometry();

    // The walls or triangles of one sector.
    struct cSector {
        int mCount;             // 0x0
        int* mItems;            // 0x4 their indexes
    };

    // The open ground of a strip that runs across the field.
    struct cStrip {
        float mMin;             // 0x0
        float mMax;             // 0x4
    };

    // Tests a line against the walls and against the triangles. Returns what the first thing it
    // meets is made of, or -1. share is how much of the line comes before it. In progress: their
    // code is in another object.
    int CastRayAtWalls(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                       COORD3* normal, int* isWall, float* fence, float radius);
    int CastRayAtTriangles(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                           COORD3* normal, float radius);
    int CastRayAtBases(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                       COORD3* normal, float radius);
    float FindNearestWallPoint(const COORD3* from, COORD3* nearest);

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
    float mSectorSlopes[4][kSectorsInQuarter]; // 0x3C where each one starts
    int mWallCount;             // 0x7C
    int mTriangleCount;         // 0x80
    cBallparkWall* mWalls;      // 0x84
    cBallparkTriangle* mTriangles; // 0x88
    cSector mWallSectors[kSectors];     // 0x8C
    cSector mTriangleSectors[kSectors]; // 0x10C
    cBallparkTriangle* mBaseTriangles[3]; // 0x18C the bags of first, second and third
    COORD3 mLeftFoulPole;       // 0x198
    COORD3 mRightFoulPole;      // 0x1A4
};

// The ballpark's geometry as a scene uses it.
class cCollider {
public:
    cCollider(cTPScene* scene);
    virtual ~cCollider();

    // Casts a line between two points and returns what the first wall in its way is made of, or
    // -1. share is how much of the line comes before the hit, and normal the way the wall faces.
    int CastRay(const COORD3* from, const COORD3* to, float* share, COORD3* hit, COORD3* normal,
                int* isWall, float* fence, float radius);
    // The same against walls and triangles. The triangles are left out for a line near no wall,
    // unless the ball has bounced or testsAll is set.
    int CastBallRay(const COORD3* from, const COORD3* to, float radius, int hasBounced,
                    int testsAll, float* share, COORD3* hit, COORD3* normal, int* isWall,
                    int* isNearWalls, float* fence);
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
    virtual void ClientSlot5();
    virtual void Update() {}
    virtual void ClientSlot13();
    // Forgets the players.
    virtual void Clear();

    void Reset();

private:
    enum { kMaxPlayers = 60 };

    struct cEntry {
        cPlayer* mPlayer;       // 0x0
        int mRank;              // 0x4 who stays: the higher of the two
        float mDistance;        // 0x8 from home plate, in inches
        int mCanOverlap;        // 0xC left alone for now
    };

    void AddPlayer(cPlayer* player, int isBatting);
    void MeasurePlayers();
    void AddPlayers();
    static int CompareDistances(const void* left, const void* right);

    cTPScene* mScene;           // 0x24
    cEntry mEntries[kMaxPlayers]; // 0x28
    int mCount;                 // 0x3E8
};

#endif
