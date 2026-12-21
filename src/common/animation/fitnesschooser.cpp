// fitnesschooser.cpp: cFitnessChooser and its list (fitnesschooser.h). Its code follows the linear
// chooser's (0x80275F24..0x80279758). EA's file for it is not known.
#include "common/animation/fitnesschooser.h"
#include "common/ai/runner/runattrib.h"
#include "common/animation/blendevents.h"
#include "common/animation/exitevents.h"
#include "common/animation/movementgoal.h"
#include "common/ai/physics/ball.h"
#include "gamelib/gamelib.h"
#include "gamelib/animlib/animinfo.h"
#include "eagl/transform.h"
#include "realcore/realmath.h"
#include <cmath>
#include <stdlib.h>

#define CLAMP(value, low, high) ((value) > (high) ? (high) : (value) < (low) ? (low) : (value))

extern "C" {
float fn_8037AF10(const COORD3* point, const COORD3* start, const COORD3* end, int, int);
float fn_8037AC20(const COORD3* point, const COORD3* start, const COORD3* end, int, int);
float fn_8037A06C(const COORD3* start, const COORD3* end, const COORD3* otherStart,
                  const COORD3* otherEnd, float* fraction, float* otherFraction);
void fn_8018C4D0(cBallActor* ball, const COORD3* position, int, float, float time, float);
int fn_8024B99C(cPlayer* player, const COORD3* from, const COORD3* to, COORD3* wall, COORD3* normal,
                int* hit);
void fn_80244D4C(cPlayer* player, int count, int* nodes, COORD3* positions, float time);
void MATRIX4_multyrot(const MATRIX4* matrix, float turns, MATRIX4* result);
}

// In progress: the object's data is not split yet, so these wait for that split.
extern float lbl_8061E684;      // 0.4f: heights count less than ground distance
extern float lbl_8061E688;      // 10.0f: inches added to a tag's reach
extern float lbl_8061E68C;      // 25.0f: degrees a tag is turned to either side
extern signed char lbl_806EF9C4;    // the left constraint node
extern signed char lbl_806EF9C7;    // the hips node
extern signed char lbl_806EF9C5;    // the right constraint node
extern signed char lbl_806EF9C6;    // the left hand node
extern signed char lbl_806EF9C9;    // the right hand node
extern signed char lbl_806EF9CA;    // the left foot node
extern signed char lbl_806EF9CB;    // the right foot node
extern signed char lbl_806EF9DC;    // the upper spine node
extern float lbl_8061E678;      // 12.0f: inches the ball may be over or under the glove
extern float lbl_8061E67C;      // 24.0f: inches the glove may be from the ball's path
extern float lbl_8061E694;      // 450.0f: how much steeper than flat a ball that drops is, squared
extern float lbl_8061E680;      // 4.0f: inches the glove may be from the runner's body

// An empty list, not worked out yet.
cFitnessAnimList::cFitnessAnimList() {
    mPrepared = 0;
    mCount = 0;
    mEntries = 0;
}

// Free the entries.
cFitnessAnimList::~cFitnessAnimList() {
    if (mCount)
        delete[] mEntries;
}

// A catch is tried straight ahead and turned to either side; a tag turns while it is scored.
int cFitnessAnimList::GetTurnCount() {
    switch (mLogicType) {
    case kCatch:
        return 3;
    case kTag:
        return 1;
    default:
        return 1;
    }
}

// A tag lasts a while, so its start, middle and end are entries of their own.
int cFitnessAnimList::GetMomentCount() {
    switch (mLogicType) {
    case kCatch:
        return 1;
    case kTag:
        return 3;
    default:
        return 1;
    }
}

// Reads "count#name#name#...": every entry of an animation gets its name's hash.
void cFitnessAnimList::Parse(const char* text, int size) {
    mPrepared = 0;
    if (size) {
        const char* str;
        int len;
        const char* token;
        int tokenLen;

        len = size;
        str = text;
        SplitToken(&str, &len, '#', &token, &tokenLen);
        if (mEntries)
            delete[] mEntries;
        mCount = atoi(token);
        mEntries = new (gMainHeap) cFitnessEntry[mCount * GetTurnCount() * GetMomentCount()];
        for (int i = 0; i < mCount * GetTurnCount() * GetMomentCount();) {
            SplitToken(&str, &len, '#', &token, &tokenLen);
            for (int j = 0; j < GetTurnCount() * GetMomentCount(); j++, i++)
                mEntries[i].mNameHash = HashString(token, tokenLen);
        }
        SplitToken(&str, &len, '#', &token, &tokenLen);
    }
}

// Orders catches for qsort: the soonest first, then the least turned, then the ones whose glove is
// 12 inches to the side.
static int CompareCatches(const void* a, const void* b) {
    const cFitnessEntry* first = (const cFitnessEntry*)a;
    const cFitnessEntry* second = (const cFitnessEntry*)b;
    if (first->mCatch.mTime < second->mCatch.mTime)
        return -1;
    if (first->mCatch.mTime > second->mCatch.mTime)
        return 1;
    float firstValue = abs((float)first->mCatch.mTurn);
    float secondValue = abs((float)second->mCatch.mTurn);
    if (firstValue < secondValue)
        return -1;
    if (firstValue > secondValue)
        return 1;
    firstValue = abs(first->mCatch.mPosition.x - 12.0f);
    secondValue = abs(second->mCatch.mPosition.x - 12.0f);
    if (firstValue < secondValue)
        return -1;
    return firstValue > secondValue;
}

// On the first call, reads each animation's catch event and works out where the glove is then, for
// each of the three turns.
void cFitnessAnimList::GetCatch(int index, cChooseContext* context, cAnimAsset** asset,
                                cFitnessCatch* entry) {
    if (!mPrepared) {
        EAGL::Transform turns[3];
        float angle = 20.0f;
        float frame;
        float distance;
        COORD3 position;

        mReachSquared = 0.0f;
        mNearestSquared = 100000000.0f;
        turns[0].BuildIdentity();
        turns[1].BuildRotate(angle, 0.0f, 1.0f, 0.0f);
        turns[2].BuildRotate(-angle, 0.0f, 1.0f, 0.0f);
        for (int i = 0; i < mCount * GetTurnCount();) {
            mEntries[i].mCatch.mTurn = 0;
            mEntries[i + 1].mCatch.mTurn = (signed char)angle;
            mEntries[i + 2].mCatch.mTurn = (signed char)-angle;
            mEntries[i + 1].mAsset = mEntries[i + 2].mAsset = mEntries[i].mAsset =
                cAnimAsset::Find(mEntries[i].mNameHash);

            cAnimation* animation = mEntries[i].mAsset->GetAnimation();
            cAnimInfo* info = animation->GetAnimInfo();
            cAnimationEventList* events = &info->GetEvents();
            int catchIndex = events->FindEventType(cCatchBall::TYPE_ID);
            frame = events->GetEventTime(catchIndex);
            cCatchBall* catchBall = (cCatchBall*)events->GetEvent(catchIndex);
            unsigned char spread = (unsigned char)(catchBall->GetCatchSpread() * 0.5f);
            signed char direction = (signed char)(catchBall->GetDirection() * 0.5f);
            int overShoulder = catchBall->IsOverShoulder();
            animation->GetNodePosition(context, lbl_806EF9C4, &position, 0, 0, frame);
            float fraction = frame / animation->GetFrameCount();
            float seconds = frame / info->GetDataRate();
            float enterTime = 0.0f;
            int enterIndex = events->FindEventType(cEnterLate::TYPE_ID);
            if (enterIndex > 0) {
                float enterFrame = events->GetEventTime(enterIndex);
                enterTime = enterFrame / info->GetDataRate();
            }
            for (int j = 0; j < GetTurnCount(); j++, i++) {
                mEntries[i].mCatch.mTime = seconds;
                mEntries[i].mCatch.mEnterTime = enterTime;
                mEntries[i].mCatch.mFraction = fraction;
                mEntries[i].mCatch.mSpread = spread;
                mEntries[i].mCatch.mDirection = direction;
                mEntries[i].mCatch.mOverShoulder = overShoulder;
                turns[j].TransformPoint(position, mEntries[i].mCatch.mPosition);
            }
            distance = DotProduct(position, position);
            if (distance > mReachSquared)
                mReachSquared = distance;
            if (distance < mNearestSquared)
                mNearestSquared = distance;
        }
        mReachSquared = Sqrt(mReachSquared) + 20.0f;
        mReachSquared = mReachSquared * mReachSquared;
        qsort(mEntries, mCount * GetTurnCount(), sizeof(cFitnessEntry), CompareCatches);
        mPrepared = 1;
    }
    *asset = mEntries[index].mAsset;
    *entry = mEntries[index].mCatch;
    if (context->Unk80256BFC())
        entry->mPosition.x = -entry->mPosition.x;
}

// Orders tags for qsort: the soonest first, then the least turned, then the ones whose glove is
// least to the side.
static int CompareTags(const void* a, const void* b) {
    const cFitnessEntry* first = (const cFitnessEntry*)a;
    const cFitnessEntry* second = (const cFitnessEntry*)b;
    if (first->mTag.mTime < second->mTag.mTime)
        return -1;
    if (first->mTag.mTime > second->mTag.mTime)
        return 1;
    if (abs(first->mTag.mTurn) < second->mTag.mTurn)
        return -1;
    if (abs(first->mTag.mTurn) > second->mTag.mTurn)
        return 1;
    if (abs(first->mTag.mPositions[1].x) < abs(second->mTag.mPositions[1].x))
        return -1;
    return abs(first->mTag.mPositions[1].x) > abs(second->mTag.mPositions[1].x);
}

// On the first call, reads each animation's tag event and works out where the glove is at its three
// moments, each with the player turned three ways.
void cFitnessAnimList::GetTag(int index, cChooseContext* context, cAnimAsset** asset,
                              cFitnessTag* entry) {
    if (!mPrepared) {
        EAGL::Transform turns[3];
        float turn = lbl_8061E68C;
        float angle = -turn;
        float step = 2.0f * turn / 2.0f;
        float frame;
        float duration;
        float distance;
        COORD3 position;
        COORD3 hips;
        float hipsAngle;

        mReachSquared = 0.0f;
        mNearestSquared = 100000000.0f;
        for (int i = 0; i < 3; i++) {
            turns[i].BuildRotate(angle, 0.0f, 1.0f, 0.0f);
            angle += step;
        }
        for (int i = 0; i < mCount * GetMomentCount();) {
            MATRIX4 identity = kIdentityMatrix;
            MATRIX4 rotation;
            cAnimAsset* asset = cAnimAsset::Find(mEntries[i].mNameHash);
            cAnimation* animation = asset->GetAnimation();
            cAnimInfo* info = animation->GetAnimInfo();
            cAnimationEventList* events = &info->GetEvents();
            int tagIndex = events->FindEventType(cTagRunner::TYPE_ID);
            cTagRunner* tag = (cTagRunner*)events->GetEvent(tagIndex);
            frame = events->GetEventTime(tagIndex);
            duration = events->GetEventDuration(tagIndex);
            animation->GetNodePosition(context, lbl_806EF9C7, &hips, &hipsAngle, 0, 0.0f);
            hips.y = 0.0f;
            for (int j = 0; j < GetMomentCount(); j++, i++) {
                mEntries[i].mAsset = asset;
                mEntries[i].mTag.mTurn = turn;
                mEntries[i].mTag.mDirection = tag->GetTagDirection() >> 1;
                mEntries[i].mTag.mSpread = tag->GetTagSpread() >> 1;
                float momentFrame = frame + duration * ((float)j / (GetMomentCount() - 1));
                animation->GetNodePosition(context, lbl_806EF9C5, &position, 0, 0, momentFrame);
                position.y *= lbl_8061E684;
                SubtractFrom(position, hips);
                MATRIX4_multyrot(&identity, -hipsAngle * 0.15915494f, &rotation);
                MATRIX4_vect3mult3(&position, &rotation, &position);
                float fraction = momentFrame / animation->GetFrameCount();
                float seconds = momentFrame / info->GetDataRate();
                mEntries[i].mTag.mTime = seconds;
                mEntries[i].mTag.mFraction = fraction;
                distance = position.x * position.x + position.z * position.z;
                if (distance > mReachSquared)
                    mReachSquared = distance;
                if (distance < mNearestSquared)
                    mNearestSquared = distance;
                for (int k = 0; k < 3; k++)
                    turns[k].TransformPoint(position, mEntries[i].mTag.mPositions[k]);
            }
        }
        mReachSquared = Sqrt(mReachSquared) + lbl_8061E688;
        mReachSquared = mReachSquared * mReachSquared;
        qsort(mEntries, mCount * GetMomentCount(), sizeof(cFitnessEntry), CompareTags);
        mPrepared = 1;
    }
    *asset = mEntries[index].mAsset;
    *entry = mEntries[index].mTag;
    if (context->Unk80256BFC()) {
        entry->mPositions[0].x = -entry->mPositions[0].x;
        entry->mPositions[1].x = -entry->mPositions[1].x;
        entry->mPositions[2].x = -entry->mPositions[2].x;
    }
}

// One node of a predicted pose, packed: whole inches, x and z from -1000.
struct cPackedNode {
    void Pack(const COORD3& position) {
        mX = (int)position.x + 1000;
        mZ = (int)position.z + 1000;
        mY = CLAMP((int)position.y, 0, 63);
    }
    void Unpack(COORD3* position) const {
        position->x = (float)mX - 1000.0f;
        position->z = (float)mZ - 1000.0f;
        position->y = mY;
    }

    unsigned int mX : 13;
    unsigned int mZ : 13;
    unsigned int mY : 6;
};

// Six packed nodes at one time.
struct cPackedPose {
    enum {
        NODE_COUNT = 6
    };

    void Pack(int count, COORD3* positions) {
        for (int i = 0; i < count; i++) {
            positions[i].y *= lbl_8061E684;
            mNodes[i].Pack(positions[i]);
        }
    }
    void Unpack(int count, COORD3* positions) const {
        for (int i = 0; i < count; i++)
            mNodes[i].Unpack(&positions[i]);
    }

    cPackedNode mNodes[NODE_COUNT];
};

// Where six nodes of a player will be over the next second, 30 times a second. The samples form a
// ring that grows as later times are asked for.
struct cNodePrediction {
    enum {
        ACTION_COUNT = 16,
        SAMPLE_COUNT = 30
    };

    cChooseContext* mContext;                       // 0x00 the player it is for
    cPlayerActionLink* mActions[ACTION_COUNT];      // 0x04 the player's actions it was made from
    int mActionCount;                               // 0x44
    float mFirstTime;                               // 0x48 scene time of the first sample
    float mLastTime;                                // 0x4C and of the last, 0 while there is none
    int mFirst;                                     // 0x50 the first sample's place in the ring
    int mCount;                                     // 0x54
    cPackedPose mSamples[SAMPLE_COUNT];             // 0x58
};

const int kPredictionCount = 1;
extern cNodePrediction lbl_8068D5E4[kPredictionCount];

// Set while a caller only asks which animation would be chosen, and the name hash it gets.
extern int lbl_806EF9D0;
extern unsigned int lbl_806EF9D4;

// The settings start off, and no prediction is kept.
cFitnessChooser::cFitnessChooser() : cChooser(sName) {
    mCatchInAirOnly = false;
    mCatchAtWall = false;
    mFitnessTestMultiplier = 1.0f;
    for (int i = 0; i < kPredictionCount; i++)
        lbl_8068D5E4[i].mContext = 0;
}

// Names the settings for the tuning files.
void cFitnessChooser::Register() {
    AddEnum("LogicType", &mAnimations.mLogicType, "Catch,Tag", 0);
    AddParsable("a", "animlist", &mAnimations, 0);
    AddBool("CatchInAirOnly", &mCatchInAirOnly, "0,1", "0");
    AddBool("CatchAtWall", &mCatchAtWall, "0,1", "0");
    AddFloat("FitnessTestMultiplier", &mFitnessTestMultiplier, "0.1,10", "1");
    AddInt("FastestTimeWarp", &mFastestTimeWarp, "50,100", "100");
    AddInt("SlowestTimeWarp", &mSlowestTimeWarp, "100,200", "100");
}

// Release the registered animation list when the tuning record is removed.
cFitnessChooser::~cFitnessChooser() {
}

// Tunable instances use the main heap.
cTunables* cFitnessChooser::Create() {
    return new (gMainHeap) cFitnessChooser;
}

// Picks one animation, or none when nothing fits.
int cFitnessChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    cPlayer* player = context->GetPlayer();
    choice->mAssetCount = 0;
    Fit(player, choice);
    return Finish(choice, player, a, b, c, d) && choice->mAssetCount;
}

// Fills choice with the catch or tag that fits best. While a caller only asks, choice is left alone
// and the animation's name is kept for it.
void cFitnessChooser::Fit(cChooseContext* context, cChoice* choice) {
    if (lbl_806EF9D0) {
        cChoice asked;
        switch (mAnimations.mLogicType) {
        case cFitnessAnimList::kCatch:
            FitCatch(context, &asked);
            break;
        case cFitnessAnimList::kTag:
            FitTag(context, &asked);
            break;
        }
        if (asked.mAssetCount)
            lbl_806EF9D4 = asked.mAssets[0]->GetAsset()->GetAnimation()->GetAnimName();
    } else {
        switch (mAnimations.mLogicType) {
        case cFitnessAnimList::kCatch:
            FitCatch(context, choice);
            break;
        case cFitnessAnimList::kTag:
            FitTag(context, choice);
            break;
        }
    }
}

// Starts and ends asking which animation would be chosen.
void Unk802771A0(int asking) {
    if (asking)
        lbl_806EF9D4 = 0;
    lbl_806EF9D0 = asking;
}

// The ground heading of a direction, in radians.
static inline float Heading(const COORD3& direction) {
    return atan2f(direction.x, direction.z);
}

// Picks the catch whose glove comes nearest the ball. The catches are sorted by time, so it goes
// through them a frame's worth at a time, together with the piece of the ball's path that belongs
// to that frame. Only catches turned to where the ball comes from count.
void cFitnessChooser::FitCatch(cChooseContext* context, cChoice* choice) {
    COORD3 glove;
    COORD3 ballStart;
    COORD3 ballEnd;
    COORD3 travel;
    COORD3 position;
    COORD3 toBall;
    float flatLengthSquared;
    float distance;
    COORD3 bestGlove;
    float bestScore;
    float bestTime;
    float score;
    float heading;
    float ballDirection;
    EAGL::Transform placement;
    cFitnessCatch entry;
    float reach;
    float halfFrame;
    float startTime;
    float endTime;
    cAnimAsset* asset;
    int bestIndex = -1;
    int bestState = 0;
    bool first = true;
    int inAirOnly;
    int firstState = 3;
    int tries = 0;
    int state = 3;
    cPlayer* player = context->GetPlayer();
    ballStart = gZeroCoord3;
    ballEnd = gZeroCoord3;
    bestGlove = gZeroCoord3;
    bestScore = 0.0f;
    cBallActor* ball = player->mScene->mBall;
    int total = mAnimations.GetAnimationCount() * mAnimations.GetTurnCount();
    reach = lbl_8061E67C * lbl_8061E67C;
    inAirOnly = mCatchInAirOnly;
    mFitnessTestMultiplier = CLAMP(mFitnessTestMultiplier, 1.0f, 5.0f);
    if (lbl_806EF9D0)
        mFitnessTestMultiplier = 2.0f;
    reach *= mFitnessTestMultiplier * mFitnessTestMultiplier;

    // A player already running into the catch, in one of two animations (their name hashes), enters
    // it late.
    bool entersLate = false;
    unsigned int kind = ((cPlayerNode618*)player->mNodes618[0])->mKindId;
    if (kind == 0xBC3E4517 || kind == 0x12A7B064)
        entersLate = true;
    position = player->mPosition;
    halfFrame = gFrameStep * (1.0f / 120.0f);
    int index = 0;
    int count = 0;
    heading = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
    COORD3 scale = player->mScale;
    placement.BuildSRT(scale.x, scale.y, scale.z, 0.0f, heading * 57.295773f, 0.0f, position.x,
                       position.y, position.z);

    while (true) {
        bool done = false;
        while (count && !done) {
            mAnimations.GetCatch(index, player, &asset, &entry);
            float time = entry.mTime;
            if (entersLate)
                time -= entry.mEnterTime;
            if (time * mSlowestTimeWarp * 0.01f < endTime) {
                count -= mAnimations.GetTurnCount();
                index += mAnimations.GetTurnCount();
            } else {
                done = true;
            }
        }
        if (index >= total)
            break;

        done = false;
        if (count) {
            startTime = endTime;
            endTime += gFrameStep * (1.0f / 60.0f);
        }
        while (!done && index + count < total) {
            mAnimations.GetCatch(index + count, player, &asset, &entry);
            float time = entry.mTime;
            if (entersLate)
                time -= entry.mEnterTime;
            if (!count) {
                startTime = time * mFastestTimeWarp * 0.01f - halfFrame;
                endTime = startTime + gFrameStep * (1.0f / 60.0f);
                count = mAnimations.GetTurnCount();
            } else if (time * mFastestTimeWarp * 0.01f < endTime) {
                count += mAnimations.GetTurnCount();
            } else {
                done = true;
            }
        }

        if (!ball)
            continue;
        if (lbl_806EF9D0) {
            ballStart = ball->Unk8018959C(startTime + 0.5f);
            ballEnd = ball->Unk8018959C(endTime + 0.5f);
        } else {
            ballStart = ball->Unk8018959C(startTime);
            ballEnd = ball->Unk8018959C(endTime);
        }
        tries++;
        if (firstState == 3 && state == 3) {
            state = ball->GetPoseStateAtOffset(startTime + halfFrame);
            if (tries == 1)
                firstState = state;
            if (state != 3 && (tries > 2 || inAirOnly))
                break;
        }
        if (ballStart.y > 180.0f && ballEnd.y > 180.0f)
            continue;
        toBall = Subtract(ballStart, player->mPosition);
        distance = DotProduct(toBall, toBall);
        if (distance > mAnimations.mReachSquared) {
            toBall = Subtract(ballEnd, player->mPosition);
            distance = DotProduct(toBall, toBall);
            if (distance > mAnimations.mReachSquared)
                continue;
        }

        travel = Subtract(ballEnd, ballStart);
        int falling = travel.y < 0.0f;
        float lengthSquared = DotProduct(travel, travel);
        int steep = travel.y * travel.y >
                    (travel.x * travel.x + travel.z * travel.z) * lbl_8061E694;
        travel.y = 0.0f;
        flatLengthSquared = DotProduct(travel, travel);
        if (first) {
            first = false;
            heading = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
            ballDirection = AngleBetween(Heading(Negate(travel)), heading);
        }
        for (int i = index; i < index + count; i++) {
            mAnimations.GetCatch(i, player, &asset, &entry);
            bool rejected = false;
            if (lengthSquared > 20.0f) {
                if (!steep) {
                    float direction = entry.mDirection;
                    if (player->SceneSlot4())
                        direction = -direction;
                    int difference = (int)(AngleBetween(ballDirection,
                                                        direction * (2.0f * 0.017453294f)) *
                                           57.295776f);
                    if (difference < 0)
                        difference = -difference;
                    if (difference > entry.mSpread)
                        rejected = true;
                }
                if (!falling && entry.mOverShoulder)
                    rejected = true;
            }
            if (rejected)
                continue;

            placement.TransformPoint(entry.mPosition, glove);
            float top = glove.y + lbl_8061E678;
            float bottom = glove.y - lbl_8061E678;
            if ((ballStart.y > bottom && ballEnd.y < top) ||
                (ballEnd.y > bottom && ballStart.y < top)) {
                distance = fn_8037AC20(&glove, &ballStart, &ballEnd, 1, 0);
                if (distance < reach) {
                    score = 1.0f - distance / reach;
                    if (score > bestScore) {
                        if (mCatchAtWall) {
                            COORD3 wall;
                            COORD3 normal;
                            int hit = 0;
                            if (fn_8024B99C(player, &position, &glove, &wall, &normal, &hit) &&
                                hit) {
                                SubtractFrom(wall, glove);
                                float wallDistance = wall.x * wall.x + wall.z * wall.z;
                                if (wallDistance < 1296.0f) {
                                    bestIndex = i;
                                    bestState = state;
                                    bestScore = score;
                                    bestGlove = glove;
                                    bestTime = startTime + halfFrame;
                                }
                            }
                        } else {
                            bestIndex = i;
                            bestState = state;
                            bestScore = score;
                            bestGlove = glove;
                            bestTime = startTime + halfFrame;
                        }
                    }
                }
            }
        }
    }

    if (bestIndex >= 0) {
        choice->mAssetCount = 1;
        choice->mWeights[0] = 1.0f;
        mAnimations.GetCatch(bestIndex, player, &asset, &entry);
        choice->mAssets[0] = asset;
        if (entry.mTurn) {
            choice->mGroups.mHas44 = 1;
            choice->mFloats44[1] = choice->mFloats44[2] = 0.0f;
            choice->mFloats44[0] = entry.mTurn * 0.017453294f;
        }
        float time = entry.mTime;
        if (entersLate)
            time -= entry.mEnterTime;
        choice->mFloats50[0] = time / bestTime;
        choice->mFloats50[1] = 0.0f;
        choice->mFloats50[2] = entry.mFraction;
        choice->mGroups.mHas50 = choice->mFloats50[0] > 1.0001f || choice->mFloats50[0] < 0.9999f;

        placement.Inverse();
        ballEnd = ball->Unk8018959C(bestTime);
        placement.TransformPoint(ballEnd, ballStart);
        choice->mPosition30 = Subtract(ballStart, entry.mPosition);
        if (player->SceneSlot4())
            choice->mPosition30.x = -choice->mPosition30.x;
        else
            choice->mFloats44[0] = -choice->mFloats44[0];
        choice->mPosition30.y = 0.0f;
        choice->mGroups.mHas30 = 1;
        choice->mFloat3C = 0.0f;
        choice->mFloat40 = entry.mFraction;
        if (bestState == 3 && ball->GetPoseStateAtOffset(bestTime + 1.0f / 60.0f) == 3) {
            if (mCatchAtWall)
                ballEnd = bestGlove;
            else
                ballEnd.y = bestGlove.y;
            if (!lbl_806EF9D0)
                fn_8018C4D0(ball, &ballEnd, 0, 0.0f, bestTime, -1.0f);
        }
    }
}

// Whether the kept prediction is the player's and its actions are still the ones it was made from.
int cFitnessChooser::FindPrediction(cChooseContext* context, int* index) {
    *index = 0;
    cPlayer* player = context->GetPlayer();
    for (int i = 0; i < kPredictionCount; i++) {
        if (lbl_8068D5E4[i].mContext == player) {
            cPlayerActionLink* action = player->mActions;
            if (action) {
                action = FindActionChainLast(action);
                for (int j = lbl_8068D5E4[i].mActionCount - 1; j >= 0 && action; j--) {
                    if (lbl_8068D5E4[i].mActions[j] != action)
                        return 0;
                    if (action)
                        action = action->mPrev;
                }
                return 1;
            }
        }
    }
    return 0;
}

// Brings a place that ran over either end back into the ring of samples.
static int WrapSample(int sample) {
    return (sample + cNodePrediction::SAMPLE_COUNT * 2) % cNodePrediction::SAMPLE_COUNT;
}

// Where the player's nodes will be in time seconds. The samples it needs are taken once and kept,
// and a time between two of them is interpolated.
void cFitnessChooser::PredictNodes(cChooseContext* context, float time, int count, int* nodes,
                                   COORD3* positions) {
    cPlayer* player = context->GetPlayer();
    int index = 0;
    for (int i = 0; i < cPackedPose::NODE_COUNT; i++)
        positions[i] = gZeroCoord3;

    float now = player->mScene->mFrameCount * (1.0f / 60.0f);
    const float step = 1.0f / 30.0f;
    float wanted = now + time;
    if (lbl_8068D5E4[index].mLastTime < now || wanted < lbl_8068D5E4[index].mFirstTime ||
        !FindPrediction(player, &index)) {
        lbl_8068D5E4[index].mFirstTime = wanted;
        lbl_8068D5E4[index].mLastTime = 0.0f;
        lbl_8068D5E4[index].mCount = 0;
        lbl_8068D5E4[index].mFirst = 0;
        lbl_8068D5E4[index].mContext = player;
        cPlayerAction* action = player->mActions;
        int actions = 0;
        if (action)
            actions = CountLinkedActions(action);
        for (int i = 0; i < actions; i++) {
            lbl_8068D5E4[index].mActions[i] = action;
            if (action)
                action = action->mNext;
        }
        lbl_8068D5E4[index].mActionCount = actions;
    }

    float first = lbl_8068D5E4[index].mFirstTime;
    float last = lbl_8068D5E4[index].mLastTime;
    int sample = lbl_8068D5E4[index].mFirst;
    bool after = false;
    bool before = false;
    int next = 0;
    float fraction = (wanted - lbl_8068D5E4[index].mFirstTime) * 30.0f;
    int samples = (int)ceilf(fraction);
    fraction = samples - fraction;
    sample = WrapSample(sample + samples);

    if (wanted > last) {
        after = true;
        next = lbl_8068D5E4[index].mCount + lbl_8068D5E4[index].mFirst;
    } else if (wanted < first) {
        before = true;
        next = lbl_8068D5E4[index].mFirst + samples;
    }

    cPackedPose* pose;
    if (after || before) {
        next = WrapSample(next);
        float from = wanted;
        float to = wanted;
        if (before) {
            to = lbl_8068D5E4[index].mFirstTime - step;
            from = lbl_8068D5E4[index].mFirstTime + samples * step;
        } else if (lbl_8068D5E4[index].mLastTime == 0.0f) {
            from = wanted;
        } else {
            from = lbl_8068D5E4[index].mLastTime + step;
        }

        float at = from;
        while (at < to + step) {
            fn_80244D4C(player, count, nodes, positions, at - now);
            pose = &lbl_8068D5E4[index].mSamples[next];
            pose->Pack(count, positions);
            if (++next == cNodePrediction::SAMPLE_COUNT)
                next = 0;
            at += step;
            if (lbl_8068D5E4[index].mCount == cNodePrediction::SAMPLE_COUNT) {
                lbl_8068D5E4[index].mFirstTime += step;
                lbl_8068D5E4[index].mFirst++;
            } else {
                lbl_8068D5E4[index].mCount++;
            }
        }
        if (!before)
            lbl_8068D5E4[index].mLastTime = at - step;
    }

    if (fraction < 0.05f) {
        pose = &lbl_8068D5E4[index].mSamples[sample];
        pose->Unpack(count, positions);
    } else if (fraction > 0.95f) {
        pose = &lbl_8068D5E4[index].mSamples[WrapSample(sample - 1)];
        pose->Unpack(count, positions);
    } else {
        float rest = 1.0f - fraction;
        pose = &lbl_8068D5E4[index].mSamples[WrapSample(sample - 1)];
        cPackedPose* following = &lbl_8068D5E4[index].mSamples[sample];
        for (int i = 0; i < count; i++) {
            COORD3 position;
            pose->mNodes[i].Unpack(&positions[i]);
            ScaleBy(positions[i], fraction);
            following->mNodes[i].Unpack(&position);
            AddTo(positions[i], Scale(position, rest));
        }
    }
}

// The squared distance from point to the segment from start to end, when that is under nearest.
static float GetNearer(float nearest, const COORD3* point, const COORD3* start, const COORD3* end) {
    float distance = fn_8037AF10(point, start, end, 1, 0);
    if (distance < nearest)
        nearest = distance;
    return nearest;
}

// The squared distance from point to a player's six nodes: to where they are on the line to where
// they were when others is given, and to the limbs between them when it is not. A player whose
// first and last nodes are in one place has no pose, and counts as one point.
static float GetPoseDistance(int* single, const COORD3* point, const COORD3* nodes,
                             const COORD3* others) {
    float nearest = 100000000.0f;
    float distance = 100000000.0f;
    *single = nodes[0].x == nodes[5].x && nodes[0].z == nodes[5].z;
    if (*single) {
        if (others) {
            nearest = fn_8037AC20(point, nodes, others, 1, 0);
        } else {
            nearest = (nodes->x - point->x) * (nodes->x - point->x) +
                      (nodes->z - point->z) * (nodes->z - point->z);
        }
    } else if (others) {
        for (int i = 0; i < 6; i++) {
            distance = fn_8037AF10(point, &nodes[i], &others[i], 1, 0);
            if (distance < nearest)
                nearest = distance;
        }
    } else {
        nearest = GetNearer(nearest, point, &nodes[0], &nodes[1]);
        nearest = GetNearer(nearest, point, &nodes[0], &nodes[2]);
        nearest = GetNearer(nearest, point, &nodes[0], &nodes[3]);
        nearest = GetNearer(nearest, point, &nodes[1], &nodes[4]);
        nearest = GetNearer(nearest, point, &nodes[1], &nodes[5]);
    }
    return nearest;
}

// The same for the segment from start to end. fraction gets how far along it the nearest point is.
// The limbs' far ends come from others, which is not given then: the code only works with others.
static float GetPoseDistance(int* single, const COORD3* start, const COORD3* end, float* fraction,
                             const COORD3* nodes, const COORD3* others) {
    float nearest = 100000000.0f;
    float distance = 100000000.0f;
    float otherFraction;
    float along;
    *single = nodes[0].x == nodes[5].x && nodes[0].z == nodes[5].z;
    if (*single) {
        COORD3 flatStart;
        COORD3 flatEnd;
        COORD3 flatNode;
        COORD3 flatOther;
        flatNode = *nodes;
        flatNode.y = 0.0f;
        flatStart = *start;
        flatStart.y = 0.0f;
        flatEnd = *end;
        flatEnd.y = 0.0f;
        if (others) {
            flatOther = *others;
            flatOther.y = 0.0f;
        } else {
            flatOther = *nodes;
            flatOther.y = 1.0f;
        }
        nearest = fn_8037A06C(&flatStart, &flatEnd, &flatNode, &flatOther, fraction,
                              &otherFraction);
    } else if (others) {
        for (int i = 0; i < 6; i++) {
            distance = fn_8037A06C(start, end, &nodes[i], &others[i], &along, &otherFraction);
            if (distance < nearest) {
                nearest = distance;
                *fraction = along;
            }
        }
    } else {
        for (int i = 1; i < 6; i++) {
            const COORD3* from = i > 3 ? &nodes[1] : &nodes[0];
            distance = fn_8037A06C(start, end, from, &others[i], &along, &otherFraction);
            if (distance < nearest) {
                nearest = distance;
                *fraction = along;
            }
        }
    }
    return nearest;
}

// Picks a tag.
void cFitnessChooser::FitTag(cChooseContext* context, cChoice* choice) {
    FindBestTag(context, choice);
}

// Picks the tag whose glove passes nearest the runner's body at the moment it gets there, among
// those that face the runner, and the turn that brings it nearer still. A runner on a base is left
// alone unless they are within three feet of leaving it.
void cFitnessChooser::FindBestTag(cChooseContext* context, cChoice* choice) {
    bool nearBase = false;
    int bestIndex = -1;
    bool first = true;
    cPlayer* player = context->GetPlayer();
    int count = mAnimations.GetAnimationCount();
    cPlayer* runner = (cPlayer*)player->mInt928;
    COORD3 tagPoints[3];
    COORD3 now[cPackedPose::NODE_COUNT];
    COORD3 later[cPackedPose::NODE_COUNT];
    COORD3 position;
    float poseTime = -1.0f;
    float missedTime = -1.0f;
    float distance;
    float bestScore = 0.0f;
    float bestTurn = 0.0f;
    float score;
    float heading;
    EAGL::Transform placement;
    cFitnessTag tag;
    int nodes[cPackedPose::NODE_COUNT];
    nodes[0] = lbl_806EF9C7;
    nodes[1] = lbl_806EF9DC;
    nodes[2] = lbl_806EF9CA;
    nodes[3] = lbl_806EF9CB;
    nodes[4] = lbl_806EF9C6;
    nodes[5] = lbl_806EF9C9;
    for (int i = 0; i < cPackedPose::NODE_COUNT; i++) {
        now[i] = gZeroCoord3;
        later[i] = gZeroCoord3;
    }
    float baseDistance = 0.0f;
    int onBase = 0;
    int base = 3;
    int side = 0;
    int single = 0;
    cAnimAsset* asset;
    if (runner) {
        if (runner->mModelNoPose) {
            choice->mAssetCount = 0;
            return;
        }
        position = player->mPosition;
        onBase = FindBaseWithRunner(player, runner, &base, &side, &baseDistance);
        if (onBase) {
            fn_80244D4C(runner, cPackedPose::NODE_COUNT, nodes, later, 0.1f);
            COORD3 basePosition = GetBasePosition(base);
            distance = GetPoseDistance(&single, &basePosition, later, 0);
            if (distance < 1296.0f)
                nearBase = true;
        }
    }

    float halfFrame = gFrameStep * (1.0f / 120.0f);
    float poseReach = lbl_8061E680 * lbl_8061E680;
    float pointReach = lbl_8061E688 * lbl_8061E688;
    float direction;
    for (int i = 0; i < count * mAnimations.GetMomentCount(); i++) {
        mAnimations.GetTag(i, player, &asset, &tag);
        if (!runner || missedTime == tag.mTime)
            continue;
        if (tag.mTime != poseTime) {
            float change = tag.mTime - halfFrame - poseTime;
            if (abs(change) > 0.0001f) {
                PredictNodes(runner, tag.mTime - halfFrame, cPackedPose::NODE_COUNT, nodes, now);
            } else {
                for (int j = 0; j < cPackedPose::NODE_COUNT; j++)
                    now[j] = later[j];
            }
            direction = atan2f(now[0].x - position.x, now[0].z - position.z);
            PredictNodes(runner, tag.mTime + halfFrame, cPackedPose::NODE_COUNT, nodes, later);
            if (onBase && !nearBase && !IsClearOfBase(base, later, side, 0))
                break;
            distance = GetPoseDistance(&single, &position, later, now);
            if (single)
                distance *= 0.5f;
            poseTime = tag.mTime;
            if (distance > mAnimations.mReachSquared) {
                missedTime = tag.mTime;
                continue;
            }
        }
        if (first) {
            first = false;
            heading = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
            COORD3 scale = player->mScale;
            placement.BuildSRT(scale.x, scale.y, scale.z, 0.0f, heading * 57.295773f, 0.0f,
                               position.x, position.y, position.z);
        }
        float tagDirection = (tag.mDirection << 1) * 0.017453294f;
        float spread = tag.mSpread * 0.017453294f;
        if (player->SceneSlot4())
            tagDirection = -tagDirection;
        float difference = AngleBetween(direction, tagDirection + heading);
        if (abs(difference) > spread)
            continue;

        placement.TransformPoint(tag.mPositions[0], tagPoints[0]);
        placement.TransformPoint(tag.mPositions[1], tagPoints[1]);
        placement.TransformPoint(tag.mPositions[2], tagPoints[2]);
        if (onBase && !IsClearOfBase(base, &tagPoints[0], side, 0) &&
            !IsClearOfBase(base, &tagPoints[1], side, 0) &&
            !IsClearOfBase(base, &tagPoints[2], side, 0))
            continue;

        float fraction = 0.0f;
        float otherFraction = 0.0f;
        float turn;
        float otherDistance = 100000000.0f;
        distance = GetPoseDistance(&single, &tagPoints[1], &tagPoints[0], &fraction, later, now);
        if (distance > 0.0001f)
            otherDistance = GetPoseDistance(&single, &tagPoints[1], &tagPoints[2], &otherFraction,
                                            later, now);
        if (distance < otherDistance) {
            turn = fraction * -tag.mTurn;
        } else {
            fraction = otherFraction;
            distance = otherDistance;
            turn = fraction * tag.mTurn;
        }
        float reach = single ? pointReach : poseReach;
        if (distance < reach) {
            score = 1.0f - distance / reach;
            if (score > bestScore) {
                bestScore = score;
                bestTurn = turn;
                bestIndex = i;
            }
        }
    }

    if (bestIndex >= 0) {
        choice->mAssetCount = 1;
        choice->mWeights[0] = 1.0f;
        mAnimations.GetTag(bestIndex, player, &asset, &tag);
        choice->mAssets[0] = asset;
        if (bestTurn != 0.0f) {
            choice->mGroups.mHas44 = 1;
            choice->mFloats44[1] = choice->mFloats44[2] = 0.0f;
            choice->mFloats44[0] = bestTurn * 0.017453294f;
        }
        if (!player->SceneSlot4())
            choice->mFloats44[0] = -choice->mFloats44[0];
    }
}
