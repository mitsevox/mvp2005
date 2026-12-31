// choosecontext.h: what an animation is chosen for. Every name here is ours (evidence.tsv).
#ifndef CHOOSECONTEXT_H
#define CHOOSECONTEXT_H

#include "realcore/realmath.h"

class cLibNode;
class cPlayer;
namespace EAGL { class Transform; }

// What a choice is made for: the animation choosers ask it for the player and read or place its
// body through it (animation lane's name).
class cChooseContext {
public:
    virtual cPlayer* GetPlayer() = 0;
    // Where these nodes are in the player's skeleton.
    virtual int GetHipsNodeIndex() = 0;
    virtual int GetTrajectoryNodeIndex() = 0;
    virtual int GetLeftConstraintNodeIndex() = 0;
    virtual int Unk80256B90(int value) = 0;
    virtual int Unk80256B98(int value) = 0;
    virtual int GetTransformLimbNodeIndex() = 0;
    virtual int GetBestDetailLevel() = 0;
    virtual int IsUnk71CPositive() = 0;
    virtual bool IsMirrored() = 0;
    virtual int IsShownMirrored() = 0;
    virtual const COORD3& GetModelScale() const = 0;
    virtual float GetModelScaleFactor() const = 0;
    virtual const COORD3& GetModelPosition() const = 0;
    virtual void SetChooserPosition(COORD3 position) = 0;
    // The animation chooser gives the height of the hips here after it has placed them.
    virtual void SetHipsHeight(float value) = 0;
    virtual COORD3 GetAnimVector320() = 0;
    virtual COORD3 GetAnimVector338() = 0;
    virtual COORD3 GetAnimVector32C() = 0;
    virtual const EAGL::Transform* GetChooserTransform() = 0;
    virtual const EAGL::Transform* GetPoseTransform() = 0;
    virtual float GetHeading() = 0;
    virtual cLibNode* GetAuxiliaryAnimationNode() = 0;
    virtual cLibNode* GetAnimationNode(int index) = 0;
    // An animation reports an event it has reached, with that event's values.
    virtual void OnAnimationEvent(int event, const float* values, int value) = 0;
    virtual void GetLeftEyePoint(COORD3* point) = 0;
    virtual void GetRightEyePoint(COORD3* point) = 0;
    virtual void GetHatScale(COORD3* point) = 0;
    virtual void GetHatPoint(COORD3* point) = 0;
    virtual int IsFlipped() = 0;
};

#endif
