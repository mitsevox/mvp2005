// posenode.h: the nodes that hold the pose of a model. The file name and the names are ours.
#ifndef GAMELIB_ANIMLIB_POSENODE_H
#define GAMELIB_ANIMLIB_POSENODE_H

#include "gamelib/corelib/libnode.h"
#include "realcore/realmath.h"

namespace EAGLAnim { class Skeleton; }

// Tells where the nodes of a skeleton are.
class cNodeSource {
public:
    virtual ~cNodeSource();
    // Any of the three results can be left out.
    virtual int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat) = 0;
};

// The node that holds a model's finished pose (vtables 0x80685118 and 0x80685138). In progress: the
// layout after mSkeleton is unknown.
class cPoseNode : public cLibNode, public cNodeSource {
public:
    virtual ~cPoseNode();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    virtual void Slot8();
    virtual void Slot9();
    // Called with the detail level just before the model is drawn.
    virtual void Slot10(int level);
    // The pose as the renderer takes it: scale, rotation and position of each node.
    virtual const float* GetPose();
    virtual int GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat);

    int mUnk10;                    // 0x10 unknown use
    EAGLAnim::Skeleton* mSkeleton; // 0x14 the nodes and what each hangs from
};

#endif
