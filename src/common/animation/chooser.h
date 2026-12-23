// chooser.h: cChooser, the base of the tuning records that pick an animation for a player
// (cRandom, cLinearChooser, cPitchChooser and the other "cXxxChooser" records), and the classes
// a choice reads. The base's own code is in the animation library
// (gamelib/animlib/Unk8037B3AC.cpp), and every name here is ours (evidence.tsv).
#ifndef CHOOSER_H
#define CHOOSER_H

#include "common/animation/animationnode.h"
#include "common/animation/randomgenerator.h"
#include "gamelib/tunables.h"
#include "common/parsable.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/player/player.h"
#include <math.h>

inline float cTPScene::RandomFloat(float top, const char* file, int line) {
    return mRandom->Random(1000000, file, line) * top * 0.000001f;
}

inline int cTPScene::Random(int range, const char* file, int line)
{
    return mRandom->Random(range, file, line);
}

class cSubContainer;

// Which of a chooser's ways of choosing an animation asks for.
enum eChooseMode {
    kChooseFirst = 0,
    kChooseAgain = 1,
    kChooseUpdate = 3
};

// What the animation graph's state records and the animations a list names have in common.
class cAnimRecord : public cTunables {
public:
    cAnimRecord(unsigned int typeId) : cTunables(typeId) {}
    // Uses the shared tuning-record cleanup.
    virtual ~cAnimRecord() {}

    // The record itself, for the callers that know which kind it is.
    virtual cState* GetState() { return (cState*)this; }
    virtual cAnimAsset* GetAsset() { return (cAnimAsset*)this; }
    virtual int IsState() { return 0; }
    virtual int IsAsset() { return 0; }
    // Fills *choice with what to play; returns whether it could. Only a container has a choice.
    virtual int Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d);
};

// An animation a weight list names: a cAnimation or cSubContainer record, found by name.
// In progress: virtual slots 17 and 19..21 are unknown.
class cAnimAsset : public cAnimRecord {
public:
    cAnimAsset(unsigned int typeId) : cAnimRecord(typeId) {}

    virtual int IsAsset() { return 1; }
    virtual int Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d);
    // Describes the animation for the pose in up to capacity records; returns how many it filled.
    virtual int Describe(cWarpPlayback* playback, int capacity) { return 0; }
    virtual cAnimAsset* AssetSlot17() { return 0; }
    // The record itself when it is a cAnimation, else 0.
    virtual cAnimation* GetAnimation() { return 0; }
    virtual cAnimAsset* AssetSlot19() { return 0; }
    virtual cAnimAsset* AssetSlot20() { return 0; }
    virtual cAnimAsset* AssetSlot21() { return 0; }
    // The record itself when it is a cSubContainer, else 0.
    virtual cSubContainer* GetSubContainer() { return 0; }

    // The cAnimation record with this name hash, else the cSubContainer one (0x80383334).
    static cAnimAsset* Find(unsigned int nameHash);
};

inline int cAnimRecord::Choose(cChoice* choice, cChooseContext*, int, int, int, int)
{
    choice->mAssetCount = 0;
    return 1;
}

inline int cAnimAsset::Choose(cChoice* choice, cChooseContext*, int, int, int, int)
{
    choice->mAssetCount = 0;
    return 1;
}

// A tuning record that picks an animation. In progress: slots 12..16 are named by number; 12 to
// 14 choose again with a set first number, 15 and 16 count and index a chooser's animations.
class cChooser : public cTunables {
public:
    cChooser(unsigned int typeId) : cTunables(typeId) {}
    cChooser(const char* name) : cTunables(name) {}


    // Choose(choice, context, 0, b, c, 0) (0x80382D70).
    virtual int Choose(cChoice* choice, cChooseContext* context, int b, int c);
    // 0 in the base (0x8038B860); cEventChooser chooses again with 2 and d.
    virtual int ChooserSlot12(cChoice* choice, cChooseContext* context, int d);
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context) = 0;
    // Slot 13's answer in the base (0x8038B868).
    virtual int ChooserSlot14(cChoice* choice, cChooseContext* context);
    // 0 in the base (0x8038B89C); cHandChooser's number of listed animations.
    virtual int ChooserSlot15();
    // 0 in the base (0x8038B8A4); cHandChooser's animation at index.
    virtual cAnimAsset* ChooserSlot16(int index);
    // Picks an animation for the context's player into *choice; returns Finish's answer.
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) = 0;

protected:
    // The shared end of every Choose (0x80382DB4); returns what the chooser it hands on to returns.
    int Finish(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);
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

// Animations listed by key (an event id, the hash of a hand's name), read from text. Library
// code in the animlib split (0x80384F28..0x803853F8). The tokenizer and cleanup remain in the
// original object.
class cHashTable;
class cAnimPairList : public cParsable {
public:
    cAnimPairList();
    // Text is NUL-terminated. Parse temporarily replaces the first '#' if present,
    // so that character must be writable.
    virtual void Parse(const char* text, int size);
    virtual ~cAnimPairList();

    // Finds the records the entries and the default name among the records of the class
    // typeName ("cAnimation", "cSubContainer"); names not found keep what they had.
    void Resolve(const char* typeName);
    // The offset-th animation listed under key, else the default.
    cAnimAsset* Get(unsigned int key, int offset);
    // Copies the records under this key, limited by a nonzero capacity.
    int Collect(unsigned int key, cTunables** records, int capacity);
    // Copies a separate list's mapping and default.
    void CopyFrom(const cAnimPairList& input);
    // The offset-th unresolved name under key, else the default name hash.
    unsigned int GetNameHash(unsigned int key, int offset);
    // The number of entries; 0 with no map.
    int Count();
    // Entry index's animation, else the default with no map.
    cAnimAsset* GetAt(int index);

    unsigned int mDefaultName;   // 0x4 the default animation's name hash
    cAnimAsset* mDefault;        // 0x8 the animation Get answers when the key is not listed
    cHashTable* mMap;            // 0xC
};

#endif
