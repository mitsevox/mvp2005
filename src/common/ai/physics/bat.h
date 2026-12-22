// The scene's animated Bat and Second Bat and their physics helpers.
#ifndef BAT_H
#define BAT_H

#include "common/ai/player/player.h"

class cTPScene;

// One sampled pose of the bat. In progress: only the validity word is modeled.
struct cBatPoseSample {
    char mPad00[0x60];          // 0x00 unmodeled pose data
    int mValid;                // 0x60 nonzero when this pose can be used
    char mPad64[0x1C];          // 0x64 unmodeled tail
};

// The recorded poses used to pick the starting pose for contact. In progress.
class cBatPoseHistory {
public:
    virtual ~cBatPoseHistory();
    int GetNextPoseIndex();

    int mCount;               // 0x00 number of entries in the sample array
    cBatPoseSample* mSamples; // 0x04 recorded poses
    char mPad08[0x4];          // 0x08 unmodeled pointer to the second sample array
    int mCurrent;             // 0x0C -1 before the first sample
};

// An animated bat in the scene. In progress: the constructor, pose streams and contact code
// establish the fields shown here.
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
    const COORD4* GetPlacementPoint();
    const COORD4* GetHandlePoint();
    const COORD4* GetTipPoint();
    float GetFirstContactRadius();
    float GetSecondContactRadius();
    void UpdateAttachedPose();
    virtual void ClientSlot5();
    void UpdateContactPose();
    void UpdateStationaryPose();
    void RotateContactPoints(const COORD4* pivot, COORD4* first, COORD4* second);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ClearTrack(int track);
    virtual int SavePose(unsigned int** stream);

    cPlayer* mUnk36C;           // 0x36C compared with a player who may hold the bat
    char mPad370[0x8];          // 0x370 unmodeled bat fields
    cPlayer* mPlayer;          // 0x378 holder, or 0 when detached
    int mBatKind;               // 0x37C selects local geometry and contact radii
    int mUnk380;                // 0x380 word saved with the bat pose
    int mPoseState;             // 0x384 selects the per-frame pose update
    char mPad388[0x68];         // 0x388 unmodeled contact, transform and scene fields
    COORD3 mSpin;              // 0x3F0 rotation axis with angular speed as its length
    cBatPoseHistory mHistory;  // 0x3FC sampled bat pose history
    char mPad410[0x10];         // 0x410 unmodeled tail of the 0x420-byte actor
};

// A sampled bat contact. The swept-contact writer at 0x80197D24 and the sort at
// 0x80197DEC establish the fraction, position and 0x10-byte record size.
struct BatContact {
    float mTime;
    COORD3 mPosition;
};

// The moving pose used by the separate bat physics actor. In progress.
struct cBatMotionPose {
    COORD3 mPosition;          // 0x00 location of the bat pose
    COORD3 mVelocity;          // 0x0C translation per unit of integration time
    char mPad18[0x24];         // 0x18 unmodeled pose fields before the rotation axis
    COORD3 mAxis;              // 0x3C rotation axis
    float mAngle;              // 0x48 rotation in radians
    float mAngularVelocity;    // 0x4C rotation in radians per unit of integration time
    char mPad50[0xC];          // 0x50 unmodeled tail of the moving pose
};

// Point transform and integration state for the separate bat physics actor. In progress.
class cBatMotion {
public:
    virtual ~cBatMotion();
    void Update();
    void AdvancePose(cBatMotionPose* pose, float time);
    void TransformPosePoints(const cBatMotionPose* pose, COORD3* results);

    cBatMotionPose mPose;      // 0x00 pose from which each update starts
    float (*mPoints)[3];       // 0x5C local points transformed by the moving pose
    float (*mPreviousPoints)[3]; // 0x60 local points transformed by the previous pose
    float (*mNextPoints)[3];   // 0x64 local points transformed by the next pose
    BatContact* mContacts;     // 0x68 swept contacts between the two poses
    unsigned int mPointCount;  // 0x6C number of points in the local array
    char mPad70[0x20];          // 0x70 unmodeled remainder before the vtable pointer
};

// The scene's optional physics actor next to the two bats. In progress: its motion base,
// track overrides and reset word are modeled.
class cBatPhysicsActor : public cAnimActor, public cLibNodeUser, public cBatMotion {
public:
    virtual ~cBatPhysicsActor();
    void SetResetWord(int value);
    virtual void SetModelNoPose(int noPose);
    virtual void ClientSlot5();
    void Reset();
    virtual void Update();
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual int SavePose(unsigned int** stream);

    char mPad400[0x4];          // 0x400 unmodeled word after the motion base
    int mUnk404;                // 0x404 cleared when the scene resets

private:
    cBatPhysicsActor();
};

#endif
