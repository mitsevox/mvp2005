// player.h: the classes defined in EA's player.cpp ("/mvp2004/source/common/ai/player/player.cpp",
// the asserts' __FILE__). This header's own name and path are not in the binary. In progress: so
// far the attribute modifiers that open the file and the animated body under cPlayer; cPlayer
// follows.
#ifndef PLAYER_H
#define PLAYER_H

#include "common/animation/animactor.h"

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
    int mOn;    // 0x00 the debug menu's on switch

    cAttributeModifier();

    virtual int IsActive() = 0;
    virtual int AdjustPitcherAttribute(int id, int value, int side);
    virtual int AdjustPlayerAttribute(int id, int value, int side);
    virtual int AdjustBatterAttribute(int id, int value, int side);
    virtual int Adjust(int slot, int value, int side) = 0;
    virtual int IsOn();

    void SetOn(int on);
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
    int mActive;             // 0x84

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
    int mActive;        // 0x08 the level is 1 to 3
    int mLevel;         // 0x0C 0 to 3
    int* mBoosts[4];    // 0x10 per level, NUM_ATTRS values each (set when a game starts)

    cAttributeBoost();
    virtual int IsActive() { return mActive; }
    virtual int Adjust(int slot, int value, int side);

    int Get(int slot);
    void Set(int slot, int value);
    int* Boosts();
};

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

// The animation number that means none: one past the last animation.
#define NO_ANIM 901

// The debug setting that makes every player play one chosen animation, and that animation's number.
extern int gForceAnim;
extern int gForcedAnim;

// A player's record of one animation: which animation (mAnim) and how it plays. In progress:
// only what Reset sets is known.
struct cPlayerAnim {
    void Reset();

    char mPad00[0x20];          // 0x00 unknown: not read by matched code
    unsigned int mNameHash;     // 0x20 HashString of the animation's name
    unsigned int mBits24 : 7;   // 0x24 unknown use: Reset clears it
    unsigned int : 25;
    int mInt28;                 // 0x28 unknown use: Reset clears it
    int mInt2C;                 // 0x2C unknown use: Reset clears it
    int mInt30;                 // 0x30 unknown use: Reset sets 72
    int mInt34;                 // 0x34 unknown use: Reset sets 200
    // 0x38 unknown use: Reset clears all three; the AI code reads mBits38b.
    unsigned int mBits38a : 9;
    unsigned int mBits38b : 3;
    unsigned int mBits38c : 20;
    unsigned int mAnim : 10;    // 0x3C the animation's number, NO_ANIM for none
    // 0x3C unknown use: Reset clears them.
    unsigned int mFlag3C0 : 1;
    unsigned int mFlag3C1 : 1;
    unsigned int mFlag3C2 : 1;
    unsigned int mFlag3C3 : 1;
    unsigned int mFlag3C4 : 1;
    unsigned int mFlag3C5 : 1;
    unsigned int mBits3C : 6;
    unsigned int : 10;
    // 0x40..0x70 unknown use: Reset clears them.
    int mInt40;
    int mInt44;
    int mInt48;
    int mInt4C;
    int mInt50;
    int mInt54;
    int mInt58;
    int mInt5C;
    int mInt60;
    int mInt64;
    int mInt68;
    int mInt6C;
    int mInt70;
};

// The scene: the game's state of play every player reads (batter's class; the scene header is not
// in this tree yet).
class cScene;

// The animated body every player is built on: the actor, two animation records and the scene the
// player is in. The class name is ours; cPlayer is its only subclass.
class cPlayerActor : public cAnimActor {
public:
    cPlayerActor(int kind, cScene* scene);

    // Clears the actor and both animation records.
    void Init();

    cPlayerAnim mAnim360;   // 0x360 unknown use: Init resets it
    cPlayerAnim mAnim3D4;   // 0x3D4 unknown use: Init resets it
    int mInt448;            // 0x448 unknown use: Init clears it
    cScene* mScene;         // 0x44C the scene the player is in
    int mInt450;            // 0x450 unknown use: Init clears it
    int mInt454;            // 0x454 unknown use: Init clears it
    int mSlot;              // 0x458 the player's slot (9 to 12 are the batter-runner and the
                            //       runners, per the runner code), -1 for none
    int mInt45C;            // 0x45C unknown use: Init sets -1
    int mInt460;            // 0x460 unknown use: Init sets -1
};

#endif
