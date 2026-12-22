// collider.cpp: keeps players apart, and finds what stands in the way of the ball and the players
// in the ballpark. The file name is ours: the functions stand between bat.cpp's last and the throw
// solver's first, and no path of EA's covers them.
#include "common/ai/physics/collider.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "gamelib/corelib/geometry.h"

// Puts two places on a circle in order, the short way round (0x802BBAE0).
extern "C" void OrderWrappedInterval(int first, int second, int period, int* lower, int* upper);

// Whether players walk through each other. The debug menu turns it on.
bool gDisablePlayerCollisionVolumes = false;

// How far out the search for the ballpark's edges starts, and how far from a wall the open ground
// ends, in inches.
static float sFarthest = 4800.0f;
static float sWallMargin = 60.0f;
static float sFarthestStrip = 4800.0f;

cColliderManager::cColliderManager(cTPScene* scene) : cAnimClient(4, scene), mScene(scene)
{
    Clear();
}

void cColliderManager::Clear()
{
    mCount = 0;
}

// Forgets the players, for a new scene.
void cColliderManager::Reset()
{
    Clear();
}

// Adds a player who can get in the way. Runners rank above fielders, the ones farther along the
// bases above the others, and a fielder without the ball above the one who holds it. A runner who
// was taken out of the play ranks last.
void cColliderManager::AddPlayer(cPlayer* player, int isBatting)
{
    if (!player)
        return;
    int slot = player->mSlot;
    if (player->mModelNoPose || slot == kSlotDugout)
        return;
    cEntry& entry = mEntries[mCount];
    int rank = 2;
    if (isBatting) {
        rank = 0;
        if (!player->mFlag04_1) {
            rank = 3;
            if (slot >= kSlotBatter && slot <= kSlotRunnerThird)
                rank = slot - 6;
        }
    } else if (player->mHeldBall) {
        rank = 1;
    }
    entry.mRank = rank;
    entry.mPlayer = player;
    entry.mDistance = 0.0f;
    entry.mCanOverlap = player->mIntB68 != 0;
    mCount++;
}

// Works out how far each player is from home plate, and who may be walked through: a player whose
// animation says so, one the ball was thrown to, and one on a move that needs it.
void cColliderManager::MeasurePlayers()
{
    cBallActor* ball = mScene->mBall;
    int isThrown = ball->mAction == BALL_THROWN;
    cPlayer* receiver = ball->mReceiver;
    for (int i = 0; i < mCount; i++) {
        COORD3 position = mEntries[i].mPlayer->GetPosition();
        mEntries[i].mDistance = Sqrt(position.x * position.x + position.z * position.z);
        bool canOverlap = mEntries[i].mPlayer->mIntB68 != 0;
        mEntries[i].mCanOverlap = canOverlap;
        if ((isThrown && receiver == mEntries[i].mPlayer)
            || IsAnimationCode20To27(mEntries[i].mPlayer, 0))
            mEntries[i].mCanOverlap = 1;
    }
}

// Adds everyone who can be on the field: the team at bat, the team in the field and the umpires.
void cColliderManager::AddPlayers()
{
    mCount = 0;
    int i;
    int side = mScene->mBackend->mGame.mState->mState.GetBattingSide();
    int count = mScene->GetRosterCount(side);
    for (i = 0; i < count; i++)
        AddPlayer(mScene->GetRosterPlayer(side, i), 1);
    side = mScene->mBackend->mGame.mState->mState.GetFieldingSide();
    count = mScene->GetRosterCount(side);
    for (i = 0; i < count; i++)
        AddPlayer(mScene->GetRosterPlayer(side, i), 0);
    for (i = 0; i < 4; i++)
        AddPlayer(mScene->GetUmpire(i), 0);
}

// Orders the players by how far they are from home plate, for qsort.
int cColliderManager::CompareDistances(const void* left, const void* right)
{
    const cEntry* a = (const cEntry*)left;
    const cEntry* b = (const cEntry*)right;
    if (a->mDistance < b->mDistance)
        return -1;
    return a->mDistance != b->mDistance;
}

// Moves players apart who stand within 30 inches of each other. Only neighbours in the order of
// their distance from home plate are compared.
void cColliderManager::ClientSlot5()
{
    if (gDisablePlayerCollisionVolumes || mScene->mMode == 1)
        return;
    if (mCount == 0)
        ClientSlot13();
    MeasurePlayers();
    qsort(mEntries, mCount, sizeof(cEntry), CompareDistances);
    for (int i = 0; i < mCount - 1; i++) {
        if (!mEntries[i].mPlayer || mEntries[i].mPlayer->mModelNoPose || !mEntries[i + 1].mPlayer
            || mEntries[i + 1].mPlayer->mModelNoPose || mEntries[i].mCanOverlap
            || mEntries[i + 1].mCanOverlap)
            continue;
        if (Abs(mEntries[i].mDistance - mEntries[i + 1].mDistance) > 30.0f)
            continue;
        float apart = DistanceSquared(mEntries[i].mPlayer->GetPosition(),
                                      mEntries[i + 1].mPlayer->GetPosition());
        if (apart < 900.0f && !mEntries[i].mPlayer->IsMovingWithPlayer()
            && !mEntries[i + 1].mPlayer->IsMovingWithPlayer()) {
            int moves = i + 1;
            int stays = i;
            if (mEntries[i].mRank < mEntries[i + 1].mRank) {
                stays = moves;
                moves = i;
            }
            COORD3 line = Subtract(mEntries[moves].mPlayer->GetPosition(),
                                   mEntries[stays].mPlayer->GetPosition());
            COORD3 away = Normalize(line);
            COORD3 position = Add(mEntries[stays].mPlayer->GetPosition(), Scale(away, 30.0f));
            mEntries[moves].mPlayer->SetPosition(position);
        }
    }
}

void cColliderManager::ClientSlot13()
{
    if (mScene->mMode != 1)
        AddPlayers();
}

cCollider::cCollider(cTPScene* scene)
{
    mScene = scene;
    mGeometry = lbl_8061E978->GetBallparkGeometry();
}

cCollider::~cCollider()
{
    mGeometry = 0;
}

int cCollider::CastRay(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                       COORD3* normal, int* isWall, float* fence, float radius)
{
    return mGeometry->CastRayAtWalls(from, to, share, hit, normal, isWall, fence, radius);
}

int cCollider::CastBallRay(const COORD3* from, const COORD3* to, float radius, int hasBounced,
                           int testsAll, float* share, COORD3* hit, COORD3* normal, int* isWall,
                           int* isNearWalls, float* fence)
{
    if (!testsAll && mGeometry->IsOpenBetween(from, to))
        return -1;
    *isNearWalls = 1;
    int wall = mGeometry->CastRayAtWalls(from, to, share, hit, normal, isWall, fence, radius);
    int triangle = -1;
    COORD3 point;
    COORD3 facing;
    float time;
    if (testsAll || hasBounced || *isWall)
        triangle = mGeometry->CastRayAtTriangles(from, to, &time, &point, &facing, radius);
    if (triangle != -1 && (wall == -1 || time < *share)) {
        *share = time;
        *hit = point;
        *normal = facing;
    }
    int found = wall;
    if (found == -1)
        found = triangle;
    return found;
}

int cCollider::CastRayAtBases(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                              COORD3* normal, float radius)
{
    return mGeometry->CastRayAtBases(from, to, share, hit, normal, radius);
}

float cCollider::FindNearestWallPoint(const COORD3* from, COORD3* nearest)
{
    return mGeometry->FindNearestWallPoint(from, nearest);
}

// Whether a box on the ground touches no wall.
static int IsBoxOpen(const COORD2& low, const COORD2& high, cBallparkGeometry* geometry)
{
    COORD3 corners[4];
    for (int i = 0; i < 4; i++) {
        corners[i].x = i <= 1 ? low.x : high.x;
        corners[i].y = 0.0f;
        corners[i].z = i == 1 || i == 2 ? high.y : low.y;
    }
    for (int i = 0; i < 4; i++) {
        int next = (i + 1) % 4;
        COORD3 hit;
        COORD3 normal;
        float share;
        float fence;
        int isWall;
        if (geometry->CastRayAtWalls(&corners[i], &corners[next], &share, &hit, &normal,
                                     &isWall, &fence, 0.0f) != -1)
            return 0;
    }
    return 1;
}

// The sector that a place is in, by its direction from second base.
int cBallparkGeometry::GetSector(float x, float z)
{
    int sector = 0;
    float dx = x - mCentre.x;
    float dz = z - mCentre.y;
    int quarter;
    if (dz >= 0.0f) {
        if (dx >= 0.0f)
            quarter = 0;
        else
            quarter = 3;
    } else {
        if (dx >= 0.0f)
            quarter = 1;
        else
            quarter = 2;
    }
    float slope = 0.0f;
    if (dx < 0.01f && dx > -0.01f) {
        slope = 0.0f;
    } else if (dz < 0.01f && dz > -0.01f) {
        slope = 1e8f;
        if (quarter == 1 || quarter == 3)
            slope = -slope;
    } else {
        slope = dx / dz;
    }
    if (quarter == 0 || quarter == 2) {
        for (int i = 3; i >= 0; i--) {
            if (slope > mSectorSlopes[quarter][i]) {
                sector = i;
                break;
            }
        }
    } else {
        for (int i = 0; i < 4; i++) {
            if (slope <= mSectorSlopes[quarter][i]) {
                sector = i;
                break;
            }
        }
    }
    return sector + quarter * 4;
}

// The point on the ground for a place on the plan of the ballpark.
static inline COORD3 ToGround(const COORD2& place)
{
    COORD3 point = {0.0f};
    point.x = place.x;
    point.z = place.y;
    return point;
}

// The wall nearest to from on the way to to: where the line meets it, or 0, 0 when it meets none.
static COORD2 FindNearestHit(const COORD2& from, const COORD2& to, cBallparkGeometry* geometry)
{
    COORD3 start = (COORD3){from.x, 0.0f, from.y};
    COORD3 end = (COORD3){to.x, 0.0f, to.y};
    COORD2 last = gZeroCoord2;
    int found;
    do {
        COORD3 hit;
        COORD3 normal;
        float share;
        float fence;
        int isWall;
        found = geometry->CastRayAtWalls(&start, &end, &share, &hit, &normal, &isWall, &fence,
                                         0.0f);
        if (found != -1) {
            last.x = hit.x;
            last.y = hit.z;
            COORD3 nearer = Add(hit, Scale(Scale(Normalize(Subtract(start, hit)), 2.0f), 1.0f));
            end = nearer;
        }
    } while (found != -1);
    return last;
}

// Finds the open ground of a strip that starts at place on an axis: between the walls on the two
// sides of the field, less a margin.
static void MeasureStrip(float* low, float* high, int axis, cBallparkGeometry* geometry,
                         float place)
{
    float far = place + 120.0f + sWallMargin * 0.5f;
    place -= sWallMargin * 0.5f;
    COORD2 points[6];
    if (axis) {
        points[0].y = points[2].y = points[4].y = place;
        points[1].y = points[3].y = points[5].y = far;
        points[0].x = points[1].x = 0.0f;
        points[2].x = points[3].x = sFarthest;
        points[4].x = points[5].x = -sFarthest;
    } else {
        points[0].x = points[2].x = points[4].x = place;
        points[1].x = points[3].x = points[5].x = far;
        points[0].y = points[1].y = 0.0f;
        points[2].y = points[3].y = sFarthest;
        points[4].y = points[5].y = -sFarthest;
    }
    int i;
    *high = sFarthest;
    *low = -sFarthest;
    for (i = 0; i < 2; i++) {
        COORD2 hit = FindNearestHit(points[i], points[i + 2], geometry);
        float across = axis ? hit.x : hit.y;
        if (across < *high)
            *high = across;
    }
    for (i = 0; i < 2; i++) {
        COORD2 hit = FindNearestHit(points[i], points[i + 4], geometry);
        float across = axis ? hit.x : hit.y;
        if (across > *low)
            *low = across;
    }
    *low += sWallMargin;
    *high -= sWallMargin;
}

// Rounds a number towards 0.
static float RoundToZero(float value)
{
    if (value > 0.0f)
        return floor(value);
    return -(float)floor(-value);
}

// Second base, where the sectors meet.
static const COORD2 sSectorCentre = {1080.0f, 1080.0f};

// Sorts the walls and triangles into the sectors, and finds the open ground.
void cBallparkGeometry::Build()
{
    int i;
    int counts[kSectors][2];
    int* lists[kSectors][2];
    mCentre = sSectorCentre;
    for (i = 0; i < kSectors; i++) {
        counts[i][0] = 0;
        lists[i][0] = new ((cMemHeap*)0x100) int[mWallCount];
        counts[i][1] = 0;
        lists[i][1] = new ((cMemHeap*)0x100) int[mTriangleCount];
    }

    for (i = 0; i < mWallCount; i++) {
        COORD2 start = mWalls[i].mStart;
        COORD2 end = Add(start, mWalls[i].mSide);
        int first = GetSector(start);
        int last = GetSector(end);
        OrderWrappedInterval(first, last, kSectors, &first, &last);
        for (int j = first; j <= last; j++) {
            int sector = j & (kSectors - 1);
            lists[sector][0][counts[sector][0]++] = i;
        }
    }

    for (i = 0; i < mTriangleCount; i++) {
        COORD3 corners[3];
        corners[0] = mTriangles[i].mCorner;
        corners[1] = Add(mTriangles[i].mCorner, mTriangles[i].mSides[0]);
        corners[2] = Add(mTriangles[i].mCorner, mTriangles[i].mSides[1]);
        int first = -1;
        int last = -1;
        int most = 0;
        int j;
        for (j = 0; j < 2; j++) {
            int sector = GetSector(corners[j]);
            for (int k = j; k < 3; k++) {
                int low;
                int high;
                OrderWrappedInterval(sector, GetSector(corners[k]), kSectors,
                                     &low, &high);
                int count = high - low + 1;
                if (count > most) {
                    most = count;
                    first = low;
                    last = high;
                }
            }
        }
        for (j = first; j <= last; j++) {
            int sector = j & (kSectors - 1);
            lists[sector][1][counts[sector][1]++] = i;
        }
    }

    for (i = 0; i < kSectors; i++) {
        int j;
        mWallSectors[i].mCount = counts[i][0];
        mWallSectors[i].mItems = new (0) int[counts[i][0]];
        for (j = 0; j < counts[i][0]; j++)
            mWallSectors[i].mItems[j] = lists[i][0][j];
        delete[] lists[i][0];
        lists[i][0] = 0;
        mTriangleSectors[i].mCount = counts[i][1];
        mTriangleSectors[i].mItems = new (0) int[counts[i][1]];
        for (j = 0; j < counts[i][1]; j++)
            mTriangleSectors[i].mItems[j] = lists[i][1][j];
        delete[] lists[i][1];
        lists[i][1] = 0;
    }

    // Grows a box from home plate: first the far corner, by half the step each time that a wall is
    // in the way, and then the near one.
    float step = 1080.0f;
    int isDone = 0;
    int isFar = 1;
    mBoxMin.x = mBoxMin.y = mBoxMax.x = mBoxMax.y = 0.0f;
    do {
        COORD2 low = mBoxMin;
        COORD2 high = mBoxMax;
        COORD2* corner = &low;
        if (isFar)
            corner = &high;
        corner->x += step;
        corner->y += step;
        if (IsBoxOpen(low, high, this)) {
            mBoxMin = low;
            mBoxMax = high;
            if (step < 12.0f || corner->x > 4800.0f) {
                isFar ^= 1;
                if (isFar)
                    isDone = 1;
                step = 1080.0f * isFar ? 1.0f : -1.0f;
            }
        } else {
            step *= 0.5f;
        }
    } while (!isDone);

    for (i = 0; i < 2; i++) {
        COORD2 near;
        COORD2 far;
        near.x = i == 0 ? -sFarthestStrip : 0.0f;
        near.y = i == 0 ? 0.0f : -sFarthestStrip;
        far.x = i == 0 ? sFarthestStrip : 0.0f;
        far.y = i == 0 ? 0.0f : sFarthestStrip;
        COORD2 nearHit;
        COORD2 farHit;
        nearHit = FindNearestHit(gZeroCoord2, near, this);
        farHit = FindNearestHit(gZeroCoord2, far, this);
        mStripMin[i] = i == 0 ? nearHit.x : nearHit.y;
        mStripMax[i] = i == 0 ? farHit.x : farHit.y;
        mStripMin[i] += sWallMargin;
        mStripMax[i] -= sWallMargin;
        mStripMin[i] = RoundToZero(mStripMin[i] * (1.0f / 120.0f)) * 120.0f;
        mStripMax[i] = RoundToZero(mStripMax[i] * (1.0f / 120.0f)) * 120.0f;
        mStripCount[i] = (int)((mStripMax[i] - mStripMin[i]) * (1.0f / 120.0f));
        mStrips[i] = new (0) cStrip[mStripCount[i]];
        for (float place = mStripMin[i]; place < mStripMax[i]; place += 120.0f) {
            int strip = GetStrip(i, place + 60.0f);
            if (strip < mStripCount[i])
                MeasureStrip(&mStrips[i][strip].mMin, &mStrips[i][strip].mMax, i, this,
                             place);
        }
    }
    mHasOpenGround = 1;
}

// Whether nothing can stand between two points.
int cBallparkGeometry::IsOpenBetween(const COORD3* from, const COORD3* to)
{
    return AreInOpenGround(from, to);
}

// Whether two points are in the open box, or in the open ground of the same strip.
int cBallparkGeometry::AreInOpenGround(const COORD3* from, const COORD3* to)
{
    if (mHasOpenGround) {
        if (from->x > mBoxMin.x && to->x > mBoxMin.x && from->x < mBoxMax.x && to->x < mBoxMax.x
            && from->z > mBoxMin.y && to->z > mBoxMin.y && from->z < mBoxMax.y
            && to->z < mBoxMax.y)
            return 1;
        for (int axis = 0; axis < 2; axis++) {
            float fromPlace = axis == 0 ? from->x : from->z;
            float toPlace = axis == 0 ? to->x : to->z;
            float fromAcross = axis == 0 ? from->z : from->x;
            float toAcross = axis == 0 ? to->z : to->x;
            int strip = GetStrip(axis, fromPlace);
            int toStrip = GetStrip(axis, toPlace);
            if (strip < mStripCount[axis] && strip >= 0 && strip == toStrip) {
                if (fromAcross < mStrips[axis][strip].mMax && fromAcross > mStrips[axis][strip].mMin
                    && toAcross < mStrips[axis][strip].mMax
                    && toAcross > mStrips[axis][strip].mMin)
                    return 1;
            }
        }
    }
    return 0;
}

const COORD3* cCollider::GetLeftFoulPole()
{
    return &mGeometry->mLeftFoulPole;
}

const COORD3* cCollider::GetRightFoulPole()
{
    return &mGeometry->mRightFoulPole;
}
