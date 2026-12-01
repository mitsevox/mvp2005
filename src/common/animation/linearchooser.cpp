// linearchooser.cpp: cLinearList and cLinearChooser (linearchooser.h). Their code runs from the
// list's constructor (0x80272B20) to cLinearChooser::Choose (0x802735F4); the chooser's
// destructor, GetName and GetTypeId follow at the end of the object (0x802ACA94).
#include "common/animation/linearchooser.h"
#include <stdlib.h>

// In progress: cLinearChooser::sName ("cLinearChooser", 0x8061E670) belongs here; the object's
// .data is not split yet, so its definition waits for that split.

cLinearList::cLinearList() {
    mCount = 0;
    mResolved = 0;
    mFixedValue = 0.0f;
    mEntries = 0;
}

cLinearList::~cLinearList() {
    if (mCount) {
        mCount = 0;
        delete[] mEntries;
        mEntries = 0;
    }
}

// "count#name,min,unused,max#...#fixed value#". An entry missing its name or min ends the reading.
void cLinearList::Parse(const char* text, int size) {
    mResolved = 0;
    if (size) {
        const char* str = text;
        int len = size;
        const char* token;
        int tokenLen;
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mCount = atoi(token);
        if (mEntries) {
            delete[] mEntries;
            mEntries = 0;
        }
        mEntries = new ((cMemHeap*)((unsigned int)gMainHeap | 0x100)) cLinearEntry[mCount];
        int bad = 0;
        for (int i = 0; i < mCount && !bad; i++) {
            const char* name;
            int nameLen;
            const char* min;
            int minLen;
            const char* unused;
            int unusedLen;
            const char* max;
            int maxLen;
            SplitToken(&str, &len, ',', &name, &nameLen);
            SplitToken(&str, &len, ',', &min, &minLen);
            SplitToken(&str, &len, ',', &unused, &unusedLen);
            SplitToken(&str, &len, '#', &max, &maxLen);
            if (nameLen && minLen) {
                mEntries[i].mName = HashString(name, nameLen);
                mEntries[i].mMin = atof(min);
                mEntries[i].mMax = atof(max);
            } else
                bad = 1;
        }
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mFixedValue = atof(token);
    }
}

void cLinearList::Resolve() {
    if (!mResolved) {
        for (int i = 0; i < mCount; i++)
            mEntries[i].mAsset = cAnimAsset::Find(mEntries[i].mName);
        mResolved = 1;
    }
}

// The flat direction of a heading (radians), with y up.
static inline COORD3 HeadingDirection(float heading) {
    COORD3 v;
    v.x = sinf(heading);
    v.y = 0.0f;
    v.z = cosf(heading);
    return v;
}

static inline COORD3 Scale(const COORD3& v, float s) {
    COORD3 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    return r;
}

static inline COORD3 Add(const COORD3& a, const COORD3& b) {
    COORD3 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    return r;
}

int cLinearList::Choose(cPlayer* player, float value, cChoice* choice, int place) {
    Resolve();
    int found = -1;
    if (player->mAnimFixed) {
        value = mFixedValue;
        if (place) {
            const COORD3& position = player->mPosition;
            const float distance = 1080.0f;
            float heading = (value + value - 1.0f) * 3.1415927f;
            float turn = AngleBetween(((cPlayerNode618*)player->mNodes618[0])->GetHeading(), heading);
            COORD3 point = Add(position, Scale(HeadingDirection(turn), distance));
            player->Unk8024D178(player);
            player->Unk8024D1A4(point);
        }
    }
    if (mCount == 0)
        return 0;
    for (int i = 0; i < mCount; i++) {
        if (mEntries[i].mMin > value) {
            found = i;
            break;
        }
    }
    int pick;
    if (found != -1)
        pick = found;
    else
        pick = mCount - 1;
    if (mCount > 1 && found != 0 && found != -1) {
        int prev = found - 1;
        float above = mEntries[found].mMin - value;
        float below = value - mEntries[found - 1].mMin;
        if (mNoBlend) {
            pick = found;
            if (value < mEntries[prev].mMax)
                pick = prev;
        } else {
            pick = found;
            if (above > below)
                pick = prev;
            if (above > 0.001f && below > 0.001f) {
                float prevMax = mEntries[prev].mMax;
                if (value < prevMax) {
                    float min = mEntries[prev].mMin;
                    float span = prevMax - min;
                    choice->mBlend2 = below / span * 0.5f;
                    choice->mBlend = 1.0f - choice->mBlend2;
                } else if (value > prevMax) {
                    float next = mEntries[found].mMin;
                    float span = next - prevMax;
                    choice->mBlend = above / span * 0.5f;
                    choice->mBlend2 = 1.0f - choice->mBlend;
                } else {
                    choice->mBlend = 0.5f;
                    choice->mBlend2 = 1.0f - choice->mBlend;
                }
                choice->mKind = 2;
                choice->mAsset = mEntries[prev].mAsset;
                choice->mAsset2 = mEntries[found].mAsset;
                return 1;
            }
        }
    }
    choice->mKind = 1;
    choice->mAsset = mEntries[pick].mAsset;
    choice->mBlend = 1.0f;
    return 1;
}

cLinearChooser::cLinearChooser() : cChooser(0xF8EB0036) {
    mState = 0;
    mType = kThrowAngle;
}

void cLinearChooser::Register() {
    AddEnum("type", &mType,
            "SharpTurn,ThrowAngle,ThrowDist,StartAngle,StartSpeed,AnimStyle,BareHandStyle,"
            "FielderCallBall,LeadOffDist,TeamMomentum,StartAngleSnap,DroppedBall,"
            "StrafeType,IdleIntensity,ByTheWallType,IsBaseHome,ReadyToThrow,"
            "OnPlaceRotation,UmpireSignal,StopAngle,StopSpeed,RunnerReachStyle,"
            "RunnerSlideStyle,StopAngleSnap,HitByBall,OnPlaceRotationIntensity,"
            "LeadRetreatStyle,ShortReachDistance,ThrowAngleSnap,RunnerReachIntensity,"
            "DodgePitchType,BullpenPitcherCatchType,ObviousHomeRun,ManualActionStick,"
            "CatchPerformance,CatchExtension,ThrowAngleSpecial,LeftRightStickDifference,"
            "RightStick,IsBaserunner,UseStartToStrafe,ManualWallClimbRunning,"
            "ManualRunStretch,ManualStandStretch,PitcherWalkbackStyle,BattedBallSpeed,"
            "ManualRunSlide,TagBaseStyle,UseOBStretchTag,SwingClassification,"
            "CatcherUrgentPlay,DoublePlaySide,ManualWallClimbStanding");
    AddParsable("matrix1dx", "scale", &mList, 0);
}

int cLinearChooser::ChooserSlot13(cChoice* choice, cChooseContext* context) {
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

int cLinearChooser::ChooserSlot14(cChoice* choice, cChooseContext* context) {
    if (mState == 2)
        return Choose(choice, context, 1, 0, 0, 0);
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

cTunables* cLinearChooser::Create() {
    return new (gMainHeap) cLinearChooser;
}
