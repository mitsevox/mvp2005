// warpslots.h: the body the animation library poses. The names are ours, except EAGL's.
#ifndef GAMELIB_ANIMLIB_WARPSLOTS_H
#define GAMELIB_ANIMLIB_WARPSLOTS_H

#include "gamelib/corelib/libnode.h"
#include "realcore/realmath.h"

class cChooseContext;
class cAnimInfo;
class cSceneObject;
struct cWarpPlayback;
namespace EAGL { class Transform; }
namespace EAGLAnim { class FnAnim; class Skeleton; }

// Tells where the nodes of a skeleton are.
class cNodeSource {
public:
    virtual ~cNodeSource() {}
    // Any of the three results can be left out.
    virtual int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat) = 0;
};

// Holds a body's finished pose. A pose is made in three steps: Begin, any number of Pose calls,
// and Finish. flags tells which of two sets of animations the step is about (kAlternateBank).
class cPoseNode : public cLibNode, public cNodeSource {
public:
    // Finds the animations and moves their time on.
    virtual void Advance(cWarpPlayback* playbacks, int count, int flags) = 0;
    virtual void Pose(cWarpPlayback* playbacks, int count, int flags, int unk862) = 0;
    // How far the pose moves in a time; every pose answers with an object that has not moved.
    virtual cSceneObject GetMovement(float time) = 0;
    virtual void Begin(int flags) = 0;
    virtual void Finish(int flags) = 0;
    // Goes back to the skeleton's own pose.
    virtual void ResetPose() {}
    virtual void PoseSlot9() {}
};

// The pose of a player, made from animations of the game's animation files. In progress.
class cWarpObject : public cPoseNode
{
public:
    enum { kSlotCount = 15, kAlternateBank = 8 };

    virtual ~cWarpObject();
    virtual void Advance(cWarpPlayback* playbacks, int count, int flags);
    virtual void Pose(cWarpPlayback* playbacks, int count, int flags, int unk862);
    virtual cSceneObject GetMovement(float time);
    virtual void Begin(int flags);
    virtual void Finish(int flags);
    virtual void ResetPose();
    virtual void PoseSlot9();
    virtual int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat);
    // Moves the eyes and the hat or helmet to where the player's own face has them.
    virtual void PlaceFace(int hatOnly);
    virtual float* GetPose() { return mPose; }
    virtual void SetPose(float* pose) { mPose = pose; }
    virtual float* GetShownPose() { return mShownPose; }
    virtual void SetShownPose(float* pose) { mShownPose = pose; }
    virtual void* PoseSlot15() { return mUnk294; }

    void ClearSlotMarks(int flags);
    int MarkSlotByKey(int flags, unsigned int key, float);
    // Lets go of the animations that were not used since the last Begin.
    void ReleaseUnmarked(int flags);
    // Lets go of all animations of both sets.
    void ReleaseAll();
    // Takes a slot for a new animation, -1 if all are in use.
    int TakeSlot(int flags);
    // Finds or loads each animation and tells which slot it is in; returns 0 if one is missing.
    int LoadAnimations(int flags, cWarpPlayback* playbacks, int count, int* slots);
    // Moves a playback on by a time in seconds; *fraction is how far it is, from 0 to 1.
    void AdvanceFraction(cAnimInfo* info, float* fraction, float duration, float time);
    // Moves a pose part of the way to another one, for the bones of one of four masks.
    void BlendPose(float* pose, const float* other, float weight, int mask);
    // Tells the player where the hips of a pose are.
    void ReportHips(float* pose);
    // Puts the hips of a pose above the player's own place.
    void CenterHips(float* pose, int unscale);

    // What GetNodeTransform and GetNode are asked for.
    enum {
        kPlaced = 1,    // where the player stands, else in the player's own space
        kWorkPose = 2   // from the pose being made, else from the one last shown
    };
    void GetNodeTransform(int node, EAGL::Transform* transform, int flags);
    int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat, int flags);

private:
    // An animation the pose holds on to.
    struct Slot
    {
        int mMarked;                     // 0x00 used since the last Begin
        unsigned int mKey;               // 0x04 the hash of its name, 0 for a free slot
        EAGLAnim::FnAnim* mAnimation;    // 0x08
        EAGLAnim::FnAnim* mAuxiliary;    // 0x0C
        float mDuration;                 // 0x10 in frames
    };

    int mUnk10;                          // 0x10 zero for the second set of animations
    EAGLAnim::Skeleton* mSkeleton;                 // 0x14
    cChooseContext* mContext;            // 0x18
    Slot mSlots[kSlotCount];             // 0x1C
    Slot mAlternateSlots[kSlotCount];    // 0x148
    Slot mMissing;                       // 0x274 stands in for an animation that found no slot
    char mPosedParts;                    // 0x288 which of the poses have the hands' bones replaced
    signed char mBoneCount;              // 0x289
    float* mPose;                        // 0x28C twelve numbers for each bone
    float* mShownPose;                   // 0x290 the same, as the player's model shows it
    char mUnk294[4];                     // 0x294 size unknown
};

#endif
