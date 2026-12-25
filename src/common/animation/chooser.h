// chooser.h: what a choice of an animation for a player reads: the state a player is in and the
// target of a planned movement. The records that choose are in gamelib/animlib/animrecord.h.
// Every name here is ours (evidence.tsv).
#ifndef CHOOSER_H
#define CHOOSER_H

#include "common/animation/animationnode.h"
#include "common/animation/randomgenerator.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/player/player.h"
#include "gamelib/animlib/animrecord.h"
#include <math.h>

inline float cTPScene::RandomFloat(float top, const char* file, int line) {
    return mRandom->Random(1000000, file, line) * top * 0.000001f;
}

inline int cTPScene::Random(int range, const char* file, int line)
{
    return mRandom->Random(range, file, line);
}

// Which of a chooser's ways of choosing an animation asks for.
enum eChooseMode {
    kChooseFirst = 0,
    kChooseAgain = 1,
    kChooseUpdate = 3
};

// Where a player stands and which animation they are in, for working out an animation before it
// plays. mFlags says which parts were given; the player's own values serve for the others.
// In progress: 0xA4..0xBB are unknown.
class cAnimationState {
public:
    // The parts given (mFlags).
    enum {
        kHasTransform = 1,
        kHasTime = 2,
        kHasChoice = 4,
        kHasKind = 8,
        kHasWarps = 0x20,
        kHasAll = 0x2F
    };

    cAnimationState() : mKindId(0), mFlags(0) {}

    COORD3 GetPosition();
    void SetPosition(const COORD3& position);
    // The way it faces in radians: -atan2(z, x) of the first row.
    float GetHeading();
    void SetHeading(float heading);

    EAGL::Transform mTransform; // 0x00
    float mTime;                // 0x40 how far into the animation, in seconds
    cChoice mChoice;            // 0x44 the animations being played
    unsigned int mKindId;       // 0xA0 the animation's name hash
    COORD3 mPositionA4;         // 0xA4 a copy of the player's 0x93C
    cAnimationWarp* mWarps[3];  // 0xB0 the warps of the animation, 0 for none
    int mFlags;                 // 0xBC
};

// A stage of a player's planned movement: where they will be and how they will be moving.
class cChooseTarget : public cAnimationState {
public:
    // At the origin, standing still.
    cChooseTarget();
    // As the player is now.
    cChooseTarget(cPlayer* player);

    void Set(cPlayer* player);
    void Set(cChooseTarget* other);

    COORD3 GetPoint() {
        COORD3 point = GetPosition();
        return point;
    }
    float GetAngle() {
        float angle = GetHeading();
        return angle;
    }

    // Whether the plan got to its end, and at what time in seconds (-1 when it did not).
    int GetTime(float* time) {
        int done = mUnkD8;
        *time = done ? mPlanTime : -1.0f;
        return done;
    }

    // The placement and heading, marked as given.
    void PlaceAs(cSceneObject* object);
    void PlaceAt(COORD3 position);
    void Face(float heading);
    void SetSpeed(float speed) { mSpeed = speed; }
    void SetAnimationCode(int code) { mAnimationCode = code; }
    void SetPlanTime(float time) { mPlanTime = time; }
    void AddPlanTime(float time) { mPlanTime += time; }
    // Ends the plan at a time.
    void EndAt(float time) {
        mUnkD8 = 1;
        mPlanTime = time;
    }
    void SetKind(unsigned int kind) {
        mKindId = kind;
        mFlags |= kHasKind;
    }

    char mPadC0[0xC];         // 0xC0 through 0xCB unknown
    int mAnimationCode;       // 0xCC code used when this target is supplied
    float mSpeed;             // 0xD0 in inches a second
    float mPlanTime;          // 0xD4 how many seconds ahead of now the plan is
    int mUnkD8;               // 0xD8 whether the goal planned last got to its end
};

// The heading a choice turns to: the target's when it has one, else the player's own (0x8026D504).
float GetTargetHeading(cPlayer* player, cChooseTarget* target);

// Whether the player's current animation kind is 0x94C34DBD.
int IsBatterAnimationKind(cPlayer* player);

// The animation code of a supplied target, or the player's when there is no target.
int GetAnimationCode(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode4(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode5(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode6(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode7(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode8(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode10(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode11(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode12(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode13(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode14(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode15(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode16(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode17(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode20(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode24(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode27(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode28(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode29(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode30(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode32(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode33(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode34(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode20To27(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode13To15(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode28Or29(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode30Or31(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode22Or25(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode22Or25Alternate(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode23Or26(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode3_4_7Or16(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode9Or11(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode16To19(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode14Or19(cPlayer* player, cChooseTarget* target);
bool Unk8026DB3C(cPlayer* player, cChooseTarget* target);
bool Unk8026DC5C(cPlayer* player, cChooseTarget* target);

// Which side of a base a point is on, and the base a player stands by (choicehelpers.cpp).
int IsNearerPreviousBase(int base, const COORD3* point);
int FindBaseWithRunner(cPlayer* player, cPlayer* runner, int* base, int* previousSide,
                       float* distanceSquared);
bool IsClearOfBase(int base, const COORD3* point, int previousSide, COORD3* corner);

// The eighth of a circle a controller's stick points to, 0 to 7.
int GetRightStickOctant(int slot, int relative);
int GetLeftStickOctant(int slot, int relative);
// Where a base is on the field: 0 to 2 for first to third, anything else for home plate.
COORD3 GetBasePosition(int base);

// The flat direction of a heading (radians), with y up.
static inline COORD3 HeadingDirection(float heading) {
    COORD3 v;
    v.x = sinf(heading);
    v.y = 0.0f;
    v.z = cosf(heading);
    return v;
}

inline void cMovementRequest::StoreHeading(float heading) {
    mDirection = HeadingDirection(heading);
    mHasDirection = 1;
}

// The angle from b to a, in radians, brought into -pi to pi.
static inline float AngleBetween(float a, float b) {
    float d = a - b;
    d -= (float)floor(d * 0.15915494f + 0.5f) * 6.2831855f;
    return d;
}

// The turn from one heading to another, in radians, from -pi to pi.
static inline float GetTurnBetween(float from, float to)
{
    float turn = AngleBetween(to, from);
    turn = turn > 3.1415927f ? 3.1415927f : turn < -3.1415927f ? -3.1415927f : turn;
    return turn;
}

// How far apart two headings are, in radians.
static inline float GetAngleApart(float from, float to)
{
    return Abs(GetTurnBetween(from, to));
}

#endif
