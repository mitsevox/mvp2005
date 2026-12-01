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
