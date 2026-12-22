// posenode.h: the nodes that hold the pose of a model. The file name and the names are ours.
#ifndef GAMELIB_ANIMLIB_POSENODE_H
#define GAMELIB_ANIMLIB_POSENODE_H

#include "gamelib/corelib/libnode.h"
#include "realcore/realmath.h"

class cSceneObject;
struct cWarpPlayback;

// Playback defaults shared by animation info and the active playback record. In progress.
struct cAnimPlaybackSettings {
    void Reset();
    // Leaves the current settings in place when no source is supplied.
    void CopyFrom(const cAnimPlaybackSettings* other);
    // Meant for the settings of a further animation that is blended in; they are ignored.
    void Combine(const cAnimPlaybackSettings* other);

    float mDataRate;
    char mLoop;
    char mPad05[3]; // Padding or packed playback fields remain unresolved.
    bool mMirror;
};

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
    virtual void Pose(cWarpPlayback* playbacks, int count, int flags, int part) = 0;
    // How far the pose moves in a time; every pose answers with an object that has not moved.
    virtual cSceneObject GetMovement(float time) = 0;
    virtual void Begin(int flags) = 0;
    virtual void Finish(int flags) = 0;
    // Goes back to the skeleton's own pose.
    virtual void ResetPose() {}
    virtual void PoseSlot9() {}
};

#endif
