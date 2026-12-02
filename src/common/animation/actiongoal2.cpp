#include "common/animation/actiongoal2.h"
#include "common/animation/sceneobject.h"

// Records the key the action dispatcher uses to compare two requests.
void cActionGoalUnk2::SetActionKey(unsigned int key)
{
    mKey = key;
}

// Checks whether an existing request uses the same action key.
bool cActionGoalUnk2::HasSameActionKey(const cActionGoalUnk2& other)
{
    return other.mKey == mKey;
}

// Starts a kind-2 action without a key or an explicit point.
void cActionGoalUnk2::Reset()
{
    mUnk00 = 0;
    mKey = 0;
    mUnk4C = -1;
    mUnk50 = -1;
    mPoint = gZeroCoord3;
    mHasPoint = 0;
    mUnk64 = 0;
}

// Carries the fielding setup value when there is no explicit point.
void cActionGoalUnk2::SetUnk50(int value)
{
    mUnk50 = value;
}

// Supplies a point along with the fielding setup value.
void cActionGoalUnk2::Unk80287E0C(int value, const COORD3& point)
{
    mPoint = point;
    mHasPoint = 1;
    SetUnk50(value);
}
