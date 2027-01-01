// animrecord.h: the bases of the records the animation graph is made of. Their own code is in the
// animation library (gamelib/animlib/animation). Every name here is ours (evidence.tsv).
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
    virtual int Choose(cChoice* choice, cChooseContext*, int, int, int, int) {
        choice->mAssetCount = 0;
        return 1;
    }
};

// An animation a weight list names: a cAnimation or cSubContainer record, found by name.
// In progress: virtual slots 17 and 19..21 are unknown.
class cAnimAsset : public cAnimRecord {
public:
    cAnimAsset(unsigned int typeId) : cAnimRecord(typeId) {}

    virtual int Choose(cChoice* choice, cChooseContext*, int, int, int, int) {
        choice->mAssetCount = 0;
        return 1;
    }
    // Describes the animation for the pose in up to capacity records; returns how many it filled.
    virtual int Describe(cWarpPlayback* playback, int capacity) { return 0; }
    virtual cAnimAsset* AsAnimationAsset() { return 0; }
    // The record itself when it is a cAnimation, else 0.
    virtual cAnimation* GetAnimation() { return 0; }
    virtual cAnimAsset* AsUnusedAsset1() { return 0; }
    virtual cAnimAsset* AsUnusedAsset2() { return 0; }
    virtual cAnimAsset* AsSubContainerAsset() { return 0; }
    // The record itself when it is a cSubContainer, else 0.
    virtual cSubContainer* GetSubContainer() { return 0; }
    virtual int IsAsset() { return 1; }

    // The cAnimation record with this name hash, else the cSubContainer one.
    static cAnimAsset* Find(unsigned int nameHash);
};

// Animations listed by key (an event id, the hash of a hand's name), read from text.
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

// Reads name pairs out of a list's text into a table; returns the hash of the default name.
unsigned int ParsePairs(char* text, int size, cHashTable** map, int keyedPairs,
                        const char* listType, const char* defaultToken);

// Checks for a keyed list or a default name.
inline int HasAnimationNames(const cAnimPairList& transitions)
{
    return transitions.mMap || transitions.mDefaultName;
}

#endif
