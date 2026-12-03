// The animated bat and its contact poses. Retail Random calls at 0x8019A77C and 0x8019A91C
// carry C:/mvp2004/source/common/ai/physics/bat.cpp. Inner function placement is provisional.
#include "common/ai/physics/bat.h"
#include "common/animation/chooser.h"
#include "eagl/transform.h"

static const float sBatRadiansToDegrees = 57.295776f;
static const float sBatSpinDegreesPerFrame = 0.95492959f;

// A sampled point of contact pairs its time fraction with its world position.
struct BatContact {
    float mTime;
    COORD3 mPosition;
};

// Releases the local sample points, the two transformed sets and the contact buffer.
cBatMotion::~cBatMotion()
{
    if (mPoints) {
        delete[] mPoints;
        mPoints = 0;
    }
    if (mPreviousPoints) {
        delete[] mPreviousPoints;
        mPreviousPoints = 0;
    }
    if (mNextPoints) {
        delete[] mNextPoints;
        mNextPoints = 0;
    }
    if (mContacts) {
        delete[] mContacts;
        mContacts = 0;
    }
}

// Advances the swept-contact pose and keeps its angle in the signed half-turn range.
void cBatMotion::AdvancePose(cBatMotionPose* pose, float time)
{
    pose->mAngle += pose->mAngularVelocity * time;

    COORD3 displacement;
    displacement.x = pose->mVelocity.x * time;
    displacement.y = pose->mVelocity.y * time;
    displacement.z = pose->mVelocity.z * time;
    pose->mPosition.x += displacement.x;
    pose->mPosition.y += displacement.y;
    pose->mPosition.z += displacement.z;
    pose->mAngle = AngleBetween(pose->mAngle, 0.0f);
}

// Moves each local sample point into the bat's current position and orientation.
void cBatMotion::TransformPosePoints(const cBatMotionPose* pose, COORD3* results)
{
    EAGL::Transform transform;
    transform.BuildRotate(pose->mAngle * sBatRadiansToDegrees,
                          pose->mAxis.x, pose->mAxis.y, pose->mAxis.z);
    transform.AppendTranslate(pose->mPosition.x, pose->mPosition.y, pose->mPosition.z);
    transform.TransformPoints(mPointCount, mPoints, sizeof(COORD3), results, sizeof(COORD3));
}

// Orders sampled contacts so the earliest contact time is first.
int CompareBatContactTimes(const void* left, const void* right)
{
    const BatContact* first = (const BatContact*)left;
    const BatContact* second = (const BatContact*)right;
    if (first->mTime < second->mTime)
        return -1;
    return first->mTime > second->mTime;
}

// Finds the next recorded pose, or the first slot if the next one is unavailable.
int cBatPoseHistory::GetNextPoseIndex()
{
    if (mCurrent == -1)
        return -1;
    int next = (mCurrent + 1) % mCount;
    if (mSamples[next].mValid)
        return next;
    return 0;
}

// Restarts this bat when the scene is reset.
void cBatActor::Reset()
{
    Init();
}

// A holder supplies the bat's pose until it is detached.
void cBatActor::AttachToPlayer(cPlayer* player)
{
    if (player != 0)
        SetModelNoPose(0);
    mPlayer = player;
    if (player != 0)
        mPoseState = 1;
    else if (mPoseState == 1)
        mPoseState = 0;
}

// Allowing a model pose also clears the bat's own pose selection.
void cBatActor::SetModelNoPose(int noPose)
{
    if (!noPose)
        mPoseState = 0;
    mModelNoPose = noPose;
}

// Selects the local bat geometry and contact radii together.
void cBatActor::SetBatKind(int kind)
{
    mBatKind = kind;
}

static const COORD4 sBatHandle = {-3.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatTip = {26.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatPlacement = {20.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatSecondHandle = {10.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatSecondTip = {26.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatSecondPlacement = {18.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatOtherHandle = {-3.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatOtherTip = {9.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatOtherPlacement = {3.0f, 0.0f, 0.0f, 1.0f};

// The point used to place the animation after a contact pose is chosen.
const COORD4* cBatActor::GetPlacementPoint()
{
    if (mBatKind == 1)
        return &sBatPlacement;
    if (mBatKind == 3)
        return &sBatSecondPlacement;
    return &sBatOtherPlacement;
}

// The nearer end of the bat segment used for contact tests.
const COORD4* cBatActor::GetHandlePoint()
{
    if (mBatKind == 1)
        return &sBatHandle;
    if (mBatKind == 3)
        return &sBatSecondHandle;
    return &sBatOtherHandle;
}

// The farther end of the bat segment used for contact tests.
const COORD4* cBatActor::GetTipPoint()
{
    if (mBatKind == 1)
        return &sBatTip;
    if (mBatKind == 3)
        return &sBatSecondTip;
    return &sBatOtherTip;
}

// Clearance used at the first contact sample.
float cBatActor::GetFirstContactRadius()
{
    if (mBatKind == 3)
        return 1.25f;
    return 1.0f;
}

// Clearance used at the second contact sample.
float cBatActor::GetSecondContactRadius()
{
    if (mBatKind == 2)
        return 1.25f;
    return 1.35f;
}

// The active bat updates from its holder or from the contact pose, depending on its state.
void cBatActor::ClientSlot5()
{
    switch (mPoseState) {
    case 0:
        break;
    case 1:
        UpdateAttachedPose();
        break;
    case 2:
        UpdateContactPose();
        break;
    case 3:
        UpdateStationaryPose();
        break;
    }
}

// The stationary state keeps the last pose.
void cBatActor::UpdateStationaryPose()
{
}

// Turns the two contact points around the bat's pivot by one frame of its spin.
void cBatActor::RotateContactPoints(const COORD4* pivot, COORD4* first, COORD4* second)
{
    const COORD3& spin = mSpin;
    float speed = Sqrt(spin.x * spin.x + spin.y * spin.y + spin.z * spin.z);
    if (speed >= 0.0001f) {
        EAGL::Transform transform;
        transform.BuildIdentity();
        transform.AppendTranslate(-pivot->x, -pivot->y, -pivot->z);
        transform.AppendRotate(speed * sBatSpinDegreesPerFrame, mSpin.x, mSpin.y, mSpin.z);
        transform.AppendTranslate(pivot->x, pivot->y, pivot->z);
        MATRIX4_vect4mult(first, &transform.m, first);
        MATRIX4_vect4mult(second, &transform.m, second);
    }
}

void ExtractBatRotation(const MATRIX4* matrix, cQuat* rotation);

// Takes the rotation of the bat's local axis and its location from the pose transform.
void ExtractBatPose(const MATRIX4* matrix, cQuat* rotation, COORD3* position)
{
    ExtractBatRotation(matrix, rotation);
    position->x = matrix->m44[3][0];
    position->y = matrix->m44[3][1];
    position->z = matrix->m44[3][2];
}

// Records the track streams and blend weight in the animation base.
void cBatActor::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cAnimActor::SetTrack(track, from, to, weight);
}

// Clearing a track also marks the bat as having no pose.
void cBatActor::ClearTrack(int track)
{
    ResetTrack(track);
    SetNoPose(1);
}

// Saves the bat kind and the holder's roster identity with the animation pose.
int cBatActor::SavePose(unsigned int** stream)
{
    if (!mModelNoPose) {
        cAnimActor::SavePose(stream);
        unsigned int* out = *stream;
        unsigned int player = 0xFF;
        int team = 0;
        if (mPlayer != 0) {
            player = (unsigned char)mPlayer->mByte70C;
            team = mPlayer->mInt708;
        }
        out[0] = mUnk380;
        out[1] = mBatKind;
        out[2] = player;
        out[3] = team;
        *stream = out + 4;
        return 1;
    }
    return 0;
}

// Stores the word the scene clears at reset.
void cBatPhysicsActor::SetResetWord(int value)
{
    mUnk404 = value;
}

// Stores model-pose availability for the motion actor.
void cBatPhysicsActor::SetModelNoPose(int noPose)
{
    mModelNoPose = noPose;
}

// Advances the bat's motion before rendering the resulting pose.
void cBatPhysicsActor::ClientSlot5()
{
    cBatMotion::Update();
}

// Clears the motion actor's reset word when the scene resets.
void cBatPhysicsActor::Reset()
{
    SetResetWord(0);
}

// The physics actor's update slot has no additional animation work.
void cBatPhysicsActor::Update()
{
}

// Records the track streams and blend weight in the animation base.
void cBatPhysicsActor::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cAnimActor::SetTrack(track, from, to, weight);
}

// The motion actor does not take its pose from an animation track.
void cBatPhysicsActor::ApplyTrack(int)
{
}

// Clearing a track also marks the motion actor as having no pose.
void cBatPhysicsActor::ClearTrack(int track)
{
    ResetTrack(track);
    SetNoPose(1);
}

// The motion actor writes no pose to the animation stream.
int cBatPhysicsActor::SavePose(unsigned int**)
{
    return 0;
}
