// chooser.h: cChooser, the base of the tuning records that pick an animation for a player
// (cRandom, cLinearChooser, cPitchChooser and the other "cXxxChooser" records), and the classes
// a choice reads. The base's own code is outside the animation object (0x80382D70..0x8038B8AC,
// unsplit); its file is not known, and every name here is ours (evidence.tsv).
#ifndef CHOOSER_H
#define CHOOSER_H

#include "gamelib/tunables.h"
#include "common/parsable.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/player/player.h"
#include <math.h>

// The game's random number generator. In progress: its code is outside the gameplay objects.
// A six-word generator state with the last bounded result.
class cRandomGenerator {
public:
    void Reset();
    void SetSeed(unsigned int seed);

    // A number from 0 to range - 1. file and line name the caller (__FILE__, __LINE__).
    unsigned int Random(unsigned int range, const char* file, int line);
    // A number from 0 up to range.
    float RandomFloat(float range, const char* file, int line)
    {
        return Random(1000000, file, line) * range * 0.000001f;
    }

private:
    unsigned int mLastResult;
    unsigned int mSeedWords[6];
};

class cAnimClip;

// An animation a weight list names: a cAnimation or cSubContainer record, found by name.
// In progress: virtual slots 11 and 13..17 are unknown.
class cAnimAsset : public cTunables {
public:
    cAnimAsset(unsigned int typeId) : cTunables(typeId) {}

    virtual void AssetSlot11();
    // Returns the asset interface stored by the choice value list.
    virtual cAnimAsset* GetAsset();
    virtual void AssetSlot13();
    virtual void AssetSlot14();
    virtual void AssetSlot15();
    virtual void AssetSlot16();
    virtual void AssetSlot17();
    // The clips the record plays.
    virtual cAnimClip* GetClips();

    // The cAnimation record with this name hash, else the cSubContainer one (0x80383334).
    static cAnimAsset* Find(unsigned int nameHash);
};

// What cAnimAsset::GetClips returns. In progress: only slot 23, the count, is known.
class cAnimClip {
public:
    virtual void ClipSlot1();
    virtual void ClipSlot2();
    virtual void ClipSlot3();
    virtual void ClipSlot4();
    virtual void ClipSlot5();
    virtual void ClipSlot6();
    virtual void ClipSlot7();
    virtual void ClipSlot8();
    virtual void ClipSlot9();
    virtual void ClipSlot10();
    virtual void ClipSlot11();
    virtual void ClipSlot12();
    virtual void ClipSlot13();
    virtual void ClipSlot14();
    virtual void ClipSlot15();
    virtual void ClipSlot16();
    virtual void ClipSlot17();
    virtual void ClipSlot18();
    virtual void ClipSlot19();
    virtual void ClipSlot20();
    virtual void ClipSlot21();
    virtual void ClipSlot22();
    virtual int GetCount();
};

// The result of a choice. In progress: 0x08..0x13 are not written by matched code.
struct cChoice {
    unsigned int mKind : 4;   // 0x00 1 when an animation was picked
    cAnimAsset* mAsset;       // 0x04
    cAnimAsset* mAsset2;      // 0x08 the second animation of a blend
    char mPad0C[0x8];         // 0x0C unknown
    float mBlend;             // 0x14
    float mBlend2;            // 0x18 the second animation's weight
};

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

    // How the current animation is being played.
    Playback GetPlayback() { return mSlots[mSlot].mPlayback; }

    // Current heading in radians for chooser comparisons.
    float GetHeading();
    void SetHeading(float heading);
    // Records an animation selection code when one was supplied.
    void SetAnimationCode(int code);
    // The previous animation slot's kind, or 0 for an empty slot.
    unsigned int GetPreviousAnimationKind();

    char mPad0C[4];             // 0x00C through 0x00F unknown
    Slot mSlots[3];             // 0x010 the current animation and the ones it blends from
    char mPad1A8[0x688];        // 0x1A8 through 0x82F unknown
    int mAnimationCode;        // 0x830 code used when there is no chooser target
    char mPad834[4];            // 0x834 through 0x837 unknown
    unsigned int mKindId;       // 0x838 compared with batter kind IDs
    char mPad83C[0x25];         // 0x83C through 0x860 unknown
    signed char mSlot;          // 0x861 the slot of the current animation
    char mPad862[0x1E];         // 0x862 through 0x87F unknown
    cScene* mScene;             // 0x880
    char mPad884[4];            // 0x884 word remains unresolved
    float mHeading;             // 0x888 heading in radians
};

// In progress. Optional placement for a choice, with a basis and position.
class cChooseTarget {
public:
    // Its direction as a heading: -atan2(z, x) (0x8037B1F0).
    float GetHeading();
    void SetHeading(float heading);
    COORD3 GetPosition();
    void SetPosition(const COORD3& position);

    COORD3 mXAxis;            // 0x00
    char mPad0C[4];           // 0x0C: unresolved word after the X axis
    COORD3 mYAxis;            // 0x10
    char mPad1C[4];           // 0x1C: unresolved word after the Y axis
    COORD3 mZAxis;            // 0x20
    char mPad2C[4];           // 0x2C: unresolved word after the Z axis
    COORD3 mPosition;         // 0x30
    char mPad3C[0x80];        // 0x3C..0xBB before the flags, layout unresolved
    int mFlags;               // 0xBC bit 0: use supplied placement
    char mPadC0[0xC];         // 0xC0 through 0xCB unknown
    int mAnimationCode;       // 0xCC code used when this target is supplied
    char mPadD0[8];           // 0xD0..0xD7: target timing state unused here
    int mUnkD8;               // 0xD8 set when the movement action skips selection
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
extern "C" bool fn_8026DC5C(cPlayer* player, cChooseTarget* target);

// A stick value from 0 to 8 for a controller slot. The linear chooser passes selector 0.
int Unk8026D184(int slot, int selector);
// Unknown game code outside the gameplay objects (0x8014E388, unsplit): a point for an index.
COORD3 Unk8014E388(int index);
// Unknown library code (0x80303CA0, unsplit): takes a string, three floats and variable arguments.
void Unk80303CA0(const char* text, float, float, float, ...);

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
