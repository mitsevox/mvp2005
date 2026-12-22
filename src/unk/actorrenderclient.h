// actorrenderclient.h: what draws the actors. The file name and the names are ours.
#ifndef ACTORRENDERCLIENT_H
#define ACTORRENDERCLIENT_H

#include "common/animation/animactor.h"

namespace EAGL { class Model; }
class cPoseNode;

// A part of an actor's model that draws it. In progress: the allocations establish the extents of the
// three classes.
class cActorRenderClient : public cActorModelPart {
public:
    cActorRenderClient(int kind, cAnimActor* actor, void* owner, EAGL::Model* model,
                       cPoseNode* pose);
    virtual ~cActorRenderClient();
    void SetModel(EAGL::Model* model);

private:
    char mPad0C[0x18C]; // The model's bindings start at 0x24; the rest is not read yet.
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
