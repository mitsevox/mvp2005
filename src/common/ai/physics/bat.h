// bat.h: the bat in the batter's hands, the half that flies off when it breaks, and a bat that
// flies on its own, which this build never makes. The code is in bat.cpp (EA's name).
#ifndef BAT_H
#define BAT_H

#include "common/ai/general/gameevent.h"
#include "common/ai/player/player.h"
#include "common/render/actorrenderclient.h"

class cTPScene;

// Takes the turn of a bat's length and its location from a transform.
void ExtractBatPose(const MATRIX4* matrix, cQuat* rotation, COORD3* position);

// The last places of a bat in the hand. They tell how fast it leaves the hand.
class cBatPoseHistory {
public:
    enum { kSampleCount = 15 };

    // Where the bat was in one frame.
    struct cSample {
        cSample() { Clear(); }

        void Clear()
        {
            mTime = 0.0f;
            mTransform.BuildIdentity();
            mValid = 0;
        }

        float mTime;                // 0x00 in seconds
        char mPad04[0x1C];          // 0x04 not read by matched code
        EAGL::Transform mTransform; // 0x20
        int mValid;                 // 0x60 the sample has been filled in
        char mPad64[0x1C];          // 0x64 not read by matched code
    };

    // How the bat moved from one sample to the next.
    struct cMove {
        cMove() { Clear(); }

        void Clear()
        {
            mVelocity = gZeroCoord3;
            mSpin = gZeroCoord3;
            mValid = 0;
        }

        COORD3 mVelocity;           // 0x00 of the balance point, in inches a second
        COORD3 mSpin;               // 0x0C the axis it turned around, as long as it turned fast in
                                    //      radians a second
        int mValid;                 // 0x18
    };

    cBatPoseHistory() : mCount(kSampleCount), mCurrent(-1)
    {
        mSamples = new (0) cSample[kSampleCount];
        mMoves = new (0) cMove[kSampleCount - 1];
    }

    virtual ~cBatPoseHistory()
    {
        delete[] mSamples;
        delete[] mMoves;
    }

    // Forgets every sample.
    void Reset()
    {
        ClearMoves();
        for (int i = 0; i < mCount; i++)
            mSamples[i].Clear();
        mCurrent = -1;
    }

    // Adds a place, once for each time.
    void Record(const EAGL::Transform& transform, float time)
    {
        int isNew = 0;
        if (mCurrent == -1 || mSamples[mCurrent].mTime < time)
            isNew = 1;
        if (isNew) {
            mCurrent = GetNextIndex(mCurrent);
            mSamples[mCurrent].mTransform = transform;
            mSamples[mCurrent].mTime = time;
            mSamples[mCurrent].mValid = 1;
        }
    }

    // Gives the newest place, or the origin when there is none.
    void GetNewestPose(cQuat* rotation, COORD3* position)
    {
        if (mCurrent == -1) {
            *position = gZeroCoord3;
            *rotation = gIdentityQuat;
        } else {
            ExtractBatPose(&mSamples[mCurrent].mTransform.m, rotation, position);
        }
    }

    int GetOldestIndex();
    void GetMotion(const COORD4* balance, const COORD4* handle, const COORD4* tip,
                   COORD3* velocity, COORD3* spin);

    void ClearMoves()
    {
        for (int i = 0; i < mCount - 1; i++)
            mMoves[i].Clear();
    }

    int GetNextIndex(int index) { return (index + 1) % mCount; }

    int GetPreviousIndex(int index)
    {
        if (index - 1 < 0)
            return mCount - 1;
        return index - 1;
    }

    void MeasureMove(const COORD4* balance, const COORD4* handle, const COORD4* tip,
                     const cSample& from, const cSample& to, cMove& move);

    int mCount;               // 0x00 how many samples there is room for
    cSample* mSamples;        // 0x04 used in a circle
    cMove* mMoves;            // 0x08 between the samples, one fewer
    int mCurrent;             // 0x0C the newest sample, -1 before the first
};

// Which part of a bat an actor is.
enum eBatKind {
    BAT_WHOLE = 1,
    BAT_BROKEN_HANDLE = 2,
    BAT_BROKEN_BARREL = 3
};

// What moves the bat.
enum eBatPoseState {
    BAT_IDLE,
    BAT_IN_HAND,
    BAT_LOOSE,
    BAT_AT_REST
};

// The bat has come down on the ground.
class cBatGroundEvent : public cGameEvent {
public:
    cBatGroundEvent(const COORD3& position)
        : cGameEvent(BATEVENT_COLLISIONWITHGROUND), mPosition(position) {}
    virtual ~cBatGroundEvent() {}

    COORD3 mPosition; // 0x08
};

// A bat in the scene.
class cBatActor : public cAnimActor, public cLibNodeUser {
public:
    cBatActor(cTPScene* scene);
    virtual ~cBatActor();
    void Init();
    void Reset();
    void AttachToPlayer(cPlayer* player);
    virtual void SetModelNoPose(int noPose);
    // Called by the player who holds it while they are drawn.
    virtual void Draw();
    void SetBatKind(int kind);
    const COORD4* GetBalancePoint();
    const COORD4* GetHandlePoint();
    const COORD4* GetTipPoint();
    float GetHandleRadius();
    float GetTipRadius();
    void UpdateAttachedPose();
    virtual void ClientSlot5();
    void MoveContactPoints(COORD4* balance, COORD4* handle, COORD4* tip);
    void UpdateStationaryPose();
    int TouchesGround(const COORD4* point, float radius);
    void UpdateLoosePose();
    void HitGround(const COORD4* fromBalance, const COORD4* fromHandle, const COORD4* fromTip,
                   COORD4* balance, COORD4* handle, COORD4* tip);
    void BounceEnd(const COORD4* from, const COORD4* fromOther, const COORD4* fromBalance,
                   COORD4* end, COORD4* other, COORD4* balance, float radius, float otherRadius);
    void RotateContactPoints(const COORD4* pivot, COORD4* first, COORD4* second);
    void BreakOff(const COORD3& handle, COORD3 along, int leftHanded);
    void Drop();
    void ShowPart(RenderModelGroupSlots* groups);
    void SetUpModels();
    void Light();
    virtual void Update();
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to,
                          float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual int SavePose(unsigned int** stream);

    // What the layer being drawn shows, from the poses that were saved.
    cPlayer* mDrawnPlayer;      // 0x36C who holds it, or 0
    int mDrawnBatKind;          // 0x370
    int mDrawnBatColour;        // 0x374

    cPlayer* mPlayer;           // 0x378 who holds it, or 0
    int mBatKind;               // 0x37C an eBatKind
    int mBatColour;             // 0x380 which of the eight loaded bats it looks like
    int mPoseState;             // 0x384 an eBatPoseState
    int mHasHitGround;          // 0x388 it came down since it left the hand
    char mPad38C[0x14];         // 0x38C not read by matched code
    EAGL::Transform mDrawnTransform; // 0x3A0 the hand that holds it in the layer being drawn
    cTPScene* mScene;           // 0x3E0
    COORD3 mVelocity;           // 0x3E4 of a loose bat, in inches a second
    COORD3 mSpin;               // 0x3F0 rotation axis with angular speed as its length
    cBatPoseHistory mHistory;   // 0x3FC
    char mPad410[0x10];         // 0x410 not read by matched code
};

// Where a point of the bat that flies on its own goes through the ground.
struct BatContact {
    float mTime;                // 0x00 how much of the step comes before it, 0 to 1
    COORD3 mPosition;           // 0x04
};

// Where the bat that flies on its own is and how it moves. Its time runs in frames.
struct cBatMotionPose {
    COORD3 mPosition;           // 0x00
    COORD3 mVelocity;           // 0x0C
    char mPad18[0x24];          // 0x18 not read by matched code
    COORD3 mAxis;               // 0x3C what it turns around
    float mAngle;               // 0x48 in radians
    float mAngularVelocity;     // 0x4C
    char mPad50[0x4];           // 0x50 not read by matched code
    float mBounceLoss;          // 0x54 how much of its speed a bounce takes, 0 to 1
    char mPad58[0x4];           // 0x58 not read by matched code
};

// What moves such a bat.
enum eBatMotionState {
    BAT_MOTION_FLYING = 3
};

// A body made of points that flies and bounces off the ground, one frame at a time.
class cBatMotion {
public:
    virtual ~cBatMotion();
    void Update();
    void AdvancePose(cBatMotionPose* pose, float time);
    void TransformPosePoints(const cBatMotionPose* pose, COORD3* results);
    int FindContacts(const COORD3* from, const COORD3* to, int* count, BatContact* contacts);
    int Bounce(cBatMotionPose* from, cBatMotionPose to, int count, BatContact* contacts,
               float* time);
    void AddGravity(cBatMotionPose* pose);

    cBatMotionPose mPose;      // 0x00 pose from which each update starts
    float (*mPoints)[3];       // 0x5C local points transformed by the moving pose
    float (*mPreviousPoints)[3]; // 0x60 local points transformed by the previous pose
    float (*mNextPoints)[3];   // 0x64 local points transformed by the next pose
    BatContact* mContacts;     // 0x68 where they go through the ground between the two
    int mPointCount;           // 0x6C number of points in the local array
    int mState;                // 0x70 an eBatMotionState; the others stand still
    cTPScene* mScene;          // 0x74
    char mPad78[0x18];         // 0x78 not read by matched code
};

// A bat that flies as such a body. This build makes none.
class cBatPhysicsActor : public cAnimActor, public cLibNodeUser, public cBatMotion {
public:
    virtual ~cBatPhysicsActor();
    void SetResetWord(int value);
    virtual void SetModelNoPose(int noPose);
    virtual void ClientSlot5();
    void Reset();
    virtual void Update();
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to,
                          float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual int SavePose(unsigned int** stream);

    char mPad400[0x4];          // 0x400 not read by matched code
    int mUnk404;                // 0x404 cleared when the scene resets

private:
    cBatPhysicsActor();
};

#endif
