// playerattributes.h: a player's ratings by number, and what changes them in a game. The code is in
// playerattributes.cpp (EA's name).
#ifndef PLAYERATTRIBUTES_H
#define PLAYERATTRIBUTES_H

class cTPScene;

// Returns the pitch group used by the batter and pitcher lookup tables.
int GetPitchGroup(int pitch);

// Maps the raw rating index onto the approach table's integer settings.
int Unk8024F59C(int rating);
int Unk8024F5CC(int rating);

// The 15 ratings a modifier can change, one per slot. Their order is EA's: the debug menu's
// option ids list them as HOME_<name> and AWAY_<name> in this order.
enum {
    ATTR_UNUSED,
    ATTR_CONTACT,
    ATTR_POWER,
    ATTR_BUNTING,
    ATTR_SPEED,
    ATTR_THROWSTR,
    ATTR_THROWACC,
    ATTR_FIELDING,
    ATTR_RANGE,
    ATTR_DURABILITY,
    ATTR_PLATEDISCIPLINE,
    ATTR_STEALAGGRESS,
    ATTR_BASERUNNING,
    ATTR_PITCHCONTROL,
    ATTR_PITCHERSTAMINA,
    NUM_ATTRS
};

// One team's value for each slot.
struct cAttributeSet {
    int mValue[NUM_ATTRS];

    void SetDefaults();
    void Clear();
};

// Changes a player's ratings as the game reads them from the database. A rating is looked up by
// its id in one of three groups (pitcher, player, batter ratings); each group's ids map onto the
// slots above, and ids with no slot are left alone. side is the team (0 or 1).
class cAttributeModifier {
public:
    bool mOn;   // 0x00 the debug menu's on switch

    cAttributeModifier();

    virtual int IsActive() = 0;
    virtual int AdjustPitcherAttribute(int id, int value, int side);
    virtual int AdjustPlayerAttribute(int id, int value, int side);
    virtual int AdjustBatterAttribute(int id, int value, int side);
    virtual int Adjust(int slot, int value, int side) = 0;
    virtual bool IsOn();

    void SetOn(bool on);
    int PitcherSlot(int id);
    int PlayerSlot(int id);
    int BatterSlot(int id);
    int ChangesPitcherAttribute(int id, int needOn);
    int ChangesPlayerAttribute(int id, int needOn);
    int ChangesBatterAttribute(int id, int needOn);
    void ModifyPitcherAttribute(int id, int* value, int side, int needOn);
    void ModifyPlayerAttribute(int id, int* value, int side, int needOn);
    void ModifyBatterAttribute(int id, int* value, int side, int needOn);
};

// The debug menu's per-team override: replaces a rating with the menu's value for its slot.
class cAttributeOverride : public cAttributeModifier {
public:
    cAttributeSet mSets[2];  // 0x08 home team, then away team
    int mUnk80;              // 0x80 unknown: no matched code reads it
    bool mActive;            // 0x84
    int mUnk88[2];           // 0x88 unknown: nothing reads them

    cAttributeOverride();
    virtual int IsActive() { return mActive; }
    virtual int Adjust(int slot, int value, int side);

    int Get(int slot, int side);
    void Set(int slot, int side, int value);
};

// Raises ratings in minor-league games: a fixed boost per slot, picked by the lower of the two
// teams' levels.
class cAttributeBoost : public cAttributeModifier {
public:
    bool mActive;       // 0x08 the level is 1 to 3
    int mLevel;         // 0x0C 0 to 3
    int* mBoosts[4];    // 0x10 per level, NUM_ATTRS values each (set when a game starts)

    cAttributeBoost();
    void StartGame(cTPScene* scene);
    virtual int IsActive() { return mActive; }
    virtual int Adjust(int slot, int value, int side);

    int Get(int slot);
    void Set(int slot, int value);
    int* Boosts();
};

// Debug menu: every fielder gets every dive in.
extern bool gEverybodyCanAlwaysDive;

// The menu's override and the minor-league boost the game applies.
extern cAttributeOverride gAttributeOverride;
extern cAttributeBoost gAttributeBoost;

// A team's own adjustment per slot (each team record holds one).
class cTeamAttributeModifier : public cAttributeModifier {
public:
    int mActive;            // 0x08
    int mUnkC;              // 0x0C unknown: no matched code reads it
    cAttributeSet mDeltas;  // 0x10

    cTeamAttributeModifier();
    virtual int IsActive() { return mActive; }
    virtual int Adjust(int slot, int value, int side);

    void Reset();
    void Set(int slot, int value);
};

#endif
