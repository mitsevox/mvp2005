// actorrenderclient.h: what draws the actors. The file name and the names are ours.
#ifndef ACTORRENDERCLIENT_H
#define ACTORRENDERCLIENT_H

#include "common/animation/animactor.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/assetmanager/skeletonnodes.h"

namespace EAGL { class Model; }
class cStadium;
class cTPScene;
class cWarpObject;

// The matrix that flattens what is drawn onto the ground at a height, as light shines from a point.
void BuildShadowMatrix(const COORD3& light, MATRIX4& matrix, float height);

// The bones of the actor being drawn, each as it moves the skin.
extern EAGL::Transform EAGLAnimationBuffer[kPoseBoneCount];

// The colour that shadows are drawn in, and how much of what is under them they hide.
extern COORD4 gShadowColour;
extern int gMirroringOff;

inline void SetShadowColour(const COORD4& colour)
{
    gShadowColour = colour;
}

// Tells the drawing of the player in the menus whom it shows: someone who is still being made, or a
// player of the database.
void SetMenuPlayer(int isNew, unsigned int player);

// A part of an actor's model that draws one of its own models where the actor is.
class cActorRenderClient : public cActorModelPart {
public:
    cActorRenderClient(int kind, cAnimActor* actor, void* owner, EAGL::Model* model,
                       cWarpObject* pose);
    virtual ~cActorRenderClient();
    virtual void UpdatePose();
    virtual void UnusedPartHook();
    virtual void Draw();
    virtual void DrawHead(int node);
    // Draws the part somewhere else than where the actor is. The second argument is not used.
    virtual void Draw(const MATRIX4& place, int);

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

protected:
    cWarpObject* mPose; // 0x1C the body that the model is bent to, or 0

private:
    float* mShownPose; // 0x20 the pose it was last bent to

public:
    RenderModelSnapshot mShown; // 0x24 the model that is drawn

protected:
    cAnimActor* mActor; // 0x18C
    void* mOwner;       // 0x190 the scene

private:
    int mIsShown; // 0x194 nothing clears it
};

// Draws a bat (vtable 0x80665C38), in the hand of the player who holds it if there is one.
class cBatRenderClient : public cActorRenderClient {
public:
    cBatRenderClient(int kind, cAnimActor* actor, void* owner);
    virtual ~cBatRenderClient();
    virtual void UpdatePose();
    virtual void Draw();
};

// Draws the shadow of a bat on the ground (vtable 0x80665BF8).
class cBatShadowRenderClient : public cActorRenderClient {
public:
    cBatShadowRenderClient(int kind, cAnimActor* actor, void* owner);
    virtual ~cBatShadowRenderClient();
    virtual void UpdatePose();
    virtual void Draw();

private:
    void DrawShadow(EAGL::Model* model, const MATRIX4& place, const COORD3& position, cTPScene* scene);
};

// Draws the ball, which has no pose (vtable 0x80665BB8).
class cBallRenderClient : public cActorRenderClient {
public:
    cBallRenderClient(int kind, cAnimActor* actor, void* owner);
    virtual ~cBallRenderClient();
    virtual void UpdatePose();
    virtual void Draw();
};

// Draws the shadow of a player or an umpire on the ground (vtable 0x80665C78).
class cActorShadowRenderClient : public cActorRenderClient {
public:
    cActorShadowRenderClient(int kind, cAnimActor* actor, void* owner, cWarpObject* pose);
    virtual ~cActorShadowRenderClient();
    virtual void Draw();

private:
    void DrawShadow(EAGL::Model* model, const MATRIX4& place, COORD3& position, cTPScene* scene,
                    const COORD3& middle);

    char* mUnk198; // 0x198 an array that nothing makes
};

// Lines of the debug menu.
extern bool gPoseToGlobalFirst;
extern bool gDrawSoftBatterShadow;
// Whether every player gets the thicker bones of one build, and which.
extern bool gOverrideBoneScaling;
extern int gBoneScalingIndex;

#endif
