// actorrenderclient.h: what draws the actors. The file name and the names are ours.
#ifndef ACTORRENDERCLIENT_H
#define ACTORRENDERCLIENT_H

#include "common/animation/animactor.h"
#include "common/assetmanager/resource_model_banks.h"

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
    // Takes a copy of the model to draw.
    void SetModel(const RenderModelSnapshot& model);
    // Draws nothing.
    void ClearModel()
    {
        mShown.mModel = 0;
        mShown.GetGroupSlots()->Reset();
    }
    EAGL::Model* GetModel();
    // The colour of the ballpark's light where the part is, which its model is drawn with.
    COORD4 GetLight();
    void SetDiffuse(EAGL::Model* model, const COORD4& colour);

private:
    char mPad0C[0x10]; // 0x0C not read yet
    cPoseNode* mPose;  // 0x1C
    int mUnk20;        // 0x20 not read yet

public:
    RenderModelSnapshot mShown; // 0x24 the model that is drawn

private:
    cAnimActor* mActor; // 0x18C
    void* mOwner;       // 0x190
    int mUnk194;        // 0x194 not read yet
};

// Draws a bat (vtable 0x80665C38), in the hand of the player who holds it if there is one.
class cBatRenderClient : public cActorRenderClient {
public:
    cBatRenderClient(int kind, cAnimActor* actor, void* owner);
    virtual ~cBatRenderClient();
};

// Draws the shadow of a bat on the ground (vtable 0x80665BF8).
class cBatShadowRenderClient : public cActorRenderClient {
public:
    cBatShadowRenderClient(int kind, cAnimActor* actor, void* owner);
    virtual ~cBatShadowRenderClient();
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
