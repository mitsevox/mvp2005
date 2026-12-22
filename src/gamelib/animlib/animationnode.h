// animationnode.h: the nodes that play animations into a pose. The file name and the names are ours.
#ifndef GAMELIB_ANIMLIB_ANIMATIONNODE_H
#define GAMELIB_ANIMLIB_ANIMATIONNODE_H

#include "gamelib/corelib/libnode.h"

class cChooseContext;
class cPoseNode;

// Plays the animations of one part of a player (vtable 0x80684F48). In progress: the allocation at
// 0x802AE6A8 gives its size.
class cAnimationNode : public cLibNode {
public:
    cAnimationNode(cPoseNode* pose, int part, void* owner, cChooseContext* context);
    virtual ~cAnimationNode();

private:
    char mPad0C[0x884]; // The playback state is not read yet.
};

#endif
