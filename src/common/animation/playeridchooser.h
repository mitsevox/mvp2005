// playeridchooser.h: the classes of EA's playeridchooser.cpp
// ("C:/mvp2004/source/common/animation/choosers/playeridchooser.cpp"): ICommonPlayerID, the
// chooser that picks a player's signature animation, and the list it reads. The header's path is
// ours; ICommonPlayerID is EA's name (its name string, whose hash is its type id); the list's
// name and every member name are ours.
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
    virtual const char* GetName() { return sName; }
    virtual unsigned int GetTypeId() { return sTypeId; }
    virtual cTunables* Create();
    virtual int ChooserSlot12() { return 0; }
    virtual int ChooserSlot13() { return 0; }
    virtual void Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);

    // Puts the entries tagged playerID in mMatches; returns how many.
    int FindMatches(int count, int playerID);
    // One of the count matches, at random.
    cAnimAsset* PickMatch(cScene* scene, int count);
    // One of the untagged entries at random, or any of the count when there are none.
    cAnimAsset* PickDefault(cScene* scene, int count);

    // "ICommonPlayerID".
    static const char* sName;
    // HashString(sName).
    static unsigned int sTypeId;

    cPlayerIDList mIDs;      // 0x04
};

#endif
