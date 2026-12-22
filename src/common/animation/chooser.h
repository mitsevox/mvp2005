// chooser.h: cChooser, the base of the tuning records that pick an animation for a player
// (cRandom, cLinearChooser, cPitchChooser and the other "cXxxChooser" records), and the classes
// a choice reads. The base's own code is outside the animation object (0x80382D70..0x8038B8AC,
// unsplit); its file is not known, and every name here is ours (evidence.tsv).
#ifndef CHOOSER_H
#define CHOOSER_H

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

class cAnimation;
class cSubContainer;

class cAnimAsset;
struct cChoice;

// What the animation graph's state records and the animations a list names have in common.
// In progress: what virtual slots 11 and 13 are for is unknown.
class cAnimRecord : public cTunables {
public:
    cAnimRecord(unsigned int typeId) : cTunables(typeId) {}
    // Uses the shared tuning-record cleanup.
    virtual ~cAnimRecord() {}

    virtual void AssetSlot11() {}
    // The record as an animation that a choice can hold.
    virtual cAnimAsset* GetAsset();
    virtual int AssetSlot13() { return 0; }
    // 1 for the animations a list names, 0 for the graph's states.
    virtual int AssetSlot14() { return 0; }
    // Empties the choice.
    virtual int AssetSlot15(cChoice* choice);
};

// An animation a weight list names: a cAnimation or cSubContainer record, found by name.
// In progress: virtual slots 16, 17 and 19..21 are unknown.
class cAnimAsset : public cAnimRecord {
public:
    cAnimAsset(unsigned int typeId) : cAnimRecord(typeId) {}

    virtual int AssetSlot14() { return 1; }
    virtual int AssetSlot15(cChoice* choice);
    virtual int AssetSlot16() { return 0; }
    virtual int AssetSlot17() { return 0; }
    // The record itself when it is a cAnimation, else 0.
    virtual cAnimation* GetAnimation() { return 0; }
    virtual int AssetSlot19() { return 0; }
    virtual int AssetSlot20() { return 0; }
    virtual int AssetSlot21() { return 0; }
    // The record itself when it is a cSubContainer, else 0.
    virtual cSubContainer* GetSubContainer() { return 0; }

    // The cAnimation record with this name hash, else the cSubContainer one (0x80383334).
    static cAnimAsset* Find(unsigned int nameHash);
};

inline cAnimAsset* cAnimRecord::GetAsset() { return (cAnimAsset*)this; }

// Which of the three groups of numbers that end a cChoice are set. In progress: what the groups
// are for is unknown.
struct cChoiceGroups {
    cChoiceGroups() {
        mHas30 = 0;
        mHas44 = 0;
        mHas50 = 0;
    }

    int mHas30;                     // 0x0
    int mHas44;                     // 0x4
    int mHas50;                     // 0x8
};

// The result of a choice: the animations to play together and how much of each.
struct cChoice {
    cChoice() : mAssetCount(0) {}

    int mAssetCount : 4;            // 0x00 how many of the animations are used, 0 for none
    cAnimAsset* mAssets[4];         // 0x04
    float mWeights[4];              // 0x14 each animation's share; together they make 1
    cChoiceGroups mGroups;          // 0x24
    COORD3 mPosition30;             // 0x30
    float mFloat3C;                 // 0x3C
    float mFloat40;                 // 0x40
    float mFloats44[3];             // 0x44
    float mFloats50[3];             // 0x50
};

inline int cAnimRecord::AssetSlot15(cChoice* choice)
{
    choice->mAssetCount = 0;
    return 1;
}

inline int cAnimAsset::AssetSlot15(cChoice* choice)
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

// The first of the three objects the player owns at 0x618. In progress: its construction and
// original type name are unresolved.
class cPlayerNode618 : public cLibNode {
public:
    // How an animation is being played. In progress: only the animation is known.
    struct Playback {
        int mInt00;             // 0x00 unknown use
        cAnimAsset* mAsset;     // 0x04 the animation
        char mPad08[0x54];      // 0x08 through 0x5B unknown
    };

    // One of the three animations the node keeps while it blends from one to the next.
    struct Slot {
        unsigned int mKindId;   // 0x00 the kind of the animation
        int mInt04;             // 0x04 unknown use
        Playback mPlayback;     // 0x08
        char mPad64[0x20];      // 0x64 through 0x83 unknown
        int mInUse;             // 0x84 zero for an empty slot
    };

    // The animations mixed into a pose, up to eight. In progress: what a part holds is unknown.
    struct Mix {
        int mCount;             // 0x00
        char mParts[8][0x68];   // 0x04
    };

    // Whether any animation is playing, so that there is a pose to show.
    bool IsPlaying() const { return mShownMix.mCount != 0; }
    // How the current animation is being played.
    Playback GetPlayback() { return mSlots[mSlot].mPlayback; }

    // Current heading in radians for chooser comparisons.
    float GetHeading();
    void SetHeading(float heading);
    // Records an animation selection code when one was supplied.
    void SetAnimationCode(int code);
    // The previous animation slot's kind, or 0 for an empty slot.
    unsigned int GetPreviousAnimationKind();
    // How far one of the last three animations has played, from 0 to 1: entry 0 is the current one, 1
    // the oldest and 2 the previous. -1 for an empty entry.
    float GetAnimationTime(int entry);

    char mPad0C[4];             // 0x00C through 0x00F unknown
    Slot mSlots[3];             // 0x010 the current animation and the ones it blends from
    Mix mMix;                   // 0x1A8 as the player is now
    Mix mShownMix;              // 0x4EC as last shown
    int mAnimationCode;        // 0x830 code used when there is no chooser target
    char mPad834[4];            // 0x834 through 0x837 unknown
    unsigned int mKindId;       // 0x838 compared with batter kind IDs
    unsigned int mUnk83C;       // 0x83C the animation last played over the current one
    char mPad840[0x1C];         // 0x840 through 0x85B unknown
    int mUnk85C;                // 0x85C cleared before each update of the player
    char mUnk860;               // 0x860 unknown
    signed char mSlot;          // 0x861 the slot of the current animation
    char mPad862[0x1E];         // 0x862 through 0x87F unknown
    cTPScene* mScene;           // 0x880
    char mPad884[4];            // 0x884 word remains unresolved
    float mHeading;             // 0x888 heading in radians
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
        kHasKind = 8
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
    char mPadB0[0xC];           // 0xB0 unknown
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

// The angle from b to a, in radians, brought into -pi to pi.
static inline float AngleBetween(float a, float b) {
    float d = a - b;
    d -= (float)floor(d * 0.15915494f + 0.5f) * 6.2831855f;
    return d;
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
