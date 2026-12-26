// playeridchooser.h: the classes of EA's playeridchooser.cpp
// ("C:/mvp2004/source/common/animation/choosers/playeridchooser.cpp"): ICommonPlayerID and
// cSignatureChooser, the choosers that pick a player's signature animation, and the lists they
// read. The header's path is ours; ICommonPlayerID and cSignatureChooser are EA's names (their
// name strings, whose hashes are their type ids); the lists' names and every member name are ours.
#ifndef PLAYERIDCHOOSER_H
#define PLAYERIDCHOOSER_H

#include "common/parsable.h"
#include "common/animation/chooser.h"

// One entry of a player id list.
struct cPlayerIDEntry {
    unsigned int mID;     // 0x0 HashString of the animation's name
    cAnimAsset* mAsset;   // 0x4 the record mID names, once resolved
    int mPlayerID;        // 0x8 the signature id it belongs to; 0 for any player
};

// Animations tagged with signature ids, read from text: "name,id,name,id,...".
class cPlayerIDList : public cParsable {
public:
    cPlayerIDList();
    virtual void Parse(const char* text, int size);
    virtual ~cPlayerIDList();

    // Entry index's animation and id; false when there is no such entry.
    bool Get(int index, cAnimAsset** asset, int* playerID);
    // Match index's animation (an index into mMatches).
    bool GetMatch(int index, cAnimAsset** asset, int* playerID) {
        return Get(mMatches[index], asset, playerID);
    }
    // Untagged entry index's animation (an index into mDefaults).
    bool GetDefault(int index, cAnimAsset** asset, int* playerID) {
        return Get(mDefaults[index], asset, playerID);
    }

    int GetCount() const { return mNumIDs; }
    int GetDefaultCount() const { return mNumDefaults; }

    int mNumIDs;             // 0x04
    int mNumDefaults;        // 0x08
    int mResolved;           // 0x0C
    cPlayerIDEntry* mIDs;    // 0x10
    int* mDefaults;          // 0x14 the entries with id 0
    int* mMatches;           // 0x18 the entries a choice found for the player's id
};

// Picks the player's own signature animation from its list when it has one, else one of the
// untagged ones, at random.
class ICommonPlayerID : public cChooser {
public:
    ICommonPlayerID();
    virtual ~ICommonPlayerID();
    virtual void Register();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context) { return 0; }
    virtual int ChooserSlot12(cChoice* choice, cChooseContext* context, int d) { return 0; }
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // Puts the entries tagged playerID in mMatches; returns how many.
    int FindMatches(int count, int playerID);
    // One of the count matches, at random.
    cAnimAsset* PickMatch(cTPScene* scene, int count);
    // One of the untagged entries at random, or any of the count when there are none.
    cAnimAsset* PickDefault(cTPScene* scene, int count);

    // "ICommonPlayerID".
    static const char* sName;
    // HashString(sName).
    static unsigned int sTypeId;

    cPlayerIDList mIDs;      // 0x04
};

// Animations by signature id, kept sorted by id, read from text: "name,id,name,id,...". The
// names are hashed, or read as numbers when the list is built with hashNames 0.
class cSignatureList : public cParsable {
public:
    cSignatureList(int hashNames);
    virtual void Parse(const char* text, int size);
    virtual ~cSignatureList();

    // Looks id up: true with *index at its entry, else false with *index where it would go.
    bool Search(signed char id, int* index);
    // Adds id with its name in order; an id already listed is left as it is.
    void Insert(unsigned char id, unsigned int name);
    // Finds each entry's animation among the records of typeId; names not found keep theirs.
    void Resolve(unsigned int typeId);
    // id's animation, or the first entry's when id is not listed.
    cAnimAsset* Get(unsigned char id);
    // Entry index's animation.
    cAnimAsset* GetAt(int index);

    signed char* mIDs;       // 0x04 in ascending order
    unsigned int* mNames;    // 0x08 one block holds all three arrays
    cAnimAsset** mAssets;    // 0x0C
    short mCount;            // 0x10
    short mCapacity;         // 0x12
    int mHashNames;          // 0x14
};

// The kinds of signature a cSignatureChooser picks by, in the order of its "sigtype" names.
enum {
    SIG_BATTING,
    SIG_PITCHING,
    SIG_FIELDING,
    SIG_HRTOFIRSTCELEBRATION,
    SIG_POWERSWING,
    SIG_BODYTYPE
};

// Picks the animation listed for the player's signature id of one kind (its batting stance,
// pitching motion, home run trot and so on), or the list's first one.
class cSignatureChooser : public cChooser {
public:
    cSignatureChooser();
    virtual ~cSignatureChooser();
    virtual void Register();
    virtual int ChooserSlot12(cChoice* choice, cChooseContext* context, int d) { return 0; }
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return 0x29505A6D; }
    virtual cTunables* Create();
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context);
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);
    // Entry index's animation.
    virtual cAnimAsset* GetAnim(int index) { return mList.GetAt(index); }

    // "cSignatureChooser".
    static const char* sName;

    int mType;               // 0x04 SIG_*
    cSignatureList mList;    // 0x08
    int mResolved;           // 0x20
};

#endif
