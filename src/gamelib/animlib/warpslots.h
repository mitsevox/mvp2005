// warpslots.h: the body the animation library poses. The names are ours, except EAGL's.
#ifndef GAMELIB_ANIMLIB_WARPSLOTS_H
#define GAMELIB_ANIMLIB_WARPSLOTS_H

#include "gamelib/animlib/posenode.h"

class cAnimInfo;
class cChooseContext;
namespace EAGL { class Transform; }
namespace EAGLAnim { class FnAnim; class Skeleton; }

// The pose of a player, made from animations of the game's animation files. In progress.
class cWarpObject : public cPoseNode
{
public:
    enum { kSlotCount = 15 };
    // The flags of Advance, Begin, Pose and Finish.
    enum {
        kMoving = 1,        // the player moves with the animations
        kWithHands = 2,     // the bones of the hands are needed too
        kInPlace = 4,       // the pose stays at the origin
        kAlternateBank = 8  // the second set of animations and the pose that is shown
    };
    // What part of the body a pose is for.
    enum { kBody = 0, kFace = 1, kHands = 2, kHipsAndPath = 3 };

    // hipsNode is the number of the hips in the skeleton.
    cWarpObject(cChooseContext* context, EAGLAnim::Skeleton* skeleton, int hipsNode);
    virtual ~cWarpObject();
    virtual void Advance(cWarpPlayback* playbacks, int count, int flags);
    virtual void Pose(cWarpPlayback* playbacks, int count, int flags, int part);
    virtual cSceneObject GetMovement(float time);
    virtual void Begin(int flags);
    virtual void Finish(int flags);
    virtual void ResetPose();
    virtual void OnAnimationsReplaced();
    virtual int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat);
    // Moves the eyes and the hat or helmet to where the player's own face has them, before a
    // model of this detail level is drawn. Only level 0, the closest, has eyes.
    virtual void PlaceFace(int level);
    virtual float* GetPose() { return mPose; }
    virtual void SetPose(float* pose) { mPose = pose; }
    virtual float* GetShownPose() { return mShownPose; }
    virtual void SetShownPose(float* pose) { mShownPose = pose; }
    virtual cAnimPlaybackSettings* GetPlayback() { return &mPlayback; }

    EAGLAnim::Skeleton* GetSkeleton() const { return mSkeleton; }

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
    // Reads the pose of an animation at frame to, from being the frame before it. A mask other
    // than 0 leaves the pose alone.
    void EvalAnimation(EAGLAnim::FnAnim* animation, EAGLAnim::FnAnim* auxiliary, float from,
                       float to, float start, float length, float* pose, int mask, int absTrans,
                       int withHands);
    // Turns the player's path and the hips by a heading and puts the hips, scaled, this far from
    // the origin. turn is the turn of their place, mostly the heading as well.
    void PlaceHips(float heading, float turn, float* pose, COORD3 scale, COORD3 offset,
                   int mirrored);
    // Moves a pose part of the way to another one, for the bones of one of four masks.
    void BlendPose(float* pose, const float* other, float weight, int mask);
    // Tells the player where the hips of a pose are.
    void ReportHips(float* pose);
    // Puts the hips of a pose above the player's own place.
    void CenterHips(float* pose, int unscale);

    // Turns the head and the neck of the shown pose toward a place in the world, all the way at
    // weight 1. With hasLast the turn starts from the place that was looked at before.
    void LookAt(float weight, const COORD3& target, int hasLast, COORD3* lastTarget);

    // What GetNodeTransform and GetNode are asked for.
    enum {
        kPlaced = 1,    // where the player stands, else in the player's own space
        kWorkPose = 2   // from the pose being made, else from the one last shown
    };
    void GetNodeTransform(int node, EAGL::Transform* transform, int flags);
    int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat, int flags);
    // Works out where count nodes are at one or more times in an animation, step frames apart, in
    // the player's own space. Below zero means the end. The turns come as matrices or else as
    // quaternions. Any of the outputs may be 0. Returns 0 if the animation is not loaded.
    int SampleNodes(unsigned int animName, int count, int* nodes, float time, int mirrored,
                    COORD3* positions, COORD4* quats, float* unused, MATRIX3* rotations,
                    float* length, float step, int times);

private:
    // The still turns of the left eye and of the hat, from the first pose.
    static COORD4 sLeftEyeTurn;
    static COORD4 sHatTurn;
    // How many numbers a pose has, and how many groups of four they make.
    static int sPoseSize;
    static int sPoseGroupCount;
    static int sUnusedCount; // nothing reads it

    // An animation the pose holds on to.
    struct Slot
    {
        Slot() : mMarked(0), mKey(0), mAnimation(0), mAuxiliary(0), mDuration(0.0f) {}

        int mMarked;                     // 0x00 used since the last Begin
        unsigned int mKey;               // 0x04 the hash of its name, 0 for a free slot
        EAGLAnim::FnAnim* mAnimation;    // 0x08
        EAGLAnim::FnAnim* mAuxiliary;    // 0x0C
        float mDuration;                 // 0x10 in frames
    };

    int mUnk10;                          // 0x10 zero for the second set of animations
    EAGLAnim::Skeleton* mSkeleton;       // 0x14
    cChooseContext* mContext;            // 0x18
    Slot mSlots[kSlotCount];             // 0x1C
    Slot mAlternateSlots[kSlotCount];    // 0x148
    Slot mMissing;                       // 0x274 stands in for an animation that found no slot
    char mPosedParts;                    // 0x288 which of the poses have the hands' bones replaced
    signed char mBoneCount;              // 0x289
    float* mPose;                        // 0x28C twelve numbers for each bone
    float* mShownPose;                   // 0x290 the same, as the player's model shows it
    cAnimPlaybackSettings mPlayback;     // 0x294 those of the first animation
};

#endif
