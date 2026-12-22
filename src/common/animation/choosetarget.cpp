#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/ai/runner/runattrib.h"

// Starts from where the player stands, how fast it moves and what it is playing.
cChooseTarget::cChooseTarget(cPlayer* player)
{
    mSpeed = player->GetSpeed();
    mAnimationCode = ((cPlayerNode618*)player->mNodes618[0])->mAnimationCode;
    mPlanTime = 0.0f;
    mFlags = 0;
    mPositionA4 = player->GetPos93C();
    PlaceAs(player);
    Face(((cPlayerNode618*)player->mNodes618[0])->GetHeading());
    mUnkD8 = 0;
}

// Starts at the origin, standing still.
cChooseTarget::cChooseTarget()
{
    mAnimationCode = 3;
    mSpeed = 0.0f;
    mPlanTime = 0.0f;
    mTransform.m = kIdentityMatrix;
    mTime = 0.0f;
    mFlags = kHasTransform | kHasTime;
    mPositionA4 = gZeroCoord3;
    mPositionA4.y = -1000.0f;
    mUnkD8 = 0;
}

// Goes back to where the player is now.
void cChooseTarget::Set(cPlayer* player)
{
    mFlags = 0;
    mPositionA4 = player->GetPos93C();
    mSpeed = player->GetSpeed();
    mAnimationCode = ((cPlayerNode618*)player->mNodes618[0])->mAnimationCode;
    mPlanTime = 0.0f;
    mTransform = *player->GetCachedTransform();
    mFlags |= kHasTransform;
    Face(((cPlayerNode618*)player->mNodes618[0])->GetHeading());
}

// Copies another planned position, with its pose.
void cChooseTarget::Set(cChooseTarget* other)
{
    *(cAnimationState*)this = *other;
    mSpeed = other->mSpeed;
    mAnimationCode = other->mAnimationCode;
    mPlanTime = other->mPlanTime;
    mTransform = other->mTransform;
    mFlags |= kHasTransform;
    float heading = other->GetHeading();
    Face(heading);
}

// Puts the target where the object is.
inline void cChooseTarget::PlaceAs(cSceneObject* object)
{
    mTransform = *object->GetCachedTransform();
    mFlags |= kHasTransform;
}

// Puts the target at a point.
inline void cChooseTarget::PlaceAt(COORD3 position)
{
    SetPosition(position);
    mFlags |= kHasTransform;
}

// Turns the target on the spot.
inline void cChooseTarget::Face(float heading)
{
    SetHeading(heading);
    mFlags |= kHasTransform;
}
