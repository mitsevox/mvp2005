// player.h: the classes defined in EA's player.cpp ("/mvp2004/source/common/ai/player/player.cpp",
// the asserts' __FILE__). This header's own name and path are not in the binary. In progress: so
// far the attribute modifiers that open the file and the animated body under cPlayer; cPlayer
// follows.
#ifndef PLAYER_H
#define PLAYER_H

#include <string.h>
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
    virtual ~cPlayerActor() {}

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
    char mPad464[0x1C];     // 0x464 unknown: not read by matched code
};

class cPlayer;

// The player's pitching part (its code is in EA's playerpitcher.cpp). In progress: only the
// player it belongs to is known.
class cPlayerPitcher {
public:
    cPlayerPitcher(cPlayer* player) : mPlayer(player) {}
    virtual ~cPlayerPitcher() {}

    int mInt00;             // 0x00 unknown use
    cPlayer* mPlayer;       // 0x04 the player it belongs to
    int mPitchingSignature; // 0x08 the pitching signature id when the scene does not fix one
    char mPad0C[0x48];      // 0x0C unknown: not read by matched code
};

class cRunnerWatch;

// One runner a player watches: the batter-runner or a runner on base, and the base it is
// running to.
struct cWatchedRunner {
    cWatchedRunner() { Reset(); }

    void SetWatch(cRunnerWatch* watch);
    void Reset();

    cRunnerWatch* mWatch;   // 0x00 the watch it belongs to
    int mState;             // 0x04 0 none, 1 watched, 2 reached mBaseReached
    cPlayer* mRunner;       // 0x08
    int mBase;              // 0x0C the base the runner is going to, 0 to 2; -1 for none
    int mBaseReached;       // 0x10 -1 for none
};

// The batter-runner and the runners on base (field slots 9 to 12) a fielder keeps track of.
class cRunnerWatch {
public:
    cRunnerWatch(cPlayer* player);
    virtual ~cRunnerWatch() {}

    void Reset();

    cPlayer* mPlayer;               // 0x00 the player watching
    int mActive;                    // 0x04
    cWatchedRunner mRunners[4];     // 0x08 slots 9 to 12
};

// The player's runner watch. In progress: 0x5C..0xA3 are not read by matched code.
class cPlayerRunnerWatch : public cRunnerWatch {
public:
    cPlayerRunnerWatch(cPlayer* player) : cRunnerWatch(player), mOwner(player) {}
    virtual ~cPlayerRunnerWatch() {}

    char mPad5C[0x48];      // 0x5C unknown: not read by matched code
    cPlayer* mOwner;        // 0xA4 the player it belongs to
};

// A part of the player at +0x580. In progress: only the player it belongs to is known.
class cPlayerPart580 {
public:
    cPlayerPart580(cPlayer* player) : mPlayer(player) {}
    virtual ~cPlayerPart580() {}

    cPlayer* mPlayer;       // 0x00 the player it belongs to
};

// The player's ratings as the game reads them, with the rating modifiers applied. The names are
// the animation lane's.
class cPlayerRatings {
public:
    cPlayerRatings(cPlayer* player) : mPlayer(player) {}

    // The player's rating number attribute with the rating modifiers applied (0x20: the
    // signature animation set's id).
    int Get(int attribute);

    cPlayer* mPlayer;       // 0x00 the player they belong to
};

// A part of the player at +0x58C. In progress: only the player it belongs to is known.
class cPlayerPart58C {
public:
    cPlayerPart58C(cPlayer* player) : mPlayer(player) {}
    virtual ~cPlayerPart58C() {}

    cPlayer* mPlayer;       // 0x00 the player it belongs to
    char mPad04[0x50];      // 0x04 unknown: not read by matched code
};

// One action in a player's list (its class is the animation object's: constructor 0x8027C654).
// The players share one pool of them. In progress: only the list links are known.
class cPlayerActionLink {
public:
    virtual ~cPlayerActionLink() {}

    class cPlayerAction* mNext;     // 0x00
    class cPlayerAction* mPrev;     // 0x04
};

class cPlayerAction : public cPlayerActionLink {
public:
    cPlayerAction();
    virtual ~cPlayerAction();

    int mInt0C;             // 0x0C unknown use: cleared when the pool is built
    char mPad10[0x32C];     // 0x10 unknown: not read by matched code
};

// EA library class the player's +0x5E4 part is built on (constructor 0x803785E4, outside the
// gameplay objects). In progress: its members are unknown.
class cLibNode {
public:
    cLibNode();
    virtual ~cLibNode();
    virtual void Slot2();

    int mInt00;             // 0x00 unknown use
    int mInt04;             // 0x04 unknown use
};

// The class the player's +0x5E4 part is (its code is outside the gameplay objects, 0x8034439C).
// In progress: what its slots do is unknown.
class cLibNodeUser : public cLibNode {
public:
    cLibNodeUser() {}
    virtual ~cLibNodeUser() {}
    virtual void Slot2();
    virtual void Slot3();
};

// What a choice is made for: the animation choosers ask it for the player (animation lane's
// name). In progress: only slot 1 is known.
class cChooseContext {
public:
    virtual cPlayer* GetPlayer() = 0;
};

// A record at +0x734 of the player, cleared when built. In progress: its use is unknown.
class cPlayerRecord734 {
public:
    cPlayerRecord734() {
        memset(mData, 0, sizeof(mData));
        mInt190 = 1;
    }
    virtual ~cPlayerRecord734() {}

    char mData[0x190];      // 0x000 unknown: cleared when built
    int mInt190;            // 0x190 unknown use: 1 when built
    int mInt194;            // 0x194 unknown use
};

// A part at +0xA0C of the player (constructor 0x8024EA50). In progress: its use is unknown.
class cPlayerPartA0C {
public:
    cPlayerPartA0C(cPlayer* player);
    virtual ~cPlayerPartA0C() {}

    char mPad00[0xA0];      // 0x00 unknown: two 0x4C-byte records
    cPlayer* mPlayer;       // 0xA0 the player it belongs to
};

// A player on the field, of any role: the batter, the fielders, the pitcher and the runners
// all build on it. In progress: the layout is read from the constructor (0x8023CB50); Init
// (0x8023CD70) also writes +0xB64..+0xB7B, which are not declared yet.
class cPlayer : public cPlayerActor,
                public cPlayerPitcher,
                public cPlayerRunnerWatch,
                public cPlayerPart580,
                public cPlayerRatings,
                public cPlayerPart58C,
                public cLibNodeUser,
                public cChooseContext {
public:
    cPlayer(cScene* scene, int int704, int int708, char byte70C);
    virtual ~cPlayer();

    // Resets the player for a new play; the constructor calls it.
    void Init();

    // Builds the action pool the players share, once.
    static void InitPool();

    static cPlayerAction* sActionPool;  // the pool, 80 actions; freed with the last player
    static cPlayerAction* sFreeActions; // the pool's unused actions, linked by mNext

    // Replaces the player's action list with actions (0 empties it); the list it drops goes to
    // 0x8024497C.
    void SetActions(cPlayerAction* actions, int keep);

    // The player's own signature id for celebrations, for the few players who have one
    // (0x8024D9A0); false for the rest.
    bool GetSpecialSignature(int* signature);
    // True for the fixed pitching signatures 17, 18, 24 and 30 (0x8024DCFC); the pitch chooser
    // then picks the stretch.
    static bool IsStretchSignature(int signature);
    // True in slots 15 and 16, or when the scene's +0x564 record holds 1 or 2 at +0x14
    // (0x8024D4C0); what those cases are is unknown.
    bool InSlot15Or16();

    virtual void Slot3();
    virtual cPlayer* GetPlayer() { return this; }

    char mPad5F4[0x24];         // 0x5F4 unknown: not read by matched code
    cLibNode* mNodes618[3];     // 0x618 unknown use: deleted with the player
    int mInt624;                // 0x624 unknown use
    int mInt628[6];             // 0x628 unknown use: cleared when built
    int mInt640[6];             // 0x640 unknown use: cleared when built
    int mInt658;                // 0x658 unknown use: cleared when built
    struct {
        int mInt0;              // 4 when built
        int mInt4;              // 4 when built
        int mInt8;              // 0 when built
    } mRec65C[6];               // 0x65C unknown use
    int mInt6A4[6];             // 0x6A4 unknown use: cleared when built
    char mPad6BC[0x18];         // 0x6BC unknown: not read by matched code
    float mFloat6D4[6];         // 0x6D4 unknown use
    int mInt6EC[6];             // 0x6EC unknown use: cleared when built
    int mInt704;                // 0x704 unknown use: constructor argument
    int mInt708;                // 0x708 unknown use: constructor argument; above 1, the
                                //       signature chooser skips the ratings
    char mByte70C;              // 0x70C unknown use: constructor argument
    char mPad70D[0xF];          // 0x70D unknown: not read by matched code
    int mAnimFlags;             // 0x71C bit 0x800: animation weight lists use their fixed index
    char mPad720[0x14];         // 0x720 unknown: not read by matched code
    cPlayerRecord734 mRecord734;        // 0x734
    char mPad8D0[0x64];         // 0x8D0 unknown: not read by matched code
    cPlayerAction* mActions;    // 0x934 the player's action list, empty when built
    char mPad938[0xD4];         // 0x938 unknown: not read by matched code
    cPlayerPartA0C mPartA0C;    // 0xA0C
    char mPadAB4[0x4];          // 0xAB4 unknown: not read by matched code
    cLibNode* mNodeAB8;         // 0xAB8 unknown use: deleted with the player
    char mPadABC[0x90];         // 0xABC unknown: not read by matched code
    int mFixedBattingSignature;  // 0xB4C the batting signature id when the scene's kind is 1
    int mFixedPitchingSignature; // 0xB50 the pitching signature id when the scene's kind is 1
    char mPadB54[0x4];          // 0xB54 unknown: not read by matched code
    int mIntB58;                // 0xB58 unknown use: cleared when built
    int mIntB5C;                // 0xB5C unknown use: cleared when built
    int mIntB60;                // 0xB60 unknown use: cleared when built
};

// How many players exist.
extern int gPlayerCount;

#endif
