// player.h: the classes defined in EA's player.cpp ("/mvp2004/source/common/ai/player/player.cpp",
// the asserts' __FILE__). This header's own name and path are not in the binary. In progress: so
// far the attribute modifiers that open the file and the animated body under cPlayer; cPlayer
// follows.
#ifndef PLAYER_H
#define PLAYER_H

#include <string.h>
#include "common/database/databasecolumns.h"
#include "common/ai/player/bodypart.h"
#include "common/animation/animactor.h"
#include "common/animation/animationnode.h"
#include "common/animation/animtimecache.h"
#include "common/animation/movementgoal.h"
#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/clamp.h"
#include "common/database/gametuning.h"
#include "gamelib/animlib/warpslots.h"
#include "gamelib/corelib/libnode.h"
#include "gamelib/tunables.h"
#include "common/render/native_render_resources.h"

// The runner slot associated with a base (0 is first, 3 is home).
int BaseToRunnerSlot(int base);

// The base a runner's field slot stands for: -1 for the batter (9), 0 to 3 for slots 10 to 13,
// else -1.
int RunnerSlotToBase(int slot);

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

// The pieces of a player's model that can be shown or hidden. The names are EA's: the model files
// call each piece G_<name>Shape. HAT_C, LEGS_C and TORSO_C are the old-time cuts, the _F ones are
// for heavy players, and MAJ is the maker's mark on a sleeve.
enum eModelPart {
    PART_LHD,
    PART_RHD,
    PART_HEAD,
    PART_HAIR,
    PART_HAIRLONG,
    PART_GGLF,
    PART_GGLL,
    PART_LEGSP,
    PART_LEGS_F,
    PART_LEGS_L,
    PART_LEGS_LF,
    PART_LEGS_C,
    PART_LEGS_CF,
    PART_SHOE,
    PART_LACES,
    PART_GLVF,
    PART_GLVC,
    PART_TORSO,
    PART_TORSO_F,
    PART_TORSO_C,
    PART_TORSO_M,
    PART_HAT,
    PART_HAT_C,
    PART_HATSHD,
    PART_BATTERSHIN,
    PART_CHSTP,
    PART_WRISTBS,
    PART_WRISTBL,
    PART_ELBOGH,
    PART_ELBOGS,
    PART_WRISTBLR,
    PART_WRISTBSR,
    PART_NBFA,
    PART_NBFF,
    PART_MAJAR,
    PART_MAJAL,
    PART_MAJBR,
    PART_MAJBL,
    PART_MAJMR,
    PART_MAJML,
    PART_HELM,
    PART_MASK,
    PART_SHIN,
    PART_HHLM,
    PART_HCAGE,
    PART_MASK_
};

// The head model's only piece that can be hidden.
enum { HEAD_PART_HAIR };

// The first of the heads that are not a real player's.
#define GENERIC_FACE 901

// The last created player's place among the bone profiles of cAssetSkeletonCache. A player's own column
// has 0 to 24 for a created player, one less than the place. From 26 on it is the place itself: a
// profile out of the file, which goes with one body type.
#define LAST_CREATED_BONE_PROFILE NUM_CREATED_PLAYERS

// The debug menu's "Override Player Head": every player wears one chosen head.
extern bool gOverrideHead;
extern int gOverrideHeadIndex;

// The debug menu's "Everybody Break Bat Cheat Player": every player has the break-bat cheat.
extern bool gEverybodyBreakBatCheatPlayer;
// The debug menu's "Everybody Power Hitter Cheat Player": every player has the power hitter cheat.
extern bool gEverybodyPowerHitterCheatPlayer;

// Nonzero while the game's debug features are on.
extern int gDebugEnabled;

// A head's skin tone, and whether it is modelled as it was in the 2004 game.
int GetHeadSkinTone(int head);
int GetHeadFace2004Style(int head);

// How the player wears their trousers.
enum eSocks {
    SOCKS_NORMAL,           // as long as goes with the build
    SOCKS_HIGH,             // the trousers of the picture legb
    SOCKS_LONG_TROUSERS
};

// How one player looks and who they are on the back of the shirt: read from the database when the
// player joins the game. The field names follow the database's columns.
struct cPlayerAppearance {
    void Reset();

    // Wipes the dirt and the torn cloth off the uniform.
    void ClearDirt()
    {
        mDirtLeftButt = 0;
        mDirtRightButt = 0;
        mDirtLeftQuad = 0;
        mDirtRightQuad = 0;
        mDirtLeftShin = 0;
        mDirtRightShin = 0;
        mDirtChest = 0;
        mRipBackLeft = 0;
        mRipBackRight = 0;
        mRipFrontLeft = 0;
        mRipFrontRight = 0;
    }

    char mLastName[0x20];       // 0x00 the name on the shirt
    unsigned int mNameHash;     // 0x20 HashString of the name
    unsigned int mJerseyNumber : 7; // 0x24
    unsigned int : 25;
    int mBats;                  // 0x28 0 right-handed, 1 left-handed, 2 both
    int mThrows;                // 0x2C 0 right-handed, 1 left-handed
    int mHeight;                // 0x30 inches
    int mWeight;                // 0x34 pounds
    unsigned int mCatcherMask : 1;      // 0x38 1: the helmet with a cage, not the plain mask
    unsigned int mHairStyle : 4;
    unsigned int mSkinTone : 4;
    unsigned int mHairColour : 3;
    unsigned int mFieldGloveColour : 3; //      one above the database's number
    unsigned int mBatColour : 4;
    unsigned int mFacialHair : 3;
    unsigned int mElbowGuard : 2;
    unsigned int mShinGuard : 2;
    unsigned int mWristband : 3;        //      which wrists have one, and which kind
    unsigned int mBits38_0 : 3;         //      unknown use: always 0
    unsigned int mFace : 10;            // 0x3C the head's number; GENERIC_FACE and up are nobody's
    unsigned int mFace2004Style : 1;    //      the head as it was in the 2004 game
    unsigned int mBodyType : 2;         //      1 average, 2 heavy
    eSocks mSocks : 2;
    unsigned int mBatGlove : 1;
    unsigned int mBoneProfile : 6;      //      the body's proportions
    unsigned int : 10;
    // 0x40 the places the uniform is dirty, then where it is torn. The names are the dirt
    // animation event's.
    int mDirtLeftButt;
    int mDirtRightButt;
    int mDirtLeftQuad;
    int mDirtRightQuad;
    int mDirtLeftShin;
    int mDirtRightShin;
    int mDirtChest;
    int mRipFrontLeft;
    int mRipFrontRight;
    int mRipBackLeft;
    int mRipBackRight;
    int mIsMinorLeague;         // 0x6C the uniform is of a minor league club
    int mOldUniform;            // 0x70 the team's uniform is from 2003 or earlier
};

// The scene: the game's state of play every player reads (batter's class; the scene header is not
// in this tree yet).
class cBallActor;
class cTPScene;
class cGameEvent;
class cCatchGoal;
class cActorModelPart;
class cActorRenderClient;
struct cPlayerChoice628;
struct AssetTextureKey;
class GeomSkeleton;
class GeomIntersection;
struct GeomIntersectionList;
namespace EAGL { struct Transform; }
namespace EAGLAnim { class Skeleton; }
class cPresentationView;
struct AssetTextureCacheRecord;

// The ways a player can be hurt. The names without a number are those of the debug menu's "Trigger
// Injury" page, which switches each one on. The numbered ones have no switch there: they are the
// other places a ball can hit a pitcher or a batter.
enum eInjury {
    INJURY_BASE_RUNNING,
    INJURY_FEETFIRST_SLIDING,
    INJURY_HEADFIRST_SLIDING,
    INJURY_DOUBLEPLAY_THROW,
    INJURY_PITCHER_STAMINA,
    INJURY_PITCHER_THROW,
    INJURY_PITCHER_COMEBACKER,
    INJURY_PITCHER_COMEBACKER_7,
    INJURY_PITCHER_COMEBACKER_8,
    INJURY_PITCHER_COMEBACKER_9,
    INJURY_PITCHER_COMEBACKER_10,
    INJURY_PITCHER_COMEBACKER_11,
    INJURY_BATTER_PITCHER_BRAWL,
    INJURY_DIVE_CATCH,
    INJURY_FIELDER_NEARWALL,
    INJURY_FIELDER_NEARDUGOUT,
    INJURY_HOME_TAG,
    INJURY_WALL_CATCH,
    INJURY_BATTER_HITBYPITCH,
    INJURY_BATTER_HITBYPITCH_19,
    INJURY_BATTER_HITBYPITCH_20,
    INJURY_BATTER_HITBYPITCH_21,
    INJURY_BATTER_HITBYPITCH_22,
    INJURY_BATTER_HITBYPITCH_23,
    INJURY_BATTER_HITBYPITCH_24,
    INJURY_BATTER_HITBYPITCH_25,
    INJURY_BATTER_HITBYFOULBALL,
    NUM_INJURIES
};

// The debug switch that makes every injury roll succeed, and the one for each kind.
extern int gForceInjuries;
extern bool gForceInjury[NUM_INJURIES];

// The injuries each event can cause, up to ten each: the minor ones and the major ones.
extern int gMinorInjuries[NUM_INJURIES][10];
extern int gMajorInjuries[NUM_INJURIES][10];

// The settings for injuries, all shared: the record itself holds nothing. How often one is major
// and how often a major one means a long absence, in percent; for each injury, the days it keeps
// a player out and its weight in the draw; and how likely each event is to cause one, in percent,
// before the player's durability is counted.
class cPlayerInjuryTuning {
public:
    cPlayerInjuryTuning();
    virtual ~cPlayerInjuryTuning() {}

    float GetMajorChance() { return sMajorChance; }
    float GetLongAbsenceChance() { return sLongAbsenceChance; }
    int GetMinDays(int injury) { return sMinDays[injury]; }
    int GetMaxDays(int injury) { return sMaxDays[injury]; }
    int GetLongMinDays(int injury) { return sLongMinDays[injury]; }
    int GetLongMaxDays(int injury) { return sLongMaxDays[injury]; }
    float GetWeight(int injury) { return sWeights[injury]; }
    float GetBaseRunning() { return sBaseRunning; }
    float GetFeetFirstSliding() { return sFeetFirstSliding; }
    float GetHeadFirstSliding() { return sHeadFirstSliding; }
    float GetDoublePlayThrow() { return sDoublePlayThrow; }
    float GetPitcherStamina() { return sPitcherStamina; }
    float GetPitcherThrow() { return sPitcherThrow; }
    float GetComebackerHead() { return sComebackerHead; }
    float GetComebackerBody() { return sComebackerBody; }
    float GetComebackerLimbs() { return sComebackerLimbs; }
    float GetDiveCatch() { return sDiveCatch; }
    float GetHomeTag() { return sHomeTag; }
    float GetWallCatch() { return sWallCatch; }
    float GetHitByPitch() { return sHitByPitch; }
    float GetBrawl() { return sBrawl; }
    float GetHitByFoulBall() { return sHitByFoulBall; }

    static float sMajorChance;
    static float sLongAbsenceChance;
    static int sMinDays[50];
    static int sMaxDays[50];
    static int sLongMinDays[50];
    static int sLongMaxDays[50];
    static float sWeights[50];
    static float sBaseRunning;
    static float sFeetFirstSliding;
    static float sHeadFirstSliding;
    static float sDoublePlayThrow;
    static float sPitcherStamina;
    static float sPitcherThrow;
    static float sComebackerHead;
    static float sComebackerBody;
    static float sComebackerLimbs;
    static float sDiveCatch;
    static float sNearWall;
    static float sNearDugout;
    static float sHomeTag;
    static float sWallCatch;
    static float sHitByPitch;
    static float sBrawl;
    static float sHitByFoulBall;
};

// The shared model-scale settings. In progress: instance fields are unknown.
class cPlayerModelScaleTuning {
public:
    cPlayerModelScaleTuning() {}
    virtual ~cPlayerModelScaleTuning() {}

    static float sReferenceSizeFeet;
};

// The animated body every player is built on: the actor, two animation records and the scene the
// player is in. The class name is ours; cPlayer is its only subclass.
class cPlayerActor : public cAnimActor {
public:
    cPlayerActor(int kind, cTPScene* scene);
    virtual ~cPlayerActor() {}

    virtual void Unk8023F298() = 0;
    // Describes how the player looks in a field slot (-1: the slot last drawn), so the matching
    // model and textures can be found.
    virtual void FillTextureKey(AssetTextureKey* key, int slot) = 0;
    // The detail level of the choice a track is showing, 4 when it shows none; -1 asks for the
    // player's own.
    virtual int GetShownLevel(int track) = 0;
    // Asks for a track's model at a detail level.
    virtual void ShowModel(int track, int level) = 0;

    // Clears the actor and both appearance records.
    void Init();

    int GetSlot() const { return mSlot; }

    cPlayerAppearance mAppearance;      // 0x360 how the player looks now
    cPlayerAppearance mShownAppearance; // 0x3D4 how the player looked in the pose being shown: a
                                        //       replay shows the dirt as it was
    int mIsNearMound;       // 0x448 the player last made ready was near the mound
    cTPScene* mScene;       // 0x44C the scene the player is in
    cBallActor* mHeldBall;  // 0x450 the ball in the player's hand, or 0
    cBallActor* mShownBall; // 0x454 the ball drawn in their hand, or 0
    int mSlot;              // 0x458 the player's slot (9 to 12 are the batter-runner and the
                            //       runners, per the runner code), -1 for none
    int mShownSlot;         // 0x45C the field slot of the pose shown last, -1 before the first
    int mInt460;            // 0x460 the position they play in the field, -1 for none
};

class cPlayer;

// The settings for how the fielders play the ball, all shared. In progress: only fifteen of its
// values have a known use; the others are named by address.
class cPlayerFieldingTuning {
public:
    cPlayerFieldingTuning() {}
    virtual ~cPlayerFieldingTuning() {}

    float GetAssistTimeScale() { return sAssistTimeScale; }
    float GetStickAimCosine() { return sStickAimCosine; }
    // How near a base, squared in inches, a fielder with the ball has to be to run to it.
    float GetRunToBaseDistanceSquared() { return sRunToBaseFeet * 144.0f * sRunToBaseFeet; }
    float GetPlayTimeLimit() { return sPlayTimeLimit; }
    float GetRelayFeet() { return sRelayFeet; }
    float GetWindDownLeast() { return sWindDownLeast; }
    float GetWindDownMost() { return sWindDownMost; }
    float GetReturnWaitScale() { return sReturnWaitScale; }
    float GetGivenInfieldFeet() { return sGivenInfieldFeet; }
    float GetGivenShallowFeet() { return sGivenShallowFeet; }
    float GetGivenShallowTime() { return sGivenShallowTime; }
    float GetInfieldFeet() { return sInfieldFeet; }
    float GetShallowFeet() { return sShallowFeet; }
    float GetShallowTime() { return sShallowTime; }
    // These four are in inches, as positions are.
    float GetThrowTargetHeight() { return sThrowTargetFeet * 12.0f; }
    float GetReachHeight() { return sReachFeet * 12.0f; }
    float GetSecondCatchHeight() { return sSecondCatchFeet * 12.0f; }
    float GetReturnExtraHeight() { return sReturnExtraFeet * 12.0f; }
    float GetRelayMinimumDistance() { return sRelayMinimumFeet * 12.0f; }

    static float sReturnExtraFeet;
    static float sThrowTargetFeet;
    static float sUnkD564;
    static float sReachFeet;
    static float sSecondCatchFeet;
    static float sUnkD570;
    static float sAssistTimeScale;
    static float sUnkD578;
    static float sUnkD57C;
    static float sUnkD580;
    static float sUnkD584;
    static float sUnkD588;
    static float sUnkD58C;
    static float sUnkD590;
    static float sUnkD594;
    static float sUnkD598;
    static float sUnkD59C;
    static float sUnkD5A0;
    static float sUnkD5A4;
    static float sUnkD5A8;
    static float sRunToBaseFeet;
    static float sStickAimCosine;
    static float sUnkD5B4;
    static float sPlayTimeLimit;
    static float sWindDownLeast;    // the seconds picked when a play winds down, from this
    static float sWindDownMost;     // to this
    static float sReturnWaitScale;  // stretches the wait before a fielder walks back
    static float sUnkD5C8;
    static float sUnkD5CC;
    static float sGivenInfieldFeet;  // how deep a ball counts as hit, for a point that is given
    static float sGivenShallowFeet;
    static float sGivenShallowTime;
    static float sInfieldFeet;       // the same for the spot worked out for the ball
    static float sShallowFeet;
    static float sShallowTime;
    static float sUnkD5E8;
    static float sRelayMinimumFeet;
    static float sUnkD5F0;
    static float sRelayFeet;
};

// The settings for how soon a fielder reacts to a batted ball, all shared. A fielding rating picks
// one of four bands, the odds for that band pick another, and that one picks the delay.
class cPlayerRatingThresholdTuning {
public:
    cPlayerRatingThresholdTuning() {}
    virtual ~cPlayerRatingThresholdTuning() {}

    const float* GetOdds(int band) { return sOdds[band]; }
    const float* GetDelays() { return sDelays; }
    const float* GetAlternateDelays() { return sAlternateDelays; }
    const float* GetBandLimits() { return sBandLimits; }
    float GetPassingBallBonus() { return sPassingBallBonus; }
    float GetSlowBallBonus() { return sSlowBallBonus; }
    float GetFastBallBonus() { return sFastBallBonus; }

    static float sOdds[4][4];
    static float sAlternateDelays[4];
    static float sDelays[4];
    static float sBandLimits[4];
    static float sPassingBallBonus;
    static float sSlowBallBonus;
    static float sFastBallBonus;
};

// The settings for what a fielder's rating is worth on a ball they can reach, all shared: the
// chances, in percent, that they tip, drop or bobble it, or dive for it, by rating band.
class cPlayerAttributeBlendTuning {
public:
    cPlayerAttributeBlendTuning() {}
    virtual ~cPlayerAttributeBlendTuning() {}

    const float* GetBandLimits() { return sBandLimits; }
    float GetTipChance(int band, int catchKind) { return sTipChances[band][catchKind]; }
    float GetEasyTipChance(int band, int catchKind) { return sEasyTipChances[band][catchKind]; }
    float GetDropChance(int band) { return sMisplayChances[band][0]; }
    float GetBobbleChance(int band) { return sMisplayChances[band][1]; }
    float GetDiveChance(int band) { return sDiveChances[band]; }

    static float sBandLimits[4];
    static float sTipChances[4][5];
    static float sEasyTipChances[4][5];
    static float sMisplayChances[4][2];
    static float sDiveChances[4];
};

// The player initializer constructs this record with the table at 0x80660F50.
class cPlayerTuningUnkCCF0 {
public:
    cPlayerTuningUnkCCF0();
    virtual ~cPlayerTuningUnkCCF0() {}

    // Nothing reads any of these.
    static float sUnkD790;
    static float sUnkD794;
    static float sUnkD798;
    static float sUnkD79C;
    static float sUnkD7A0;
    static float sUnkD7A4;
    static float sUnkD7A8[4];
    static float sUnkD7B8[4];
    static float sUnkD7C8[4];
};

// The settings object consulted before reading the throw-rating band and scale tables.
class cPlayerThrowRatingTuning {
public:
    cPlayerThrowRatingTuning();
    virtual ~cPlayerThrowRatingTuning() {}

    const float* GetBandLimits() { return sBandLimits; }
    const float* GetScales() { return sScales; }

    static float sBandLimits[4];
    static float sScales[4];
};

// The player initializer constructs this adjustment record with the table at 0x80660F20.
class cPlayerTuningUnkCCF8 {
public:
    cPlayerTuningUnkCCF8();
    virtual ~cPlayerTuningUnkCCF8() {}

    const float* GetBandLimits() { return sBandLimits; }
    const float* GetPickoffChances() { return sPickoffChances; }

    static float sBandLimits[4];
    static float sPickoffChances[4];
};

// The jobs a team's pitchers have, numbered on from the nine fielding positions and the rest of the
// line-up.
enum ePitcherRole {
    PITCHERROLE_STARTER = 15,
    PITCHERROLE_MIDDLE_RELIEF,
    PITCHERROLE_LONG_RELIEF,
    PITCHERROLE_SETUP,
    PITCHERROLE_CLOSER,
    PITCHERROLE_NONE = 0xFF
};

// How well a pitcher is throwing today.
enum ePitchForm {
    PITCHFORM_OFF,
    PITCHFORM_NORMAL,
    PITCHFORM_SHARP
};

// The player's pitching part (its code is in EA's playerpitcher.cpp): their stamina, how warm they
// are, and the ratings of their pitches.
class cPlayerPitcher {
public:
    cPlayerPitcher(cPlayer* player) : mPlayer(player) {}
    virtual ~cPlayerPitcher() {}

    // Clears the pitching state; Init calls it (0x80252D38).
    void Reset();

    // The job the team's roster gives this pitcher, or none when it gives none.
    int GetRole(int none);

    void SetReferencePlayer(const cPlayer* player);
    bool HasPitchProfile() const;
    // The stamina used by the pitcher's injury and pitch-selection checks.
    float GetEffectiveStamina();
    void RefreshStaminaFraction();
    void AdvanceCounter38();
    void Unk802526D4();
    void Unk80252A90();
    void Unk802526D8();
    void SetMoundVisitBoost(float boost);
    void LimitSavedStamina();
    void RefreshStamina();
    void SetPitching(int pitching);
    void RefreshEntryLead();
    void SetStaminaFraction(float fraction);
    void Tire(float amount);
    void StartEntry();
    void WarmUp(int pitches, int free);
    float GetWarmth();
    int IsRightHanded();
    bool IsPitching() { return mIsPitching; }
    int GetCurrentRole() { return mRole; }

    int mForm;              // 0x00 how well they throw today, one of ePitchForm
    cPlayer* mPlayer;       // 0x04 the player it belongs to
    int mPitchingSignature; // 0x08 the pitching signature id when the scene does not fix one;
                            //      0 after Reset
    float mPitchControl[5];  // 0x0C the control rating of each pitch, from the fastball
    float mPickoff;          // 0x20 the pickoff rating, 0 to 1
    float mStamina;          // 0x24 the stamina left, in rating points
    float mStaminaFraction;  // 0x28 the same as a fraction of the stamina rating
    float mMoundVisitBoost;  // 0x2C what a mound visit adds to the fraction
    int mWarmUpPitches;     // 0x30 pitches thrown to warm up, less those cooled off since
    int mBullpenPitches;    // 0x34 every pitch thrown in the bullpen
    int mInt38;             // 0x38 counts up in AdvanceCounter38; each one is worth five warm-up
                            //      pitches
    int mEntryInning;       // 0x3C the inning the pitcher came in; -1 before
    int mEntryLead;         // 0x40 the runs their team was ahead by when they started the play
    unsigned int mIsPitching : 1;   // 0x44 SetPitching's flag
    unsigned int mFlag44_1 : 1;     //      the mound visit boost is new
    unsigned int mFlag44_2 : 1;     //      warm enough whatever the counts say
    unsigned int mBits44_3 : 29;    //      unknown: not read by matched code
    int mRole;              // 0x48 the pitcher's job in the bullpen, a starter when they have none
    int mRoleOrNone;        // 0x4C the same, 0xFF when they have none
    int mInt50;             // 0x50 unknown use: 0 after Reset
};



class cRunnerWatch;

// What let a runner move up: the fielder's error, the pitcher's wild pitch or the catcher's passed
// ball.
enum eMisplay {
    MISPLAY_NONE,
    MISPLAY_ERROR,
    MISPLAY_WILD_PITCH,
    MISPLAY_PASSED_BALL
};

// One runner a player watches: the batter-runner or a runner on base, and the base it is
// running to.
struct cWatchedRunner {
    cWatchedRunner() { Reset(); }

    // The watch this record belongs to (0x8024FCF8).
    void SetWatch(cRunnerWatch* watch);

    // No runner and no base (0x8024FD00).
    void Reset();

    // Watches runner going to base; a base above 2 is ignored (0x8024FD1C).
    void Watch(cPlayer* runner, int base);

    // The runner has reached base (0x8024FE3C).
    void Reached(int base);

    // Follows the runner for a frame and returns mState (0x8024FD38).
    int Update(int stopped);

    void ChargeMisplay(int misplay);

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

    // Inactive, with every watched runner cleared (0x8024F7C8).
    void Reset();

    // Follows every runner for a frame, and is done when none of them is left (0x8024FBEC).
    void Unk8024FBEC(int stopped);

    // Starts watching for a misplay whose runners may be on their way already (0x8024F930).
    void WatchRunners(int misplay, int droppedStrike);

    // Clears the watch; its argument is unused (0x8024FC74).
    void Unk8024FC74(int unused);

    // Calls ChargeMisplay(mActive) on the first record in state 2 (reached), then clears the
    // watch (0x8024FC94).
    void Unk8024FC94();

    // When inactive: calls RecordBatterTarget on the batter's AI's +0xE0, then hands over to
    // Unk8024FAE0 when the batter's AI's +0xF8 is set; otherwise watches the runner in slot
    // (going to the base its slot stands for when mode is 1, else to its mTargetBase), clears
    // the other records and stores active in mActive (0x8024F810).
    void Unk8024F810(int active, int unused, int slot, int mode);

    // When inactive: calls RecordBatterTarget on the batter's AI's +0xE0, then watches each runner
    // whose +0x58C part's IsLiveRunner returns 1 (going to its mTargetBase, or to Unk80255028
    // when the part's +0x08 is 0), storing active in mActive; clears the other records
    // (0x8024FAE0).
    void Unk8024FAE0(int active);

    cPlayer* mPlayer;               // 0x00 the player watching
    int mActive;                    // 0x04 the misplay it is for, one of eMisplay; 0 when off
    cWatchedRunner mRunners[4];     // 0x08 slots 9 to 12
};

// The player's runner watch. In progress: the use of its own fields is unknown.
class cPlayerRunnerWatch : public cRunnerWatch {
public:
    cPlayerRunnerWatch(cPlayer* player) : cRunnerWatch(player), mOwner(player) {}
    virtual ~cPlayerRunnerWatch() {}

    // Clears the watch and its own state; Init calls it (0x8024FFC0).
    void Reset();

    // Sets +0x74; Reset goes through it.
    void SetFloat74(float v) { mFloat74 = v; }
    void SetFloat90(float v) { mFloat90 = v; }
    float GetThrowAccuracy() const { return mThrowAccuracy; }
    float GetFielding() const { return mFielding; }
    int GetUnk94() const { return mInt94; }
    bool HasUnk94() const { return mInt94 != -1; }

    // Unknown; sets +0x80 to 0, +0x84 to -1 and +0x88 to 0. Reset calls it before its last
    // store (0x80250244).
    void Unk80250244();

    void RefreshRunnerRatings();
    void ResetSelection();
    bool IsSelectionWindowOpen();
    void SetTimedSlot(int slot);
    void StartEmptySlotWindow();
    int GetTimedSlot();
    bool HasEmptySlotWindow();
    float GetHardestThrowSpeed(float distance, float speed);
    float GetSoftestThrowSpeed(float distance, float speed);
    float GetThrowSpeed(float meter, float distance, float speed);
    int GetPivotSide();
    void SetUnk9C(int value);
    void NotifyFieldingEvent();

    void SetThrowSpeed(float speed) { mThrowSpeed = speed; }
    float GetThrowStrength() const { return mThrowStrength; }

    float mThrowAccuracy;   // 0x5C the player's fielding ratings, 0 to 1
    float mThrowStrength;   // 0x60
    float mThrowSpeed;      // 0x64 of the throw being made, inches a second
    float mFielding;        // 0x68
    float mRange;           // 0x6C
    int mInt70;             // 0x70 unknown use: 0 after Reset
    float mFloat74;         // 0x74 unknown use: 0 after Reset
    int mInt78;             // 0x78 unknown use: 0 after Reset
    int mInt7C;             // 0x7C unknown use: 0 after Reset
    float mFloat80;         // 0x80 unknown use: 0 after Reset
    int mInt84;             // 0x84 unknown use: -1 after Reset
    int mInt88;             // 0x88 unknown use: 0 after Reset
    float mFloat8C;         // 0x8C unknown use: 0 after Reset
    float mFloat90;         // 0x90 unknown use: 0 when the cutoff throw is over
    int mInt94;             // 0x94 unknown use: -1 after Reset
    int mInt98;             // 0x98 unknown use
    int mInt9C;             // 0x9C unknown use: -1 after Reset
    float mFloatA0;         // 0xA0 unknown use: 0 after Reset
    cPlayer* mOwner;        // 0xA4 the player it belongs to
};

// A part of the player at +0x580: tells the game's listeners what to credit the player with in the
// statistics.
class cPlayerStatistics {
public:
    cPlayerStatistics(cPlayer* player) : mPlayer(player) {}
    virtual ~cPlayerStatistics() {}

    void CreditFieldingChance();
    void CreditPutOut(cPlayer* runner);
    void CreditAssist(cPlayer* runner, cPlayer* fielder);
    void ChargeError(cPlayer* runner);
    void ChargeWildPitch(cPlayer* runner);
    void ChargePassedBall(cPlayer* runner);

    cPlayer* mPlayer;       // 0x00 the player it belongs to
};

// The columns of a pitcher's row that describe one of their pitches, and the pitch's place there.
struct cPitchColumns {
    int mType; // -1 for the fastball, which has none
    int mControl;
    int mMovement;
    int mVelocity;
    int mDescription;
    int mIndex;
};

// The player's ratings as the game reads them, with the rating modifiers applied. The names are
// the animation lane's.
class cPlayerRatings {
public:
    cPlayerRatings(cPlayer* player) : mPlayer(player) {}

    // The player's rating number attribute with the rating modifiers applied (0x20: the
    // signature animation set's id).
    int Get(int attribute);
    float GetNormalized(int attribute);
    // The same for a pitching rating, and for a batting rating against a left- or right-handed
    // pitcher.
    int GetPitcherRating(int attribute);
    float GetPitcherNormalized(int attribute);
    int GetBatterRating(int attribute, int hand);
    float GetBatterNormalized(int attribute, int hand);
    int FindPitch(const int* index, const int* type, cPitchColumns* pitch);
    char* CopyRosterName(int part, char* output);
    float GetBatterRecordFloat(int category);
    float GetPitcherRecordFloat(int category);

    int Unk80253DB0(int category, int split);
    int Unk80253DF4(int category, int split);
    float Unk80253E38(int category, int split);
    int Unk80253E7C(int category, int group, int split);
    float Unk80253EC4(int category, int group, int split);
    int Unk80253F0C(int category, int group, int split);
    float Unk80253F54(int category, int group, int split);
    int Unk80253F9C(int category);
    int Unk80253FDC(int category);
    float Unk8025401C(int category);
    int Unk8025405C(int category, int group);
    float Unk802540A0(int category, int group);
    int Unk802540E4(int category, int group);
    float Unk80254128(int category, int group);

    cPlayer* mPlayer;       // 0x00 the player they belong to
};

// Blown-call settings. The six floats register under "BaseUmpire" at 0x801C0378.
// The retail name query at 0x801C1934 identifies the class. In progress:
// the field layout is used here through existing instances.
class cBlownCallTunables : public cTunables {
public:
    cBlownCallTunables();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    // Lookup hook slot. The full argument list is unresolved.
    virtual void Slot8(unsigned int nameHash);
    float GetBaseProbability(int base);

    float mTimeWindowSecs;   // 0x04 "TimeWindowSecs", subtracted from a stored time
    float mTagProbability;   // 0x08
    float mFirstBaseProbability; // 0x0C
    float mSecondBaseProbability; // 0x10
    float mThirdBaseProbability;  // 0x14
    float mHomeProbability;  // 0x18
};

// Finds the blown-call tuning record by its type and name hashes.
cBlownCallTunables* GetBlownCallTunables();

// The player as a base runner: where they are going, whether they are safe, and the umpire's calls
// on them that are still to come.
//
// The umpire can blow a call. The call is right in the end, but comes late: the time it is due is
// kept, and the runner is only made safe, tagged or out when it has passed.
class cPlayerPart58C {
public:
    cPlayerPart58C(cPlayer* player) : mPlayer(player) {}
    virtual ~cPlayerPart58C() {}

    // Clears the part; Init calls it (0x802546E4).
    void Reset();

    // Whether the runner is in the play: not off the bases, and for the batter, on their way to
    // first.
    int IsLiveRunner();

    // Unknown; returns what 0x80258740 returns for the AI manager's +0x3B4 (0x80255028).
    int Unk80255028();

    int GetNextBase(bool fromSlot);
    int IsDoneRunning();
    int IsBatterAnimationAtHome();
    int CanTrackBase();
    bool Unk80254B60();
    int CanStillBeOut();
    int CanBeChased();
    int HasRunnerAheadForBase(int base);
    void Unk80255058();
    void ClearRunTimers();
    void SetMoveId(int move);
    void RefreshRunScale();
    void SetRunScale(float scale) { mFloat4C = scale; }
    void SaveCurrentBase(bool enabled);
    // Changes the running bit and refreshes the batting runner's recorded status.
    void SetRunningFlag(int enabled);
    // Sets the base the runner has to touch before moving on, -1 once they have.
    void SetTagUpBase(int base);
    int GetForceBase(int beforeContact);
    void SetTimedRunAction(float delay);
    float GetLateSafePlayTime();
    float GetLateTagPlayTime();
    float GetLateOutPlayTime();

    // Marks the runner safe on the base they are at, or no longer safe.
    void SetSafe(bool safe);
    // The three calls the umpire can be late with: set or cleared by the first of each pair, and
    // made by the second when their time comes.
    void SetLateSafeCall(int pending, int base);
    void UpdateLateSafeCall();
    void SetLateTagCall(int pending);
    void UpdateLateTagCall();
    void SetLateOutCall(int pending, int base, cPlayer* fielder);
    void UpdateLateOutCall();

    // The base the player's slot stands for (RunnerSlotToBase). An inline, defined in
    // playerpitcher.cpp after the part's Reset; pooled copy 0x8035E318.
    int Unk8035E318();
    // Whether the runner is making for a base past the one their slot stands for.
    bool IsPastSlotBase() {
        int base = mInt30;
        return base > Unk8035E318();
    }

    // Makes base the one the runner goes for, unless a runner ahead has it; update passes the
    // change on when it is a new base.
    void SetTargetBase(int base, int update);
    void RaiseReachedBase(int base, int oldBase);

    bool HasScored() { return mInt44 == 1; }
    bool IsOut() { return mInt44 == 2; }
    // What the umpires read and set.
    int GetInt3C() { return mInt3C; }
    void SetInt3C(int value) { mInt3C = value; }
    void SetInt40(int value) { mInt40 = value; }
    void SetTargetBase(int base) { mTargetBase = base; }
    int GetLateSafeBase() { return mLateSafeBase; }
    float GetLateSafeTime() { return mLateSafeTime; }
    float GetLateOutTime() { return mLateOutTime; }
    // Whether a wrong call on the runner is still to be put right.
    int HasLateCall() {
        return mLateOutTime != 0.0f || mLateSafeTime != 0.0f || mLateTagTime != 0.0f;
    }
    bool GetFlag04_2() { return mFlag04_2; }
    bool GetFlag04_3() { return mFlag04_3; }
    int GetTargetBase() { return mTargetBase; }
    // Whether the runner is bound for the base they already have.
    bool IsStaying() { return mInt30 == mTargetBase; }
    bool IsSafe() { return mSafeTime != 0.0f; }
    int GetInt40() { return mInt40; }
    int GetInt30() { return mInt30; }
    void SetFlag04_1(int value) { mFlag04_1 = value; }
    void SetFlag04_3(int value) { mFlag04_3 = value; }

    cPlayer* mPlayer;       // 0x00 the player it belongs to
    unsigned int mFlag04_0 : 1;     // 0x04 unknown use: 0 after Reset
    unsigned int mFlag04_1 : 1;     //      unknown use: 0 after Reset
    unsigned int mFlag04_2 : 1;     //      unknown use: 0 after Reset
    unsigned int mFlag04_3 : 1;     //      set on a runner caught in a rundown; other uses unknown
    unsigned int mBits04_4 : 28;    //      unknown: not read by matched code
    float mSafeTime;        // 0x08 when the runner became safe on a base, 0 while they are not
    float mLateSafeTime;    // 0x0C when a late safe call is due, 0 for none
    int mLateSafeBase;      // 0x10 the base it is about, -1 for none
    float mLateTagTime;     // 0x14 when a late tag call is due, 0 for none
    float mLateOutTime;     // 0x18 when a late out call is due, 0 for none
    int mLateOutBase;       // 0x1C the base it is about, -1 for none
    cPlayer* mLateOutFielder; // 0x20 the fielder it is credited to
    int mCallBlown;         // 0x24 1 once a call on this runner is late: one a play
    int mInt5B4;            // 0x28 (player +0x5B4) unknown use: 26 after Reset
    int mInt2C;             // 0x2C unknown use: -1 after Reset
    int mInt30;             // 0x30 unknown use: -1 after Reset
    int mTagUpBase;         // 0x34 the base the runner must touch before moving on, -1 for none
    int mTargetBase;        // 0x38 the base the runner watch passes to Watch; -1 after Reset
    int mInt3C;             // 0x3C the base the runner is on, or -1
    int mInt40;             // 0x40 the base the umpires have given the runner, or -1
    int mInt44;             // 0x44 1 when the runner has scored, 2 when they are out
    float mFloat48;         // 0x48 unknown use: 0 after Reset
    float mFloat4C;         // 0x4C the speed rating of this player, 0 to 1; 1 after Reset
    cBlownCallTunables* mTunables50; // 0x50 blown-call settings looked up on Reset
};

extern "C" {
void SetRunnerTargetBaseAndNotify(cPlayerPart58C* movement, int base, int update);
}

class cActionGoalUnk2;
class cActionGoalUnk5;
class cCatchGoal;
class cMoveGoal;
class cUserPickupBallGoal;

// What an action of kind 5 works from: a throw. In progress: only what the runner AI reads.
struct cPlayerAction5Data {
    char mPad0[0x10];       // 0x00 layout unknown
    COORD3 mTarget;         // 0x10 where the ball is thrown to
    char mPad1C[0xC];       // 0x1C layout unknown
    int mUnk28;             // 0x28 nonzero when mTarget is set
    char mPad2C[0x20];      // 0x2C layout unknown
    cPlayer* mReceiver;     // 0x4C who the throw is for
    COORD3 GetTarget() const { return mTarget; }
};

// One action in a player's list (its class is the animation object's: constructor 0x8027C654).
// The players share one pool of them. In progress: the links and action header are known.
class cPlayerActionLink {
public:
    cPlayerActionLink() : mNext(0), mPrev(0) {}
    virtual ~cPlayerActionLink() {}

    class cPlayerAction* mNext;     // 0x00
    class cPlayerAction* mPrev;     // 0x04
};

class cPlayerAction : public cPlayerActionLink {
public:
    cPlayerAction();
    virtual ~cPlayerAction() {}

    // The goal the action's kind selects.
    cMovementRequest* GetGoal();
    // Prepares the goal the action's kind selects.
    void Reset();
    // Works at the goal for one step; 2 when there is nothing left to do.
    int Update();
    void SelectMovement(cChooseTarget* target, int event, float time, COORD3* points,
                        int* selection, int pointCount);
    int HasSameGoal(cPlayerAction* other, cPlayer* player, cChooseTarget* target);
    void Predict(int event, cChooseTarget* target, float time, COORD3* points, int* selection,
                 int pointCount);
    int PredictEvent(float* time, COORD3* hips, COORD3* position, float* heading);
    int PredictEvent(int event, float* time, COORD3* hips, COORD3* position, float* heading);
    int IsSliding(int* mode);
    int IsFinished(cPlayer* player, cChooseTarget* target);

    // Prepare the action for a kind of goal and return the goal.
    void Start(int kind) {
        mKind = kind;
        Reset();
    }
    cActionGoal0* StartSwing() { Start(0); return (cActionGoal0*)mPayload; }
    cActionGoal1* StartWindup() { Start(1); return (cActionGoal1*)mPayload; }
    cActionGoalUnk2* StartStand() { Start(2); return (cActionGoalUnk2*)mPayload; }
    cActionGoal3* StartGoal3() { Start(3); return (cActionGoal3*)mPayload; }
    cMovementGoal4* StartMovement4() { Start(4); return (cMovementGoal4*)mPayload; }
    cActionGoalUnk5* GetThrow() { return mKind == 5 ? (cActionGoalUnk5*)mPayload : 0; }
    cActionGoalUnk5* StartThrow() { Start(5); return (cActionGoalUnk5*)mPayload; }
    cCatchGoal* GetCatch() { return mKind == 6 ? (cCatchGoal*)mPayload : 0; }
    cCatchGoal* StartCatch() { Start(6); return (cCatchGoal*)mPayload; }
    cActionGoal9* StartGoal9() { Start(9); return (cActionGoal9*)mPayload; }
    cMoveGoal* StartMove() { Start(10); return (cMoveGoal*)mPayload; }
    cActionGoal12* StartGoal12() { Start(12); return (cActionGoal12*)mPayload; }
    cActionGoal11* StartGoal11() { Start(11); return (cActionGoal11*)mPayload; }
    void StartAnimation(unsigned int animation) {
        Start(11);
        ((cActionGoal11*)mPayload)->SetActionKey(animation);
    }
    cActionGoal13* StartPlayerMove() { Start(13); return (cActionGoal13*)mPayload; }
    cUserPickupBallGoal* StartPickup() { Start(14); return (cUserPickupBallGoal*)mPayload; }
    cActionGoal15* StartUmpireSignal() { Start(15); return (cActionGoal15*)mPayload; }
    cActionGoal16* StartGoal16() { Start(16); return (cActionGoal16*)mPayload; }
    cActionGoal17* StartStep() { Start(17); return (cActionGoal17*)mPayload; }

    // The goal when it is of this kind, else 0.
    cMoveGoal* GetMoveGoal() { return mKind == 10 ? (cMoveGoal*)mPayload : 0; }
    cActionGoalUnk2* GetStand() {
        if (mKind == 2)
            return (cActionGoalUnk2*)mPayload;
        return 0;
    }
    cUserPickupBallGoal* GetPickup() { return mKind == 14 ? (cUserPickupBallGoal*)mPayload : 0; }
    cMovementGoal4* GetMovement4() { return mKind == 4 ? (cMovementGoal4*)mPayload : 0; }
    cActionGoal12* GetGoal12() { return mKind == 12 ? (cActionGoal12*)mPayload : 0; }
    cActionGoal17* GetStep() { return mKind == 17 ? (cActionGoal17*)mPayload : 0; }
    cActionGoal13* GetPlayerMove() { return mKind == 13 ? (cActionGoal13*)mPayload : 0; }

    // Set the shared values on the action's goal and on the movement request paired with it.
    void SetUnk34(int value) {
        GetGoal()->SetUnk34(value);
        mMovement.SetUnk34(value);
    }
    void SetUnk38(int value) {
        GetGoal()->SetUnk38(value);
        mMovement.SetUnk38(value);
    }
    void SetUnk40(int value) {
        GetGoal()->SetUnk40(value);
        mMovement.SetUnk40(value);
    }

    cPlayer* mOwner;        // 0x0C the player that took this action from the pool
    int mKind;              // 0x10 discriminates the action payload
    int mSkip;              // 0x14 actions with value 1 do not count as the first action
    char mPayload[0xEC];    // 0x18 the goal; its class depends on the action kind
    cGoalMovement mMovement; // 0x104 the movement request the goal drives
    cAnimationTimeCache mTimeCache; // 0x294
};

// What a choice is made for: the animation choosers ask it for the player and read or place its
// body through it (animation lane's name).
class cChooseContext {
public:
    virtual cPlayer* GetPlayer() = 0;
    // Where these nodes are in the player's skeleton.
    virtual int GetHipsNodeIndex() = 0;
    virtual int GetTrajectoryNodeIndex() = 0;
    virtual int GetLeftConstraintNodeIndex() = 0;
    virtual int Unk80256B90(int value) = 0;
    virtual int Unk80256B98(int value) = 0;
    virtual int Unk80256BA0() = 0;
    virtual int Unk80256BB0() = 0;
    virtual int IsUnk71CPositive() = 0;
    virtual bool Unk80256BFC() = 0;
    virtual int Unk80256C30() = 0;
    virtual const COORD3& GetModelScale() const = 0;
    virtual float GetModelScaleFactor() const = 0;
    virtual const COORD3& GetModelPosition() const = 0;
    virtual void SetChooserPosition(COORD3 position) = 0;
    virtual void Unk80256CB4(float value) = 0;
    virtual COORD3 GetAnimVector320() = 0;
    virtual COORD3 GetAnimVector338() = 0;
    virtual COORD3 GetAnimVector32C() = 0;
    virtual const EAGL::Transform* GetChooserTransform() = 0;
    virtual const EAGL::Transform* GetPoseTransform() = 0;
    virtual float GetHeading() = 0;
    virtual cLibNode* GetAuxiliaryAnimationNode() = 0;
    virtual cLibNode* GetAnimationNode(int index) = 0;
    // An animation reports an event it has reached, with that event's values.
    virtual void OnAnimationEvent(int event, const float* values, int value) = 0;
    virtual void GetChoicePoint0(COORD3* point) = 0;
    virtual void GetChoicePoint1(COORD3* point) = 0;
    virtual void GetChoicePoint2(COORD3* point) = 0;
    virtual void GetChoicePoint3(COORD3* point) = 0;
    virtual int Unk80256EBC() = 0;
};

namespace EAGL { class Model; }
struct SHAPE;

// One of the models that the players are drawn with, for one detail level: the body, the two heads it can
// have, and whose looks it was made for.
struct cPlayerChoice628 {
    cPlayerChoice628();
    void SetFaceTexture(SHAPE* face);
    void SelectModelVariant(int alternate);

    typedef RenderModelSnapshot ModelVariant;

    ModelVariant mBody;
    ModelVariant mHead;
    ModelVariant mHead2004;     // the head for a face in the style of the 2004 game
    ModelVariant* mSelected;    // 0x438 the head that is shown
    ModelVariant* mShadowModel; // 0x43C the model that casts the player's shadow
    cPlayer* mOwner;            // 0x440 the player who shows it
    int mLastDrawn;             // 0x444 the frame the choice was last drawn in
    int mLastShown[6];          // 0x448 the frame each track last showed the choice
    int mPriority;          // 0x460 the lower value wins between occupied slots
    int mUnk464;            // 0x464 always 0; a model with another value is never given out
    int mIndex;             // 0x468 its place among the models of its level
    int mRefCount;          // 0x46C count of occupied slots sharing the record
    COORD3 mPoints[4];      // 0x470 the chooser can ask for any of the four points
    ModelTextureId mTextureId; // 0x4A0 what its pictures were made for
    SHAPE* mFace;
};

// What a player is about to throw.
enum eThrowKind {
    kThrowNone,
    kThrowPitch,
    kThrowFielder,  // to another fielder or a point
    kThrowWarmUp    // between the players who warm up a pitcher
};

// A try at a catch that goes on for some frames, once in each: what the catch marker asked for.
struct cRepeatedCatch {
    // Clears the record.
    void Reset()
    {
        mFramesLeft = 0.0f;
        mKind = 0;
        mDifficulty = 0;
        mIsJuggle = 0;
        mIsBackHand = 0;
        mIsBareHand = 0;
        mIsOverShoulder = 0;
        mIsDrop = 0;
    }

    float mFramesLeft;          // 0x00 above 0 while the player still tries
    int mKind;                  // 0x04 the rest is passed on to each try
    int mDifficulty;            // 0x08
    int mIsJuggle;              // 0x0C
    int mIsBackHand;            // 0x10
    int mIsBareHand;            // 0x14
    int mIsOverShoulder;        // 0x18
    int mIsDrop;                // 0x1C
};

// The keys of the player's +0x734 record, one per pair of values (Init sets 19 as ints and 29
// as floats; kValue14 and kValue31 it leaves unset). In progress: the keys the circle chooser
// reads are named for its "type" strings; the rest are numbered.
enum ePlayerValue734 {
    kValue00,
    kValue01,
    kValue02,
    kValue03,
    kValue04,
    kValue05,
    kValue06,
    kValue07,
    kValueCatchDirection,      // radians: the direction of a catch
    kValue09,
    kValue10,
    kValue11,
    kValue12,
    kValue13,
    kValue14,             // not set by Init
    kValue15,
    kValue16,
    kValue17,
    kValue18,
    kValue19,
    kValue20,
    kValue21,
    kValue22,
    kValue23,
    kValue24,
    kValue25,
    kValue26,
    kValue27,
    kValueStepDirection,       // radians: where a small step goes
    kValueStepFacing,          // radians: the facing a small step's turn is measured from
    kValue30,
    kValue31,             // not set by Init
    kValueMedDistDirection,    // radians: where a medium-distance move goes
    kValueStrafeDirection,     // radians: the direction of a strafe
    kValue34,
    kValue35,
    kValue36,
    kValue37,
    kValue38,
    kValue39,
    kValueDiveDirection,       // radians: the direction to recover from a dive
    kValue41,
    kValue42,
    kValue43,
    kValue44,
    kValue45,
    kValue46,
    kValue47,
    kValue48,
    kValue49,
    kNumPlayerValues734
};

// One value of the +0x734 record: an int or a float, by key.
union cPlayerValue734 {
    int i;
    float f;
};

class cPlayerRecord734 {
public:
    cPlayerRecord734() {
        memset(mValues, 0, sizeof(mValues));
        mInt190 = 1;
    }
    virtual ~cPlayerRecord734() {}

    // Sets both of key's values to v.
    void SetAll(int key, float v)
    {
        for (int i = 0; i < 2; i++)
            mValues[key][i].f = v;
    }
    void SetAll(int key, int v)
    {
        for (int i = 0; i < 2; i++)
            mValues[key][i].i = v;
    }
    // Sets both of key's values to v.
    void Set(int key, float v) { SetAll(key, v); }
    void Set(int key, int v) { SetAll(key, v); }
    // Sets key's value in use, and the other one too when that is the second.
    void SetInUse(int key, float v)
    {
        if (mInt190 == 1)
            mValues[key][0].f = v;
        mValues[key][mInt190].f = v;
    }
    void SetInUse(int key, int v)
    {
        if (mInt190 == 1)
            mValues[key][0].i = v;
        mValues[key][mInt190].i = v;
    }

    // Sets key's value in use as SetInUse does, but always as a float, also when v is a whole number.
    void SetValue(int key, float v) { SetInUse(key, v); }

    // Uses the set kept for planning until Restore, so that a plan leaves the live values alone.
    void UsePlan() {
        mInt194 = mInt190;
        mInt190 = 0;
    }
    // Uses the live set until Restore.
    void UseLive() {
        mInt194 = mInt190;
        mInt190 = 1;
    }
    void Restore() { mInt190 = mInt194; }

    // Key's value in use (mInt190 picks one of the two).
    float Get(int key) { return mValues[key][mInt190].f; }
    // The same, for a key that holds an int.
    int GetInt(int key) { return mValues[key][mInt190].i; }

    cPlayerValue734 mValues[kNumPlayerValues734][2];    // 0x000 two per key; cleared when built
    int mInt190;            // 0x190 which value of each pair is in use: 1 when built
    int mInt194;            // 0x194 mInt190 as it was before UsePlan
};

// Where the player's batted balls go and how they are hit, each from 0 to 1. Named by the roster
// columns they are read from (eLRAttrib). No matched code reads them.
struct cHitChances {
    cHitChances() {
        mLeftField = 0.0f;
        mCenterField = 0.0f;
        mRightField = 0.0f;
        mHomeRun = 0.0f;
        mFlyBall = 0.0f;
        mLineDrive = 0.0f;
        mGroundBall = 0.0f;
    }

    float mLeftField;       // 0x00
    float mCenterField;     // 0x04
    float mRightField;      // 0x08
    float mHomeRun;         // 0x0C
    float mFlyBall;         // 0x10
    float mLineDrive;       // 0x14
    float mGroundBall;      // 0x18
};

// How the player bats against pitchers of one hand. The three arrays are indexed by the group of
// the pitch: fastball, hard breaking ball, slow breaking ball.
struct cBattingHandRatings {
    cBattingHandRatings() { Reset(); }

    // Clears the record but for the hit chances (inline; the out-of-line copy is 0x8035DEAC).
    void Reset() {
        mPower = 0.0f;
        mContact = 0.0f;
        mFloat08 = 0.0f;
        for (int i = 0; i < 3; i++) {
            mChase[i] = 0;
            mTake[i] = 0;
            mMiss[i] = 0;
        }
    }

    float mPower;             // 0x00 0 to 1
    float mContact;           // 0x04 0 to 1
    float mFloat08;           // 0x08 unknown use: 0 after Reset
    cHitChances mHitChances;  // 0x0C cleared when built
    int mChase[3];            // 0x28 how often the player swings at a ball off the plate
    int mTake[3];             // 0x34 how often the player lets a strike go by
    int mMiss[3];             // 0x40 how often the player swings and misses
};

// The player's batting ratings, by the hand of the pitcher they face.
class cBattingRatings {
public:
    cBattingRatings(cPlayer* player);

    // Clears the ratings; Init calls it (0x8024EAE4).
    void Reset();
    // Reads the ratings from the roster, all of them or those against pitchers of one hand.
    void RefreshRatings();
    void RefreshHand(int hand);
    // The player's power and contact, 0 to 1. The settings of the game and how often the pitcher
    // has repeated a pitch change them, unless they are asked for on paper.
    float GetPower(int hand, cTPScene* scene, int team, int onPaper);
    float GetContact(int hand, cTPScene* scene, int team, int onPaper);
    // How well the player bunts, 0 to 1.
    float GetBunting(cTPScene* scene, int team);
    int GetChaseChance(int hand, cTPScene* scene, int group);
    int GetTakeChance(int hand, cTPScene* scene, int group);
    float GetPlateDiscipline() { return mPlateDiscipline; }
    virtual ~cBattingRatings() {}

    cBattingHandRatings mRecords[2]; // 0x00 against right-handers, then left-handers
    float mBunting;         // 0x98 0 to 1
    float mPlateDiscipline; // 0x9C 0 to 1
    cPlayer* mPlayer;       // 0xA0 the player they belong to
};

// What a player looks at.
enum eLookKind {
    LOOK_KIND_NONE,
    LOOK_KIND_POINT,
    LOOK_KIND_OBJECT
};

// How far a player has got with turning their head to it.
enum eLookState {
    LOOK_OFF,           // there is something to look at, but they do not
    LOOK_TURNING_TO,
    LOOK_TURNING_BACK,  // to LOOK_OFF
    LOOK_ON,
    LOOK_LOSING,        // it went behind them
    LOOK_FINDING,       // it is in front of them again
    LOOK_BEHIND,
    LOOK_ENDING,        // to LOOK_NONE
    LOOK_NONE
};

// What a fielder has to react to, worked out from the ball as it leaves the bat.
struct cBallReaction {
    cBallReaction(int slowBall)
    {
        mAlternate = 0;
        mPassingBall = 0;
        mSlowBall = slowBall;
        mFastBall = 0;
    }

    int mSlowBall;    // 0x0 the ball is slow
    int mFastBall;    // 0x4 the ball is fast
    int mPassingBall; // 0x8 the ball's path passes within 20 feet of the fielder
    int mAlternate;   // 0xC use the alternate delays
};

extern signed char lbl_8061EC9C[];

class cThrowMeterTunables;

// A player on the field, of any role: the batter, the fielders, the pitcher and the runners
// all build on it. In progress: the layout is read from the constructor (0x8023CB50); Init
// (0x8023CD70) also writes +0xB64..+0xB7B, which are not declared yet.
class cPlayer : public cPlayerActor,
                public cPlayerPitcher,
                public cPlayerRunnerWatch,
                public cPlayerStatistics,
                public cPlayerRatings,
                public cPlayerPart58C,
                public cLibNodeUser,
                public cChooseContext {
public:
    cPlayer(cTPScene* scene, int int704, int int708, unsigned char byte70C);
    virtual ~cPlayer();

    // cAnimActor's virtuals.
    // SceneSlot4 below, for the pose a track is showing.
    virtual int SceneSlot5(int track);
    virtual void SetModelNoPose(int noPose);

    // cPlayerActor's virtuals.
    virtual void Unk8023F298();
    virtual void FillTextureKey(AssetTextureKey* key, int slot);
    virtual int GetShownLevel(int track);
    virtual void ShowModel(int track, int level);

    // The player's own virtuals.
    virtual void DrawMoundShadow();
    virtual void ClearAnimationChoice(cPlayerChoice628* choice);
    virtual void ClearAnimationChoicesForOwner(AssetTextureCacheRecord* owner);
    // Sets the textures that the player's face is drawn with.
    virtual void SetFaceTextures(AssetTextureCacheRecord* value) { mFaceTextures = value; }
    // The player turns about the vertical axis only.
    virtual void SetHeading(float x, float heading, float z) { Unk80244858(heading); }
    // Turns the player to the supplied angle in radians.
    virtual void SetHeading(float heading) { Unk80244858(heading); }
    // Only the vertical component of the facing angles affects the player.
    virtual void SetHeading(const COORD3& angles) { Unk80244858(angles.y); }
    // Returns the heading as the yaw of an otherwise unrotated orientation.
    virtual COORD3 GetHeadingAngles()
    {
        COORD3 angles = gZeroCoord3;
        angles.y = mNodes618[0]->GetHeading();
        return angles;
    }
    // Whether the player is batting or throwing left-handed.
    virtual bool SceneSlot4() { return mLeftHanded; }
    // Whether the player throws left-handed.
    virtual bool Unk80256A90() { return Unk80256AC4(); }
    // Reports the current player state through the scene virtual.
    virtual bool Unk80256AC4() { return SceneSlot4(); }
    // Reports the current player state through the scene virtual.
    virtual bool Unk80256AF8() { return SceneSlot4(); }
    virtual void ResetPlayer();
    // What chose the player's level of detail on a layer last: small when he is near the camera or
    // near the middle of the picture. 1e13 when he was not seen.
    virtual float GetLevelDistance(int track) { return mLevelDistances[track]; }
    virtual void SetLevelDistance(int track, float distance) { mLevelDistances[track] = distance; }
    // The best detail level of the choices the tracks show.
    virtual int GetBestChoicePriority();
    virtual int GetDrawnLevel() const;

    // cAnimClient's virtuals.
    virtual void ClientSlot5();
    virtual void ClientSlot6();
    virtual void ClientSlot7();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void ClientSlot13();
    // Binds the textures of a track's model and shows the parts that the player wears; -1: of all.
    virtual void PrepareModel(int track);

    // cLibNodeUser's virtuals.
    virtual void OnEvent(int event, cGameEvent* payload, int value);

    // cChooseContext's virtuals. The chooser treats this body as the player implementing its
    // context.
    virtual cPlayer* GetPlayer() { return this; }
    // Returns the index assigned to the Hips animation node.
    virtual int GetHipsNodeIndex() { return gHipsNode; }
    // Returns the index assigned to the Trajectory animation node.
    virtual int GetTrajectoryNodeIndex() { return gTrajectoryNode; }
    // Returns the index assigned to the LConstraint animation node.
    virtual int GetLeftConstraintNodeIndex() { return gLConstraintNode; }
    // The chooser gets back the value it gave.
    virtual int Unk80256B90(int value) { return value; }
    // The chooser gets back the value it gave.
    virtual int Unk80256B98(int value) { return value; }
    // Returns the signed index at the start of the chooser record.
    virtual int Unk80256BA0() { return lbl_8061EC9C[0]; }
    // Gives the animation chooser the best detail level the tracks show.
    virtual int Unk80256BB0() { return GetBestChoicePriority(); }
    // Tests the signed halfword of player state that the chooser reads.
    virtual int IsUnk71CPositive() { return (short)mBits71C > 0; }
    // Gives the animation chooser the state returned by the scene virtual.
    virtual bool Unk80256BFC() { return SceneSlot4(); }
    // Gives the animation chooser the hand the player is shown using in the second track.
    virtual int Unk80256C30() { return SceneSlot5(1); }
    // The scale of the player's placed model.
    virtual const COORD3& GetModelScale() const { return mScale; }
    // The common factor used on each model axis.
    virtual float GetModelScaleFactor() const { return mModelScaleFactor; }
    // The model position in field coordinates.
    virtual const COORD3& GetModelPosition() const { return mPosition; }
    // Applies the position supplied by the chooser through the scene object.
    virtual void SetChooserPosition(COORD3 position) { SetPosition(position); }
    // Takes a value the animation chooser sets on the actor.
    virtual void Unk80256CB4(float value) { SetFloat350(value); }
    // Supplies the first of the actor's auxiliary animation vectors.
    virtual COORD3 GetAnimVector320() { return mVec320; }
    // Supplies the third auxiliary animation vector.
    virtual COORD3 GetAnimVector338() { return mVec338; }
    // Supplies the second auxiliary animation vector.
    virtual COORD3 GetAnimVector32C() { return mVec32C; }
    // Supplies the chooser with the transform of the player in the scene.
    virtual const EAGL::Transform* GetChooserTransform() { return GetCachedTransform(); }
    // Supplies the chooser with the separate pose transform.
    virtual const EAGL::Transform* GetPoseTransform() { return GetPose()->GetCachedTransform(); }
    // Returns the animation node's present heading in radians.
    virtual float GetHeading() { return mNodes618[0]->GetHeading(); }
    // Supplies the separately owned animation node when one is bound.
    virtual cLibNode* GetAuxiliaryAnimationNode() { return mNodeAB8; }
    // Selects the animation node bound to this player at the requested index.
    virtual cLibNode* GetAnimationNode(int index) { return mNodes618[index]; }
    virtual void OnAnimationEvent(int event, const float* values, int value);
    // Gives the chooser the selected slot's first point.
    virtual void GetChoicePoint0(COORD3* point) { Unk8023ECD4(0, point); }
    // Gives the chooser the selected slot's second point.
    virtual void GetChoicePoint1(COORD3* point) { Unk8023ECD4(1, point); }
    // Gives the chooser the selected slot's third point.
    virtual void GetChoicePoint2(COORD3* point) { Unk8023ECD4(2, point); }
    // Gives the chooser the selected slot's fourth point.
    virtual void GetChoicePoint3(COORD3* point) { Unk8023ECD4(3, point); }
    // The player supplies no value for this chooser query.
    virtual int Unk80256EBC() { return 0; }
    // Keeps the primary animation node in step with the player's pose visibility.
    virtual void SetNoPose(int noPose)
    {
        mNoPose = noPose;
        mNodes618[0]->SetPosing(noPose ^ 1);
    }

    // Sets the player's state to its starting values; the constructor calls it.
    void Init();

    // Builds the action pool the players share, once.
    static void InitPool();

    static cPlayerAction* sActionPool;  // the pool, 80 actions; freed with the last player
    static cPlayerAction* sFreeActions; // the pool's unused actions, linked by mNext

    // Replaces the player's action list with actions (0 empties it); the list it drops goes to
    // 0x8024497C.
    void SetActions(cPlayerAction* actions, int keep);
    void ReturnPooledActions(cPlayerAction* actions);
    void AppendActions(cPlayerAction* actions, int keep);
    cPlayerAction* TakePooledActions(int count);
    void ClearPooledPlayerActions();
    bool GetBatterAnimationPosition(COORD3* position);
    // Turning the player's head. A look takes duration seconds to come and go.
    void LookAt(COORD3 point, float duration, int overShoulder);
    void LookAt(cSceneObject* object, float duration, int overShoulder, int atBall);
    void LookAtBall(float duration, int overShoulder);
    void UpdateLook();
    void UpdatePose(int track);
    void ShowLook();
    void StartSpeedBlend(float speed);
    void StartLeanBlend(float lean);
    float BlendCounter8D4(float value);
    float BlendCounter8E0(float value);
    void QueueAnimation(int mode);
    void CompleteRunnerLead(int style);
    COORD3 GetHeadingVector();
    // Whether the fielding AI has the player on its list to check first, or second.
    int IsPrimaryFielder() const { return mFlag71C_4000; }
    int IsSecondaryFielder() const { return mFlag71C_2000; }
    float GetMovementRange(int allowance, int squareDistance);
    void SetAnimationNode(cAnimationNode* node, int index);
    cActorRenderClient* GetBodyPart();
    cActorRenderClient* GetHeadPart();
    cActorRenderClient* GetShadowPart();

    cPlayerAction* GetFirstAction();
    void* FindAction6Data();
    void* GetAction6Data();
    void* GetAction14Data();
    void* GetAction10Data();
    void* GetAction13Data();
    int MustSlowDownFor(const COORD3& point);
    void KeepOffWalls();
    COORD3 GetWallCheckPosition() const { return mWallCheckPosition; }
    int SlideAlongWalls(const COORD3& from, const COORD3& to, COORD3* end, COORD3* normal,
                        int* isOver);
    void DeflectBall(const COORD3& normal, float base, float scale, const COORD3* from);
    float GetFieldingTime(const COORD3& point, const COORD3* ball, int mode, int allowance,
                          int option, const float* facing);
    float GetTimeToBase(int base, int mode, int);
    int IsAnimatedThisFrame(int level);
    // Whether his shadow is drawn on a layer.
    void SetHasShadow(int track, int hasShadow) { mHasShadow[track] = hasShadow; }
    int IsMovingWithPlayer();
    // Whether the player's model is moved to a pose each frame.
    bool HasPose() const { return !mModelNoPose; }
    int IsHeadingIntoSlide();
    int IsStepping(int* closer, float* timeLeft);
    cPlayerAction5Data* GetAction5Data();
    bool IsInfieldSlot() const;
    bool IsOutfieldSlot() const;

    void ResetRunningState();
    void MarkModelChanged(int slot);
    void UpdateRepeatedCatch(cPlayer* player);
    bool TryCatch(const COORD3* hand, int kind, int difficulty, int isJuggle, int isBackHand,
                  int isBareHand, int isOverShoulder, int isDrop, int isRepeat);
    bool IsFirstCatchTry(int kind, int difficulty, int isJuggle, int isBackHand, int isBareHand,
                         int isOverShoulder, int isDrop, int isRepeat);
    bool TakeCatchWindow();
    bool AttemptCatch(const COORD3* hand, int kind, int difficulty, int isJuggle, int isBackHand,
                      int isBareHand, int isOverShoulder, int isDrop, int isRepeat);
    int TagRunner(const COORD3& point);
    float GetActionTime(const COORD3& point, int value38, int value40);
    float GetRunTime(float distance, cChooseTarget* start, int mode, int allowance, int isStarting,
                     const float* facing, const float* rate, const COORD3* point);
    float GetRunTime(cChooseTarget* start, const COORD3& point, int mode, int allowance,
                     int option);
    float GetRunTime(const COORD3& from, const COORD3& point, int mode, int allowance, int option);
    float GetRunTime(const COORD3& point, int mode, int allowance);
    void StartDust(const COORD3& point, const float start, const float end);
    void AddDust(float time, int show);
    void UpdateDust();
    void GetNodesAtTime(float time, int count, int* nodes, COORD3* positions);
    COORD3 GetHipsAtTime(const float time);
    int GetBatAtTime(float time, float rate, COORD3* position, MATRIX3* rotation);
    void DrawDebugText();
    void DrawTextOverPlayer(float x, float y, int count, char** lines, int centred);
    // The throw the player is at, or 0.
    cActionGoalUnk5* GetThrow() {
        cPlayerAction* action = GetFirstAction();
        if (action)
            return action->GetThrow();
        return 0;
    }
    int ReleaseBall(const COORD3& hand, float speedMPH);
    void SetRepeatedCatch(float frames, int kind, int difficulty, int isJuggle, int isBackHand,
                          int isBareHand, int isOverShoulder, int isDrop);
    // The player stops looking after so many seconds.
    void SetLookTimeLeft(float value);
    void AdvanceCounter8D4();
    void AdvanceCounter8E0();
    // Whether the player's head is modelled on the real one.
    bool HasOwnFace();
    bool Unk80243944();
    bool Unk8024394C();
    void Unk80244A60(cPlayerActionLink*);
    float GetRunRate(int mode);
    float GetFastRunSpeed();
    float GetSlowRunSpeed();
    float GetAlternateRunSpeed();
    float GetRunSpeed();
    float GetScaledRunSpeed(float scale);
    COORD3 GetPos93C() const { return mPos93C; }
    COORD3 GetPos948() const { return mPos948; }
    COORD3 GetPos960() const { return mPos960; }
    void SetPos93C(COORD3 point) { mPos93C = point; }
    void SetPos948(COORD3 point) { mPos948 = point; }
    // Marks the point as unused.
    void ClearPos93C() { mPos93C.y = -1000.0f; }
    void ClearPos948() { mPos948.y = -1000.0f; }
    // How fast the player is moving over the ground now, in inches a second.
    float GetSpeed() const { return Sqrt(mFloat8E8) / (gFrameStep * (1.0f / 60.0f)); }
    // The speed up to which a fielder stands and walks, in inches a second.
    float GetWalkSpeed() const { return mFloat720; }
    void SetPlayRate(float rate) { mRecord734.SetInUse(kValue09, rate); }
    // Turns the player by an angle a frame, for a number of frames.
    void TurnBy(float angle, int frames) {
        mFloat954 = angle;
        mInt95C = 0;
        mInt958 = frames;
    }
    // For a number of frames, stretches what the animation moves the player in x and z, and moves
    // them by shift as well.
    void ShiftBy(COORD3 shift, float stretchX, float stretchZ, int frames) {
        mFloat96C = stretchX;
        mFloat970 = stretchZ;
        mInt978 = 0;
        mPos960 = shift;
        mInt974 = frames;
    }
    int GetGenericFaceSkinTone(int index);
    void Unk802456C8(float delay, int active, cCatchGoal* goal);
    void UpdateQueuedAnimation();
    void PlayQueuedAnimation();
    // Whether there is something the player looks at.
    int IsLooking();
    void EnableLook(int enabled);
    void SetWatchingBall(int enabled);
    void SetLookDuration(float duration);
    void Unk8024A674(cPlayer*);
    static int GetBodyType(unsigned int boneProfile);

    float BlendTuningValues(int selector, float low, float high);
    float BlendControlTuningValues(int cpuSelector, int userSelector, float low, float high);
    float GetTuningBlend(int selector);
    int GetDifficulty();
    int GetUserDifficulty();
    float GetUserAssistTime();
    float GetCPUFielderThrowPower();
    int HasController();
    int HasNoController();
    void TracePlayerEvent(const char*, int);

    // Puts the debug menu's head on the player, if it is forcing one.
    void OverrideHead()
    {
        if (gOverrideHead) {
            mAppearance.mFace = gOverrideHeadIndex;
            if (gDebugEnabled)
                mAppearance.mFace2004Style = GetHeadFace2004Style(gOverrideHeadIndex);
        }
    }

    // The steps of Init that set how the player looks: first like nobody in particular, then from
    // the database row of the team's manager or of the player.
    void SetDefaultAppearance();
    void LoadManagerAppearance();
    void LoadAppearance();
    // Refreshes what the player's parts work out from the ratings.
    void Unk8024C0D0();
    // Picks out the few players whose names are listed here, for their own size and moves.
    void CheckSpecialNames();
    // The look of a player who is nobody on the roster.
    void SetGenericAppearance();
    // Works out which hands the player bats and throws with, and which hand the other team's
    // pitcher throws with.
    void RefreshHands();
    // Whether the player is left-handed in the current slot, for those batting and throwing hands.
    bool IsLeftHanded(int batHand, int throwHand);
    void RefreshHandedness();
    // isPitchCamera and isFromMound are what the layer's camera says of the view it gives.
    int IsVisible(int track, const cPresentationView* view, int isPitchCamera, int isFromMound);
    int GetBodyPoints(COORD3* leftHand, COORD3* rightHand, COORD3* leftFoot, COORD3* rightFoot,
                      COORD3* lowerSpine, COORD3* rightConstraint, COORD3* leftConstraint,
                      COORD3* neck);
    void PlaceBodyShapes(GeomSkeleton* shapes, const EAGL::Transform* place);
    GeomIntersection* FindHit(const COORD3& from, const COORD3& to, GeomIntersectionList* hits,
                              int ignoreArms, int ignoreLowerLegs);
    // The half of the players this one is updated with: each half is updated every other frame.
    int GetUpdateHalf();
    void RefreshGroundHeight();
    int IsBattingOrOnDeck(int slot);
    // Whether a player in the slot has a glove on: not the batter, the runners, the manager, the
    // umpires or the bench.
    static int WearsGlove(int slot)
    {
        int wearsGlove = 1;
        switch (slot) {
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 17:
            wearsGlove = 0;
            break;
        }
        return wearsGlove;
    }
    int Unk8023F1EC();

    // Showing and hiding the pieces of the player's model.
    void HideModelParts(cPlayerChoice628* choice);
    void HideModelParts(RenderModelGroupSlots* parts);
    int GetMakersMark(const int& slot, const AssetTextureKey* key);
    void ShowUniform(cPlayerChoice628* choice, int hideLegs, int slot, const AssetTextureKey* key);
    void ShowUniform(RenderModelGroupSlots* parts, int hideLegs, int slot,
                     const AssetTextureKey* key);
    void ShowHands(cPlayerChoice628* choice, int unused, int holdingBat, int slot,
                   const AssetTextureKey* key);
    void ShowHands(RenderModelGroupSlots* parts, int unused, int holdingBat, int slot, int gearModel,
                   const AssetTextureKey* key);
    void ShowHat(cPlayerChoice628* choice, int slot, const AssetTextureKey* key);
    void ShowCatcherGear(cPlayerChoice628* choice, int hideLegs, int slot,
                         const AssetTextureKey* key);
    void ShowCatcherGear(RenderModelGroupSlots* parts, int hideLegs, int slot,
                         const AssetTextureKey* key);
    void RefreshArea(int slot, const cAnimTrack* track, cPlayerChoice628* choice);

    // Sets where a swing in the menus goes, and whether it is a bunt.
    void SetSwing(float x, float y, int isBunting)
    {
        mSwingX = x;
        mSwingY = y;
        mIsBunting = isBunting;
    }
    // Where the player's swing in the menus goes now.
    void GetSwing(float* x, float* y)
    {
        *x = mSwingX;
        *y = mSwingY;
    }
    // Has the player bat and pitch the way these signature ids say, in a scene of one player.
    void SetFixedSignatures(int batting, int pitching)
    {
        mFixedBattingSignature = batting;
        mFixedPitchingSignature = pitching;
    }
    // Sets how fast the player runs, in inches a second.
    void SetRunSpeed(float speed) { mRecord734.SetInUse(kValue01, speed); }
    void SetValue02(float heading) { mRecord734.SetInUse(kValue02, heading); }
    void SetValue03(int value) { mRecord734.SetInUse(kValue03, value); }
    void SetValue43(int value) { mRecord734.SetInUse(kValue43, value); }
    // How fast the next animation plays, 1 for its own speed.
    void SetPlaySpeed(float speed) { mRecord734.SetInUse(kValue09, speed); }
    // Sets the four values at +0x720..+0x72C from one the player computes (0x802491D8).
    void RefreshRunRates();

    // Unknown; stores value at +0x8EC and calls RefreshRunRates when it changed (0x80242E28). The
    // runner code calls it, and ai_all once, mostly with 1.
    void Unk80242E28(float value);

    // Injury rolls, one for each way a player can be hurt.
    bool CanRollInjury();
    int IsInjuryEventEnabled(int event);
    void ApplyInjury(int event);
    float GetInjuryOdds(int selector);
    void RollBaseRunningInjury();
    void RollFeetFirstSlideInjury();
    void RollFielderPlayInjury();
    void RollHeadFirstSlideInjury();
    void RollDoublePlayThrowInjury();
    // A pitch rolls one of these two, by how much stamina the pitcher has left.
    void RollPitcherStaminaInjury();
    void RollPitcherThrowInjury();
    // Rolls for a pitcher hit by a batted ball: its speed and the spot on their body it hit.
    void RollComebackerInjury(float speed, int spot);
    void RollDiveCatchInjury();
    void RollHomeTagInjury();
    void RollWallCatchInjury();
    void RollHitByPitchInjury();
    void RollBrawlInjury();
    void RollFoulBallInjury(int spot);

    // The player's own signature id for celebrations, for the few players who have one
    // (0x8024D9A0); false for the rest.
    bool GetSpecialSignature(int* signature);
    // True for the fixed pitching signatures 17, 18, 24 and 30 (0x8024DCFC); the pitch chooser
    // then picks the stretch.
    static bool IsStretchSignature(int signature);
    bool IsBullpenPitcher() const { return mSlot == 15; }
    bool IsBullpenCatcher() const { return mSlot == 16; }
    bool IsWarmingUp();
    float GetThrowRatingScale();
    int GetSlot() const { return mSlot; }
    COORD3 GetVec320() const { return mVec320; }
    int GetRosterID() const { return mInt704; }
    unsigned char GetRosterIndex() const { return mByte70C; }
    COORD3 GetVec32C() const { return mVec32C; }
    void SetHeadingAngles(COORD3 angles) { SetHeading(angles); }
    void SetVec320(COORD3 value) { mVec320 = value; }
    void SetVec32C(COORD3 value) { mVec32C = value; }
    COORD3 GetVec344() const { return mVec344; }
    void SetVec338(COORD3 value) { mVec338 = value; }
    void SetVec344(COORD3 value) { mVec344 = value; }
    int GetThrowRatingBand(float rating);
    float GetRatingBandValue(int band, int selector);
    int RollReactionBand(int band);
    int GetReactionBand(float percent);
    float RollReactionDelay(const cBallReaction* reaction);
    bool RollCatchTip(int catchKind);
    bool RollCleanCatch(int catchKind);
    int GetFieldingBand(float fielding);
    bool RollFailedCatch();
    bool RollBobble();
    bool RollDrop();
    bool RollPickoff(int);
    int GetPickoffBand(float pickoff);
    // Whether a dive at target makes sense, given the way back along the ball's path and the
    // square of the ball's speed. Any of the three may be left out.
    bool CanDive(int byUser, const COORD3* target, const float* heading,
                 const float* speedSquared);
    bool RollDive();
    // Sets +0x918 to player and +0x91C to gNoCoords (0x8024D178). cLinearList::Choose passes the
    // player itself.
    void Unk8024D178(cPlayer* player);
    // Copies point to +0x8F8 (0x8024D1A4).
    void Unk8024D1A4(const COORD3& point);
    void SetFloat904(float time) { mFloat904 = time; }
    // Normalizes a heading in radians before storing it on the primary animation node.
    void Unk80244858(float angle);
    void Unk8023ECD4(int index, COORD3* point);
    // Whether the player breaks the bat when they hit, by their own cheat or the debug menu's.
    int HasBreakBatCheat() const {
        if (gEverybodyBreakBatCheatPlayer)
            return 1;
        return mBreakBatCheat;
    }
    // Whether the player is a power hitter whatever their ratings, by their own cheat or the debug
    // menu's.
    int HasPowerHitterCheat() const {
        if (gEverybodyPowerHitterCheatPlayer)
            return 1;
        return mPowerHitterCheat;
    }
    // The hand the player throws with: 0 right, 1 left. Catchers always throw right-handed.
    int GetThrowHand() { return mSlot == 1 ? 0 : mAppearance.mThrows; }

    cPlayerFieldingTuning* GetFieldingTuning();
    cThrowMeterTunables* GetThrowMeterTunables();
    cPlayerRatingThresholdTuning* GetRatingThresholdTuning();
    cPlayerAttributeBlendTuning* GetAttributeBlendTuning();
    cPlayerThrowRatingTuning* GetThrowRatingTuning();
    cPlayerTuningUnkCCF8* GetPitchingAdjustmentTuning();
    cPlayerInjuryTuning* GetInjuryTuning();

    cPlayerModelScaleTuning* GetModelScaleTuning();
    void SetModelScaleFromSize(float sizeInches);

    int GetNearestBase(float* distanceSquared);
    void SetFieldSlot(int slot);
    float GetRunSkillScale();
    float ApplyRunSkillScale(float speed);

    cRepeatedCatch mRepeatedCatch; // 0x5F4
    float mFloat614;            // 0x614 unknown use: 0 after Init
    cAnimationNode* mNodes618[3]; // 0x618 play the player's animations: the first the body's, the
                                //       others unknown; deleted with the player
    float mFloat624;            // 0x624 unknown use: 0 after Init
    cPlayerChoice628* mChoices628[6]; // 0x628 one selection record per slot, or 0
    int mHasShadow[6];          // 0x640 whether the shadow is drawn, for each layer
    AssetTextureCacheRecord* mFaceTextures; // 0x658 the player's own face, for the close levels
    // The detail level a track's model has. Level 4 is no model.
    struct cShownLevel {
        int mWanted;
        int mShown;
        int mChangeFrame; // the frame it last changed in
    };
    cShownLevel mShownLevels[6]; // 0x65C (4, 4, 0) when built
    int mModelChanged[6];       // 0x6A4 the track's model must be looked up again
    int mShownLevel;            // 0x6BC the detail level that was made ready last: 3 after Init
    int mDrawnLevel;            // 0x6C0 the detail level drawn last; 4 for none
    int mArea[4];               // 0x6C4 where the model shown at each detail level stands, an
                                //       eLightArea
    float mLevelDistances[6];   // 0x6D4 what chose the level of detail last, for each layer
    int mModelReady[6];         // 0x6EC the track's model is ready to be drawn
    int mInt704;                // 0x704 unknown use: constructor argument; Init compares it
                                //       with the team record's +0x1A0
    int mInt708;                // 0x708 unknown use: constructor argument; Init picks the team
                                //       record with it (2: none); above 1, the signature
                                //       chooser skips the ratings
    unsigned char mByte70C;     // 0x70C unknown use: constructor argument
    COORD3 mWallCheckPosition;  // 0x710 where the fielder was when KeepOffWalls last ran
    unsigned int mBits71C : 16;     // 0x71C frames left of the hat marker, whose value sets it
    unsigned int mHeldOffWall : 1;  //       1 when KeepOffWalls just moved the fielder off a wall
    unsigned int mFlag71C_4000 : 1; //       on the fielding AI's primary list; 0 after Init
    unsigned int mFlag71C_2000 : 1; //       on the fielding AI's secondary list; 0 after Init
    unsigned int mFlag71C_1000 : 1; //       unknown use: 0 after Init
    unsigned int mAnimFixed : 1;    //       animation weight lists use their fixed index
    unsigned int mHasLastLookPoint : 1; //   mLastLookPoint is set
    unsigned int mHasShownLastLook : 1; //   mShownLastLookPoint is in use
    unsigned int mBits71C_0 : 9;    //       unknown: not read by matched code
    float mFloat720;            // 0x720 the walking speed: 65.26 after Init; RefreshRunRates
                                //       sets this and the next three, from a walk to a full run
    float mFloat724;            // 0x724 157.7 after Init
    float mFloat728;            // 0x728 220.7 after Init, which also copies it to
                                //       the record's second pair
    float mFloat72C;            // 0x72C 263.2 after Init
    int mInt730;                // 0x730 unknown use: -1 after Init
    cPlayerRecord734 mRecord734; // 0x734
    float mFloat8D0;            // 0x8D0 the speed a step of the animation gave, blended to the real
    int mInt8D4;                // 0x8D4 how far that blend is: counts up to mInt8D8
    int mInt8D8;                // 0x8D8 how many updates it takes
    float mFloat8DC;            // 0x8DC how hard that step leans, blended the same way
    int mInt8E0;                // 0x8E0 counts up to mInt8E4
    int mInt8E4;                // 0x8E4 upper bound for mInt8E0
    float mFloat8E8;            // 0x8E8 the square of the distance moved in an update, smoothed
    float mFloat8EC;            // 0x8EC unknown use: 1 after Init
    int mThrowKind;             // 0x8F0 an eThrowKind: what the player is about to throw
    int mThrowDifficulty;       // 0x8F4 how hard their last throw to a fielder was to make, 0 to 4
    COORD3 mPos8F8;             // 0x8F8 where a throw to the player is aimed
    float mFloat904;            // 0x904 unknown use: 0 after Init; the time a warm-up throw to the
                                //       player ends
    cBallActor* mWatchedBall;   // 0x908 the ball the player is told to watch in place of the one
                                //       in play, or 0
    float mFloat90C;            // 0x90C unknown use: 0 after Init
    cCatchGoal* mCatchGoal910;  // 0x910 catch goal for the pending selection, or 0
    int mInt914;                // 0x914 unknown use: 0 after Init
    cPlayer* mPlayer918;        // 0x918 unknown use: 0 after Init; Unk8024D178 sets it
    COORD3 mPos91C;             // 0x91C unknown use: gNoCoords after Init
    cPlayer* mTagRunner;        // 0x928 the runner the player is trying to tag, or 0
    int mHitBodyPart;           // 0x92C eBodyPart: where the ball hit the batter
    int mDodgeRegion;           // 0x930 eBodyRegion: what the batter pulls away from a pitch
    // The base-running goal of the first action; 0 when there is none.
    cMovementGoal4* GetMovement4() { return mActions ? mActions->GetMovement4() : 0; }

    cPlayerAction* mActions;    // 0x934 the player's action list, empty when built
    int mInt938;                // 0x938 the next update moves the body's animations on in mode 2
    COORD3 mPos93C;             // 0x93C unknown use: (0, -1000, 0) after Init
    COORD3 mPos948;             // 0x948 unknown use: (0, -1000, 0) after Init
    float mFloat954;            // 0x954 unknown use: 0 after Init
    int mInt958;                // 0x958 unknown use: 0 after Init
    int mInt95C;                // 0x95C unknown use: 0 after Init
    COORD3 mPos960;             // 0x960 unknown use: zero after Init
    float mFloat96C;            // 0x96C unknown use: 0 after Init
    float mFloat970;            // 0x970 unknown use: 0 after Init
    int mInt974;                // 0x974 unknown use: 0 after Init
    int mInt978;                // 0x978 unknown use: 0 after Init
    int mInt97C[8];             // 0x97C whether GetBodyPoints has worked out a point this update
    COORD3 mPos99C[8];          // 0x99C the points: hands, feet and other parts of the body
    int mBatHand;               // 0x9FC the hand the player bats with: 0 right, 1 left
    int mThrowHand;             // 0xA00 the hand the player throws with
    int mPitcherHand;           // 0xA04 the hand the other team's pitcher throws with
    bool mLeftHanded;           // 0xA08 left-handed in the current slot
    cBattingRatings mBattingRatings; // 0xA0C
    float mModelScaleFactor;    // 0xAB4 factor used for all three model axes
    cWarpObject* mNodeAB8;      // 0xAB8 the pose the player's model shows
    float mPosedTime;           // 0xABC the picture time the shown pose was worked out for
    float mLookedTime;          // 0xAC0 the picture time the head was last turned to look
    int mDustOn;                // 0xAC4 the player is kicking up dust
    float mDustStart;           // 0xAC8 when the dust starts and ends, -1 for none
    float mDustEnd;             // 0xACC
    float mDustTime;            // 0xAD0 when the last puff was added, -1 for none
    COORD3 mDustDirection;      // 0xAD4 the way the player goes while they kick it up
    int mQueuedAnimation;       // 0xAE0 the animation the player plays as soon as they can, or 0
    float mQueuedTime;          // 0xAE4 when it was asked for, -1 for none
    int mAnimationQueued;       // 0xAE8
    // Where the player looks. The point is one on the field, or an object's place.
    COORD3 mLookPoint;          // 0xAEC (0, -1000, 0) after Init
    COORD3 mLastLookPoint;      // 0xAF8 where they looked before, while the head turns away from it
    cSceneObject* mLookObject;  // 0xB04 set when mLookKind is LOOK_KIND_OBJECT
    int mLookKind;              // 0xB08 an eLookKind
    int mLookState;             // 0xB0C an eLookState
    float mLookTime;            // 0xB10 how far the head has turned: seconds out of mLookDuration
    float mLookDuration;        // 0xB14
    float mLookTimeLeft;        // 0xB18 seconds until the player stops looking, -1 for no limit
    int mLookSide;              // 0xB1C the shoulder they look over at what is right behind them: 1,
                                //       2, or 0 when it is not
    // The look of the recorded pose being shown.
    COORD3 mShownLookPoint;     // 0xB20
    COORD3 mShownLastLookPoint; // 0xB2C where they looked before, passed on with that look
    float mShownLookWeight;     // 0xB38 how far the head has turned, 0 to 1
    unsigned int mLookAtBall : 1;       // 0xB3C the object is the ball
    unsigned int mShownLookAtBall : 1;
    unsigned int mLookOverShoulder : 1; //       look at the point even when it is behind
    unsigned int mWatchingBall : 1;     //       the head follows the ball in play
    // The cheats of the players CheckSpecialNames looks for. The debug menu can give the first and
    // the third to everybody.
    unsigned int mBreakBatCheat : 1;    // breaks the bat when they hit; the bat is half as thick
    unsigned int mFlagB3C_5 : 1;        // unknown: only written by matched code
    unsigned int mPowerHitterCheat : 1;
    unsigned int mBigBatCheat : 1;      // the bat is twice as thick
    unsigned int mBitsB3C_0 : 24;   //       unknown: not read by matched code
    float mSwingX;              // 0xB40 where a swing in the menus goes, 0 to 1 each way
    float mSwingY;              // 0xB44
    int mIsBunting;             // 0xB48 and whether it is a bunt
    int mFixedBattingSignature; // 0xB4C the batting signature id when the scene's kind is 1
    int mFixedPitchingSignature;// 0xB50 the pitching signature id when the scene's kind is 1
    int mUpdateHalf;            // 0xB54 the half of the players this one is updated with, 0 or 1
    cActorRenderClient* mBodyPart; // 0xB58 the parts of the model once looked up: the body
    cActorRenderClient* mHeadPart; // 0xB5C the head
    cActorRenderClient* mShadowPart; // 0xB60 the model that casts the shadow
    int mIntB64;                // 0xB64 unknown use: 0 after Init
    int mIntB68;                // 0xB68 frames left of the marker for no player collisions
    int mIntB6C;                // 0xB6C unknown use: 0 after Init
    int mIntB70;                // 0xB70 unknown use: 0 after Init
    int mIntB74;                // 0xB74 set once a script has shown the pitcher warm up; 0 after Init
    float mFloatB78;            // 0xB78 unknown use: 1 after Init
};

// The tuning record registered under "Throw_Meter". The error curve lives separately.
class cThrowMeterTunables : public cTunables {
public:
    cThrowMeterTunables();
    virtual ~cThrowMeterTunables() {}
    virtual void Register();
    virtual const char* GetName() { return sClassName; }
    virtual unsigned int GetTypeId() { return 0x4DACE415; }
    virtual cTunables* Create();
    // The throw meter has no extra work for this tuning hook.
    virtual void Slot8(unsigned int nameHash) {}

    float GetHighestMeter() { return sHighestMeter; }
    float GetUnkD610() { return sUnkD610; }
    // Where the meter stops for the worst throw a fielder can be expected to make, and the best.
    float GetWorstThrowMeter() { return sWorstThrowMeter; }
    float GetBestThrowMeter() { return sBestThrowMeter; }

private:
    static const char* sClassName; // the name the game looks the settings up by
    static float sWorstThrowMeter;
    static float sBestThrowMeter;
    static float sUnkD608;
    static float sUnkD60C;
    static float sUnkD610;
    static float sUnkD614;
    static float sUnkD618;
    static float sUnkD61C;
    static float sUnkD620;
    static float sUnkD624;
    static float sUnkD628;
    static float sUnkD62C;
    static float sHighestMeter;    // the most the throw meter counts for
};

// How many players exist.
extern int gPlayerCount;

// Maps a chooser context to the partner context involved in its last selection.
struct cChooseCache {
    // Starts with no owner recorded.
    cChooseCache();
    // Reads one recorded partner or returns zero when the owner is absent.
    cChooseContext* Get(cChooseContext* context, int index);
    // Records the partner list for this owner. This build has room for one partner.
    int Remember(cChooseContext* context, int count, cChooseContext* const* partners);
    // Clears the record if it belongs to context.
    void Forget(cChooseContext* context);
    // Finds the owner that references a partner, if any.
    cChooseContext* FindOwner(cChooseContext* partner);

private:
    enum { ENTRY_COUNT = 1, PARTNER_COUNT = 1 };

    struct Entry {
        cChooseContext* mContext;
        cChooseContext* mPartners[PARTNER_COUNT];
        int mCount;
    };
    Entry mEntries[ENTRY_COUNT];
};

// The cache Init clears each player from.
extern cChooseCache gChooseCache;


#endif
