// animrecord.h: the bases of the records the animation graph is made of, and cChooser, the base of
// the tuning records that pick an animation for a player (cRandom, cLinearChooser, cPitchChooser
// and the other "cXxxChooser" records). Their own code is in the animation library
// (gamelib/animlib/animlib_all.cpp). It stands apart from common/animation/chooser.h because
// animgraph.h is read before the scene's headers. Every name here is ours (evidence.tsv).
#ifndef GAMELIB_ANIMLIB_ANIMRECORD_H
#define GAMELIB_ANIMLIB_ANIMRECORD_H

#include "common/animation/animationnode.h"
#include "common/parsable.h"
#include "gamelib/tunables.h"

class cSubContainer;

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
