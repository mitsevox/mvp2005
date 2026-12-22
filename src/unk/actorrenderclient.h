// actorrenderclient.h: what draws the actors. The file name and the names are ours.
#ifndef ACTORRENDERCLIENT_H
#define ACTORRENDERCLIENT_H

#include "common/animation/animactor.h"

namespace EAGL { class Model; }
class cPoseNode;

// Draws an actor's model. In progress: the allocations establish the extents of the three classes.
class cActorRenderClient : public cAnimClient {
public:
    cActorRenderClient(int kind, cAnimActor* actor, void* owner, EAGL::Model* model,
                       cPoseNode* pose);
    virtual ~cActorRenderClient();
    void SetModel(EAGL::Model* model);

private:
    char mPad24[0x174]; // The model's bindings start here; the rest is not read yet.
};

// Draws the ball, which has no pose (vtable 0x80665BB8).
class cBallRenderClient : public cActorRenderClient {
public:
    cBallRenderClient(int kind, cAnimActor* actor, void* owner);
    virtual ~cBallRenderClient();
};

// The third client of a player or an umpire (vtable 0x80665C78). Its use is not known yet.
class cActorRenderClientUnk80305B88 : public cActorRenderClient {
public:
    cActorRenderClientUnk80305B88(int kind, cAnimActor* actor, void* owner, cPoseNode* pose);
    virtual ~cActorRenderClientUnk80305B88();

private:
    int mUnk198; // The constructor clears it. Its use is not known yet.
};

#endif
