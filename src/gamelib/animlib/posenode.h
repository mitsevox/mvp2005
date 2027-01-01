// posenode.h: the nodes that hold the pose of a model. The file name and the names are ours.
#ifndef GAMELIB_ANIMLIB_POSENODE_H
#define GAMELIB_ANIMLIB_POSENODE_H

#include "common/animation/choice.h"
#include "gamelib/animlib/nodesource.h"
#include "gamelib/corelib/libnode.h"
#include "realcore/realmath.h"

class cAnimInfo;
class cAnimationEventList;
class cSceneObject;

// One animation being played, as the pose reads it.
struct cWarpPlayback {
    unsigned int mAnimName;         // 0x00 the hash of the animation's name
    cAnimInfo* mInfo;               // 0x04
    int mAbsTrans;                  // 0x08 the state's setting of that name
    int mStarted;                   // 0x0C zero for the first frame
    float mFraction;                // 0x10 how far into the animation, 0 to 1
    float mLastFraction;            // 0x14 the same a frame ago
    float mFrameTime;               // 0x18 the time the frame takes, in seconds
    float mWeight;                  // 0x1C its share of the pose
    float mMoveWeight;              // 0x20 its share of the player's movement
    cAnimationEventList* mEvents;   // 0x24 what happens during the animation
    cChoiceFit mFit;                // 0x28
    float mHeading;                 // 0x60 in radians
    float mPathHeading;             // 0x64 the heading the animation has by itself, or with
                                    //      mAbsTrans what is added to it
};

// The animations that make up a pose.
struct cPlaybackList {
    enum { kCapacity = 8 };

    int mCount;
    cWarpPlayback mEntries[kCapacity];
};

// Holds a body's finished pose. A pose is made in three steps: Begin, any number of Pose calls,
// and Finish. flags tells which of two sets of animations the step is about (kAlternateBank).
class cPoseNode : public cLibNode, public cNodeSource {
public:
    // Finds the animations and moves their time on.
    virtual void Advance(cWarpPlayback* playbacks, int count, int flags) = 0;
    virtual void Pose(cWarpPlayback* playbacks, int count, int flags, int part) = 0;
    // How far the pose moves in a time; every pose answers with an object that has not moved.
    virtual cSceneObject GetMovement(float time) = 0;
    virtual void Begin(int flags) = 0;
    virtual void Finish(int flags) = 0;
    // Goes back to the skeleton's own pose.
    virtual void ResetPose() {}
    virtual void OnAnimationsReplaced() {}
};

#endif
