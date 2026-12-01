// circlechooser.cpp: cCircleList and cCircleChooser (circlechooser.h). Their code runs from the
// list's constructor (0x80271F14) to cCircleChooser::Choose (0x802726BC); the chooser's
// destructor, GetName and GetTypeId follow at the end of the object (0x802ACA2C).
#include "common/animation/circlechooser.h"
#include <stdlib.h>
#include <math.h>

// In progress: cCircleChooser::sName ("cCircleChooser", 0x8061E66C) belongs here; the object's
// .data is not split yet, so its definition waits for that split.

// The angle from b to a, in radians, brought into -pi to pi.
static inline float AngleBetween(float a, float b) {
    float d = a - b;
    d -= (float)floor(d * 0.15915494f + 0.5f) * 6.2831855f;
    return d;
}

cCircleList::cCircleList() {
    mCount = 0;
    mResolved = 0;
    mEntries = 0;
    mFixedAngle = 0.0f;
    mLastAngle = 99999.0f;
}

cCircleList::~cCircleList() {
    if (mCount) {
        mCount = 0;
        delete[] mEntries;
        mEntries = 0;
    }
}

// "count#name,angle#name,angle#...#fixed angle#". A pair missing either part ends the reading.
void cCircleList::Parse(const char* text, int size) {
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
        mEntries = new ((cMemHeap*)((unsigned int)gMainHeap | 0x100)) cCircleEntry[mCount];
        int bad = 0;
        for (int i = 0; i < mCount && !bad; i++) {
            const char* name;
            int nameLen;
            const char* angle;
            int angleLen;
            SplitToken(&str, &len, ',', &name, &nameLen);
            SplitToken(&str, &len, '#', &angle, &angleLen);
            if (nameLen && angleLen) {
                mEntries[i].mName = HashString(name, nameLen);
                mEntries[i].mAngle = atof(angle);
            } else
                bad = 1;
        }
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mFixedAngle = atof(token);
    }
}

void cCircleList::Resolve() {
    if (!mResolved) {
        for (int i = 0; i < mCount; i++)
            mEntries[i].mAsset = cAnimAsset::Find(mEntries[i].mName);
        mResolved = 1;
    }
}

// The angle is in turns, 0 to 1. The entries are in rising angle order; the first one past the
// angle and the one before it (wrapping round the circle) are the pair it falls between.
int cCircleList::Choose(cPlayer* player, float angle, cChoice* choice) {
    int pick = 0;
    int next = 0;
    int result = 0;
    Resolve();
    if (player->mAnimFixed)
        angle = mFixedAngle;
    if (mLastAngle == angle) {
        choice->mKind = mKind;
        choice->mAsset = mFrom;
        choice->mAsset2 = mTo;
        choice->mBlend = mFromWeight;
        choice->mBlend2 = mToWeight;
        return 1;
    }
    mLastAngle = angle;
    for (int i = 0; i < mCount; i++) {
        if (mEntries[i].mAngle > angle) {
            next = i;
            break;
        }
    }
    angle *= 6.2831855f;
    if (mCount > 1) {
        float toNext = 0.0f;
        float fromPrev = 0.0f;
        int prev = next == 0 ? mCount - 1 : next - 1;
        float prevAngle = mEntries[prev].mAngle * 6.2831855f;
        float nextAngle = mEntries[next].mAngle * 6.2831855f;
        pick = next;
        toNext = AngleBetween(nextAngle, angle);
        fromPrev = AngleBetween(angle, prevAngle);
        if (toNext > fromPrev)
            pick = prev;
        if (!mNoBlend && toNext > 1e-6f && fromPrev > 1e-6f) {
            choice->mKind = 2;
            mKind = 2;
            float span = nextAngle - prevAngle;
            float t = fromPrev / span;
            choice->mBlend = mFromWeight = 1.0f - t;
            choice->mBlend2 = mToWeight = t;
            choice->mAsset = mFrom = mEntries[prev].mAsset;
            choice->mAsset2 = mTo = mEntries[next].mAsset;
            return 1;
        }
    } else
        result = 1;
    choice->mKind = mKind = 1;
    choice->mAsset = mFrom = mEntries[pick].mAsset;
    choice->mBlend = mFromWeight = 1.0f;
    return result;
}

cCircleChooser::cCircleChooser() : cChooser(sName) {
    mState = 0;
}

void cCircleChooser::Register() {
    AddEnum("type", &mType,
            "SmallStepDirection,SmallStepRotation,MedDistLocDirection,CatchDirection,"
            "RecoverAfterDiving,StrafingDirection");
    AddParsable("matrix2pi", "angles", &mList, 0);
}

int cCircleChooser::ChooserSlot13(cChoice* choice, cChooseContext* context) {
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

int cCircleChooser::ChooserSlot14(cChoice* choice, cChooseContext* context) {
    if (mState == 2)
        return Choose(choice, context, 1, 0, 0, 0);
    if (mState == 0)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

cTunables* cCircleChooser::Create() {
    return new (gMainHeap) cCircleChooser;
}

// Reads the angle the type names from the player's directions, as turns from 0 to 1 (mirrored
// for slot 4's answer), and lets the list pick. Every named type has the list pick the nearest
// animation, never a blend; only an unknown type leaves blending on.
int cCircleChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) {
    mState = -1;
    float angle = 0.0f;
    cPlayer* player = context->GetPlayer();
    int snap = -1;
    switch (mType) {
    case kSmallStepDirection: {
        mState = 2;
        snap = 1;
        float direction = player->mRecord734.mPairs.mStepDirection.m[player->mRecord734.mInt190];
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        float diff = AngleBetween(heading, direction);
        angle = diff * 0.15915494f;
        if (angle < 0.0f)
            angle += 1.0f;
        break;
    }
    case kSmallStepRotation: {
        mState = 2;
        snap = 1;
        float direction = player->mRecord734.mPairs.mStepDirection.m[player->mRecord734.mInt190];
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        float delta = direction - heading;
        // The turn to the step's direction, rounded to an eighth of a circle.
        float snapped = (int)(delta * 1.2732395f + 0.5f) * 0.7853982f;
        float turn = snapped + heading;
        float facing = player->mRecord734.mPairs.mStepFacing.m[player->mRecord734.mInt190];
        float diff = AngleBetween(turn, facing);
        angle = diff * 0.15915494f;
        if (angle < 0.0f)
            angle += 1.0f;
        break;
    }
    case kMedDistLocDirection: {
        mState = 2;
        snap = 1;
        float direction = player->mRecord734.mPairs.mMedDistDirection.m[player->mRecord734.mInt190];
        angle = direction * 0.15915494f;
        if (angle < 0.0f)
            angle += 1.0f;
        break;
    }
    case kStrafingDirection: {
        mState = 0;
        snap = 1;
        float direction = player->mRecord734.mPairs.mStrafeDirection.m[player->mRecord734.mInt190];
        angle = direction * 0.15915494f;
        if (angle < 0.0f)
            angle += 1.0f;
        break;
    }
    case kCatchDirection: {
        mState = 2;
        snap = 1;
        float direction = player->mRecord734.mPairs.mCatchDirection.m[player->mRecord734.mInt190];
        angle = direction * 0.15915494f;
        if (angle < 0.0f)
            angle += 1.0f;
        break;
    }
    case kRecoverAfterDiving: {
        mState = 2;
        snap = 1;
        float direction = player->mRecord734.mPairs.mDiveDirection.m[player->mRecord734.mInt190];
        float heading = GetTargetHeading(player, (cChooseTarget*)c);
        float diff = AngleBetween(heading, direction);
        angle = diff * 0.15915494f;
        if (angle < 0.0f)
            angle += 1.0f;
        break;
    }
    }
    if (player->SceneSlot4())
        angle = 1.0f - angle;
    cCircleList* list = &mList;
    list->mNoBlend = snap == 1;
    list->Choose(player, angle, choice);
    return Finish(choice, player, a, b, c, d);
}
