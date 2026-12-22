// player.cpp: the player object, and the attribute modifiers that adjust the ratings players
// read from the database.
// File: EA's path string "/mvp2004/source/common/ai/player/player.cpp" (asserts' __FILE__), the
// first of the player object's files in path order, which the object's code follows
// (docs/filemap.md). Built inside player_all.cpp. Its start is the object's first function
// (0x8023BD88); its end is open.
#include "common/ai/player/player.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/bat.h"
#include "eagl/transform.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/ai/umpire/umpireai.h"
#include "gc/exception/gameloop.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/bench/benchai.h"
#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/general/stadium.h"
#include "common/ai/scenes/scenestates.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/animationmarkers.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/userpickupballgoal.h"
#include "common/animation/movementgoal.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/presentationcamera.h"
#include "common/ai/pitcher/pitcherai.h"
#include "eagl/device.h"
#include "eagl/spheremapmanager.h"
#include "eagl/state.h"
#include "eagl/tevstage.h"
#include "eagl/viewport.h"
#include "unk/native_render_model.h"
#include "common/script/scriptcommandcontext.h"
#include "common/geomlib/geom.h"
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomlib.h"
#include "common/geomlib/geomray.h"
#include "common/geomlib/geomskeleton.h"
#include "common/spline.h"
#include "eagl/skeleton.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gamelib/gamelib.h"
#include "gc/exception/basepositions.h"
#include "gc/exception/floatcolor.h"
#include "unk/actorrenderclient.h"
#include "unk/debugtext.h"
#include "unk/native_render_api.h"
#include "unk/unk_803249D4.h"
#include <math.h>
#include <stdio.h>

// The highest rating, and the highest level of a rating kept on the level scale.
#define MAX_RATING 99
#define MAX_LEVEL 15

// The rating each level starts at, lowest first. The last entry is past any rating.
static const int sLevelRatings[] = {
    0, 10, 20, 30, 40, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 99, 101
};

// What each rating gains in the majors and in the minor leagues, by slot.
static int sMajorLeagueBoosts[NUM_ATTRS] = { 0 };
static int sMinorLeagueBoosts[NUM_ATTRS] = {
    0, 20, 20, 10, 0, 20, 30, 0, 0, 0, 15, 15, 0, 20, 25
};

cAttributeOverride gAttributeOverride;
cAttributeBoost gAttributeBoost;

// Two zero points this file holds and does not read.
#include "common/ai/general/zeropoints.h"
#include "common/database/leagues.h"

// The settings every player shares. The records hold nothing: the numbers are their classes' own.
static cPlayerFieldingTuning sFieldingTuning;
static cPlayerModelScaleTuning sModelScaleTuning;
static cThrowMeterTunables sThrowMeterTunables;
static cPlayerRatingThresholdTuning sRatingThresholdTuning;
static cPlayerAttributeBlendTuning sAttributeBlendTuning;
static cPlayerTuningUnkCCF0 sTuningUnkCCF0;
static cPlayerThrowRatingTuning sThrowRatingTuning;
static cPlayerTuningUnkCCF8 sPickoffTuning;
static cPlayerInjuryTuning sInjuryTuning;

// The error a throw picks up along the throw meter.
static cSpline sThrowErrorSpline;

// The slot a pitcher rating id adjusts: ids 4, 9, 14, 19 and 24 are control, 0 and 27 stamina.
int cAttributeModifier::PitcherSlot(int id)
{
    int slot = ATTR_UNUSED;
    switch (id) {
    case 4: case 9: case 14: case 19: case 24:
        slot = ATTR_PITCHCONTROL;
        break;
    case 0: case 27:
        slot = ATTR_PITCHERSTAMINA;
        break;
    }
    return slot;
}

// The slot a player rating id adjusts: ids 12 to 21 are bunting through baserunning.
int cAttributeModifier::PlayerSlot(int id)
{
    if (id >= 12 && id <= 21)
        return id - 9;
    return ATTR_UNUSED;
}

// The slot a batter rating id adjusts: contact or power.
int cAttributeModifier::BatterSlot(int id)
{
    int slot = ATTR_UNUSED;
    switch (id) {
    case 0:
        slot = ATTR_CONTACT;
        break;
    case 1:
        slot = ATTR_POWER;
        break;
    }
    return slot;
}

// Starts switched off.
cAttributeModifier::cAttributeModifier() : mOn(0)
{
}

// Whether this modifier changes the pitcher rating id now. With needOn 1, only while the debug
// menu has it switched on.
int cAttributeModifier::ChangesPitcherAttribute(int id, int needOn)
{
    int changes = 0;
    if (needOn == 1 && !IsOn())
        return 0;
    if (IsActive()) {
        int slot = PitcherSlot(id);
        changes = slot > ATTR_UNUSED && slot < NUM_ATTRS;
    }
    return changes;
}

// Whether this modifier changes the batter rating id now (needOn as above).
int cAttributeModifier::ChangesBatterAttribute(int id, int needOn)
{
    int changes = 0;
    if (needOn == 1 && !IsOn())
        return 0;
    if (IsActive()) {
        int slot = BatterSlot(id);
        changes = slot > ATTR_UNUSED && slot < NUM_ATTRS;
    }
    return changes;
}

// Whether this modifier changes the player rating id now (needOn as above).
int cAttributeModifier::ChangesPlayerAttribute(int id, int needOn)
{
    int changes = 0;
    if (needOn == 1 && !IsOn())
        return 0;
    if (IsActive()) {
        int slot = PlayerSlot(id);
        changes = slot > ATTR_UNUSED && slot < NUM_ATTRS;
    }
    return changes;
}

// The batter rating id's value for team side after this modifier.
int cAttributeModifier::AdjustBatterAttribute(int id, int value, int side)
{
    int slot = BatterSlot(id);
    return Adjust(slot, value, side);
}

// The player rating id's value for team side after this modifier.
int cAttributeModifier::AdjustPlayerAttribute(int id, int value, int side)
{
    int slot = PlayerSlot(id);
    return Adjust(slot, value, side);
}

// The pitcher rating id's value for team side after this modifier.
int cAttributeModifier::AdjustPitcherAttribute(int id, int value, int side)
{
    int slot = PitcherSlot(id);
    return Adjust(slot, value, side);
}

// Whether slot holds a level (0 to MAX_LEVEL) rather than a rating (0 to MAX_RATING).
static int IsLevelSlot(int slot)
{
    int isLevel = 0;
    if (slot == ATTR_BUNTING || slot == ATTR_THROWSTR || slot == ATTR_THROWACC
        || slot == ATTR_FIELDING || slot == ATTR_RANGE || slot == ATTR_DURABILITY
        || slot == ATTR_PLATEDISCIPLINE || slot == ATTR_STEALAGGRESS
        || slot == ATTR_BASERUNNING)
        isLevel = 1;
    return isLevel;
}

// The level a rating falls in: the last level whose start it reaches. The loop runs to the
// table's size in bytes, not its count, so a rating of 101 or more reads past the table.
static int RatingToLevel(int rating)
{
    for (int i = 0; i < sizeof(sLevelRatings); i++)
        if (sLevelRatings[i] > rating)
            return i > 0 ? i - 1 : 0;
    return sizeof(sLevelRatings) - 1;
}

// Whether the debug menu has this modifier switched on.
int cAttributeModifier::IsOn()
{
    return mOn;
}

void cAttributeModifier::SetOn(int on)
{
    mOn = on;
}

// Applies this modifier to the pitcher rating id's value in place, if it changes it.
void cAttributeModifier::ModifyPitcherAttribute(int id, int* value, int side, int needOn)
{
    if (ChangesPitcherAttribute(id, needOn))
        *value = AdjustPitcherAttribute(id, *value, side);
}

// Applies this modifier to the player rating id's value in place, if it changes it.
void cAttributeModifier::ModifyPlayerAttribute(int id, int* value, int side, int needOn)
{
    if (ChangesPlayerAttribute(id, needOn))
        *value = AdjustPlayerAttribute(id, *value, side);
}

// Applies this modifier to the batter rating id's value in place, if it changes it.
void cAttributeModifier::ModifyBatterAttribute(int id, int* value, int side, int needOn)
{
    if (ChangesBatterAttribute(id, needOn))
        *value = AdjustBatterAttribute(id, *value, side);
}

// The debug menu's starting values.
void cAttributeSet::SetDefaults()
{
    mValue[ATTR_CONTACT] = 67;
    mValue[ATTR_POWER] = 54;
    mValue[ATTR_BUNTING] = 55;
    mValue[ATTR_SPEED] = 62;
    mValue[ATTR_THROWSTR] = 65;
    mValue[ATTR_THROWACC] = 65;
    mValue[ATTR_FIELDING] = 65;
    mValue[ATTR_RANGE] = 65;
    mValue[ATTR_DURABILITY] = 75;
    mValue[ATTR_PLATEDISCIPLINE] = 70;
    mValue[ATTR_STEALAGGRESS] = 30;
    mValue[ATTR_BASERUNNING] = 55;
    mValue[ATTR_PITCHCONTROL] = 55;
    mValue[ATTR_PITCHERSTAMINA] = 55;
}

// Switched on, both teams at the defaults.
cAttributeOverride::cAttributeOverride()
{
    SetOn(1);
    mSets[0].SetDefaults();
    mSets[1].SetDefaults();
}

// The menu's value for slot on team side, limited to a rating.
int cAttributeOverride::Get(int slot, int side)
{
    int value = mSets[side].mValue[slot];
    value = CLAMP(value, 0, MAX_RATING);
    return value;
}

// The rating becomes the menu's value; a level slot takes the level that value falls in.
int cAttributeOverride::Adjust(int slot, int value, int side)
{
    int result = mSets[side].mValue[slot];
    result = CLAMP(result, 0, MAX_RATING);
    if (IsLevelSlot(slot))
        result = RatingToLevel(result);
    return result;
}

void cAttributeOverride::Set(int slot, int side, int value)
{
    mSets[side].mValue[slot] = value;
}

void cAttributeSet::Clear()
{
    for (int i = 0; i < NUM_ATTRS; i++)
        mValue[i] = 0;
}

// Switched off, at level 0.
cAttributeBoost::cAttributeBoost()
{
    mLevel = 0;
    SetOn(0);
}

// How high a league is: the majors, then the three levels of the minors.
enum eLeagueLevel {
    LEAGUELEVEL_MAJORS,
    LEAGUELEVEL_AAA,
    LEAGUELEVEL_AA,
    LEAGUELEVEL_A
};


// Sets the boosts for a new game: none for the majors and the same table for every minor league.
void cAttributeBoost::StartGame(cTPScene* scene)
{
    mBoosts[0] = sMajorLeagueBoosts;
    mBoosts[1] = sMinorLeagueBoosts;
    mBoosts[2] = sMinorLeagueBoosts;
    mBoosts[3] = sMinorLeagueBoosts;
    cInGameState* game = scene->mBackend->mGame.mState;
    int home = game->mTeams[0].mTeamInfo.ReadInt(0, 0);
    int away = game->mTeams[1].mTeamInfo.ReadInt(0, 0);
    if (home == 10)
        home = 0;
    if (away == 10)
        away = 0;
    int homeLevel = GetLeagueLevel(home);
    int awayLevel = GetLeagueLevel(away);
    eLeagueLevel homeBoost = CLAMP((eLeagueLevel)homeLevel, LEAGUELEVEL_MAJORS, LEAGUELEVEL_A);
    eLeagueLevel awayBoost = CLAMP((eLeagueLevel)awayLevel, LEAGUELEVEL_MAJORS, LEAGUELEVEL_A);
    mLevel = homeBoost > awayBoost ? awayBoost : homeBoost;
    mActive = mLevel >= LEAGUELEVEL_AAA && mLevel <= LEAGUELEVEL_A;
}

// The boost for slot on team side's rating; a level slot moves by the level the boost falls in.
int cAttributeBoost::Adjust(int slot, int value, int side)
{
    int boost = Boosts()[slot];
    if (IsLevelSlot(slot))
        return CLAMP(value + RatingToLevel(boost), 0, MAX_LEVEL);
    return CLAMP(value + boost, 0, MAX_RATING);
}

int cAttributeBoost::Get(int slot)
{
    return Boosts()[slot];
}

void cAttributeBoost::Set(int slot, int value)
{
    Boosts()[slot] = value;
}

// The boosts for the current level.
int* cAttributeBoost::Boosts()
{
    return mBoosts[mLevel];
}

// Switched off, no adjustment.
cTeamAttributeModifier::cTeamAttributeModifier()
{
    SetOn(0);
    Reset();
}

void cTeamAttributeModifier::Reset()
{
    mDeltas.Clear();
}

// The team's adjustment for slot added to the rating; a level slot moves by the level the
// adjustment falls in.
int cTeamAttributeModifier::Adjust(int slot, int value, int side)
{
    int delta = mDeltas.mValue[slot];
    if (IsLevelSlot(slot))
        return CLAMP(value + RatingToLevel(delta), 0, MAX_LEVEL);
    return CLAMP(value + delta, 0, MAX_RATING);
}

void cTeamAttributeModifier::Set(int slot, int value)
{
    mDeltas.mValue[slot] = value;
}

// How the difficulty and the speed sliders change how fast the player runs: 0.8 to 1.2 times their
// speed. 1 for players who don't run in a game.
float cPlayer::GetRunSkillScale()
{
    cTPScene* scene = mScene;
    if (scene->mMode == 1)
        return 1.0f;
    int slot = mSlot;
    if (slot < 0 || slot > 13 || !scene)
        return 1.0f;
    int fielder = slot >= 0 && slot < NUM_INFIELDERS + NUM_OUTFIELDERS;
    int runner = slot >= 9 && slot <= 12;
    int cpu = scene->GetControllerSlot(mInt708) == -1;
    int difficulty = cpu ? GetUserDifficulty() : GetDifficulty();   // read and never used
    int outfielder = slot >= NUM_INFIELDERS && slot < NUM_INFIELDERS + NUM_OUTFIELDERS;
    float scale = 1.0f;
    if (fielder) {
        if (cpu) {
            if (outfielder) {
                scale = GetTuningBlend(TUNING_CPU_OUTFIELDER_SPEED);
                const float change[4] = { -0.1f, -0.1f, -0.05f, -0.0f };
                scale += change[GetDifficulty()];
            } else {
                scale = GetTuningBlend(TUNING_CPU_INFIELDER_SPEED);
                const float change[4] = { -0.3f, -0.3f, -0.3f, -0.25f };
                scale += change[GetDifficulty()];
            }
        } else if (outfielder) {
            if (mScene->mUnk700->mFielderAI->IsLivePlaySceneState1()) {
                scale = GetTuningBlend(TUNING_OUTFIELDER_ASSISTED_SPEED);
                const float change = 0.05f;
                scale += change;
            } else {
                scale = GetTuningBlend(TUNING_OUTFIELDER_MANUAL_SPEED);
                const float change = 0.2f;
                scale += change;
            }
        } else {
            if (mScene->mUnk700->mFielderAI->IsLivePlaySceneState1()) {
                scale = GetTuningBlend(TUNING_INFIELDER_ASSISTED_SPEED);
            } else {
                scale = GetTuningBlend(TUNING_INFIELDER_MANUAL_SPEED);
                const float change = 0.2f;
                scale += change;
            }
        }
    } else if (runner) {
        if (cpu)
            scale = GetTuningBlend(TUNING_CPU_BASERUNNING_SPEED);
        else
            scale = GetTuningBlend(TUNING_BASERUNNING_SPEED);
    }
    scale = Interpolate(0.8f, scale, 1.2f);
    return scale;
}

// Supplies the settings shared by the fielder's position and pursuit checks.
cPlayerFieldingTuning* cPlayer::GetFieldingTuning()
{
    return &sFieldingTuning;
}

// Identifies the player's shared model-scale tuning record.
cPlayerModelScaleTuning* cPlayer::GetModelScaleTuning()
{
    return &sModelScaleTuning;
}

// Returns the shared throw-meter settings for this player.
cThrowMeterTunables* cPlayer::GetThrowMeterTunables()
{
    return &sThrowMeterTunables;
}

// Supplies the settings used by the player's rating threshold checks.
cPlayerRatingThresholdTuning* cPlayer::GetRatingThresholdTuning()
{
    return &sRatingThresholdTuning;
}

// Supplies the settings associated with the player's attribute blend.
cPlayerAttributeBlendTuning* cPlayer::GetAttributeBlendTuning()
{
    return &sAttributeBlendTuning;
}

// Supplies the shared throw-rating settings.
cPlayerThrowRatingTuning* cPlayer::GetThrowRatingTuning()
{
    return &sThrowRatingTuning;
}

// Supplies the shared settings consulted by the pitching adjustment.
cPlayerTuningUnkCCF8* cPlayer::GetPitchingAdjustmentTuning()
{
    return &sPickoffTuning;
}

// Supplies the shared registration for player injury settings.
cPlayerInjuryTuning* cPlayer::GetInjuryTuning()
{
    return &sInjuryTuning;
}

// Builds the player's parts, counts it, makes sure the shared action pool exists, clears the
// per-slot tables and resets the player for play.
cPlayer::cPlayer(cTPScene* scene, int int704, int int708, unsigned char byte70C)
    : cPlayerActor(3, scene), cPlayerPitcher(this), cPlayerRunnerWatch(this),
      cPlayerStatistics(this), cPlayerRatings(this), cPlayerPart58C(this), mInt704(int704),
      mInt708(int708), mByte70C(byte70C), mBattingRatings(this)
{
    gPlayerCount++;
    mActions = 0;
    InitPool();
    for (int i = 0; i < 3; i++)
        mNodes618[i] = 0;
    for (int i = 0; i < 6; i++) {
        mChoices628[i] = 0;
        mShownLevels[i].mShown = 4;
        mShownLevels[i].mWanted = 4;
        mShownLevels[i].mChangeFrame = 0;
        mModelChanged[i] = 0;
        mFloat6D4[i] = 1e13f;
        mModelReady[i] = 0;
        mInt640[i] = 0;
    }
    mFaceTextures = 0;
    mNodeAB8 = 0;
    mBodyPart = 0;
    mHeadPart = 0;
    mGearPart = 0;
    Init();
}

void cPlayer::Init()
{
    int i = 0;
    cPlayerActor::Init();
    cPlayerPitcher::Reset();
    cPlayerRunnerWatch::Reset();
    cPlayerPart58C::Reset();
    mBattingRatings.Reset();
    mRepeatedCatch.Reset();
    mFloat614 = 0.0f;
    mFlag71C_1000 = 0;
    SetActions(0, 0);
    mFloat624 = 0.0f;
    mShownLevel = 3;
    mDrawnLevel = 4;
    for (i = 0; i < 4; i++)
        mArea[i] = 0;
    mWallCheckPosition = gZeroCoord3;
    mBits71C = 0;
    mHeldOffWall = 0;
    mFlag71C_4000 = 0;
    mFlag71C_2000 = 0;
    mHasLastLookPoint = 0;
    mHasShownLastLook = 0;
    mFloat720 = 65.26f;
    mFloat724 = 157.7f;
    mFloat728 = 220.7f;
    mFloat72C = 263.2f;
    mInt730 = -1;
    mRecord734.Set(kValue00, 0.0f);
    mRecord734.Set(kValue01, mFloat728);
    mRecord734.Set(kValue02, 0.0f);
    mRecord734.Set(kValue03, 2);
    mRecord734.Set(kValue04, 0.0f);
    mRecord734.Set(kValue05, 0.0f);
    mRecord734.Set(kValue06, 0.0f);
    mRecord734.Set(kValue07, 0.0f);
    mRecord734.Set(kValueCatchDirection, 0.0f);
    mRecord734.Set(kValue09, -1.0f);
    mRecord734.Set(kValue10, -1.0f);
    mRecord734.Set(kValue11, 0);
    mRecord734.Set(kValue12, 0.0f);
    mRecord734.Set(kValue13, 1);
    mRecord734.Set(kValue15, 0);
    mRecord734.Set(kValue16, 0.0f);
    mRecord734.Set(kValue17, 0.0f);
    mRecord734.Set(kValue18, 0);
    mRecord734.Set(kValue19, 0.0f);
    mRecord734.Set(kValue20, 0);
    mRecord734.Set(kValue21, 0);
    mRecord734.Set(kValue22, 0.0f);
    mRecord734.Set(kValue23, 0.0f);
    mRecord734.Set(kValue24, 0.0f);
    mRecord734.Set(kValue25, 0);
    mRecord734.Set(kValue26, 0.0f);
    mRecord734.Set(kValue27, 1.0f);
    mRecord734.Set(kValueStepDirection, 0.0f);
    mRecord734.Set(kValueStepFacing, 0.0f);
    mRecord734.Set(kValue30, 0);
    mRecord734.Set(kValueMedDistDirection, 0.0f);
    mRecord734.Set(kValueStrafeDirection, 0.0f);
    mRecord734.Set(kValue34, 0.0f);
    mRecord734.Set(kValue35, 0);
    mRecord734.Set(kValue36, 0);
    mRecord734.Set(kValue37, 0);
    mRecord734.Set(kValue38, 0.0f);
    mRecord734.Set(kValue39, 5);
    mRecord734.Set(kValueDiveDirection, 0.0f);
    mRecord734.Set(kValue41, 0);
    mRecord734.Set(kValue42, 0);
    mRecord734.Set(kValue43, 0);
    mRecord734.Set(kValue44, 0);
    mRecord734.Set(kValue45, 0);
    mRecord734.Set(kValue46, -1000.0f);
    mRecord734.Set(kValue47, -1000.0f);
    mRecord734.Set(kValue48, 0.0f);
    mRecord734.Set(kValue49, 0);
    mFloat8D0 = 0.0f;
    mInt8D4 = 0;
    mInt8D8 = 0;
    mFloat8E8 = 0.0f;
    mFloat8EC = 1.0f;
    mThrowKind = kThrowNone;
    mThrowSelection = 0;
    mPos8F8 = gZeroCoord3;
    mFloat904 = 0.0f;
    mWatchedBall = 0;
    mInt914 = 0;
    mCatchGoal910 = 0;
    mFloat90C = 0.0f;
    mPlayer918 = 0;
    mPos91C = gNoCoords;
    mTagRunner = 0;
    mInt92C = 15;
    mInt930 = 0;
    mInt938 = 0;
    mPos93C = gZeroCoord3;
    ClearPos93C();
    mPos948 = gZeroCoord3;
    ClearPos948();
    mFloat954 = 0.0f;
    mInt958 = 0;
    mInt95C = 0;
    mPos960 = gZeroCoord3;
    mFloat96C = 0.0f;
    mFloat970 = 0.0f;
    mInt974 = 0;
    mInt978 = 0;
    for (i = 0; i < 8; i++) {
        mInt97C[i] = 0;
        mPos99C[i] = gZeroCoord3;
    }
    mThrowHand = 0;
    mBatHand = 0;
    mPitcherHand = 0;
    mLeftHanded = 0;
    mPosedTime = 0.0f;
    mLookedTime = 0.0f;
    mDustOn = 0;
    mDustStart = -1.0f;
    mDustEnd = -1.0f;
    mDustTime = -1.0f;
    mDustDirection = gZeroCoord3;
    mQueuedAnimation = 0;
    mQueuedTime = -1.0f;
    mAnimationQueued = 0;
    mLookPoint = gZeroCoord3;
    mLookPoint.y = -1000.0f;
    mLastLookPoint = gZeroCoord3;
    mLookObject = 0;
    mLookKind = LOOK_KIND_NONE;
    mLookState = LOOK_NONE;
    mLookAtBall = 0;
    mLookTime = 0.0f;
    mLookDuration = 0.0f;
    mLookTimeLeft = -1.0f;
    mShownLookPoint = gZeroCoord3;
    mShownLastLookPoint = gZeroCoord3;
    mShownLookWeight = 0.0f;
    mShownLookAtBall = 0;
    mLookSide = 0;
    mLookOverShoulder = 0;
    mWatchingBall = 0;
    mBreakBatCheat = 0;
    mFlagB3C_5 = 0;
    mPowerHitterCheat = 0;
    mBigBatCheat = 0;
    mFloatB40 = 0.0f;
    mFloatB44 = 0.0f;
    mIntB48 = 0;
    mFixedBattingSignature = 0;
    mFixedPitchingSignature = 0;
    mUpdateHalf = 0;
    mIntB64 = 0;
    mIntB68 = 0;
    mIntB6C = 0;
    mIntB70 = 0;
    mIntB74 = 0;
    mFloatB78 = 1.0f;
    for (i = 0; i < 3; i++) {
        if (mNodes618[i])
            mNodes618[i]->StartState(0.0f, 0, 0);
    }
    SetDefaultAppearance();
    cTPScene* scene = mScene;
    if (scene->mMode != 1 && mInt708 != 2 && mInt704 != 0) {
        cInGameTeam* team = &scene->mBackend->mGame.mState->mTeams[mInt708];
        int managerID = team->mRecord.mManagerID;
        if (managerID != 0 && managerID == mInt704)
            LoadManagerAppearance();
        else {
            LoadAppearance();
            Unk8024C0D0();
            CheckSpecialNames();
        }
    }
    RefreshRunRates();
    mAnimFixed = 0;
    gChooseCache.Forget(this);
}

void cPlayer::InitPool()
{
    if (sActionPool == 0) {
        sActionPool = new (0) cPlayerAction[80];
        sActionPool[0].mPrev = 0;
        for (int i = 0; i < 79; i++) {
            sActionPool[i].mNext = sActionPool + i + 1;
            sActionPool[i].mNext->mPrev = sActionPool + i;
            sActionPool[i].mOwner = 0;
        }
        sActionPool[79].mNext = 0;
        sFreeActions = sActionPool;
    }
}

// Scales the model uniformly from the player's size in inches.
void cPlayer::SetModelScaleFromSize(float sizeInches)
{
    mAppearance.mHeight = (int)sizeInches;
    cPlayerModelScaleTuning* tuning = GetModelScaleTuning();
    mModelScaleFactor = (unsigned int)mAppearance.mHeight / (tuning->sReferenceSizeFeet * 12.0f);
    SetScale(mModelScaleFactor, mModelScaleFactor, mModelScaleFactor);
}

// Returns the player to its initial state and refreshes its animation client.
void cPlayer::ResetPlayer()
{
    Init();
    ClientSlot13();
}

// Clears the state owned by the player's baserunning part.
void cPlayer::ResetRunningState()
{
    cPlayerPart58C::Reset();
}

// Frees what the player holds; the last player to go frees the action pool.
cPlayer::~cPlayer()
{
    gPlayerCount--;
    SetActions(0, 0);
    if (mNodeAB8) {
        delete mNodeAB8;
        mNodeAB8 = 0;
    }
    if (gPlayerCount == 0) {
        delete[] sActionPool;
        sActionPool = 0;
    }
    for (int i = 0; i < 3; i++) {
        if (mNodes618[i]) {
            delete mNodes618[i];
            mNodes618[i] = 0;
        }
    }
}

// Splits the players in two so that only half of them are updated each frame. While the player is
// out of sight the two teams take turns; otherwise the fielders share a turn, but for the catcher,
// who goes with the batting team and the umpires.
int cPlayer::GetUpdateHalf()
{
    int fieldingSide = mScene->mBackend->mGame.mState->mState.GetFieldingSide();
    int battingSide = mScene->mBackend->mGame.mState->mState.GetBattingSide();
    int side = mInt708;
    int slot = mSlot;
    if (mModelNoPose)
        return side == fieldingSide;
    if (side == battingSide || slot == 14)
        return 0;
    if (slot == 1)
        return 0;
    return 1;
}

// Updates the batter, who moves every frame, and the first half of the other players, who move two
// frames at a time.
void cPlayer::ClientSlot6()
{
    if (mSlot == 9) {
        gFrameStep = 1;
        ClientSlot5();
    } else if (mUpdateHalf) {
        gFrameStep = 2;
        ClientSlot5();
    }
}

// The same for the second half of the players.
void cPlayer::ClientSlot7()
{
    if (mSlot == 9) {
        gFrameStep = 1;
        ClientSlot5();
    } else if (!mUpdateHalf) {
        gFrameStep = 2;
        ClientSlot5();
    }
}

extern "C" {
void fn_8037F3E4(cAnimationNode* node, int);
}

// Moves the player on by a frame. Everyone in the dugout or the bullpen stands still while no
// camera can see them, and only the batter and the runners go on while a play is simulated to its
// end. The player works at the action they are on, goes to the next one when it is done, and stays
// on the ground, which is not flat everywhere.
void cPlayer::ClientSlot5()
{
    if ((mSlot == 13 || mSlot == 17 || IsBullpenPitcher() || IsBullpenCatcher())
            && !mScene->Unk801A2400())
        return;
    if (mIntB68)
        mIntB68 -= gFrameStep;
    mRecord734.UsePlan();
    if (mScene) {
        if (mScene->mSimulateToEndOfPlay && !(mSlot >= 9 && mSlot <= 12))
            return;
        cBatActor* bat = mScene->mBat;
        if (bat->mPlayer == this) {
            int colour = mAppearance.mBatColour;
            bat->mUnk380 = colour > 7 ? 7 : colour;
        }
        AdvanceCounter8D4();
        AdvanceCounter8E0();
        mNodes618[0]->mUnk85C = 0;
        for (int i = 0; i < 8; i++)
            mInt97C[i] = 0;
        if (mScene && !mModelNoPose) {
            if (mHeldBall)
                mInt938 = 1;
            if (mSlot >= 9 && mSlot <= 12)
                mInt938 = 1;
            COORD3 before = mPosition;
            cAnimActor::ClientSlot5();
            mRecord734.UseLive();
            cPlayerAction* action = mActions;
            if (action && !gChooseCache.FindOwner(this)) {
                int result = action->Update();
                if (!mModelNoPose) {
                    while (result == 2) {
                        cPlayerAction* next = action->mNext;
                        action->mSkip = 1;
                        if (!next)
                            break;
                        result = next->Update();
                        action = next;
                    }
                    if (!mModelNoPose && (result == 0 || result == 3)) {
                        cPlayerAction* next = action->mNext;
                        if (next) {
                            action->mNext = 0;
                            next->mPrev = 0;
                        }
                        mActions = next;
                        ReturnPooledActions(action);
                    }
                }
            }
            if (HasPose()) {
                for (int i = 0; i < 3; i++) {
                    if (i == 0 && mInt938) {
                        fn_8037F3E4(mNodes618[i], 2);
                        mInt938 = 0;
                    } else
                        fn_8037F3E4(mNodes618[i], 0);
                }
                mNodes618[0]->FinishPose(0);
                UpdateLook();
                UpdateDust();
                UpdateQueuedAnimation();
                if ((short)mBits71C > 0)
                    mBits71C--;
            }
            COORD3 position = mPosition;
            float height = 0.0f;
            cStadium* stadium = mScene->mStadium;
            if (stadium)
                height = stadium->GetHeight(position);
            height += mFloat624;
            position.y = height;
            SetPosition(position);
            float movedX = position.x - before.x;
            float movedZ = position.z - before.z;
            const float part = 0.1f;
            mFloat8E8 += (movedX * movedX + movedZ * movedZ - mFloat8E8) * part;
        }
    }
    UpdateRepeatedCatch(this);
}

extern signed char lbl_806EF9C6;
extern bool gDisplayNames;
extern int lbl_8068CD0C;
extern int lbl_8061D394;
extern int lbl_8061D2B0;
extern float lbl_8061D488;

// Goes on with a catch that lasts for some frames: tries it again with the left hand where it is
// now. A ball already in hand calls it off.
void cPlayer::UpdateRepeatedCatch(cPlayer* player)
{
    if (player->mRepeatedCatch.mFramesLeft > 0.0f) {
        if (player->mHeldBall && player->mHeldBall->mAttachedPlayer) {
            player->mRepeatedCatch.mFramesLeft = 0.0f;
        } else {
            player->mRepeatedCatch.mFramesLeft -= 1.0f;
            mInt938 = 1;
            COORD3 hand;
            player->mNodeAB8->GetNode(lbl_806EF9C6, &hand, 0, 0);
            if (hand.y < 0.0f)
                hand.y = 0.0f;
            TryCatch(&hand, player->mRepeatedCatch.mKind, player->mRepeatedCatch.mDifficulty,
                     player->mRepeatedCatch.mIsJuggle, player->mRepeatedCatch.mIsBackHand,
                     player->mRepeatedCatch.mIsBareHand, player->mRepeatedCatch.mIsOverShoulder,
                     player->mRepeatedCatch.mIsDrop, 1);
        }
    }
}

extern "C" {
COORD3 fn_80183A44(cStadium* stadium, int side, int spot);
int fn_801850B4(cStadium* stadium, const COORD3* position, int side, float* height);
int fn_8037EDFC(cAnimationNode* node, int bone, int, COORD3* position, MATRIX3* rotation,
                float time, float rate);
void fn_80189510(cBallActor* ball, cPlayer* player, float duration);
void fn_801896E8(cBallActor* ball, const COORD3* release, const COORD2* target, const COORD3* spin,
                 float speed, float speedFactor);
void fn_8019A998(cBatActor* bat);
void fn_80188FC4(cBallActor* ball, cPlayer* player, float speed);
void fn_8018B9D8(cBallActor* ball, const COORD3* target, cPlayer* thrower, cPlayer* receiver,
                 int isAimed, float speedMPH);
void fn_801BA4A8(cUmpireAI* umpire, const void* event);
}

// Works out how high the ground is where the player starts.
void cPlayer::RefreshGroundHeight()
{
    COORD3 position = mPosition;
    position.y = 0.0f;
    float height = 0.0f;
    if (mScene->mMode == 1)
        return;
    if (mSlot == 15) {
        height = fn_80183A44(mScene->mStadium, mInt708, 0).y;
    } else if (mSlot == 16) {
        if (position.x > 0.0f || position.z > 0.0f)
            height = fn_80183A44(mScene->mStadium, mInt708, 2).y;
    } else if (mSlot == 13 || mSlot == 17) {
        int standing = 1;
        for (cPlayerAction* action = mActions; action; action = action->mNext) {
            if (action->mKind == 4) {
                standing = 0;
                break;
            }
        }
        if (standing) {
            position = GetVec320();
            float floor = 0.0f;
            cStadium* stadium = mScene->mStadium;
            int found = 0;
            if ((unsigned int)mInt708 <= 1 && stadium) {
                COORD3 spot = position;
                found = fn_801850B4(stadium, &spot, mInt708, &floor);
            }
            if (found)
                height = floor;
        }
    } else if (mSlot == 9) {
        height = -0.5f;
    }
    mFloat624 = height;
}

extern "C" cPlayer* fn_80179058(cBenchAI* bench);

// Whether the player is at bat or waiting on deck, so wears a helmet.
int cPlayer::IsBattingOrOnDeck(int slot)
{
    if (slot == 9)
        return 1;
    if (mScene && mScene->mUnk700 && mScene->mUnk700->mBenchAI &&
        fn_80179058(mScene->mUnk700->mBenchAI) == this)
        return 1;
    return 0;
}

// Set, the uniforms are dirty and torn everywhere.
extern int lbl_8061D398;

// A head's skin tone, and whether it is a head as they were in the 2004 game.
extern "C" int fn_80337830(int head);
extern "C" int fn_80337844(int head);
// The year of the uniform that a side wears.
extern "C" int fn_802C41A0(cAssetTextureCache* textures, int side, int slot, int useOverride);

// Fills in what the textures of the player depend on: their name and number, their head, the parts
// of the uniform, and where they are dirty. A slot of -1 stands for the one the player is in.
void cPlayer::FillTextureKey(AssetTextureKey* key, int slot)
{
    if (slot == -1)
        slot = mShownSlot;
    strcpy(key->mLastName, mAppearance.mLastName);
    key->mNameHash = mAppearance.mNameHash;
    key->mFieldGloveColour = mAppearance.mFieldGloveColour;
    key->mJerseyNumber = mAppearance.mJerseyNumber;
    key->mUnk7C = 0;
    key->mUnk78 = 0;
    if (gOverrideHead)
        key->mSeries = gOverrideHeadIndex;
    else if (mScene && mScene->GetRules()->mUnk74 && mSlot == 0) {
        key->mSeries = GENERIC_FACE;
        mAppearance.mFace = GENERIC_FACE;
        key->mUnk7C = 1;
        key->mUnk78 = 1;
    } else
        key->mSeries = mAppearance.mFace;
    key->mCategory = key->mSeries < GENERIC_FACE;
    if (key->mSeries >= GENERIC_FACE) {
        key->mFirstVariant = mAppearance.mHairColour;
        key->mThirdVariant = mAppearance.mFacialHair;
        key->mSecondVariant = mAppearance.mHairStyle;
        key->mSkinTone = GetGenericFaceSkinTone(key->mSeries - GENERIC_FACE);
    } else {
        key->mSkinTone = mAppearance.mSkinTone;
        key->mFirstVariant = 0;
        key->mThirdVariant = 0;
        key->mSecondVariant = 0;
    }
    key->mFace2004Style = mAppearance.mFace2004Style;
    if (gDebugEnabled && gOverrideHead) {
        key->mSkinTone = fn_80337830(gOverrideHeadIndex);
        key->mFace2004Style = fn_80337844(gOverrideHeadIndex) == 1;
    }
    if (!mScene->GetRules()->mUnk70)
        key->mTextureSetSlot = mInt708;
    else if (mScene == gFirstGameLoop->mScenes[0])
        key->mTextureSetSlot = 1;
    else
        key->mTextureSetSlot = 0;
    key->mBankCode = slot;
    key->mForceOverride = 0;
    key->mNoJacket = 0;
    if (slot == 17)
        key->mNoJacket = mScene->mUnk700->mBenchAI->GetPlacementFlag(mInt708);
    if (mScene && mScene->GetMode() == 3 && key->mBankCode == 9)
        key->mForceOverride = 1;
    if (fn_802C41A0(lbl_8061E978->GetTextureCache(), key->mTextureSetSlot, slot,
                    key->mForceOverride) <= 1941)
        key->mUnk48 = 1;
    else
        key->mUnk48 = mScene->mBackend->mConditions->mUnk38;
    key->mSocks = mAppearance.mSocks;
    key->mBatGlove = mAppearance.mBatGlove
            && (IsBattingOrOnDeck(slot) || slot == 10 || slot == 11 || slot == 12);
    key->mShinGuard = mAppearance.mShinGuard;
    key->mElbowGuard = mAppearance.mElbowGuard <= 2;
    switch (mAppearance.mFieldGloveColour) {
    case 4:
        key->mGloveKind = 3;
        break;
    case 5:
        key->mGloveKind = 2;
        break;
    default:
        key->mGloveKind = mAppearance.mFieldGloveColour;
        break;
    }
    key->mUnk5C = 0;
    key->mLeftHanded = SceneSlot5(1);
    if (lbl_8061D398) {
        key->mLayerOverride[1].mOn = 0;
        key->mLayerOverride[2].mOn = 0;
        key->mLayerOverride[3].mOn = 0;
        key->mLayerOverride[4].mOn = 0;
        key->mLayerOverride[5].mOn = 0;
        key->mLayerOverride[6].mOn = 0;
        key->mLayerOverride[7].mOn = 0;
        key->mLayerOverride[8].mOn = 0;
        key->mLayerOverride[9].mOn = 0;
        key->mLayerOverride[10].mOn = 0;
        key->mLayerOverride[11].mOn = 0;
    } else if (key->mLeftHanded) {
        // A left-handed player's model is the other one mirrored, so left and right change places.
        key->mLayerOverride[1].mOn = mShownAppearance.mDirtRightButt ^ 1;
        key->mLayerOverride[2].mOn = mShownAppearance.mDirtLeftButt ^ 1;
        key->mLayerOverride[4].mOn = mShownAppearance.mDirtRightShin ^ 1;
        key->mLayerOverride[5].mOn = mShownAppearance.mDirtLeftShin ^ 1;
        key->mLayerOverride[6].mOn = mShownAppearance.mDirtRightQuad ^ 1;
        key->mLayerOverride[7].mOn = mShownAppearance.mDirtLeftQuad ^ 1;
        key->mLayerOverride[8].mOn = mShownAppearance.mRipFrontRight ^ 1;
        key->mLayerOverride[9].mOn = mShownAppearance.mRipFrontLeft ^ 1;
        key->mLayerOverride[10].mOn = mShownAppearance.mRipBackRight ^ 1;
        key->mLayerOverride[11].mOn = mShownAppearance.mRipBackLeft ^ 1;
        key->mLayerOverride[3].mOn = mShownAppearance.mDirtChest ^ 1;
    } else {
        key->mLayerOverride[1].mOn = mShownAppearance.mDirtLeftButt ^ 1;
        key->mLayerOverride[2].mOn = mShownAppearance.mDirtRightButt ^ 1;
        key->mLayerOverride[4].mOn = mShownAppearance.mDirtLeftShin ^ 1;
        key->mLayerOverride[5].mOn = mShownAppearance.mDirtRightShin ^ 1;
        key->mLayerOverride[6].mOn = mShownAppearance.mDirtLeftQuad ^ 1;
        key->mLayerOverride[7].mOn = mShownAppearance.mDirtRightQuad ^ 1;
        key->mLayerOverride[8].mOn = mShownAppearance.mRipFrontLeft ^ 1;
        key->mLayerOverride[9].mOn = mShownAppearance.mRipFrontRight ^ 1;
        key->mLayerOverride[10].mOn = mShownAppearance.mRipBackLeft ^ 1;
        key->mLayerOverride[11].mOn = mShownAppearance.mRipBackRight ^ 1;
        key->mLayerOverride[3].mOn = mShownAppearance.mDirtChest ^ 1;
    }
    int hasFlag = lbl_8061E978->GetTextureCache()->GetUnkB4(key->mTextureSetSlot,
                                                             key->mForceOverride);
    if (hasFlag || fn_802C41A0(lbl_8061E978->GetTextureCache(), key->mTextureSetSlot, slot,
                               key->mForceOverride) <= 2003)
        key->mLayerOverride[12].mOn = 1;
    else
        key->mLayerOverride[12].mOn = 0;
    key->mPackedGroup = mAppearance.mBodyType;
    key->mBoneProfile = mAppearance.mBoneProfile;
}

extern const int lbl_8061D420[15];

// The skin tone of a generic face.
int cPlayer::GetGenericFaceSkinTone(int index)
{
    return lbl_8061D420[index];
}

// Whether the player is left-handed in a scene with no game to play, for the hands they bat and
// throw with; false in a game. The batter bats with theirs, left-handed if they can do both, and
// everybody else throws. Catchers throw right-handed.
int cPlayer::IsLeftHanded(int batHand, int throwHand)
{
    int hand = 0;
    if (!mScene || mScene->mMode == 1) {
        if (mSlot == 9) {
            hand = batHand;
            if (hand == 2)
                hand = 1;
        } else if (mSlot == 1) {
            hand = 0;
        } else {
            hand = throwHand;
        }
    }
    return hand == 1;
}

// Whether the player is left-handed in the pose a track is showing.
int cPlayer::SceneSlot5(int track)
{
    return GetTrack(track)->mFlag != 0;
}

// Works out whether the player is left-handed now: a player of the team at bat bats, one of the
// team in the field throws, and one warming up in the bullpen always throws.
void cPlayer::RefreshHandedness()
{
    int leftHanded = 0;
    cTPScene* scene = mScene;
    RefreshHands();
    if (scene) {
        if (scene->mMode == 1) {
            leftHanded = IsLeftHanded(mBatHand, mThrowHand);
        } else {
            if (mSlot != 15 && scene->mBackend->mGame.mState->mState.GetBattingSide() == mInt708)
                leftHanded = mBatHand == 1;
            else
                leftHanded = mThrowHand == 1;
        }
    }
    mLeftHanded = leftHanded;
}

// Gives the chooser a point from the best occupied slot, or zero without a scene or choice.
void cPlayer::Unk8023ECD4(int index, COORD3* point)
{
    cTPScene* scene = mScene;
    point->x = point->y = point->z = 0.0f;
    if (!scene)
        return;

    int priority = 4;
    cPlayerChoice628* best = 0;
    for (int slot = 0; slot < 6; ++slot) {
        cPlayerChoice628* choice = mChoices628[slot];
        if (choice && choice->mPriority < priority) {
            priority = choice->mPriority;
            best = choice;
        }
    }
    if (best)
        *point = best->mPoints[index];
}

// Leave the player in a slot out of the picture. The debug menu has an item for the batter; nothing
// in this build sets the others.
extern int gHideBatter;
extern int gHideRunner1;
extern int gHideRunner2;
extern int gHideRunner3;
extern int gHidePitcher;
extern int gHideCatcher;
extern int gHideFirstBaseman;
extern int gHideSecondBaseman;
extern int gHideThirdBaseman;
extern int gHideShortstop;
extern int gHideLeftFielder;
extern int gHideCenterFielder;
extern int gHideRightFielder;
extern int gHideUmpires;

extern "C" int fn_80178DB4(cBenchAI* bench);

// Whether the player that a track shows is drawn in a layer. A practice's opening pan shows the
// ballpark without its pitcher and batter, a replay hides the bullpens, and the umpire behind the
// plate is left out of the pitch camera's picture.
int cPlayer::IsVisible(int track, const cPresentationView* view, int isPitchCamera, int isFromMound)
{
    cTPScene* scene = mScene;
    int isVisible = 1;
    if (scene->GetMode() == 1)
        return 1;
    track = Clamp(track, 0, 6);
    const cAnimTrack& shown = mTracks[track];
    if (shown.mNoPose)
        isVisible = 0;
    else {
        mShownSlot = shown.mFrame;
        switch (mShownSlot) {
        case 9:
            if (gHideBatter || !scene->GetRules()->mUnk8)
                isVisible = 0;
            if (scene->GetCurrentID() == kStatePracticeStart) {
                cScriptPlayback* playback = scene->GetLayerPlayback(cTPScene::kMainLayer);
                if (playback && playback->IsPlayingPan())
                    isVisible = 0;
            }
            if (scene->GetMode() == 2 && scene->GetCurrentID() == kStatePracticeOver
                    && gFirstGameLoop->IsPaused()
                    && !scene->GetLayerPlayback(cTPScene::kMainLayer)->GetPlaybackActive())
                isVisible = 0;
            break;
        case 0:
            if (gHidePitcher)
                isVisible = 0;
            if (scene->GetCurrentID() == kStatePracticeStart) {
                cScriptPlayback* playback = scene->GetLayerPlayback(cTPScene::kMainLayer);
                if (playback && playback->IsPlayingPan())
                    isVisible = 0;
            }
            break;
        case 14:
            if (gHideUmpires)
                isVisible = 0;
            if (view->mViewport->mLowDetail)
                isVisible = 0;
            if (scene && this == scene->GetUmpire(0) && !scene->mReplay->IsActive()
                    && !view->mReplay && isPitchCamera && !isFromMound && view->mKind != 1)
                isVisible = 0;
            break;
        case 1:
            if (gHideCatcher)
                isVisible = 0;
            if (!scene->GetRules()->mUnkC)
                isVisible = 0;
            if (scene->GetMode() == 7)
                isVisible = 0;
            break;
        case 13:
        case 17:
            if (!fn_80178DB4(scene->mUnk700->mBenchAI))
                isVisible = 0;
            if (view->mKind == 1)
                isVisible = 0;
            break;
        case 15:
        case 16:
            if (scene->mReplay->IsActive() || view->mReplay)
                isVisible = 0;
            break;
            case 2:
                isVisible = gHideFirstBaseman == 0;
                break;
            case 3:
                isVisible = gHideSecondBaseman == 0;
                break;
            case 4:
                isVisible = gHideThirdBaseman == 0;
                break;
            case 5:
                isVisible = gHideShortstop == 0;
                break;
            case 6:
                isVisible = gHideLeftFielder == 0;
                break;
            case 7:
                isVisible = gHideCenterFielder == 0;
                break;
            case 8:
                isVisible = gHideRightFielder == 0;
                break;
            case 10:
                isVisible = gHideRunner1 == 0;
                break;
            case 11:
                isVisible = gHideRunner2 == 0;
                break;
            case 12:
                isVisible = gHideRunner3 == 0;
                break;
        }
    }
    return isVisible;
}

// The part of the model that draws the body, looked up the first time it is needed.
cActorRenderClient* cPlayer::GetBodyPart()
{
    if (!mBodyPart)
        mBodyPart = (cActorRenderClient*)mModel.FindPart(24);
    return mBodyPart;
}

// The same for the head.
cActorRenderClient* cPlayer::GetHeadPart()
{
    if (!mHeadPart)
        mHeadPart = (cActorRenderClient*)mModel.FindPart(25);
    return mHeadPart;
}

// The same for the gloves and the catcher's gear.
cActorRenderClient* cPlayer::GetGearPart()
{
    if (!mGearPart)
        mGearPart = (cActorRenderClient*)mModel.FindPart(26);
    return mGearPart;
}

// Whether an animation ID precedes the reserved no-animation value.
bool cPlayer::HasOwnFace()
{
    return mAppearance.mFace < GENERIC_FACE;
}

// Whether the player is good enough for the best moves: true but for a bench player, and for one
// with a poor record in the field.
int cPlayer::Unk8023F1EC()
{
    if (mSlot == 17)
        return 0;
    int starPower = Get(PLAYERATTRIB_STARPOWER);
    if (starPower == 3 || starPower == 4)
        return 1;
    float value = Unk80253F54(0, 2, 0);
    if (value > 2.0f)
        return 1;
    return Unk80253F0C(1, 2, 0) > 2;
}

// This actor hook leaves player state alone.
void cPlayer::Unk8023F298()
{
}

// The horizontal unit vector that points along a heading.
static inline COORD3 HeadingToDirection(float heading)
{
    COORD3 direction;
    direction.x = sinf(heading);
    direction.y = 0.0f;
    direction.z = cosf(heading);
    return direction;
}

// Returns the horizontal unit vector for the primary animation node's heading.
COORD3 cPlayer::GetHeadingVector()
{
    float heading = mNodes618[0]->GetHeading();
    COORD3 forward = HeadingToDirection(heading);
    return forward;
}

// Where these nodes are in the players' skeleton. The asset manager looks them up by name.
extern signed char lbl_806EF9C4; // LConstraint
extern signed char lbl_806EF9C5; // RConstraint
extern signed char lbl_806EF9C9; // RHand
extern signed char lbl_806EF9CA; // LFoot
extern signed char lbl_806EF9CB; // RFoot
extern signed char lbl_806EF9CC; // LowerSpine
extern signed char lbl_806EF9CD; // Neck
extern EAGL::Transform EAGLAnimationBuffer[90];

extern "C" {
void MATRIX4_mult(const MATRIX4* left, const MATRIX4* right, MATRIX4* result);
void MATRIX4_vect3mult(const COORD3* point, const MATRIX4* matrix, COORD4* result);
}

// Where the player's hands, feet and other parts of the body are in the ballpark. Any of the points
// can be left out. They are worked out once a frame. Returns 0 when there is no pose to go by yet.
int cPlayer::GetBodyPoints(COORD3* leftHand, COORD3* rightHand, COORD3* leftFoot,
                           COORD3* rightFoot, COORD3* lowerSpine, COORD3* rightConstraint,
                           COORD3* leftConstraint, COORD3* neck)
{
    mInt938 = 1;
    if (!mNodes618[0]->mUnk85C)
        return 0;
    COORD3* points[8] = { leftHand, rightHand, leftFoot, rightFoot, lowerSpine, rightConstraint,
                          leftConstraint, neck };
    int isMissing = 0;
    int i;
    for (i = 0; i < 8; i++) {
        if (points[i] && !mInt97C[i]) {
            isMissing = 1;
            break;
        }
    }
    if (isMissing) {
        EAGL::Transform place;
        const COORD3& position = mPosition;
        place.BuildTranslate(position.x, position.y, position.z);
        MATRIX4 scale = kIdentityMatrix;
        scale.m[0] *= mModelScaleFactor;
        scale.m[5] *= mModelScaleFactor;
        scale.m[10] *= mModelScaleFactor;
        if (SceneSlot4())
            scale.m[0] = -scale.m[0];
        MATRIX4_mult(&scale, &place.m, &place.m);
        float* pose = mNodeAB8->GetPose();
        mNodeAB8->GetSkeleton()->PoseSQTToGlobal(pose, EAGLAnimationBuffer, 0);
        const signed char* nodes[8] = { &lbl_806EF9C6, &lbl_806EF9C9, &lbl_806EF9CA,
                                        &lbl_806EF9CB, &lbl_806EF9CC, &lbl_806EF9C5,
                                        &lbl_806EF9C4, &lbl_806EF9CD };
        // The ball goes by the other constraint once it is in the player's hand.
        if (rightConstraint && mHeldBall && this == mHeldBall->mUnk4D4)
            nodes[5] = &lbl_806EF9C4;
        for (int i = 0; i < 8; i++) {
            int node = *nodes[i];
            if (points[i] && !mInt97C[i]) {
                MATRIX4 matrix;
                MATRIX4 product;
                MATRIX4_mult(&EAGLAnimationBuffer[node].m, &place.m, &product);
                v4copy(&m4row(matrix, 0), m4row(product, 0));
                v4copy(&m4row(matrix, 1), m4row(product, 1));
                v4copy(&m4row(matrix, 2), m4row(product, 2));
                v4copy(&m4row(matrix, 3), m4row(product, 3));
                COORD4 point;
                MATRIX4_vect3mult(&gZeroCoord3, &matrix, &point);
                COORD3 spot;
                COORD3 p = { 0.0f };
                p.x = point.x;
                p.y = point.y;
                p.z = point.z;
                spot = p;
                mPos99C[i] = spot;
                mInt97C[i] = 1;
            }
        }
    }
    int isFound = 0;
    for (i = 0; i < 8; i++) {
        if (points[i] && mInt97C[i]) {
            *points[i] = mPos99C[i];
            isFound = 1;
        }
    }
    return isFound;
}

// The joints that have a shape, for telling what hits the player.
extern int lbl_8061EAF4;
extern int lbl_806E03EC[];

// Where a joint is.
struct cJointMatrix {
    MATRIX4 matrix;

    cJointMatrix() {}
};

// v divided by d.
static inline GeomVec4 v4div(const COORD4& v, float d)
{
    d = 1.0f / d;
    return GeomVec4(v.x * d, v.y * d, v.z * d, v.w * d);
}

// v at unit length.
static inline GeomVec4 v4normalized(const COORD4& v)
{
    return v4div(v, v4length(v));
}

// Moves the shapes of the player's body to where its joints are. A left-handed player is mirrored,
// and the shapes keep their size whatever the player's is.
void cPlayer::PlaceBodyShapes(GeomSkeleton* shapes, const EAGL::Transform* place)
{
    MATRIX4 world = place->m;
    if (SceneSlot4()) {
        MATRIX4 mirror = kIdentityMatrix;
        mirror.m[0] = -1.0f;
        mirror.m[5] = 1.0f;
        mirror.m[10] = 1.0f;
        mirror.m[15] = 1.0f;
        MATRIX4_mult(&mirror, &world, &world);
    }
    float* pose = mNodeAB8->GetPose();
    mNodeAB8->GetSkeleton()->PoseSQTToGlobal(pose, EAGLAnimationBuffer, 0);
    cJointMatrix matrices[90];
    const int* joints = lbl_806E03EC;
    for (int i = 0; i < lbl_8061EAF4; i++) {
        int joint = joints[i];
        MATRIX4 product;
        MATRIX4_mult(&EAGLAnimationBuffer[joint].m, &world, &product);
        v4copy(&m4row(matrices[joint].matrix, 0), v4normalized(m4row(product, 0)));
        v4copy(&m4row(matrices[joint].matrix, 1), v4normalized(m4row(product, 1)));
        v4copy(&m4row(matrices[joint].matrix, 2), v4normalized(m4row(product, 2)));
        v4copy(&m4row(matrices[joint].matrix, 3), m4row(product, 3));
    }
    shapes->Transform(&matrices[0].matrix, true);
}

cCollisionResource* GetCollisionResource();

// The point v in GeomLib's form.
static inline COORD4 ToPoint4(const COORD3& v)
{
    COORD4 r;
    r.x = v.x;
    r.y = v.y;
    r.z = v.z;
    r.w = 1.0f;
    return r;
}

// The first of the shapes of the player's body that a ball going from one point to the other hits,
// or 0. The two flags leave out shapes by the ball's surface groups (cBallActor::GetSurfaceGroup).
GeomIntersection* cPlayer::FindHit(const COORD3& from, const COORD3& to, GeomIntersectionList* hits,
                                   int ignoreGroup3, int ignoreGroup0)
{
    GeomRay ray;
    mInt938 = 1;
    if (!mNodes618[0]->mUnk85C)
        return 0;
    COORD4 dir;
    float length;
    v4copy(&dir, ToPoint4(Subtract(to, from)));
    dir.w = 0.0f;
    length = v4length(dir);
    if (length < 0.2f)
        return 0;
    v4divby(&dir, length);
    ray.Set(ToPoint4(from), dir, 1.5f, length);
    ray.Transform(&gIdentityMatrix.matrix, true);
    GeomSkeleton* body = (GeomSkeleton*)GetCollisionResource()->GetGeometry();
    EAGL::Transform place;
    COORD3 position = mPosition;
    place.BuildTranslate(position.x, position.y, position.z);
    PlaceBodyShapes(body, &place);
    TestIntersection(&ray, body, hits);
    GeomIntersection* hit = hits->mHead;
    int isFound = 0;
    while (hit && !isFound) {
        int kind = hit->mShapeB->mUserTag;
        isFound = 1;
        if (ignoreGroup3 && (kind == 13 || kind == 14 || kind == 1 || kind == 2))
            isFound = 0;
        if (ignoreGroup0 && (kind == 5 || kind == 6 || kind == 7 || kind == 8))
            isFound = 0;
        if (!isFound)
            hit = hit->mNext;
    }
    return hit;
}

// Writes lines of text on the screen over the player, one under the other.
void cPlayer::DrawTextOverPlayer(float x, float y, int count, char** lines, int centred)
{
    cTPScene* scene = mScene;
    COORD3 position = GetPose()->mPosition;
    if (count > 0) {
        COORD3 screen = scene->GetLayer(1)->ProjectToScreen(position);
        for (int i = 0; i < count; i++) {
            static const float lineHeight = 0.03f;
            COORD3 corner = screen;
            cRenderManager* render = lbl_8061FEDC;
            if (centred)
                corner.x -= render->MeasureTextWidthFraction((unsigned char*)lines[i]) * 0.5f;
            PrintDebugText(corner.x, corner.y, lines[i]);
            screen.y += lineHeight;
        }
    }
}

extern int lbl_8061E9F4; // the frames drawn so far
extern int gIsPitcherShowdown;
extern int gDisplayLodStats;  // the debug menu's "Display LOD Stats"
extern float gLodStatsY;      // where its next line goes, from 0 to 1 down the picture
extern int gEnablePerPlayerDebugText; // the debug menu's "EnablePerPlayerDebugText"
extern int gReplayActive;     // a replay is shown

// Draws the player for the layer being drawn, if the model for its track is ready and the camera
// can see them. The first time in a layer's picture it works out the pose, and in a replay it finds
// out whether the uniform has become dirtier or cleaner than the textures show. The body, the head
// and the gear take the models of the chosen detail level, and the bat and the ball in their hands
// are drawn along.
void cPlayer::Update()
{
    cTPScene* scene = mScene;
    if (mModelReady[scene->mDrawnTrack] && mShownLevels[scene->mDrawnTrack].mWanted != 4) {
        int isHidden = 0;
        cPresentationView* view = scene->mDrawnLayer;
        cAnimTrack* shown = GetTrack(scene->mDrawnTrack);
        int slot = shown->mFrame;
        int track = scene->mDrawnTrack;
        if (slot == 1 || this == (cPlayer*)scene->GetUmpire(0)) {
            if (view->mCameraView && view->mCameraView->GetTunables()
                && view->mCameraView->GetTunables()->IsCatcherHidden()
                && !scene->GetLayerCamera(1)->Slot10())
                isHidden = 1;
        }
        COORD3 centre = shown->mPosition;
        cPlayerChoice628* choice = mChoices628[track];
        centre.y += 42.0f;
        if (choice && !isHidden && choice->mLastShown[track] == lbl_8061E9F4
            && view->mViewPort->IsSphereInView(centre, 42.0f)) {
            float time = view->GetTime();
            if (mPosedTime != time) {
                mPosedTime = time;
                UpdatePose(track);
                if (!gIsPitcherShowdown
                    && (view->mReplay || scene->mReplay->IsActive() || gReplayActive)) {
                    unsigned int layers;
                    if (SceneSlot5(track)) {
                        layers = 1;
                        layers |= (mShownAppearance.mDirtLeftButt ^ 1) << 2;
                        layers |= (mShownAppearance.mDirtRightButt ^ 1) << 1;
                        layers |= (mShownAppearance.mDirtChest ^ 1) << 3;
                        layers |= (mShownAppearance.mDirtLeftShin ^ 1) << 5;
                        layers |= (mShownAppearance.mDirtRightShin ^ 1) << 4;
                        layers |= (mShownAppearance.mDirtLeftQuad ^ 1) << 7;
                        layers |= (mShownAppearance.mDirtRightQuad ^ 1) << 6;
                        layers |= (mShownAppearance.mRipFrontLeft ^ 1) << 9;
                        layers |= (mShownAppearance.mRipFrontRight ^ 1) << 8;
                        layers |= (mShownAppearance.mRipBackLeft ^ 1) << 11;
                        layers |= (mShownAppearance.mRipBackRight ^ 1) << 10;
                        layers |= (mShownAppearance.mUniformFlagB4 || mShownAppearance.mOldUniform)
                            << 12;
                    } else {
                        layers = 1;
                        layers |= (mShownAppearance.mDirtLeftButt ^ 1) << 1;
                        layers |= (mShownAppearance.mDirtRightButt ^ 1) << 2;
                        layers |= (mShownAppearance.mDirtChest ^ 1) << 3;
                        layers |= (mShownAppearance.mDirtLeftShin ^ 1) << 4;
                        layers |= (mShownAppearance.mDirtRightShin ^ 1) << 5;
                        layers |= (mShownAppearance.mDirtLeftQuad ^ 1) << 6;
                        layers |= (mShownAppearance.mDirtRightQuad ^ 1) << 7;
                        layers |= (mShownAppearance.mRipFrontLeft ^ 1) << 8;
                        layers |= (mShownAppearance.mRipFrontRight ^ 1) << 9;
                        layers |= (mShownAppearance.mRipBackLeft ^ 1) << 10;
                        layers |= (mShownAppearance.mRipBackRight ^ 1) << 11;
                        layers |= (mShownAppearance.mUniformFlagB4 || mShownAppearance.mOldUniform)
                            << 12;
                    }
                    if (choice->mTextureId.mFields.mLayerOverride != layers)
                        MarkModelChanged(track);
                }
            }

            cBatActor* bat = scene->mBat;
            cBatActor* secondBat = scene->mSecondBat;
            int isBallShown = mShownBall != 0;
            int hasBat = bat && bat->mUnk36C == this;
            int hasSecondBat = secondBat && secondBat->mUnk36C == this;
            if (choice) {
                int isFar = choice->mPriority == 3;
                if (gDisplayLodStats) {
                    switch (track) {
                    case 0:
                        PrintDebugText(0.1f, gLodStatsY, "JUMBO: %s[%d],%d", mAppearance.mLastName,
                                       mAppearance.mJerseyNumber, choice->mPriority);
                        break;
                    case 1:
                        PrintDebugText(0.1f, gLodStatsY, "MAIN: %s[%d],%d", mAppearance.mLastName,
                                       mAppearance.mJerseyNumber, choice->mPriority);
                        break;
                    case 2:
                    case 3:
                    case 4:
                        PrintDebugText(0.1f, gLodStatsY, "PIP[%d]: %s[%d],%d", track - 1,
                                       mAppearance.mLastName,
                                       mAppearance.mJerseyNumber, choice->mPriority);
                        break;
                    case 5:
                        PrintDebugText(0.1f, gLodStatsY, "SCRIPT: %s[%d],%d", mAppearance.mLastName,
                                       mAppearance.mJerseyNumber, choice->mPriority);
                        break;
                    default:
                        PrintDebugText(0.1f, gLodStatsY, "UNKNOWN: %s[%d],%d", mAppearance.mLastName,
                                       mAppearance.mJerseyNumber, choice->mPriority);
                        break;
                    }
                    gLodStatsY += 0.025f;
                }
                int isAnimated = IsAnimatedThisFrame(choice->mPriority);
                if (mLookedTime != time || gFirstGameLoop->IsPaused()) {
                    if (isAnimated) {
                        for (int i = 0; i < 3; ++i)
                            mNodes618[i]->ShowSavedPose();
                        mNodes618[0]->FinishPose(cWarpObject::kAlternateBank);
                        if (!isFar)
                            ShowLook();
                    }
                    mLookedTime = time;
                }
                mNodeAB8->PlaceFace(choice->mPriority);
                if (mNodes618[0]->IsPlaying()) {
                    EAGL::TevStage::SetPS2StyleOverBright(true, false);
                    if (hasBat)
                        bat->Draw();
                    if (hasSecondBat)
                        secondBat->Draw();
                    cActorRenderClient* body = GetBodyPart();
                    body->SetModel(choice->mVariants[0]);
                    cActorRenderClient* head = GetHeadPart();
                    head->SetModel(*choice->mSelected);
                    cActorRenderClient* gear = GetGearPart();
                    int isBelowGround = shown->mPosition.y < -2.0f;
                    if (track == 0 || isBelowGround || !mInt640[track])
                        gear->ClearModel();
                    else {
                        gear->SetModel(*choice->mGearModel);
                        if (WearsGlove(slot))
                            choice->mGearModel->GetGroupSlots()->Enable(15);
                        else
                            choice->mGearModel->GetGroupSlots()->Disable(15);
                    }
                    int isRight = 1;
                    if (shown->mFrame == 9)
                        isRight = SceneSlot5(track) == 0;
                    cBeastLight* light = cBeastLight::Get();
                    unsigned int area = mArea[choice->mPriority];
                    if (area > 3)
                        area = 0;
                    if (!mIsNearMound)
                        lbl_8061FEDC->SetReferenceHeight(mPosition.y + 1.0f);
                    COORD4 colour = head->GetLight();
                    body->SetDiffuse(body->GetModel(), colour);
                    light->LightPlayer(body, head, area, isRight, view, track, 0, 0.0f);
                    mDrawnLevel = choice->mPriority;
                    cAnimActor::Update();
                    choice->mLastDrawn = lbl_8061E9F4;
                    mFaceTextures->mLastUsed = lbl_8061E9F4;
                    if (mIsNearMound == 1 && view->mKind == 3)
                        DrawMoundShadow();
                    if (isBallShown)
                        mShownBall->Draw(this);
                    EAGL::TevStage::SetPS2StyleOverBright(false, false);
                }
            }
            if (gEnablePerPlayerDebugText)
                DrawDebugText();
        }
    }
}

extern int lbl_806201C8; // players far out in the field take turns

// Whether the player's animations are worked out this frame. All of them are while a replay or a
// scripted scene is shown. Otherwise the ones hard to see take turns.
int cPlayer::IsAnimatedThisFrame(int level)
{
    int isAnimated = 1;
    if (mScene->mReplay->IsActive())
        return 1;
    cScriptPlayback* playback = mScene->GetLayerPlayback(0);
    if (playback && playback->GetPlaybackActive())
        return 1;
    playback = mScene->GetLayerPlayback(5);
    if (playback && playback->GetPlaybackActive())
        return 1;
    if (mSlot == 14) {
        int isCalling = 0;
        unsigned int kind = mNodes618[0]->mKindId;
        if (kind == 0x64E185D4 || kind == 0x64FBD939)
            isCalling = 1;
        if (level && !isCalling && lbl_8061E9F4 % 2 == 1)
            isAnimated = 0;
    } else if (mSlot == 13 || mSlot == 17) {
        if (level == 3 && lbl_8061E9F4 % 3 != 2)
            isAnimated = 0;
    } else if (lbl_806201C8) {
        COORD3 position = mPosition;
        if (position.x > 1020.0f || position.z > 1020.0f) {
            if (mInt708 == mScene->mBackend->mGame.mState->mState.GetBattingSide()) {
                if (lbl_8061E9F4 % 2 == 1)
                    isAnimated = 0;
            } else if (lbl_8061E9F4 % 2 == 0)
                isAnimated = 0;
        }
    }
    return isAnimated;
}

// Refreshes which hand the player uses, when they are updated and the height of the ground.
void cPlayer::ClientSlot13()
{
    RefreshHandedness();
    mUpdateHalf = GetUpdateHalf();
    RefreshGroundHeight();
}

// Records where the model for the choice's detail level stands. The catcher is always on the
// field; the dugouts are below ground, one on each side of the diamond.
void cPlayer::RefreshArea(int slot, const cAnimTrack* track, cPlayerChoice628* choice)
{
    int belowGround = track->mPosition.y < -2.0f;
    int leftSide = track->mPosition.x <= 0.0f;
    switch (slot) {
    case 1:
        mArea[choice->mPriority] = 0;
        break;
    case 15:
    case 16:
        mArea[choice->mPriority] = 1;
        break;
    default:
        if (belowGround) {
            if (leftSide)
                mArea[choice->mPriority] = 2;
            else
                mArea[choice->mPriority] = 3;
        } else {
            mArea[choice->mPriority] = 0;
        }
        break;
    }
}

// Drawing the shine on the players needs the reflections.
extern int lbl_80620164;
extern int lbl_8061D2AC; // the models made ready so far
extern int lbl_8061D474; // set, the models keep the textures they have

// Points value at what a model's variable holds, if it can be changed.
static inline bool GetValue(const EAGL::Model::Variable* variable, float*& value)
{
    if (variable->IsModifiable()) {
        value = (float*)variable->mValue;
        return true;
    }
    value = 0;
    return false;
}

// The square of the distance between two points, their heights left out.
static inline float GroundDistanceSquared(const COORD3& a, const COORD3& b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

// Makes a track's model ready to be drawn, or all of them for -1: binds its textures, shows the
// parts that the player wears and places the reflections on it. The catcher's legs are hidden from
// a camera close behind the plate, except on a pitchout.
void cPlayer::PrepareModel(int track)
{
    int i = 0;
    if (track == -1) {
        for (int j = 0; j < 6; ++j) {
            mModelReady[j] = 0;
            mModelChanged[j] = 1;
        }
    } else {
        mModelReady[track] = 0;
    }

    cTPScene* scene = mScene;
    if (scene) {
        if (scene->mMode == 1)
            MarkModelChanged(1);

        int tracks[6] = { -1, -1, -1, -1, -1, -1 };
        int count = 1;
        tracks[0] = track;
        if (track == -1) {
            count = 6;
            for (i = 0; i < 6; ++i)
                tracks[i] = i;
        }

        for (i = 0; i < count; ++i) {
            int isDrawn = 1;
            cPresentationView* view = scene->GetLayer(tracks[i]);
            int current = tracks[i];
            cAnimTrack* shown = GetTrack(current);
            int slot = shown->mFrame;
            cCameraView* camera = 0;
            if (view)
                camera = view->mCameraView;
            if (isDrawn) {
                cBatActor* bat = scene->mBat;
                int isBallShown = mShownBall != 0;
                int hasBat = bat && bat->mUnk36C == this;

                mShownLevel = GetShownLevel(current);
                if (mShownLevel != 4) {
                    ++lbl_8061D2AC;
                    cPlayerChoice628* choice = mChoices628[current];
                    static AssetTextureKey key;
                    FillTextureKey(&key, slot);
                    if (!lbl_8061D474)
                        lbl_8061E978->GetTextureCache()->BindModelTextures(
                            choice->mVariants[0].mModel, mFaceTextures, choice->mPriority, &key);
                    HideModelParts(choice);

                    int hideLegs = 0;
                    if (slot == 1) {
                        int isScripted = 0;
                        if (mScene->GetLayerPlayback(5))
                            isScripted = mScene->GetLayerPlayback(5)->mPlaybackActive;
                        if (camera && camera->GetTunables()
                            && !camera->GetTunables()->IsCatcherHidden()
                            && camera->GetTunables()->AreCatcherLegsHidden() == true) {
                            cAIManager* manager = mScene->mUnk700;
                            if (!isScripted && manager && !manager->mPitcherAI->IsPitchout())
                                hideLegs = 1;
                        }
                    }
                    ShowUniform(choice, hideLegs, slot, &key);
                    ShowHat(choice, slot, &key);
                    ShowHands(choice, isBallShown, hasBat, slot, &key);
                    if (slot == 1 || slot == 16)
                        ShowCatcherGear(choice, hideLegs, slot, &key);

                    EAGL::Transform transform;
                    view->mCameraView->CopyViewTransform(&transform);
                    RefreshArea(slot, shown, choice);
                    cBeastLight* light = cBeastLight::Get();
                    if (lbl_80620164) {
                        EAGLUtil::SphereMapManager* maps = scene->mSphereMaps;
                        scene->SetIrradiance(light->mIrradiance[0]);

                        float* values = 0;
                        const EAGL::Model::Variable* end;
                        const EAGL::Model* model = choice->mSelected->mModel;
                        EAGL::Model::VariableTable::iterator variable =
                            model->GetVariableTable().find_first("Coordinate4::SphereMapScaleOffset");
                        end = model->GetVariableTable().end().mVariable;
                        if (variable.mVariable != end) {
                            if (!GetValue(variable.mVariable, values))
                                values = 0;
                        }
                        if (values) {
                            maps->GetUVScale(values[0], values[1]);
                            maps->GetUVOffset(0, values[2], values[3]);
                        }

                        model = choice->mVariants[0].mModel;
                        variable =
                            model->GetVariableTable().find_first("Coordinate4::SphereMapScaleOffset");
                        end = model->GetVariableTable().end().mVariable;
                        if (variable.mVariable != end) {
                            if (!GetValue(variable.mVariable, values))
                                values = 0;
                        }
                        if (values) {
                            maps->GetUVScale(values[0], values[1]);
                            maps->GetUVOffset(0, values[2], values[3]);
                        }
                    }

                    const float nearMound = 48013.57f;
                    if (GroundDistanceSquared(shown->mPosition, kMoundPosition) < nearMound)
                        mIsNearMound = 1;
                    else
                        mIsNearMound = 0;
                    if (isDrawn)
                        mModelReady[current] = 1;
                }
            }
        }
    }
}

// Releases this choice from every slot and clears its applied texture.
void cPlayer::ClearAnimationChoice(cPlayerChoice628* choice)
{
    for (int slot = 0; slot < 6; ++slot) {
        if (mChoices628[slot] == choice) {
            mChoices628[slot] = 0;
            --choice->mRefCount;
        }
    }
    choice->SetFaceTexture(0);
}

// Releases every occupied choice slot when clearing its recorded owner.
void cPlayer::ClearAnimationChoicesForOwner(AssetTextureCacheRecord* owner)
{
    int slot = 0;
    if (mFaceTextures != owner)
        return;

    mFaceTextures = 0;
    for (; slot < 6; ++slot) {
        cPlayerChoice628* choice = mChoices628[slot];
        if (choice) {
            choice->SetFaceTexture(0);
            mChoices628[slot] = 0;
            --choice->mRefCount;
        }
    }
}

// Sets the flag for one slot in the six-entry state array.
void cPlayer::MarkModelChanged(int slot)
{
    mModelChanged[slot] = 1;
}

extern int lbl_8061D464; // set, the textures are looked up again every time
// The frames to wait before a model is swapped for a more detailed one, and for a less detailed
// one.
extern int lbl_8061D478;
extern int lbl_8061D47C;

// The face textures for a player, and the model with its textures. Each may be one in use
// elsewhere.
extern "C" AssetTextureCacheRecord* fn_802C527C(cAssetTextureCache* textures, cPlayer* player,
                                                AssetTextureKey* key);
extern "C" cPlayerChoice628* fn_802C8100(cPackedAssetCache* models, cPlayer* player, int level,
                                         AssetTextureKey* key);

// Asks for a track's model at a detail level. A new model or face texture is looked up only when
// the level or the player's looks have changed, and not again until some frames have passed. A
// model that changed is made ready at once.
void cPlayer::ShowModel(int track, int level)
{
    int changed = 0;
    int shown = 4;
    cShownLevel* last = &mShownLevels[track];
    last->mWanted = level;
    if (mChoices628[track])
        shown = mChoices628[track]->mPriority;
    if (gOverrideHead || lbl_8061D464)
        mModelChanged[track] = 1;
    if (shown != level || mModelChanged[track]) {
        int mustChange = mModelChanged[track];
        if (shown > level) {
            if (lbl_8061E9F4 - last->mChangeFrame > lbl_8061D478)
                mustChange = 1;
        } else {
            if (lbl_8061E9F4 - last->mChangeFrame > lbl_8061D47C)
                mustChange = 1;
        }
        if (mustChange) {
            int needsModel = 0;
            int needsTextures = 0;
            int slot = GetTrack(track)->mFrame;
            AssetTextureKey key;
            FillTextureKey(&key, slot);
            if (shown != level || !mChoices628[track] || mModelChanged[track])
                needsModel = 1;
            else if (!(mChoices628[track]->mTextureId == ModelTextureId(&key)))
                needsModel = 1;
            if (!mFaceTextures || mModelChanged[track])
                needsTextures = 1;
            else if (!(mFaceTextures->mId == FaceTextureId(&key)))
                needsTextures = 1;
            if (needsTextures) {
                AssetTextureKey* wanted = &key;
                AssetTextureCacheRecord* textures = fn_802C527C(lbl_8061E978->GetTextureCache(),
                                                                this, wanted);
                if (mFaceTextures != textures) {
                    if (mFaceTextures) {
                        FaceTextureId id(wanted);
                        if (!id.IsSamePlayer(mFaceTextures->mId) || track == 1) {
                            needsModel = 1;
                            ClearAnimationChoicesForOwner(mFaceTextures);
                            mFaceTextures = textures;
                        }
                    } else {
                        mFaceTextures = textures;
                    }
                }
                changed = 1;
            }
            if (needsModel) {
                cPlayerChoice628* choice = fn_802C8100(lbl_8061E978->GetPackedAssetCache(), this,
                                                       level, &key);
                if (mChoices628[track] != choice) {
                    if (mChoices628[track]) {
                        if (mChoices628[track]->mRefCount == 1)
                            ClearAnimationChoice(mChoices628[track]);
                        else
                            --mChoices628[track]->mRefCount;
                    }
                    if (choice) {
                        ++choice->mRefCount;
                        choice->mOwner = this;
                        mShownLevels[track].mShown = choice->mPriority;
                    } else {
                        mShownLevels[track].mShown = 4;
                    }
                    mChoices628[track] = choice;
                }
                changed = 1;
            }
            mModelChanged[track] = 0;
            mShownLevels[track].mChangeFrame = lbl_8061E9F4;
        }
    } else if (level != 4) {
        mModelReady[track] = 1;
    }
    if (mChoices628[track])
        mChoices628[track]->mLastShown[track] = lbl_8061E9F4;
    if (mFaceTextures && mShownLevels[track].mShown != 4)
        mFaceTextures->mLastUsed = lbl_8061E9F4;
    if (changed && mChoices628[track]) {
        EAGL::Model* model = mChoices628[track]->mSelected->mModel;
        if (gDebugEnabled && gOverrideHead)
            mAppearance.mFace2004Style = fn_80337844(gOverrideHeadIndex);
        if (mChoices628[track]->mPriority)
            mChoices628[track]->SelectModelVariant(mAppearance.mFace2004Style);
        mChoices628[track]->SetFaceTexture(mFaceTextures->mVariant.mShape);
        model->SetTexture("mout", lbl_8061E978->GetTextureCache()->GetMouthTexture());
        model->SetTexture("teet", lbl_8061E978->GetTextureCache()->GetTeethTexture());
        PrepareModel(track);
    }
}

// The detail level of the choice a track showed this frame, 4 when it showed none.
int cPlayer::GetShownLevel(int track)
{
    if (track != -1) {
        cPlayerChoice628* choice = mChoices628[track];
        int level = 4;
        if (choice && choice->mLastShown[track] == lbl_8061E9F4)
            level = choice->mPriority;
        return level;
    }
    return mShownLevel;
}

// Returns the stored +0x6C0 value for the player interface.
int cPlayer::GetDrawnLevel() const
{
    return mDrawnLevel;
}

// Finds the best priority across the occupied slots, stopping at priority zero.
int cPlayer::GetBestChoicePriority()
{
    int priority = 4;
    for (int slot = 0; slot < 6; ++slot) {
        cPlayerChoice628* choice = mChoices628[slot];
        if (choice && choice->mPriority < priority) {
            priority = choice->mPriority;
            if (priority == 0)
                break;
        }
    }
    return priority;
}

// Writes what the debug settings ask for over the player: their name, the animations they are
// playing and the detail level of their model.
void cPlayer::DrawDebugText()
{
    cTPScene* scene = mScene;
    int show = 1;
    int count = 0;
    int centred = 0;
    char text[32][80];
    char* lines[32];
    for (int i = 0; i < 32; i++)
        lines[i] = text[i];
    if (show) {
        if (gDisplayNames && mSlot != 14 && mSlot != 17) {
            CopyRosterName(1, lines[count]);
            count = 1;
            centred = 1;
        }
        if (lbl_8068CD0C) {
            count += mNodes618[lbl_8068CD0C - 1]->ListPlaybacks(&lines[count], 32 - count);
            centred = 0;
        }
    }
    cPresentationView* view = scene->mDrawnLayer;
    int level = scene->mDrawnTrack;
    int hidden = 0;
    if (view)
        hidden = view->mViewport->mLowDetail;
    if (!hidden && view->mKind != 1) {
        if (lbl_8061D394) {
            sprintf(lines[0], "LOD: %d", mShownLevels[level].mShown);
            DrawTextOverPlayer(0.0f, 0.0f, 1, lines, 1);
            centred = 0;
        }
        if (count)
            DrawTextOverPlayer(0.0f, 0.0f, count, lines, centred);
    }
}

extern int gDrawMoundShadow;   // 1 when the game starts
extern int gHideMoundShadow;   // nothing sets it
extern float gMoundShadowHeight; // how far above the mound its shadow is drawn
extern cActorRenderClient* gMoundPart; // the part of the ballpark's model that is the mound
extern COORD3 gShadowLightPosition;
extern COORD4 gShadowColour;
extern COORD3 LocalLightDirection;
extern EAGL::Transform TextureProjectionMatrix;
extern "C" {
void GXInvalidateTexAll();
void C_MTXLightPerspective(float m[3][4], float fovY, float aspect, float scaleS, float scaleT,
                           float transS, float transT);
// Builds the view of a camera that stands at from and looks at a point.
void fn_8031682C(MATRIX4* view, const COORD3* from, const COORD3* at, const COORD3* up);
void fn_80313738(cRenderManager* render, int on);
}

// The drawing state that a model's variable holds, if it is one that can be changed.
static inline bool GetPrimState(const EAGL::Model::Variable* variable, EAGL::GeoPrimState*& state)
{
    state = 0;
    if (variable->IsModifiable()) {
        state = (EAGL::GeoPrimState*)variable->mValue;
        return true;
    }
    return false;
}

static inline void SetShadowColour(const COORD4& colour)
{
    gShadowColour = colour;
}

// What the light that casts the shadow sees: from 4 feet away to far beyond the player.
static inline float GetShadowNearPlane()
{
    return 48.0f;
}

static inline float GetShadowFarPlane()
{
    return 250000.0f;
}

// Draws the shadow of the player's gear on the mound. The gear is drawn in grey into a texture as
// the ballpark's light sees it, and the mound is drawn once more with that texture laid over it.
void cPlayer::DrawMoundShadow()
{
    if (!gDrawMoundShadow || gHideMoundShadow)
        return;
    cActorRenderClient* mound = gMoundPart;
    EAGL::Model* model = 0;
    cActorRenderClient* gear = GetGearPart();
    if (gear)
        model = gear->mShown.mModel;
    if (!mound || !gear || !model)
        return;
    COORD3 lights[4] = {
        { gShadowLightPosition.x, gShadowLightPosition.y, gShadowLightPosition.z }
    };
    if (!mScene->mStadium)
        return;
    EAGL::TextureRenderContext* context = lbl_8061FEDC->GetTextureTarget(0).GetContext();
    context->SetZWritesEnable(false);
    GXInvalidateTexAll();
    lbl_8061FEDC->GetTextureTarget(0).CaptureFramebuffer();
    const COORD3& position = GetPose()->GetPosition();
    COORD3 at = position;
    COORD3 up = { 0.0f, 1.0f, 0.0f };
    EAGL::ViewPort* viewPort = lbl_8061FEDC->GetTextureTarget(0).GetViewPort();
    const float distance = 10000.0f;
    for (int i = 0; i < 1; i++) {
        COORD3 light = lights[i];
        const float fov = 1.0f;

        // The light is moved out to the same distance, wherever it is.
        COORD3 direction = Subtract(light, position);
        float length = Length(direction);
        float scale = distance / length;
        light = Add(position, Scale(direction, scale));
        MATRIX4 view;
        fn_8031682C(&view, &light, &at, &up);
        static float nearPlane = GetShadowNearPlane();
        static float farPlane = GetShadowFarPlane();

        viewPort->SetPerspective(fov, 4.0f / 3.0f, nearPlane, farPlane);
        EAGL::Transform* projection = &TextureProjectionMatrix;
        projection->BuildIdentity();
        C_MTXLightPerspective((float(*)[4])projection, fov, 1.0f, 0.5f, -0.5f, 0.5f, 0.5f);
        projection->Transpose();
        projection->PrependMatrix(&view);
        viewPort->SetViewMatrix(view);
        viewPort->BeginView();
        viewPort->ClearViewPort(EAGL::CLEAR_CURRENT);
        viewPort->EndView();
        viewPort->BeginView();

        // The gear is drawn as one flat grey, whatever is in front of what.
        if (gear) {
            MATRIX4 world = GetPose()->GetCachedTransform()->m;
            COORD4 saved = gShadowColour;
            COORD4 colour = saved;
            colour.w = 1.0f;
            float alpha = saved.w;
            colour.z = colour.y = colour.x = (1.0f - alpha) / 6.0f;
            cRenderManager* render = lbl_8061FEDC;
            LocalLightDirection = light;
            SetShadowColour(colour);
            fn_80313738(render, 0);
            EAGL::Model::VariableTable::iterator first =
                model->GetVariableTable().find_first("GeoPrimState::State");
            EAGL::Model::VariableTable::iterator end =
                model->GetVariableTable().find_end("GeoPrimState::State");
            const EAGL::Model::Variable* it;
            for (it = first.mVariable; it != end.mVariable; ++it) {
                EAGL::GeoPrimState* state;
                if (GetPrimState(it, state))
                    state->SetDepthTestMethod(EAGL::DTM_ALWAYS);
            }
            gear->Draw(world, 0);
            for (it = first.mVariable; it != end.mVariable; ++it) {
                EAGL::GeoPrimState* state;
                if (GetPrimState(it, state))
                    state->SetDepthTestMethod(EAGL::DTM_LESS);
            }
            fn_80313738(lbl_8061FEDC, 1);
            SetShadowColour(saved);
        }

        // The mound is drawn again, a little higher, with the texture over it.
        viewPort->EndView();
        lbl_8061FEDC->GetTextureTarget(0).FinishFramebuffer();
        context->SetZWritesEnable(true);
        EAGL::ViewPort* screen =
            lbl_8061FEDC->GetDevice()->GetCurrentRenderContext()->GetCurrentViewPort();
        screen->EndView();
        mScene->GetLayer(1)->SetUpPerspective();
        screen->BeginView();
        EAGL::Transform move;
        move.BuildTranslate(0.0f, gMoundShadowHeight, 0.0f);
        fn_80313738(lbl_8061FEDC, 0);
        mound->mShown.mModel->Draw(move.m);
        fn_80313738(lbl_8061FEDC, 1);
    }
}

// Hides every piece of the model a choice shows, before the ones this player wears are shown.
void cPlayer::HideModelParts(cPlayerChoice628* choice)
{
    HideModelParts(choice->mVariants[0].GetGroupSlots());
    HideModelParts(choice->mGearModel->GetGroupSlots());
}

void cPlayer::HideModelParts(RenderModelGroupSlots* parts)
{
    int count = parts->mCount;
    for (int i = 0; i < count; i++)
        parts->Disable(i);
}

// Shows the uniform on both of the choice's models.
void cPlayer::ShowUniform(cPlayerChoice628* choice, int hideLegs, int slot,
                          const AssetTextureKey* key)
{
    ShowUniform(choice->mVariants[0].GetGroupSlots(), hideLegs, slot, key);
    ShowUniform(choice->mGearModel->GetGroupSlots(), hideLegs, slot, key);
}

// The maker's mark for the sleeve of the jacket or shirt the player has on, on their throwing arm's
// side.
inline int cPlayer::GetMakersMark(const int& slot, const AssetTextureKey* key)
{
    if (slot == 17 && !key->mNoJacket)
        return key->mLeftHanded ? PART_MAJML : PART_MAJMR;
    if (mAppearance.mBodyType == 2)
        return key->mLeftHanded ? PART_MAJBL : PART_MAJBR;
    return key->mLeftHanded ? PART_MAJAL : PART_MAJAR;
}

// Shows the shirt, trousers and shoes for the player's build, the way they wear their socks and
// the year of the uniform. The players on the bench wear their jackets.
void cPlayer::ShowUniform(RenderModelGroupSlots* parts, int hideLegs, int slot,
                          const AssetTextureKey* key)
{
    int torso = PART_TORSO;
    int legs = PART_LEGSP;
    int arms = PART_NBFA;
    int year = fn_802C41A0(lbl_8061E978->GetTextureCache(), key->mTextureSetSlot, slot,
                           key->mForceOverride);
    if (slot == 17 && !key->mNoJacket && parts->HasGroup(PART_TORSO_M)) {
        torso = PART_TORSO_M;
    } else if (slot == 14) {
        if (parts->HasGroup(PART_TORSO_F))
            torso = PART_TORSO_F;
        if (parts->HasGroup(PART_LEGS_F))
            legs = PART_LEGS_LF;
    } else if (mAppearance.mBodyType == 2) {
        if (parts->HasGroup(PART_TORSO_F))
            torso = PART_TORSO_F;
        if (year <= 1969) {
            if (parts->HasGroup(PART_LEGS_CF))
                legs = PART_LEGS_CF;
        } else if (mAppearance.mSocks == SOCKS_LONG_TROUSERS && year == 2004) {
            if (parts->HasGroup(PART_LEGS_LF))
                legs = PART_LEGS_LF;
        } else {
            if (parts->HasGroup(PART_LEGS_F))
                legs = PART_LEGS_F;
        }
        if (parts->HasGroup(PART_NBFF))
            arms = PART_NBFF;
    } else {
        if (year <= 1969) {
            if (parts->HasGroup(PART_LEGS_C))
                legs = PART_LEGS_C;
        } else if (mAppearance.mSocks == SOCKS_LONG_TROUSERS && year == 2004) {
            if (parts->HasGroup(PART_LEGS_L))
                legs = PART_LEGS_L;
        }
    }

    int isUmpire = slot == 14;
    if (lbl_8061E978->GetTextureCache()->GetUnkB8(key->mTextureSetSlot, key->mForceOverride) &&
        !isUmpire) {
        parts->Enable(GetMakersMark(slot, key));
    }
    parts->Enable(arms);
    parts->Enable(torso);
    if (slot != 1 || !hideLegs) {
        parts->Enable(legs);
        parts->Enable(PART_SHOE);
        parts->Enable(PART_LACES);
    }
}

// Shows the hands, gloves and guards on both of the choice's models.
void cPlayer::ShowHands(cPlayerChoice628* choice, int unused, int holdingBat, int slot,
                        const AssetTextureKey* key)
{
    ShowHands(choice->mVariants[0].GetGroupSlots(), unused, holdingBat, slot, 0, key);
    ShowHands(choice->mGearModel->GetGroupSlots(), unused, holdingBat, slot, 1, key);
}

// Shows the player's hands, with a glove on the left one in the field, then the batter's shin and
// elbow guards and the wristbands.
void cPlayer::ShowHands(RenderModelGroupSlots* parts, int unused, int holdingBat, int slot,
                        int gearModel, const AssetTextureKey* key)
{
    int wearsGlove = WearsGlove(slot);
    if (mShownLevel == 0) {
        parts->Enable(PART_RHD);
        parts->Enable(PART_LHD);
        if (slot == 1 || slot == 16) {
            parts->Enable(PART_GLVC);
            parts->Disable(PART_LHD);
        } else if (wearsGlove) {
            parts->Enable(PART_GLVF);
            parts->Disable(PART_LHD);
        }
    } else {
        parts->Enable(PART_RHD);
        if (holdingBat) {
            parts->Enable(PART_LHD);
        } else if (slot == 1 || slot == 16) {
            if (!gearModel)
                parts->Enable(PART_GLVC);
            else
                parts->Enable(PART_GLVF);
        } else if (wearsGlove) {
            parts->Enable(PART_GLVF);
        } else {
            parts->Enable(PART_LHD);
        }
    }

    if (slot == 14)
        return;

    if (!wearsGlove && IsBattingOrOnDeck(slot)) {
        if (mAppearance.mShinGuard)
            parts->Enable(PART_BATTERSHIN);
        if (!lbl_8061E978->GetTextureCache()->GetUnkB4(key->mTextureSetSlot,
                                                       key->mForceOverride)) {
            if (mAppearance.mElbowGuard == 1)
                parts->Enable(PART_ELBOGH);
            else if (mAppearance.mElbowGuard == 2)
                parts->Enable(PART_ELBOGS);
            else if (mAppearance.mElbowGuard == 3)
                parts->Enable(PART_ELBOGH);
        }
    }

    switch (mAppearance.mWristband) {
    case 0:
        break;
    case 1:
        if (SceneSlot5(1))
            parts->Enable(PART_WRISTBLR);
        else
            parts->Enable(PART_WRISTBL);
        break;
    case 2:
        if (SceneSlot5(1))
            parts->Enable(PART_WRISTBL);
        else
            parts->Enable(PART_WRISTBLR);
        break;
    case 3:
        parts->Enable(PART_WRISTBL);
        parts->Enable(PART_WRISTBLR);
        break;
    case 4:
        if (SceneSlot5(1))
            parts->Enable(PART_WRISTBSR);
        else
            parts->Enable(PART_WRISTBS);
        break;
    case 5:
        if (SceneSlot5(1))
            parts->Enable(PART_WRISTBS);
        else
            parts->Enable(PART_WRISTBSR);
        break;
    case 6:
        parts->Enable(PART_WRISTBS);
        parts->Enable(PART_WRISTBSR);
        break;
    }
}

// The debug menu's "Override AI Hat Decision" and "Wearing Hat".
extern int gOverrideHatDecision;
extern int gWearingHat;

// Shows what is on the player's head: a helmet for the batter, the runners and the player on deck,
// once there were helmets; a mask for the umpire behind the plate; a cap for everybody else. With
// nothing on it, the head's hair shows. The catchers' headgear is part of their gear.
void cPlayer::ShowHat(cPlayerChoice628* choice, int slot, const AssetTextureKey* key)
{
    if (slot == 1 || slot == 16)
        return;

    RenderModelGroupSlots* parts = choice->mVariants[0].GetGroupSlots();
    RenderModelGroupSlots* head = choice->mSelected->GetGroupSlots();
    int wearingHat = 1;
    if (gOverrideHatDecision)
        wearingHat = gWearingHat;
    if (wearingHat) {
        head->Disable(HEAD_PART_HAIR);
        int helmet = IsBattingOrOnDeck(slot) || slot == 10 || slot == 11 || slot == 12;
        int year = fn_802C41A0(lbl_8061E978->GetTextureCache(), key->mTextureSetSlot, slot,
                               key->mForceOverride);
        if (helmet && year <= 1954)
            helmet = 0;
        parts->Enable(PART_HATSHD);
        if (helmet) {
            parts->Enable(PART_HELM);
        } else if (slot == 14 && !mByte70C) {
            parts->Enable(PART_MASK);
            parts->Enable(PART_MASK_);
        } else {
            int hat = PART_HAT;
            if (year <= 1941 && parts->HasGroup(PART_HAT_C))
                hat = PART_HAT_C;
            parts->Enable(hat);
        }
    } else {
        head->Enable(HEAD_PART_HAIR);
    }

    if (mShownLevel == 0) {
        if (key->mSeries == 18)
            parts->Enable(PART_HAIR);
        if (key->mSeries == 65)
            parts->Enable(PART_HAIRLONG);
        if (key->mSeries == 150) {
            parts->Enable(PART_GGLF);
            parts->Enable(PART_GGLL);
        }
    }
}

// Shows the catcher's gear on both of the choice's models. The helmet with a cage leaves the hair
// showing.
void cPlayer::ShowCatcherGear(cPlayerChoice628* choice, int hideLegs, int slot,
                              const AssetTextureKey* key)
{
    ShowCatcherGear(choice->mVariants[0].GetGroupSlots(), hideLegs, slot, key);
    if (mAppearance.mCatcherMask)
        choice->mSelected->GetGroupSlots()->Enable(HEAD_PART_HAIR);
    ShowCatcherGear(choice->mGearModel->GetGroupSlots(), hideLegs, slot, key);
}

// Shows the mask or helmet, the chest protector and the shin guards.
void cPlayer::ShowCatcherGear(RenderModelGroupSlots* parts, int hideLegs, int slot,
                              const AssetTextureKey* key)
{
    if (!mAppearance.mCatcherMask) {
        parts->Enable(PART_MASK);
        parts->Enable(PART_MASK_);
    } else {
        parts->Enable(PART_HHLM);
        parts->Enable(PART_HCAGE);
    }
    parts->Enable(PART_CHSTP);
    if (!hideLegs)
        parts->Enable(PART_SHIN);
}

void cPlayer::Unk80242E28(float value)
{
    float old = mFloat8EC;
    mFloat8EC = value;
    if (old != mFloat8EC)
        RefreshRunRates();
}

// Asks the scene's runner AI to complete this player's lead with the given style.
void cPlayer::CompleteRunnerLead(int style)
{
    mScene->mUnk700->mRunnerAI->CompleteLead(this, style);
}

// Where a player looks, packed into one word of a recorded pose.
union cPackedLook {
    struct {
        unsigned char mWeight : 7;  // how far the head has turned, 0 to 127
        unsigned int mAtBall : 1;   // the player looks right at the ball
        unsigned char mDistance;    // of the point, in units of 4 inches
        signed char mHeading;       // to the point, 127 for half a turn
        signed char mPitch;
    };
    unsigned int mWord;
};

// Packs a look from one place at a point.
void PackLook(COORD3 point, COORD3 from, int atBall, cPackedLook* look, float weight)
{
    const float angleScale = 127.0f / 3.1415927f;
    look->mAtBall = atBall;
    float amount = weight * 127.0f;
    look->mWeight = (unsigned char)CLAMP(amount, 0.0f, 127.0f);
    COORD3 way = Subtract(point, from);
    COORD3 flat = way;
    flat.y = 0.0f;
    float heading = AngleBetween(atan2f(way.x, way.z), 0.0f);
    float pitch = AngleBetween(atan2f(way.y, Length(flat)), 0.0f);
    const float distance = Length(way) * 0.25f;
    look->mDistance = (unsigned char)CLAMP(distance, 0.0f, 255.0f);
    const float turn = heading * angleScale;
    look->mHeading = (signed char)CLAMP(turn, -127.0f, 127.0f);
    const float tilt = pitch * angleScale;
    look->mPitch = (signed char)CLAMP(tilt, -127.0f, 127.0f);
}

// Works out the point from a packed look and the place it is looked at from.
void UnpackLook(cPackedLook look, COORD3 from, COORD3* point, float* weight, int* atBall)
{
    const float weightScale = 1.0f / 127.0f;
    const float angleScale = 3.1415927f / 127.0f;
    *atBall = look.mAtBall;
    *weight = look.mWeight * weightScale;
    *weight = CLAMP(*weight, 0.0f, 1.0f);
    float heading = look.mHeading * angleScale;
    float pitch = look.mPitch * angleScale;
    float distance = look.mDistance * 4.0f;
    float cosHeading = cosf(heading);
    float sinHeading = sinf(heading);
    float cosPitch = cosf(pitch);
    float sinPitch = sinf(pitch);
    COORD3 way;
    way.x = sinHeading * cosPitch;
    way.z = cosHeading * cosPitch;
    way.y = sinPitch;
    ScaleBy(way, distance);
    *point = Add(from, way);
}

// Empties a track of the player's animation. Where nobody is playing, the track keeps the place the
// player stands in.
void cPlayer::ClearTrack(int track)
{
    ResetTrack(track);
    if (mScene->mMode != 1) {
        SetNoPose(1);
        mShownSlot = 13;
    }
    if (mModelNoPose == 0 && (mSlot == 13 || mSlot == 17 || mSlot == 16 || lbl_8061D2B0)) {
        cAnimTrack* empty = &mTracks[track];
        empty->mWeight = 0.0f;
        empty->mNoPose = 0;
        empty->mPosition = mPosition;
        empty->mFrame = mSlot;
        empty->mFlag = SceneSlot4();
    }
}

// The start of a player's recorded pose.
union cPlayerPoseHeader {
    struct {
        unsigned int mNoPose : 1;
        int mMode : 3;
        int mSlot : 8;      // the field slot
        int mLeftHanded : 1;
        unsigned int mHoldsBall : 1;
        int mBallSlot : 8;  // the ball the player holds
        unsigned int : 10;
    };
    unsigned int mWord;
};

// The first four words of a player's recorded pose.
struct cPlayerPoseStart {
    cPlayerPoseHeader mHeader;
    COORD3 mPosition;
};

// What follows the player's position in the recorded pose.
struct cPlayerPoseState {
    unsigned int : 7;
    unsigned int mLooking : 1;      // the words after this one say where
    unsigned int mHasLastLook : 1;
    unsigned int : 1;
    unsigned int mBit10 : 1;
    unsigned int mDirtLeftButt : 1;
    unsigned int mDirtRightButt : 1;
    unsigned int mDirtLeftQuad : 1;
    unsigned int mDirtRightQuad : 1;
    unsigned int mDirtLeftShin : 1;
    unsigned int mDirtRightShin : 1;
    unsigned int mDirtChest : 1;
    unsigned int mRipBackLeft : 1;
    unsigned int mRipBackRight : 1;
    unsigned int mRipFrontLeft : 1;
    unsigned int mRipFrontRight : 1;
    unsigned int mAnimations0 : 3;  // how many animations each of the player's nodes is playing
    unsigned int mAnimations1 : 3;
    unsigned int mAnimations2 : 3;
    unsigned int : 1;
};

extern "C" {
// Moves the animations a node shows between two recorded sets of them.
void fn_803802A0(cAnimationNode* node, int fromCount, int toCount,
                 const unsigned int** from, const unsigned int** to, float weight);
}

static inline void WritePosition(unsigned int** stream, COORD3 position)
{
    *(float*)(*stream)++ = position.x;
    *(float*)(*stream)++ = position.y;
    *(float*)(*stream)++ = position.z;
}

// Records the player's pose for this frame: where they stand, where they look, how dirty they are
// and what their animations are doing. Players off the field are left out.
int cPlayer::SavePose(unsigned int** stream)
{
    if (mModelNoPose == 0 &&
        !((mSlot == 13 || mSlot == 17 || mSlot == 16 || lbl_8061D2B0) && !mFlag71C_1000)) {
        cPlayerPoseHeader header;
        header.mNoPose = mModelNoPose;
        header.mMode = 0;
        header.mSlot = mSlot;
        header.mLeftHanded = SceneSlot4();
        COORD3 place = GetVec320();
        place.y = GetVec32C().y;
        cPlayerPoseState state;
        if (mLookState == LOOK_OFF || mLookState == LOOK_BEHIND || mLookState == LOOK_NONE) {
            state.mLooking = 0;
            state.mHasLastLook = mHasLastLookPoint;
        } else {
            state.mLooking = 1;
            state.mHasLastLook = mHasLastLookPoint;
        }
        state.mDirtLeftButt = mAppearance.mDirtLeftButt;
        state.mDirtRightButt = mAppearance.mDirtRightButt;
        state.mDirtLeftQuad = mAppearance.mDirtLeftQuad;
        state.mDirtRightQuad = mAppearance.mDirtRightQuad;
        state.mDirtLeftShin = mAppearance.mDirtLeftShin;
        state.mDirtRightShin = mAppearance.mDirtRightShin;
        state.mDirtChest = mAppearance.mDirtChest;
        state.mRipBackLeft = mAppearance.mRipBackLeft;
        state.mRipBackRight = mAppearance.mRipBackRight;
        state.mRipFrontLeft = mAppearance.mRipFrontLeft;
        state.mRipFrontRight = mAppearance.mRipFrontRight;
        cPackedLook look;
        cPackedLook lastLook;
        look.mWord = 0;
        lastLook.mWord = 0;
        if (state.mLooking) {
            float weight;
            if (mLookState == LOOK_ON)
                weight = 1.0f;
            else
                weight = mLookTime / mLookDuration;
            if (mLookKind == LOOK_KIND_OBJECT && mLookSide == 0)
                mLookPoint = mLookObject->mPosition;
            int atBall = 0;
            if (mLookAtBall)
                atBall = mLookSide == 0;
            PackLook(mLookPoint, mPosition, atBall, &look, weight);
            if (state.mHasLastLook)
                PackLook(mLastLookPoint, mPosition, 0, &lastLook, 0.0f);
        }
        if (mHeldBall) {
            header.mHoldsBall = 1;
            header.mBallSlot = mScene->GetBallSlot(mHeldBall);
        } else {
            header.mHoldsBall = 0;
            header.mBallSlot = 0;
        }
        cAnimationNode** nodes = mNodes618;
        cAnimationNode* node0 = nodes[0];
        state.mAnimations0 = node0->GetPlaybackCount();
        cAnimationNode* node1 = nodes[1];
        state.mAnimations1 = node1->GetPlaybackCount();
        cAnimationNode* node2 = nodes[2];
        state.mAnimations2 = node2->GetPlaybackCount();
        if (node0->HasAbsoluteTranslation())
            state.mBit10 = 1;
        else
            state.mBit10 = 0;
        cPlayerPoseStart* start = (cPlayerPoseStart*)((TimelineChunk*)*stream)->GetData();
        unsigned int* out = (unsigned int*)start;
        start->mHeader.mWord = header.mWord;
        out++;
        WritePosition(&out, mPosition);
        *(COORD3*)out = place;
        out += 3;
        *(cPlayerPoseState*)out++ = state;
        if (state.mLooking) {
            *out++ = look.mWord;
            if (state.mHasLastLook)
                *out++ = lastLook.mWord;
        }
        node0->SavePlaybacks(&out);
        node1->SavePlaybacks(&out);
        node2->SavePlaybacks(&out);
        *stream = out;
        return 1;
    }
    return 0;
}

// The first optional player test used by the presentation code is off in retail.
bool cPlayer::Unk80243944()
{
    return false;
}

// The second optional player test used by the presentation code is off in retail.
bool cPlayer::Unk8024394C()
{
    return false;
}

static inline void ReadPosition(const unsigned int** stream, COORD3* position)
{
    position->x = *(const float*)(*stream)++;
    position->y = *(const float*)(*stream)++;
    position->z = *(const float*)(*stream)++;
}

// Points a track at the two recorded poses it is between, and places the player between them. With
// the animations off, the track gets the place the player stands in.
void cPlayer::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cAnimTrack* shown = &mTracks[track];
    int oldSlot = shown->mFrame;
    int wasLeftHanded = shown->mFlag;
    if (lbl_8061D2B0) {
        shown->mWeight = weight;
        shown->mNoPose = 0;
        shown->mPosition = mPosition;
        shown->mFrame = mSlot;
        if (oldSlot != shown->mFrame)
            MarkModelChanged(track);
        shown->mFlag = SceneSlot4();
        if (wasLeftHanded != shown->mFlag)
            MarkModelChanged(track);
        mShownSlot = shown->mFrame;
    } else {
        shown->mWeight = weight;
        const unsigned int* fromData = (const unsigned int*)((TimelineChunk*)from)->GetData();
        const unsigned int* toData = (const unsigned int*)((TimelineChunk*)to)->GetData();
        const unsigned int** fromStream = &fromData;
        const unsigned int** toStream = &toData;
        cPlayerPoseHeader fromHeader;
        fromHeader.mWord = *fromData++;
        cPlayerPoseHeader toHeader;
        toHeader.mWord = *toData++;
        shown->mNoPose = 0;
        shown->mFrame = fromHeader.mSlot;
        if (oldSlot != shown->mFrame)
            MarkModelChanged(track);
        shown->mFlag = weight < 0.5f ? fromHeader.mLeftHanded : toHeader.mLeftHanded;
        if (wasLeftHanded != shown->mFlag)
            MarkModelChanged(track);
        COORD3 fromPosition = gZeroCoord3;
        COORD3 toPosition = gZeroCoord3;
        ReadPosition(fromStream, &fromPosition);
        ReadPosition(toStream, &toPosition);
        COORD3 position =
            Add(fromPosition, Scale(Subtract(toPosition, fromPosition), weight));
        if (track == 1) {
            mPose.SetPosition(position);
            mPose.SetScale(mScale);
        }
        shown->mPosition = position;
        shown->mFrom = from;
        shown->mTo = to;
        mShownSlot = shown->mFrame;
    }
}

// Places the player's model where a track has them. In the main view the catcher stands back a
// little while the camera is close behind them, and the pitcher moves with the ball as a replay is
// steered by hand.
void cPlayer::ApplyTrack(int track)
{
    cAnimTrack* shown = &mTracks[track];
    mNoPose = shown->mNoPose;
    COORD3 position = shown->mPosition;
    if (track == 1) {
        if (shown->mFrame == 1 && !mScene->mReplay->IsActive()) {
            cPresentationCamera* camera = mScene->GetLayerCamera(1);
            if (camera && camera->GetTunables() && camera->GetTunables()->IsCatcherMoved()) {
                position.x -= lbl_8061D488 * 12.0f;
                position.z -= lbl_8061D488 * 12.0f;
                shown->mPosition = position;
            }
        }
        if (shown->mFrame == 0 && mScene->mReplay->IsQuick())
            AddTo(position, mScene->mBall->GetUnkC04());
    }
    mPose.SetPosition(position);
    mPose.SetScale(mScale);
}

// Where a recorded player looks, unpacked.
struct cUnpackedLook {
    float mWeight;      // how far the head has turned, 0 to 1
    COORD3 mPoint;
    COORD3 mLastPoint;  // what they looked at before
    int mAtBall;
};

// Poses the player for a track: their place, dirt, ball, animations and look are blended between
// the two recorded poses the track is between. Players off the field have no recorded pose, so they
// are shown as they are now.
void cPlayer::UpdatePose(int track)
{
    cAnimTrack* shown = GetTrack(track);
    if (shown->mFrame == 13 || shown->mFrame == 17 || shown->mFrame == 16 || lbl_8061D2B0) {
        mShownAppearance = mAppearance;
        shown->mFlag = SceneSlot4();
        cAnimationNode** nodes = mNodes618;
        cAnimationNode* node0 = nodes[0];
        cAnimationNode* node1 = nodes[1];
        cAnimationNode* node2 = nodes[2];
        node0->mSavedPlaybacks = node0->mPlaybacks;
        node1->mSavedPlaybacks = node1->mPlaybacks;
        node2->mSavedPlaybacks = node2->mPlaybacks;
        mShownBall = mHeldBall;
        SetVec338(GetVec320());
        SetVec344(GetVec344());
    } else if (!mNoPose) {
        const unsigned int* from = (const unsigned int*)((TimelineChunk*)shown->mFrom)->GetData();
        const unsigned int* to = (const unsigned int*)((TimelineChunk*)shown->mTo)->GetData();
        const unsigned int** toStream = &to;
        cPlayerPoseHeader header = (*(const cPlayerPoseStart**)&from)++->mHeader;
        (*(const cPlayerPoseStart**)toStream)++;
        mShownSlot = shown->mFrame;
        float weight = shown->mWeight;
        if (mScene->mMode == 1)
            weight = 1.0f;
        COORD3 place = gZeroCoord3;
        cPlayerPoseState state;
        cPackedLook look;
        cPackedLook lastLook;
        look.mWord = 0;
        lastLook.mWord = 0;
        place = *(*(const COORD3**)&from)++;
        state = *(const cPlayerPoseState*)from++;
        if (state.mLooking) {
            look.mWord = *from++;
            if (state.mHasLastLook)
                lastLook.mWord = *from++;
        }
        COORD3 toPlace = gZeroCoord3;
        cPlayerPoseState toState;
        cPackedLook toLook;
        cPackedLook toLastLook;
        toLook.mWord = 0;
        toLastLook.mWord = 0;
        toPlace = *(*(const COORD3**)toStream)++;
        toState = *(const cPlayerPoseState*)(*toStream)++;
        if (toState.mLooking) {
            toLook.mWord = *(*toStream)++;
            if (toState.mHasLastLook)
                toLastLook.mWord = *(*toStream)++;
        }
        cAnimationNode** nodes = mNodes618;
        cAnimationNode* node0 = nodes[0];
        cAnimationNode* node1 = nodes[1];
        cAnimationNode* node2 = nodes[2];
        fn_803802A0(node0, state.mAnimations0, toState.mAnimations0, &from, toStream, weight);
        fn_803802A0(node1, state.mAnimations1, toState.mAnimations1, &from, toStream, weight);
        fn_803802A0(node2, state.mAnimations2, toState.mAnimations2, &from, toStream, weight);
        COORD3 ground = place;
        ground.y = 0.0f;
        COORD3 height = gZeroCoord3;
        height.y = place.y;
        SetVec338(ground);
        SetVec344(height);
        mShownAppearance.mDirtLeftButt = state.mDirtLeftButt;
        mShownAppearance.mDirtRightButt = state.mDirtRightButt;
        mShownAppearance.mDirtLeftQuad = state.mDirtLeftQuad;
        mShownAppearance.mDirtRightQuad = state.mDirtRightQuad;
        mShownAppearance.mDirtLeftShin = state.mDirtLeftShin;
        mShownAppearance.mDirtRightShin = state.mDirtRightShin;
        mShownAppearance.mDirtChest = state.mDirtChest;
        mShownAppearance.mRipBackLeft = state.mRipBackLeft;
        mShownAppearance.mRipBackRight = state.mRipBackRight;
        mShownAppearance.mRipFrontLeft = state.mRipFrontLeft;
        mShownAppearance.mRipFrontRight = state.mRipFrontRight;
        mShownBall = 0;
        if (header.mHoldsBall)
            mShownBall = mScene->GetBallAtSlot(header.mBallSlot);
        const cSceneObject* pose = GetPose();
        cUnpackedLook fromLook;
        fromLook.mWeight = 0.0f;
        fromLook.mPoint = gZeroCoord3;
        fromLook.mLastPoint = gZeroCoord3;
        cUnpackedLook nextLook;
        nextLook.mWeight = 0.0f;
        nextLook.mPoint = gZeroCoord3;
        nextLook.mLastPoint = gZeroCoord3;
        if (state.mLooking && toState.mLooking) {
            UnpackLook(look, pose->mPosition, &fromLook.mPoint, &fromLook.mWeight,
                       &fromLook.mAtBall);
            if (state.mHasLastLook) {
                float lastWeight;
                int lastAtBall;
                UnpackLook(lastLook, pose->mPosition, &fromLook.mLastPoint, &lastWeight,
                           &lastAtBall);
            }
            UnpackLook(toLook, pose->mPosition, &nextLook.mPoint, &nextLook.mWeight,
                       &nextLook.mAtBall);
            if (toState.mHasLastLook) {
                float lastWeight;
                int lastAtBall;
                UnpackLook(toLastLook, pose->mPosition, &nextLook.mLastPoint, &lastWeight,
                           &lastAtBall);
            }
            mShownLookWeight = fromLook.mWeight * (1.0f - weight) + nextLook.mWeight * weight;
            mShownLookPoint =
                Add(Scale(Subtract(nextLook.mPoint, fromLook.mPoint), weight), fromLook.mPoint);
            mShownLookAtBall = weight < 0.5f ? fromLook.mAtBall : nextLook.mAtBall;
            mHasShownLastLook = toState.mHasLastLook;
            if (mHasShownLastLook) {
                if (state.mHasLastLook)
                    mShownLastLookPoint =
                        Add(Scale(Subtract(nextLook.mLastPoint, fromLook.mLastPoint), weight),
                            fromLook.mLastPoint);
                else
                    mShownLastLookPoint = nextLook.mLastPoint;
            }
        } else {
            mShownLookWeight = 0.0f;
        }
    }
}

// Wraps the requested facing angle to within half a turn of zero.
void cPlayer::Unk80244858(float angle)
{
    float heading = AngleBetween(angle, 0.0f);
    mNodes618[0]->SetHeading(heading);
}

// Takes a chain of actions from the free list and assigns each to this player.
cPlayerAction* cPlayer::TakePooledActions(int count)
{
    cPlayerAction* first = sFreeActions;
    cPlayerAction* last = first;
    while (count--) {
        last = sFreeActions;
        last->mOwner = 0;
        last->mSkip = 0;
        sFreeActions = last->mNext;
    }
    if (sFreeActions)
        sFreeActions->mPrev = 0;
    first->mPrev = 0;
    last->mNext = 0;
    for (cPlayerAction* action = first; action; action = action->mNext)
        action->mOwner = this;
    return first;
}

// Puts the whole action chain back at the front of the shared free list.
void cPlayer::ReturnPooledActions(cPlayerAction* actions)
{
    if (actions) {
        cPlayerActionLink* first = FindActionChainFirst(actions, 80);
        if (first) {
            cPlayerActionLink* last = FindActionChainLast(first);
            Unk80244A60(last);
            last->mNext = sFreeActions;
            sFreeActions->mPrev = (cPlayerAction*)last;
            sFreeActions = (cPlayerAction*)first;
            Unk80244A60(first);
        }
    }
}

// Clears actions for the players referenced by this portion of the shared pool.
void cPlayer::ClearPooledPlayerActions()
{
    for (int i = 0; i < 79; ++i) {
        cPlayer* owner = sActionPool[i].mOwner;
        if (owner) {
            if (mModelNoPose)
                owner->SetActions(0, 0);
        }
    }
}

// An action-list hook left empty at both points where a list returns to the pool.
void cPlayer::Unk80244A60(cPlayerActionLink*)
{
}

// Installs a new action chain, retaining an already queued prefix when the actions agree.
void cPlayer::SetActions(cPlayerAction* actions, int keep)
{
    if (actions && !keep && mFlag71C_1000) {
        ReturnPooledActions(actions);
        return;
    }

    cPlayerAction* old = mActions;
    cPlayerAction* matchedNew = 0;
    cPlayerAction* matchedOld = 0;
    bool keepOldList = false;
    cPlayerAction* oldAction = old;
    bool matchedAny = false;
    cPlayerAction* newList = actions;
    if (newList) {
        newList = (cPlayerAction*)FindActionChainFirst(newList, -1);
        cPlayerAction* newAction = newList;
        if (old) {
            while (oldAction && newAction) {
                if (oldAction->HasSameGoal(newAction, this, 0)) {
                    keepOldList = true;
                    matchedAny = true;
                    matchedOld = oldAction;
                    matchedNew = newAction;
                } else {
                    keepOldList = false;
                    break;
                }
                oldAction = oldAction->mNext;
                newAction = newAction->mNext;
            }
        }
    }

    if (keepOldList) {
        ReturnPooledActions(newList);
        mActions = old;
    } else {
        if (matchedAny) {
            cPlayerAction* newTail = matchedNew->mNext;
            cPlayerAction* oldTail = matchedOld->mNext;
            matchedOld->mNext = newTail;
            if (newTail)
                newTail->mPrev = matchedOld;
            matchedNew->mNext = oldTail;
            if (oldTail)
                oldTail->mPrev = matchedNew;
            cPlayerAction* discarded = old;
            old = newList;
            newList = discarded;
        }
        mActions = newList;
        ReturnPooledActions(old);
    }
}

// Appends the new chain, replacing any trailing action of kind two.
void cPlayer::AppendActions(cPlayerAction* actions, int keep)
{
    if (actions) {
        if (!keep && mFlag71C_1000) {
            ReturnPooledActions(actions);
        } else if (mActions) {
            if (mActions->GetStand()) {
                SetActions(actions, keep);
            } else {
                cPlayerAction* last = (cPlayerAction*)FindActionChainLast(mActions);
                if (last->GetStand()) {
                    cPlayerAction* discarded = last;
                    last = discarded->mPrev;
                    last->mNext = 0;
                    discarded->mPrev = 0;
                    ReturnPooledActions(discarded);
                }
                last->mNext = actions;
                actions->mPrev = last;
            }
        } else {
            SetActions(actions, keep);
        }
    }
}

// Finds the first queued action whose header is not marked to skip.
cPlayerAction* cPlayer::GetFirstAction()
{
    cPlayerAction* action = mActions;
    while (action != 0 && action->mSkip == 1)
        action = action->mNext;
    return action;
}

extern signed char lbl_806EF9C7;
extern signed char lbl_806EF9C8;
extern signed char lbl_806EF9C4;
extern signed char lbl_8061EC9C[];

// Where the player's hips will be the given time from now.
COORD3 cPlayer::GetHipsAtTime(const float time)
{
    COORD3 position = gNoCoords;
    int node = lbl_806EF9C7;
    GetNodesAtTime(time, 1, &node, &position);
    return position;
}

// Works out where some nodes of the player's skeleton will be the given time from now, going by the
// actions the player has lined up.
void cPlayer::GetNodesAtTime(float time, int count, int* nodes, COORD3* positions)
{
    if (mActions) {
        cChooseTarget target(this);
        ((cPlayerAction*)FindActionChainLast(mActions))->Predict(2, &target, time, positions, nodes, count);
    }
}

// Where the bat will be in the player's hands the given time into the swing. Returns whether the
// player has a swing to look at.
int cPlayer::GetBatAtTime(float time, float rate, COORD3* position, MATRIX3* rotation)
{
    cAnimationNode* node = mNodes618[0];
    if (node->mKindId != 0x53CFCF84 && node->mKindId != 0x294A8535)
        return 0;
    return fn_8037EDFC(node, lbl_806EF9C4, 0, position, rotation, time, rate);
}

// Copies the player's position when its current animation is of batter kind.
bool cPlayer::GetBatterAnimationPosition(COORD3* position)
{
    if (mNodes618[0]->mKindId == 0x94C34DBD) {
        *position = mPosition;
        return true;
    }
    return false;
}

// Stores an animation node in the requested slot and links it to this player.
void cPlayer::SetAnimationNode(cAnimationNode* node, int index)
{
    mNodes618[index] = node;
    ConnectLibNodes(this, node);
}

// Does what a marker in the player's animation asks for when the animation comes to it: let go of
// the ball, catch it, tag a runner, get dirty, put the bat down and so on. What the player does not
// deal with is passed on to whoever listens to them.
void cPlayer::OnEvent(int event, cGameEvent* payload, int value)
{
    int isHandled = 0;
    switch (event) {
    case ANIMEVENT_HEADTRACKING: {
        cHeadTracking* tracking = (cHeadTracking*)payload;
        if (tracking->IsHeadTracking()) {
            LookAtBall(tracking->GetSecondsToTurn(), 0);
            SetLookTimeLeft(tracking->GetDurationSeconds());
        } else {
            EnableLook(0);
        }
        isHandled = 1;
        break;
    }
    case ANIMEVENT_SWITCHBALLHAND: {
        cBallActor* ball = 0;
        if (mHeldBall)
            ball = mHeldBall;
        else if (mWatchedBall)
            ball = mWatchedBall;
        else if (mScene->mBall)
            ball = mScene->mBall;
        if (ball)
            fn_80189510(ball, this, ((cSwitchBallHand*)payload)->GetDurationSeconds());
        isHandled = 1;
        break;
    }
    case ANIMEVENT_DIRTEVENT: {
        cDirtEvent* dirt = (cDirtEvent*)payload;
        float distance = Length(Subtract(GetPosition(), kMoundPosition));
        const float infieldRadius = 1140.0f;
        if (distance > infieldRadius)
            break;
        if (!mAppearance.mDirtChest)
            mAppearance.mDirtChest = dirt->mChest;
        if (!mAppearance.mDirtLeftButt)
            mAppearance.mDirtLeftButt = dirt->mLeftButt;
        if (!mAppearance.mDirtLeftQuad)
            mAppearance.mDirtLeftQuad = dirt->mLeftQuad;
        if (!mAppearance.mDirtLeftShin)
            mAppearance.mDirtLeftShin = dirt->mLeftShin;
        if (!mAppearance.mDirtRightButt)
            mAppearance.mDirtRightButt = dirt->mRightButt;
        if (!mAppearance.mDirtRightQuad)
            mAppearance.mDirtRightQuad = dirt->mRightQuad;
        if (!mAppearance.mDirtRightShin)
            mAppearance.mDirtRightShin = dirt->mRightShin;
        if (!mAppearance.mRipFrontLeft)
            mAppearance.mRipFrontLeft = dirt->mFrontLeftRip;
        if (!mAppearance.mRipFrontRight)
            mAppearance.mRipFrontRight = dirt->mFrontRightRip;
        if (!mAppearance.mRipBackLeft)
            mAppearance.mRipBackLeft = dirt->mBackLeftRip;
        if (!mAppearance.mRipBackRight)
            mAppearance.mRipBackRight = dirt->mBackRightRip;
        isHandled = 1;
        break;
    }
    case ANIMEVENT_ACCESSORIZE: {
        cAccessorize* accessory = (cAccessorize*)payload;
        if (accessory->IsBatInHand()) {
            mScene->mBat->AttachToPlayer(this);
        } else {
            COORD3 spin;
            spin.x = spin.y = spin.z = 0.0f;
            COORD3 position;
            cQuat orientation;
            accessory->GetTransform(&position, &orientation);
            fn_8019A998(mScene->mBat);
        }
        isHandled = 1;
        break;
    }
    case ANIMEVENT_FACIALANIM:
        mNodes618[1]->SetState(value, 0, 0);
        isHandled = 1;
        break;
    case ANIMEVENT_HANDANIM:
        mNodes618[2]->SetState(value, 0, 0);
        isHandled = 1;
        break;
    case ANIMEVENT_BLEND:
    case ANIMEVENT_LEFT:
    case ANIMEVENT_RIGHT:
    case ANIMEVENT_BEGINWARP:
    case ANIMEVENT_ENDWARP:
        isHandled = 1;
        break;
    case ANIMEVENT_HANDANIM_IDLE:
        mNodes618[2]->SetState(0x5798D3FB, 0, 0);
        isHandled = 1;
        break;
    case ANIMEVENT_HANDANIM_CLOSED:
        mNodes618[2]->SetState(0x9B7660D9, 0, 0);
        isHandled = 1;
        break;
    case ANIMEVENT_HANDANIM_HOLDBALL:
        mNodes618[2]->SetState(0xC21AE45F, 0, 0);
        isHandled = 1;
        break;
    case ANIMEVENT_DROPBALL:
        Unk8024D178(0);
        mPos91C = gNoCoords;
        break;
    case ANIMEVENT_LAUNCHTWOMANMOVE: {
        cChooseCache& cache = gChooseCache;
        cChooseContext* partner = cache.Get(this, 0);
        cache.Forget(this);
        if (partner) {
            partner->GetPlayer()->QueueAnimation(value);
            cHomePlateCollisionEvent collision;
            collision.mCatcher = partner ? partner->GetPlayer() : 0;
            collision.mRunner = this;
            RaiseEvent(&mScene->mSceneEventNode, collision.mCode, &collision, 0, 0);
            break;
        }
    }
    // Without a partner the marker counts as one for the hat.
    case ANIMEVENT_HATANIM:
        mBits71C = value;
        isHandled = 1;
        break;
    case ANIMEVENT_CATCHBALL: {
        cCatchBall* attempt = (cCatchBall*)payload;
        int kind = attempt->GetCatchType();
        int difficulty = attempt->GetDifficulty();
        COORD3 hand = attempt->GetPosition();
        isHandled = TryCatch(&hand, kind, difficulty, attempt->IsJuggle(), attempt->IsBackHand(),
                             attempt->IsBareHand(), attempt->IsOverShoulder(), attempt->IsDrop(), 0);
        if (attempt->UsesDuration() && attempt->GetDuration() > 1.0f)
            SetRepeatedCatch(attempt->GetDuration() - 1.0f, kind, difficulty, attempt->IsJuggle(),
                             attempt->IsBackHand(), attempt->IsBareHand(),
                             attempt->IsOverShoulder(), attempt->IsDrop());
        else
            SetRepeatedCatch(0.0f, 0, 1, 0, 0, 0, 0, 0);
        break;
    }
    case ANIMEVENT_RELEASEBALL: {
        cReleaseBall* release = (cReleaseBall*)payload;
        if (mInt98 == 1)
            break;
        cBallActor* ball = mScene->mBall;
        COORD3 hand = release->GetPosition();
        if (mScene->mMode != 1) {
            if (mSlot == kSlotPitcher)
                mScene->mUnk700->mPitcherAI->mDelivery.mDeliveryReady = 1;
            isHandled = ReleaseBall(hand, release->GetThrowSpeedMPH());
        } else if (mSlot == kSlotPitcher) {
            ball->mFlight->mUnkAF0 = 0;
            fn_801896E8(ball, &hand, &gZeroCoord2, &gZeroCoord3, 1672.0f, 1.0f);
        }
        break;
    }
    case ANIMEVENT_SWING_END_CHECK_SWING:
        if (mScene->mMode != 1 && mSlot == kSlotBatter) {
            isHandled = 1;
            mScene->mUnk700->mUnk3A4->OnEndCheckSwing();
        }
        break;
    case ANIMEVENT_TAGRUNNER: {
        COORD3 hand = ((cTagRunner*)payload)->GetPosition();
        isHandled = TagRunner(hand);
        break;
    }
    case ANIMEVENT_NOPLAYERCOLLISIONS:
        mIntB68 = value;
        break;
    case ANIMEVENT_LOOSEBALL: {
        cBallActor* ball = mScene->mBall;
        ball->SetFlag4A4_1000000(0);
        ball->SetUnk4E8(value * (1.0f / 60.0f));
        break;
    }
    case ANIMEVENT_SWING_BREAKS_STRIKEPLANE:
        if (mScene->mUnk700 && mSlot == kSlotBatter)
            mScene->mUnk700->mUnk3A4->OnSwingBreaksStrikePlane();
        break;
    case ANIMEVENT_SWING_COMPLETE:
        if (mScene->mUnk700)
            mScene->mUnk700->mUnk3A4->OnSwingMissed();
        break;
    case ANIMEVENT_AUDIOTRIGGER:
        ((cAudioTrigger*)payload)->mPlayer = this;
        isHandled = 0;
        break;
    case ANIMEVENT_CHANGEACTIONSTATE:
        if (value != 2)
            mNodes618[0]->SetAnimationCode(value);
        isHandled = 1;
        break;
    case ANIMEVENT_SIGNATUREHOMERUNTOFIRSTCELEBRATION:
        break;
    default:
        isHandled = 0;
        break;
    }
    if (!isHandled)
        RaiseEvent(this, event, payload, value, 0);
}

// Has the player go on trying a catch for some more frames, or with 0 frames stop.
void cPlayer::SetRepeatedCatch(float frames, int kind, int difficulty, int isJuggle, int isBackHand,
                               int isBareHand, int isOverShoulder, int isDrop)
{
    mRepeatedCatch.mFramesLeft = frames;
    mRepeatedCatch.mKind = kind;
    mRepeatedCatch.mDifficulty = difficulty;
    mRepeatedCatch.mIsJuggle = isJuggle;
    mRepeatedCatch.mIsBackHand = isBackHand;
    mRepeatedCatch.mIsBareHand = isBareHand;
    mRepeatedCatch.mIsOverShoulder = isOverShoulder;
    mRepeatedCatch.mIsDrop = isDrop;
}

// Schedules a selection with an optional catch goal, or clears the active word.
void cPlayer::Unk802456C8(float delay, int active, cCatchGoal* goal)
{
    if (active == 1) {
        mFloat90C = delay + mScene->GetFrameTime();
        mCatchGoal910 = goal;
        mInt914 = active;
    } else {
        mInt914 = 0;
    }
}

// Whether the ball still comes in time for the catch the player is waiting to make. The answer is
// good for one try.
bool cPlayer::TakeCatchWindow()
{
    if (mInt914) {
        mInt914 = 0;
        if (!mActions)
            return false;
        cMovementRequest* goal = mActions->GetGoal();
        if (mActions->mSkip == 1)
            goal = mActions->mNext->GetGoal();
        if (mCatchGoal910) {
            cPlayerAction* action = goal->mAction;
            void* data = action->mKind == 6 ? action->mPayload : 0;
            if (data && (cCatchGoal*)goal != mCatchGoal910)
                return false;
        }
        float now = mScene->GetFrameTime();
        return now <= mFloat90C;
    }
    return false;
}

// Tries to catch the ball with a hand.
bool cPlayer::TryCatch(const COORD3* hand, int kind, int difficulty, int isJuggle, int isBackHand,
                       int isBareHand, int isOverShoulder, int isDrop, int isRepeat)
{
    return AttemptCatch(hand, kind, difficulty, isJuggle, isBackHand, isBareHand, isOverShoulder,
                        isDrop, isRepeat);
}

// Whether a try at a catch is the first, not one of those in the frames after it.
bool cPlayer::IsFirstCatchTry(int kind, int difficulty, int isJuggle, int isBackHand,
                              int isBareHand, int isOverShoulder, int isDrop, int isRepeat)
{
    return isRepeat == 0;
}

extern "C" void fn_8018A930(cBallActor* ball, float time, int bounced, const COORD3& velocity,
                            const COORD3& spin, const COORD3* from);

// What a programmer can set in the debug menu: the fielder misses the next ball, every ball or
// every batted ball, or it glances off the glove.
extern int gMissNextBall;
extern int gAlwaysMissBall;
extern int gAlwaysMissHitBall;
extern int gTipNextBall;
extern int gAlwaysTipBall;
extern int gAlwaysTipHitBall;

// How the catches went, for the debug menu's table.
extern int gUnintentionalMisses;
extern int gIntentionalTips;
extern int gBobbledCatches;
extern int gDroppedCatches;
extern int gRoutineCatches;
extern int gEasyCatches;
extern int gMediumCatches;
extern int gHardCatches;
extern int gExtremeCatches;

// How a ball that glances off the glove flies: up to so much less than so far up, at so much of its
// speed and a little more.
extern float gCatchTipUpRandom;
extern float gCatchTipUp;
extern float gCatchTipSpeedKept;
extern float gCatchTipSpeed;

extern "C" {
int fn_801BCD3C(cUmpireAI* umpire, cBallActor* ball, cPlayer* player, int* base);
void fn_8018D258(cBallActor* ball);
}

// The number an event has for a way of catching the ball.
static inline int GetCatchEventKind(int kind)
{
    int eventKind = 0;
    switch (kind) {
    case 4:
        eventKind = 1;
        break;
    case 5:
        eventKind = 2;
        break;
    case 6:
        eventKind = 3;
        break;
    case 7:
        eventKind = 4;
        break;
    case 1:
        eventKind = 5;
        break;
    case 2:
        eventKind = 6;
        break;
    case 3:
        eventKind = 7;
        break;
    case 8:
        eventKind = 8;
        break;
    case 9:
        eventKind = 10;
        break;
    }
    return eventKind;
}

// How a try at a catch goes.
enum eCatchResult {
    kCatchCaught = 0,
    kCatchMissed = 1,
    kCatchTipped = 2,      // glances off the glove
    kCatchKnockedDown = 3, // bounces off at most of its speed; nothing picks this one
    kCatchBlocked = 4,     // loses nearly all its speed; nothing picks this one
    kCatchDropped = 5      // caught, but the fielder drops it
};

// Tries to catch the ball with a hand. The ball is caught when it passes near enough to the hand,
// is still in play and does not glance off the glove. A repeat is a later frame of a try that goes
// on: how far it reaches comes from the setting for the reach of a catch and from the difficulty.
// The umpire, the fielding AI and the game's listeners hear how it went.
bool cPlayer::AttemptCatch(const COORD3* hand, int kind, int difficulty, int isJuggle,
                           int isBackHand, int isBareHand, int isOverShoulder, int isDrop,
                           int isRepeat)
{
    cBallActor* ball = mWatchedBall;
    if (!ball)
        ball = mScene->mBall;
    mWatchedBall = 0;
    if (ball->mAttachedPlayer)
        return false;
    bool isWarmingUp = IsWarmingUp();
    if (isWarmingUp && ball == mScene->mBall)
        return false;
    float reach = 36.0f;
    float reachUp = 30.0f;
    float tipReach = 12.0f;
    float speed = Length(ball->Unk80189618(0.0f));
    if (isRepeat) {
        const float low = 1.0f;
        const float high = 5.0f;
        float range = BlendTuningValues(TUNING_ACTION_CATCH_RADIUS, low, high);
        float adjustments[4] = { 0.0f, 0.0f, -0.15f, -0.25f };
        range += adjustments[GetDifficulty()];
        reachUp = reach = range * 12.0f;
        const float fast = 1056.0f;
        if (speed > fast) {
            reach *= 1.3f;
            reachUp *= 1.3f;
        }
    }
    float fraction = -1.0f;
    bool isWaiting = TakeCatchWindow();
    if (isJuggle && !isDrop)
        gBobbledCatches++;
    if (isDrop)
        gDroppedCatches++;
    if (!isWarmingUp) {
        int code = mScene->mUnk700->mUmpireAI->GetPlayEndCode();
        if (code == 0 || code == 1)
            return false;
    }
    int isRoutine = 1;
    if (isRepeat || isWarmingUp) {
        isRoutine = 0;
    } else {
        switch (kind) {
        case 1:
            isRoutine = 0;
            break;
        case 2:
            isRoutine = 0;
            RollDiveCatchInjury();
            break;
        case 3:
            isRoutine = 0;
            RollWallCatchInjury();
            break;
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            break;
        }
    }
    const float frame = 1.0f / 60.0f;
    COORD3 before = ball->Unk8018959C(-1.0f / 60.0f);
    bool isCaught = true;
    COORD3 after = ball->Unk8018959C(1.0f / 30.0f);
    bool isOverhead = false;
    int base = -1;
    float now = mScene->mFrameCount * frame;
    COORD3 nearest = NearestPointOnSegment(before, after, *hand, now - frame, now + 1.0f / 30.0f,
                                           &fraction);
    float distance = Length(Subtract(nearest, *hand));
    float height = nearest.y - hand->y;
    float baseDistance;
    const float baseReach = 5184.0f;
    int nearestBase = GetNearestBase(&baseDistance);
    if (baseDistance < baseReach)
        base = nearestBase;
    if (!isWarmingUp && mScene->GetCurrentId() != kStateStartOfGame
        && mScene->GetCurrentId() != kStateHalfInningIntro) {
        if (isWaiting) {
            isCaught = false;
        } else {
            if (height > reachUp) {
                isOverhead = true;
                isCaught = false;
            } else if (distance > reach) {
                isCaught = false;
            }
            const float wallReach = 72.0f;
            if (!isCaught && mHeldOffWall && nearest.y < 12.0f && distance < wallReach)
                isCaught = true;
            const float early = 0.2f;
            float time = ball->mFlightTime;
            if (mInt460 == 1 && time < early && distance > 36.0f)
                isCaught = false;
            if (!isCaught)
                gUnintentionalMisses++;
            if (isRepeat && isCaught && nearest.y < 3.0f && hand->y > 12.0f)
                isCaught = false;
            if (mInt460 == 1)
                LookAtBall(0.2f, 0);
        }
    }
    int result = kCatchCaught;
    if (!isWarmingUp && isCaught && mScene->mUnk700->mUmpireAI->HasDeadBallRuling()) {
        cBallActor* played = mScene->mBall;
        float landing = played->FindNextEventTime(0.0f, 3);
        if (landing != -1.0f && played->mFlightTime > landing)
            isCaught = false;
    }
    if (isCaught) {
        if (isDrop) {
            result = kCatchDropped;
        } else {
            bool canTip = true;
            if (mInt460 == 0 && mScene->GetCurrentId() == kStateStartOfPlay)
                canTip = false;
            if (isWarmingUp)
                canTip = false;
            result = kCatchCaught;
            if (canTip && !(mInt460 == 1 && ball->mUnk38C == kPlayPitch)) {
                switch (difficulty) {
                case 0:
                    gRoutineCatches++;
                    break;
                case 1:
                    gEasyCatches++;
                    break;
                case 2:
                    gMediumCatches++;
                    break;
                case 3:
                    gHardCatches++;
                    break;
                case 4:
                    gExtremeCatches++;
                    break;
                }
                bool isTip = false;
                if (distance < tipReach)
                    isTip = RollCatchTip(difficulty);
                if (isTip) {
                    result = kCatchTipped;
                    gIntentionalTips++;
                    ShowDebugText(3.0f, 0.4f, 0.2f, "Intentional Catch Tip");
                }
            }
        }
    } else {
        result = kCatchMissed;
    }
    if (result == kCatchCaught) {
        if (gTipNextBall) {
            result = kCatchTipped;
            gTipNextBall = 0;
            ShowDebugText(1.5f, 0.4f, 0.5f, "Debug Catch Tip");
        } else if (gAlwaysTipBall) {
            result = kCatchTipped;
            ShowDebugText(1.5f, 0.4f, 0.5f, "Debug Catch Tip");
        } else if (gAlwaysTipHitBall && ball->IsHit()) {
            result = kCatchTipped;
            ShowDebugText(1.5f, 0.4f, 0.5f, "Debug Catch Tip");
        }
    }
    if (ball->mUnk38C == kPlayHit || ball->mUnk38C == kPlayThrow) {
        if (gMissNextBall == 1) {
            result = kCatchMissed;
            gMissNextBall = 0;
            ShowDebugText(1.5f, 0.4f, 0.5f, "Debug Catch Miss");
        } else if (gAlwaysMissBall) {
            result = kCatchMissed;
            ShowDebugText(1.5f, 0.4f, 0.5f, "Debug Catch Miss");
        } else if (gAlwaysMissHitBall && ball->IsHit()) {
            result = kCatchMissed;
            ShowDebugText(1.5f, 0.4f, 0.5f, "Debug Catch Miss");
        }
    }
    if (mScene->mMode) {
        switch (result) {
        case kCatchCaught:
        case kCatchMissed:
            break;
        case kCatchTipped:
        case kCatchKnockedDown:
        case kCatchBlocked:
            result = kCatchCaught;
            break;
        }
    }
    switch (result) {
    case kCatchCaught: {
        if (ball->mUnk38C == kPlayThrow && ball->mUnk378 != ball->mUnk374 && !isWarmingUp)
            mScene->mUnk700->mFielderAI->UpdateRunnerWatchNearBase(this, ball);
        LookAt((cSceneObject*)0, 1.0f / 12.0f, 0, 0);
        int outBase = -1;
        int isOut = fn_801BCD3C(mScene->mUnk700->mUmpireAI, ball, this, &outBase);
        fn_80188FC4(ball, this, fraction);
        SetFloat74(mScene->GetFrameTime());
        mRecord734.SetInUse(kValue15, 1);
        cCaughtEvent event;
        int eventKind = GetCatchEventKind(kind);
        event.Set(this, ball->mUnk378, eventKind, ball->mUnk38C);
        event.SetDifficulty(difficulty * 0.25f);
        event.SetDistance(distance);
        event.mIsJuggle = isJuggle;
        event.mIsBackHand = isBackHand;
        event.mIsBareHand = isBareHand;
        event.mIsOverShoulder = isOverShoulder;
        event.SetCaught(1);
        event.SetIsOverhead(0);
        event.mNearestBase = base;
        event.mOutBase = outBase;
        event.mUnk24 = HasUnk94();
        event.mIsOut = isOut;
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        if (mActions) {
            cUserPickupBallGoal* pickup = mActions->GetPickup();
            if (pickup && pickup->GetUnk48() == 12) {
                cActionStickCatchEvent stick;
                RaiseEvent(&mScene->mSceneEventNode, stick.mCode, &stick, 0, 0);
            }
        }
        if (isJuggle && ball && ball->IsHit()
            && IsFirstCatchTry(kind, difficulty, isJuggle, isBackHand, isBareHand, isOverShoulder,
                               isDrop, isRepeat)
            && isRoutine == 1)
            mScene->mUnk700->mFielderAI->UpdateRunnerWatchForAction(this, ball);
        break;
    }
    case kCatchMissed: {
        if (IsFirstCatchTry(kind, difficulty, isJuggle, isBackHand, isBareHand, isOverShoulder,
                            isDrop, isRepeat)) {
            if (ball->mUnk38C == kPlayThrow) {
                if (ball->mUnk378 != ball->mUnk374)
                    mScene->mUnk700->mFielderAI->UpdateRunnerWatchForBallState(this, ball);
                fn_8018D258(ball);
            } else if (ball->IsHit() && isRoutine == 1) {
                mScene->mUnk700->mFielderAI->UpdateRunnerWatchForFlight(this, ball);
            }
        }
        cCaughtEvent event;
        int eventKind = GetCatchEventKind(kind);
        event.Set(this, ball->mUnk378, eventKind, ball->mUnk38C);
        event.SetDifficulty(difficulty * 0.25f);
        event.SetDistance(distance);
        event.SetCaught(0);
        event.mIsJuggle = isJuggle;
        event.mIsBackHand = isBackHand;
        event.mIsBareHand = isBareHand;
        event.mIsOverShoulder = isOverShoulder;
        event.mIsOverhead = isOverhead;
        event.mUnk24 = HasUnk94();
        event.mNearestBase = base;
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        break;
    }
    case kCatchTipped: {
        if (ball->mUnk38C == kPlayThrow) {
            if (ball->mUnk378 != ball->mUnk374)
                mScene->mUnk700->mFielderAI->UpdateRunnerWatchForBallState(this, ball);
        } else if (ball->IsHit() && isRoutine == 1) {
            mScene->mUnk700->mFielderAI->UpdateRunnerWatchForFlight(this, ball);
        }
        mRepeatedCatch.mFramesLeft = 0.0f;
        COORD3 direction = GetHeadingVector();
#line 9278 "/mvp2004/source/common/ai/player/player.cpp"
        float up = gCatchTipUp - mScene->RandomFloat(gCatchTipUpRandom, __FILE__, __LINE__);
        direction.y += up;
        direction = Normalize(direction);
        mScene->mUnk700->OnBallPlayEvent(0, ball, this, 15);
        DeflectBall(direction, gCatchTipSpeed, gCatchTipSpeedKept, hand);
        mScene->mUnk700->OnRunnerPlayEvent(0, ball, this);
        if (ball->mUnk38C == kPlayThrow)
            fn_8018D258(ball);
        cDroppedBallEvent event;
        event.mPlayer = this;
        event.SetCaught(0);
        event.SetIsTip(1);
        event.mIsDive = kind == 2;
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        break;
    }
    case kCatchDropped: {
        if (ball->mUnk38C != kPlayThrow && ball->IsHit() && isRoutine == 1) {
            if (ball->mPoseState == 3)
                mScene->mUnk700->mFielderAI->UpdateRunnerWatchForFlight(this, ball);
            else
                mScene->mUnk700->mFielderAI->UpdateRunnerWatchForAction(this, ball);
        }
        mRepeatedCatch.mFramesLeft = 0.0f;
        LookAt((cSceneObject*)0, 1.0f / 12.0f, 0, 0);
        mScene->mUnk700->OnBallPlayEvent(2, ball, this, 15);
        fn_80188FC4(ball, this, fraction);
        SetFloat74(mScene->GetFrameTime());
        mScene->mUnk700->OnRunnerPlayEvent(2, ball, this);
        if (ball->mUnk38C == kPlayThrow)
            fn_8018D258(ball);
        cDroppedBallEvent event;
        event.mPlayer = this;
        event.SetCaught(1);
        event.SetIsTip(0);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        break;
    }
    case kCatchKnockedDown: {
        mRepeatedCatch.mFramesLeft = 0.0f;
        const float scale = 0.8f;
        const float speed = 0.0f;
        COORD3 direction = { 0.3f, -1.0f, 0.3f };
        DeflectBall(direction, speed, scale, hand);
        break;
    }
    case kCatchBlocked: {
        mRepeatedCatch.mFramesLeft = 0.0f;
        const float scale = 0.1f;
        const float speed = 24.0f;
        COORD3 direction = GetHeadingVector();
        direction = Normalize(direction);
        DeflectBall(direction, speed, scale, hand);
        break;
    }
    }
    return false;
}

// The ball bounces off the player's glove or body. It leaves mirrored at normal, at a speed of
// base plus so much of the speed it came with.
void cPlayer::DeflectBall(const COORD3& normal, float base, float scale, const COORD3* from)
{
    cBallActor* ball = mScene->mBall;
    COORD3 velocity = ball->Unk80189618(0.0f);
    float speed = Length(velocity);
    velocity = Normalize(velocity);
    float into = DotProduct(normal, velocity);
    COORD3 bounce = Subtract(velocity, Scale(normal, 2.0f * into));
    float newSpeed = base + speed * scale;
    bounce = Scale(bounce, newSpeed);
    COORD3 spin = { 0.0f };
    fn_8018A930(ball, 0.0f, 1, bounce, spin, from);
}

// Whether two points differ.
static inline bool DiffersFrom(const COORD3& a, const COORD3& b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

// Lets go of the ball at the end of a throw: a pitch, a fielder's throw or a throw to warm up. A
// throw goes to the player it is for, who is simply given the ball when they stand within six feet,
// or to a point. With neither it goes somewhere in front of the thrower, up to 100 inches away.
int cPlayer::ReleaseBall(const COORD3& hand, float speedMPH)
{
    cBallActor* ball = mHeldBall;
    if (!ball)
        return 1;
    if (mThrowKind == kThrowFielder)
        mScene->mUnk700->mFielderAI->RefreshPlayerFieldingRecords(this);
    mScene->mUnk700->mFielderAI->ClearPlayerFieldingRecords();
    for (cPlayerAction* action = mActions; action; action = action->mNext) {
        if (action->mKind == 5 && ((cActionGoalUnk5*)action->mPayload)->GetUnk54() == 2) {
            RollDoublePlayThrowInjury();
            break;
        }
    }
    if (mThrowKind == kThrowPitch) {
        mScene->mUnk700->OnPitchReleased(hand);
        return 1;
    }
    COORD3 target = gNoCoords;
    float distance = 0.0f;
    int isAimed = 1;
    cPlayer* receiver = mPlayer918;
    if (receiver) {
        target = receiver->mPos8F8;
        distance = Length(Subtract(hand, target));
        if (distance < 72.0f) {
            fn_80188FC4(ball, receiver, -1.0f);
            return 1;
        }
    } else {
        COORD3 point = mPos91C;
        if (DiffersFrom(point, gNoCoords)) {
            target = point;
        } else {
#line 9516 "/mvp2004/source/common/ai/player/player.cpp"
            distance = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
            target = Normalize(HeadingDirection(mNodes618[0]->GetHeading()));
            target.x *= distance;
            target.y = mScene->RandomFloat(24.0f, __FILE__, __LINE__);
            target.z *= distance;
            AddTo(target, GetPosition());
            receiver = this;
            isAimed = 0;
        }
    }
    ball->SetPosition(hand);
    fn_8018B9D8(ball, &target, this, receiver, isAimed, speedMPH);
    if (mThrowKind == kThrowWarmUp) {
        if (mSlot == 16 || mSlot == 1) {
            float end = receiver->mFloat904 - mScene->mUnk700->mBullpenAI->mThrowFrame * (1.0f / 60.0f);
            ball->Unk8018A8C4(target, 1, 0.0f, end, -1.0f);
        }
        cThrowEvent event;
        event.mPlayer = this;
        event.mReceiver = receiver;
        event.SetUnk10(0.0f);
        event.mBall = ball;
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mScene->mUnk700->NotifyBullpenBallEvent(ball);
    } else if (mThrowKind == kThrowFielder) {
        cActionGoalUnk5* goal = GetThrow();
        unsigned int selection = goal ? goal->GetSelectionForPlayer(this) : 0;
        const float lowDepth = 24.0f;
        mThrowSelection = selection;
        int isLow = target.y < 0.0f && target.y > -lowDepth;
        int isTracked = 0;
        int slot = mScene->mUnk700->mFielderAI->GetTrackedFielderSlot();
        if (slot != -1)
            isTracked = mScene->GetLineupPlayer(mScene->GetPitchingSide(), slot) == receiver;
        cThrowEvent event;
        event.mPlayer = this;
        event.mReceiver = receiver;
        event.SetUnk10(selection * 0.25f);
        event.mBall = ball;
        event.mIsLow = isLow;
        event.mIsTracked = isTracked;
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        if (goal && (goal->GetAnimation() == 23 || goal->GetAnimation() == 24)) {
            cSlideEvent slide;
            slide.mThrower = this;
            slide.SetUnkC(1);
            RaiseEvent(&mScene->mSceneEventNode, slide.mCode, &slide, 0, 0);
        }
        mScene->mUnk700->mRunnerAI->Unk802591CC(&event);
        fn_801BA4A8(mScene->mUnk700->mUmpireAI, &event);
    }
    mThrowKind = kThrowNone;
    return 1;
}

// Puts the tag on the runner the player is after, if they are within reach of point: 6 feet.
int cPlayer::TagRunner(const COORD3& point)
{
    cPlayer* runner = mTagRunner;
    if (runner) {
        if (Length(Subtract(point, runner->mPosition)) < 72.0f) {
            Unk8024A674(runner);
            runner->Unk80255058();
        }
    }
    return 1;
}

// Finds the nearest base in the field plane, with optional squared distance.
int cPlayer::GetNearestBase(float* distanceSquared)
{
    return FindNearestBase(mPosition, distanceSquared);
}

extern float gParticleStartDelay;
extern float gParticleEndDelay;
extern float gParticleYOffset;
extern float lbl_8061D4C4;
struct cUnk8061FE10 {
    char mPad0[0x110];
    int mUnk110;
};
extern cUnk8061FE10* lbl_8061FE10;
extern "C" void ReturnOwnedActionChain(cPlayerAction* action);

// How long an action that takes the player to a point would last, in seconds. 100,000 when no
// animation gets them there.
float cPlayer::GetActionTime(const COORD3& point, int value38, int value40)
{
    float time;
    cPlayerAction* action = TakePooledActions(1);
    action->StartMovement4()->SetDestination(point);
    action->SetUnk38(value38);
    action->SetUnk40(value40);
    if (!action->PredictEvent(&time, 0, 0, 0))
        time = 100000.0f;
    ReturnOwnedActionChain(action);
    return time;
}

// Where a run starts.
static inline COORD3 GetStartPosition(cChooseTarget* start)
{
    COORD3 position = start->GetPosition();
    return position;
}

// How far apart two points are along the ground.
static inline float FlatDistance(const COORD3& a, const COORD3& b)
{
    return Sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

// The heading of a direction along the ground, in radians.
static inline float Heading(const COORD3& direction)
{
    return atan2f(direction.x, direction.z);
}

// The heading along the ground from one point to another.
static inline float GetHeadingBetween(const COORD3& from, const COORD3& to)
{
    return atan2f(to.x - from.x, to.z - from.z);
}

extern "C" {
void fn_8030D1E4(void* particles, int kind, const COORD3* position, const COORD3* direction, int,
                 float strength);
}

// Whether an infielder with less than three feet to go is not charged for the turn.
extern int gInfieldersSkipShortTurns;
// Seconds the run time below adds for what the player is in the middle of.
extern float lbl_8061D4A0;
extern float lbl_8061D4A4;
extern float lbl_8061D4A8;
extern float lbl_8061D4AC;
extern float lbl_8061D4B0;

// How long the player would take to run a distance, in seconds, from the start given or, without
// one, from the way they are now.
float cPlayer::GetRunTime(float distance, cChooseTarget* start, int mode, int allowance,
                          int isStarting, const float* facing, const float* runRate,
                          const COORD3* point)
{
    float heading = 0.0f;
    if (start)
        heading = start->GetAngle();
    else
        heading = mNodes618[0]->GetHeading();
    float time = 0.0f;
    float rate = 0.0f;
    if (runRate)
        rate = *runRate;
    else
        rate = GetRunRate(mode);
    bool isRunning = isStarting || Unk8026DC5C(this, start);
    float turn = 0.0f;
    if (facing)
        turn = Abs(AngleBetween(*facing, heading));
    bool isClose = false;
    if (point && distance < 240.0f && IsAnimationCode13To15(this, start)) {
        cMoveGoal* move = mActions->GetMoveGoal();
        if (move && move->mHasDestination) {
            COORD3 destination = move->GetDestination();
            float away = GroundDistanceSquared(*point, destination);
            float range = GetMovementRange(allowance, 1);
            if (away < range)
                isClose = true;
        }
    }
    if (isRunning || isClose) {
        float angle = 0.0f;
        time += distance / rate;
        if (facing) {
            angle = Abs(AngleBetween(*facing, heading));
            float turnTime = 0.8f;
            float smallest = 45.0f * (3.141593f / 180.0f);
            if (mSlot >= kSlotBatter && mSlot <= kSlotRunnerThird) {
                turnTime = 1.5f;
                smallest = 135.0f * (3.141593f / 180.0f);
            }
            if (!IsAnimationCode10(this, start)) {
                bool isTurning = true;
                if (gInfieldersSkipShortTurns && IsInfieldSlot())
                    isTurning = distance >= 36.0f;
                if (isTurning && angle > smallest) {
                    float part = angle / 3.1415927f;
                    time += part * turnTime;
                }
            } else {
                float done = mNodes618[0]->GetAnimationTime(0);
                float left = 1.0f - done;
                float extra = 0.0f;
                if (angle > 90.0f * (3.141593f / 180.0f)) {
                    extra = (done - 0.5f) * 10.0f;
                    extra = extra > 1.0f ? 1.0f : extra < 0.0f ? 0.0f : extra;
                } else {
                    extra = (0.5f - done) * 10.0f;
                    extra = extra > 1.0f ? 1.0f : extra < 0.0f ? 0.0f : extra;
                }
                time += turnTime * left;
                time += turnTime * extra;
            }
        }
        const float sharp = 45.0f * (3.141593f / 180.0f);
        if ((IsAnimationCode20To27(this, start) && angle > sharp)
            || IsAnimationCode28Or29(this, start))
            time += 0.8f;
    } else {
        float range = GetMovementRange(allowance, 0);
        if (IsAnimationCode20To27(this, start)) {
            time += 0.4f;
        } else if (IsAnimationCode28(this, start)) {
            time += 0.4f;
        } else if (IsAnimationCode29(this, start)) {
            time += 0.8f;
        } else if (IsAnimationCode33(this, start) || IsAnimationCode34(this, start)) {
            float done = mNodes618[0]->GetAnimationTime(0);
            float left = 1.0f - done;
            time += lbl_8061D4A0 * left;
        }
        if (distance > range) {
            distance -= range;
            float startDistance = 48.0f;
            float startTime = 0.55f;
            if (IsAnimationCode4(this, start) || IsAnimationCode5(this, start)) {
                startDistance = 72.0f;
                startTime = 0.45f;
            } else if (mScene->mUnk700 && mScene->mUnk700->mUnk3A4->mSwing.mSwingClass == 5) {
                const float runDistance = 96.0f;
                const float runTime = 0.3f;
                startDistance = runDistance;
                startTime = runTime;
            }
            if (distance < startDistance) {
                time += startTime * (distance / startDistance);
            } else {
                unsigned int kind = mNodes618[0]->mKindId;
                if (kind == 0x52D3659D)
                    time += lbl_8061D4A4;
                if (kind == 0xC3FB7E21 || kind == 0x98DC067F)
                    time += 0.1f;
                else if (kind == 0x7133B4CB)
                    time += lbl_8061D4A8;
                else if (kind == 0xF1977099)
                    time += lbl_8061D4AC;
                const bool isWaiting = !mFlag71C_4000 && IsOutfieldSlot();
                if (isWaiting) {
                    float wait = 0.4f;
                    time += wait;
                }
                float done;
                switch (kind) {
                case 0x3453C76B:
                case 0x44D39191:
                case 0x858075AA:
                case 0xA713FF5B:
                case 0xCA0C5FC1:
                case 0xECC40882:
                    done = mNodes618[0]->GetAnimationTime(0);
                    break;
                default:
                    done = 0.0f;
                    break;
                }
                if (isWaiting && IsAnimationCode4(this, start))
                    startTime += lbl_8061D4B0;
                distance -= (1.0f - done) * startDistance;
                time += distance / rate;
                time += (1.0f - done) * startTime;
            }
        }
    }
    return time;
}

// How long the player would take to run to a point, in seconds, from the start given or, without
// one, from where they are. The turn at the start only counts when the point is over 2 feet away.
float cPlayer::GetRunTime(cChooseTarget* start, const COORD3& point, int mode, int allowance,
                          int option)
{
    COORD3 from = gZeroCoord3;
    if (start)
        from = GetStartPosition(start);
    else
        from = mPosition;
    float distance = FlatDistance(from, point);
    if (distance > 24.0f) {
        float heading = GetHeadingBetween(from, point);
        return GetRunTime(distance, start, mode, allowance, option, &heading, 0, &point);
    }
    return GetRunTime(distance, start, mode, allowance, option, 0, 0, &point);
}

// The same between two points.
float cPlayer::GetRunTime(const COORD3& from, const COORD3& point, int mode, int allowance,
                          int option)
{
    float distance = FlatDistance(from, point);
    if (distance > 24.0f) {
        float heading = GetHeadingBetween(from, point);
        return GetRunTime(distance, 0, mode, allowance, option, &heading, 0, &point);
    }
    return GetRunTime(distance, 0, mode, allowance, option, 0, 0, &point);
}

// The same from where the player is.
float cPlayer::GetRunTime(const COORD3& point, int mode, int allowance)
{
    return GetRunTime(mPosition, point, mode, allowance, 0);
}

extern unsigned int lbl_806242B0;

// The square of a direction's length along the ground.
static inline float GroundLengthSquared(const COORD3& direction)
{
    return direction.x * direction.x + direction.z * direction.z;
}

extern int lbl_8061E7A4;

// How long a fielder takes to get to a point and reach for the ball there, in seconds. ball is
// where a dive would be aimed, and facing the way the fielder has to face at the point, or 0. A
// fielder gets there by diving, by reaching from a few feet away or by running all the way: each
// saves some distance and costs some time. The farther they have to turn from facing, the slower
// they run: over 45 degrees they strafe, over 135 they back up.
float cPlayer::GetFieldingTime(const COORD3& point, const COORD3* ball, int mode, int allowance,
                               int option, const float* facing)
{
    COORD3 here = GetGroundPosition();
    float heading = GetHeadingBetween(here, point);
    float distance = FlatDistance(here, point);
    int isBehind = 0;
    int isInfield = 0;
    int isStrafing = 0;
    int byUser = 0;
    cFielderAI* fielderAI = mScene->mUnk700->mFielderAI;
    if (lbl_8061E7A4 && fielderAI->HasSceneFieldingSlot())
        byUser = fielderAI->IsLivePlaySceneState2() == 0;
    if (!byUser) {
        if (facing)
            isBehind = Abs(AngleBetween(heading, *facing)) > 2.3561945f;
        int isNear = distance < 276.0f;
        isInfield = 1;
        switch (mSlot) {
        case 6:
        case 7:
        case 8:
            isInfield = isNear;
            break;
        }
        if (facing && isNear)
            isStrafing = Abs(AngleBetween(heading, *facing)) > 0.78539819f;
    }
    float reachTime = 0.35f;
    float reach = 84.0f;
    if (isInfield) {
        reachTime = 0.3f;
        reach = 72.0f;
    }
    int isShort = option >= 2 && option <= 5;
    float time = 0.0f;
    float turnTime = 0.0f;
    if (option != 21 && option != 0 && MustSlowDownFor(point) == 1) {
        turnTime += 0.8f;
        distance += 70.8f;
    }
    float extra = 0.0f;
    if (IsAnimationCode3_4_7Or16(this, 0))
        extra = 36.0f;
    if (!isShort && mode == 4 && distance > extra + 120.0f && CanDive(byUser, ball, facing, 0)) {
        time += 0.15f;
        distance -= 120.0f;
    } else if (!isShort && distance > reach + extra) {
        distance -= reach;
        time += reachTime;
    } else {
        if (distance > 0.0f || !IsAnimationCode4(this, 0)) {
            if (option == 2 || option == 3) {
                time += 0.4f;
                distance -= 6.0f;
            } else {
                int isHardHit = 0;
                if (distance > 72.0f) {
                    cBallActor* hit = mScene->mBall;
                    if (hit && hit->mUnk38C == 1) {
                        COORD3 velocity = hit->Unk80189618(0.0f);
                        float speed = GroundLengthSquared(velocity);
                        isHardHit = speed > 1232.0f * 1232.0f;
                    }
                }
                if (isHardHit == 1) {
                    time += 0.4f;
                    distance -= 72.0f;
                } else {
                    time += 0.3f;
                    distance -= 18.0f;
                }
            }
        }
        if (distance > 0.0f) {
            float part = distance * (1.0f / 118.8f);
            if (part > 1.0f)
                part = 1.0f;
            distance -= part * 70.8f;
            time += part * 0.4f;
        }
    }
    distance = distance < 0.0f ? 0.0f : distance;
    if (lbl_8061E7A4) {
        int run = mode;
        if (isBehind && run > 2)
            run = 2;
        if (isStrafing && run > 1)
            run = run == 4 ? 2 : 1;
        time += GetRunTime(distance, 0, run, allowance, 0, &heading, 0, 0);
    } else {
        float rate = 0.0f;
        if (isBehind && mode > 2)
            rate = GetRunRate(2);
        else if (isStrafing && mode > 1) {
            if (mode == 4)
                rate = GetRunRate(2);
            else {
                float blend = BlendTuningValues(TUNING_STRAFE_VS_SPRINT_SPEED, 0.0f, 1.0f);
                rate = mFloat72C * blend;
            }
        } else
            rate = GetRunRate(mode);
        time += GetRunTime(distance, 0, mode, allowance, 0, &heading, &rate, 0);
    }
    time += turnTime;
    return time;
}

// Whether a player on the run has to slow down for a point: it is within 12 feet and they would
// have to turn 45 degrees or more to get there.
int cPlayer::MustSlowDownFor(const COORD3& point)
{
    int mustSlowDown = 0;
    bool isRunning = IsAnimationCode9Or11(this, 0) || IsAnimationCode24(this, 0);
    if (isRunning) {
        COORD3 direction = Subtract(point, GetGroundPosition());
        float wanted = Heading(direction);
        float turn = Abs(AngleBetween(wanted, mNodes618[0]->GetHeading()));
        if (turn >= 45.0f * (3.141593f / 180.0f)) {
            const float farthest = 20736.0f;
            float distance = GroundLengthSquared(direction);
            if (distance < farthest)
                mustSlowDown = 1;
        }
    }
    return mustSlowDown;
}

// How long the player would take to reach a base, in seconds. A base over 12 feet away takes a
// start first: the animation that gets them running, turned toward the base unless they run
// already.
float cPlayer::GetTimeToBase(int base, int mode, int)
{
    mRecord734.UsePlan();
    SetPlaySpeed(-1.0f);
    COORD3 point = kBasePositions[base];
    COORD3 from = mPosition;
    COORD3 direction = Subtract(point, from);
    float time = 0.0f;
    float part = 0.0f;
    cAnimationNode* node = mNodes618[0];
    cChooseTarget start(this);
    const float nearest = 20736.0f;
    float distance = GroundLengthSquared(direction);
    if (distance < nearest) {
        part = GetRunTime(from, point, mode, 6, 0);
        time += part;
    } else {
        if (!IsAnimationCode9Or11(this, 0)) {
            float heading = Heading(direction);
            SetValue43(0);
            SetValue02(heading);
            SetValue03(2);
        }
        node->PlayAhead(&start, 0x2D9F492A, lbl_806242B0, &part, 2);
        start.SetAnimationCode(9);
        time += part;
        part = GetRunTime(&start, point, mode, 6, 0);
        time += part;
    }
    mRecord734.Restore();
    return time;
}

// Applies the player's running multiplier and the skill adjustment for an occupied slot.
float cPlayer::ApplyRunSkillScale(float speed)
{
    float scale = mFloat8EC;
    if (mSlot != -1) {
        float skillScale = GetRunSkillScale();
        scale *= skillScale;
    }
    return scale * speed;
}

// Selects one of the four movement rates for the requested mode.
float cPlayer::GetRunRate(int mode)
{
    float rate = 0.0f;
    switch (mode) {
    case 3:
    case 4:
        rate = mFloat72C;
        break;
    case 2:
        rate = mFloat728;
        break;
    case 1:
        rate = mFloat724;
        break;
    case 0:
        rate = mFloat720;
        break;
    }
    return rate;
}

// Upper reference speed for the runner's movement calculation.
float cPlayer::GetFastRunSpeed()
{
    float speed = 332.64f;
    return speed;
}

// Lower reference speed for the runner's movement calculation.
float cPlayer::GetSlowRunSpeed()
{
    float speed = 217.184f;
    return speed;
}

// The reference speed used to adjust the initial batter-runner speed.
float cPlayer::GetAlternateRunSpeed()
{
    return lbl_8061D4B4;
}

// How fast the player runs right now: their speed grows from slow to fast as they get going. A
// batter who has just left for first can get a head start from the tuning settings.
float cPlayer::GetRunSpeed()
{
    float fast = GetFastRunSpeed();
    float slow = GetSlowRunSpeed();
    cPlayerPart58C* running = this;
    float progress = running->mFloat4C;
    if (mSlot == 9 && running->mTargetBase < 0) {
        cAIManager* manager = mScene->mUnk700;
        if (manager && manager->mRunnerAI->ShouldBoostBatterRunner()) {
            float alternate = GetAlternateRunSpeed();
            float slowest = alternate - (fast - alternate);
            float boosted = BlendTuningValues(63, slowest, fast);
            slow = boosted;
        }
    }
    if (progress < 0.4f)
        progress = 0.4f;
    float speed = Interpolate(slow, progress, fast);
    return ApplyRunSkillScale(speed);
}

// Scales the current reference run speed for animation playback.
float cPlayer::GetScaledRunSpeed(float scale)
{
    float low = 0.0f;
    float high = GetRunSpeed();
    float speed = low + scale * (high - low);
    return speed;
}

// Refreshes the player's current reference speed and its three scaled rates.
void cPlayer::RefreshRunRates()
{
    cTPScene* scene = mScene;
    if (scene && scene->mMode != 1 && mInt708 != 2 && mInt704 != 0) {
        cInGameTeam* team = &scene->mBackend->mGame.mState->mTeams[mInt708];
        if (mInt704 != team->mRecord.mManagerID)
            RefreshRunScale();
    }
    float speed = GetRunSpeed();
    mFloat72C = speed;
    mFloat728 = speed * 0.838f;
    mFloat724 = speed * 0.599f;
    mFloat720 = speed * 0.248f;
}

// Gets the movement radius, optionally in the units used for squared-distance tests.
float cPlayer::GetMovementRange(int allowance, int squareDistance)
{
    float range = 0.0f;
    switch (allowance) {
    case 0:
        range = 120.0f;
        break;
    case 1:
    case 2:
    case 3:
        range = 72.0f;
        break;
    case 4:
    case 7:
        range = 24.0f;
        break;
    case 5:
    case 8:
        range = 18.0f;
        break;
    case 6:
    case 9:
    case 10:
        range = 12.0f;
        break;
    case 11:
        range = 6.0f;
        break;
    }
    if (squareDistance)
        return range * range;
    return range;
}

// Sets up the dust the player kicks up on the way to a point, between two times from now.
void cPlayer::StartDust(const COORD3& point, const float start, const float end)
{
    COORD3 from = GetGroundPosition();
    float now = mScene->GetFrameTime();
    COORD3 way = Subtract(point, from);
    mDustDirection = way;
    mDustStart = start + gParticleStartDelay + now;
    mDustEnd = end + gParticleEndDelay + now;
    if (mDustEnd <= mDustStart)
        mDustEnd = mDustStart + 0.1f;
}

// Puts one more puff of dust at the player's feet. There is none in the first inning, and less of
// it in the second.
void cPlayer::AddDust(float time, int show)
{
    cTPScene* scene = mScene;
    void* particles = scene->mParticles;
    COORD3 feet = GetGroundPosition();
    feet.y += gParticleYOffset;
    if (show && (!lbl_8061FE10 || !lbl_8061FE10->mUnk110)) {
        float strength = 1.0f;
        int inning = scene->mBackend->mGame.mState->mState.mInning;
        if (inning == 0)
            strength = 0.0f;
        else if (inning == 1)
            strength = 0.4f;
        fn_8030D1E4(particles, 11, &feet, &mDustDirection, 3, strength);
    }
    mDustOn = 1;
    mDustTime = time;
}

// Keeps the dust going while its time lasts, a puff every so often.
void cPlayer::UpdateDust()
{
    if (!mScene->mParticles)
        return;
    float now = mScene->GetFrameTime();
    if (mDustOn == 0) {
        if (mDustStart > 0.0f && now >= mDustStart)
            AddDust(now, 1);
    } else if (now > mDustTime + lbl_8061D4C4) {
        if (now < mDustEnd) {
            AddDust(now, 0);
        } else {
            mDustOn = 0;
            mDustStart = -1.0f;
            mDustEnd = -1.0f;
        }
    }
}

// Has the player play an animation as soon as they can.
void cPlayer::QueueAnimation(int mode)
{
    mQueuedAnimation = mode;
    mQueuedTime = mScene->GetFrameTime();
    mAnimationQueued = 1;
    PlayQueuedAnimation();
}

// Plays the animation that waits for the player, if there is one.
void cPlayer::UpdateQueuedAnimation()
{
    if (mAnimationQueued != 0)
        PlayQueuedAnimation();
}

// Plays the animation that was asked for: at once where the one playing leaves room for it, or a
// sixth of a second later. It plays faster the longer it has waited.
void cPlayer::PlayQueuedAnimation()
{
    cAnimationNode* node = mNodes618[0];
    float now = mScene->GetFrameTime();
    float speed = -1.0f;
    float length = 2.0f / 3.0f;
    float wait = 1.0f / 6.0f;
    int ready = 0;
    if (now > mQueuedTime + wait) {
        ready = 1;
        speed = wait / length + 1.0f;
    } else {
        unsigned int kind = node->mKindId;
        if (IsAnimationCode3_4_7Or16(this, 0) && kind != 0x58A2B20F && kind != 0xB4F5C907 &&
            node->GetPreviousAnimationKind() == 0) {
            ready = 1;
            speed = (now - mQueuedTime) / length + 1.0f;
        }
    }
    if (ready) {
        speed = CLAMP(speed, 1.0f, 1.5f);
        SetPlaySpeed(speed);
        node->StartState(4.0f, mQueuedAnimation, 1);
        mAnimationQueued = 0;
        mQueuedTime = -1.0f;
        mQueuedAnimation = 0;
    } else if (IsAnimationCode30(this, 0)) {
        node->StartState(4.0f, 0xEA68D008, 1);
    }
}

// Turns the player's head to a point on the field.
void cPlayer::LookAt(COORD3 point, float duration, int overShoulder)
{
    mLookTimeLeft = -1.0f;
    mLookKind = LOOK_KIND_POINT;
    mLookSide = 0;
    mLookOverShoulder = overShoulder;
    mLookAtBall = 0;
    if (mLookState == LOOK_OFF || mLookState == LOOK_BEHIND || mLookState == LOOK_NONE) {
        mLastLookPoint = gZeroCoord3;
        mHasLastLookPoint = 0;
    } else if (LengthSquared(Subtract(point, mLookPoint)) < 3600.0f) {
        SetLookDuration(duration);
        mLookPoint = point;
        return;
    } else if (mLookState != LOOK_ENDING) {
        mLastLookPoint = mLookPoint;
        mHasLastLookPoint = 1;
    }
    mLookState = LOOK_TURNING_TO;
    mLookTime = 0.0f;
    mLookDuration = duration;
    mLookPoint = point;
}

// Turns the player's head to the ball in play and keeps it on it.
void cPlayer::LookAtBall(float duration, int overShoulder)
{
    LookAt(mScene->mBall, duration, overShoulder, 1);
}

// Turns the player's head to something and keeps it on it. With nothing to look at, the head turns
// back.
void cPlayer::LookAt(cSceneObject* object, float duration, int overShoulder, int atBall)
{
    mLookTimeLeft = -1.0f;
    mLookSide = 0;
    mLookOverShoulder = overShoulder;
    if (object) {
        if (mLookState == LOOK_OFF || mLookState == LOOK_BEHIND || mLookState == LOOK_NONE) {
            mLastLookPoint = gZeroCoord3;
            mHasLastLookPoint = 0;
        } else if (mLookKind == LOOK_KIND_OBJECT && object == mLookObject) {
            SetLookDuration(duration);
            return;
        } else if (mLookState != LOOK_ENDING) {
            mLastLookPoint = mLookPoint;
            mHasLastLookPoint = 1;
        }
        mLookState = LOOK_TURNING_TO;
        mLookTime = 0.0f;
        mLookDuration = duration;
        mLookObject = object;
        mLookPoint = object->mPosition;
        mLookKind = LOOK_KIND_OBJECT;
        mLookAtBall = atBall;
    } else if (mLookState != LOOK_NONE) {
        if (mLookState == LOOK_OFF || mLookState == LOOK_BEHIND) {
            mLookKind = LOOK_KIND_NONE;
            mLookTime = 0.0f;
            mLookAtBall = 0;
        } else if (duration != 0.0f) {
            float part = mLookTime / mLookDuration;
            part = ClampBetween(0.0f, part, 1.0f);
            mLookDuration = duration;
            mLookTime = part * mLookDuration;
        }
        mLookState = LOOK_ENDING;
    }
}

// Whether there is something the player looks at.
int cPlayer::IsLooking()
{
    int active = 0;
    switch (mLookState) {
    case LOOK_TURNING_TO:
    case LOOK_TURNING_BACK:
    case LOOK_ON:
    case LOOK_LOSING:
    case LOOK_FINDING:
    case LOOK_BEHIND:
        active = 1;
        break;
    }
    return active;
}

// Turns the player's head to what there is to look at, or back from it.
void cPlayer::EnableLook(int enabled)
{
    if (enabled) {
        switch (mLookState) {
        case LOOK_TURNING_BACK:
            mLookState = LOOK_TURNING_TO;
            break;
        case LOOK_OFF:
            mLookState = LOOK_TURNING_TO;
            mLookTime = 0.0f;
            break;
        }
    } else {
        switch (mLookState) {
        case LOOK_TURNING_TO:
        case LOOK_LOSING:
        case LOOK_FINDING:
            mLookState = LOOK_TURNING_BACK;
            break;
        case LOOK_ON:
            mLookState = LOOK_TURNING_BACK;
            mLookTime = mLookDuration;
            break;
        case LOOK_BEHIND:
            mLookState = LOOK_OFF;
            break;
        }
    }
}

// Has the player's head follow the ball in play, or stop doing so.
void cPlayer::SetWatchingBall(int enabled)
{
    mWatchingBall = enabled;
    EnableLook(enabled);
}

extern float lbl_8061D4C8;
extern float lbl_8061D4CC;
extern int lbl_8061D2B4;
extern "C" void fn_8038AC30(cWarpObject* node, float weight, const COORD3& point, int,
                            COORD3* angles);

// Moves the player's look on by a frame. A player does not look at what is behind them: the head
// turns back until it is in front again, unless they look over their shoulder at it.
void cPlayer::UpdateLook()
{
    if (mLookTimeLeft >= 0.0f) {
        mLookTimeLeft -= lbl_8061D4C8;
        if (mLookTimeLeft < 0.0f) {
            mLookTimeLeft = -1.0f;
            if (mLookState != LOOK_ENDING && mLookState != LOOK_NONE) {
                if (mLookState == LOOK_OFF)
                    return;
                EnableLook(0);
            }
        }
    }
    if (mLookState == LOOK_OFF || mLookState == LOOK_NONE)
        return;
    if (mLookKind == LOOK_KIND_OBJECT)
        mLookPoint = mLookObject->mPosition;
    if (mLookOverShoulder) {
        float facing = mNodes618[0]->GetHeading();
        COORD3 ground = GetGroundPosition();
        float heading = Heading(Subtract(mLookPoint, ground));
        float turn = AngleBetween(heading, facing - 3.1415927f);
        if (fabsval(turn) < lbl_8061D4CC * (3.14159265358979323846f / 180.0f)) {
            if (mLookSide == 0)
                mLookSide = turn < 0.0f ? 1 : 2;
            float side = mLookSide == 2 ? -1.5707964f : 1.5707964f;
            float distance = 480.0f;
            AddTo(mLookPoint, Scale(HeadingToDirection(facing + side), distance));
        } else {
            mLookSide = 0;
        }
    }
    if (mLookState != LOOK_ENDING && mLookState != LOOK_TURNING_BACK) {
        const COORD3& position = mPosition;
        COORD3 way = Subtract(mLookPoint, position);
        COORD3 facing;
        facing.z = cosf(mNodes618[0]->GetHeading());
        facing.y = 0.0f;
        facing.x = sinf(mNodes618[0]->GetHeading());
        float ahead = DotProduct(Normalize(way), facing);
        if (!mLookOverShoulder) {
            float distance = way.x * way.x + way.z * way.z;
            if (ahead < 0.0f || distance < 1296.0f) {
                if (mLookState != LOOK_TURNING_BACK && mLookState != LOOK_BEHIND)
                    mLookState = LOOK_LOSING;
            } else if (ahead > 0.25f && distance > 2304.0f) {
                if (mLookState == LOOK_LOSING || mLookState == LOOK_BEHIND)
                    mLookState = LOOK_FINDING;
            }
        }
    }
    if (mLookState == LOOK_TURNING_BACK || mLookState == LOOK_ENDING || mLookState == LOOK_LOSING)
        mLookTime -= lbl_8061D4C8;
    else if (mLookState == LOOK_TURNING_TO || mLookState == LOOK_FINDING)
        mLookTime += lbl_8061D4C8;
    if (mLookTime < 0.0f) {
        if (mLookState == LOOK_LOSING) {
            mLookState = LOOK_BEHIND;
        } else if (mLookState == LOOK_ENDING) {
            mLookKind = LOOK_KIND_NONE;
            mLookState = LOOK_NONE;
            mLookAtBall = 0;
        } else {
            mLookState = LOOK_OFF;
        }
        mHasLastLookPoint = 0;
        mLookTime = 0.0f;
    } else if (mLookTime > mLookDuration) {
        mLookTime = mLookDuration;
        mLookState = LOOK_ON;
        mHasLastLookPoint = 0;
    }
}

// Turns the head of the model being drawn to what the player looks at.
void cPlayer::ShowLook()
{
    if (lbl_8061D2B4)
        return;
    cTPScene* scene = mScene;
    int hidden = mFlag71C_1000;
    if (scene->mReplay->IsActive() || scene->mDrawnLayer->mReplay)
        hidden = 0;
    if (mShownLookWeight != 0.0f && !hidden) {
        cBallActor* ball = scene->mBall;
        if (ball && mShownLookAtBall) {
            fn_8038AC30(mNodeAB8, mShownLookWeight, ball->GetTrackPosition(1), 0,
                        &mShownLastLookPoint);
        } else {
            fn_8038AC30(mNodeAB8, mShownLookWeight, mShownLookPoint, 0, &mShownLastLookPoint);
        }
    }
}

// Changes how long the head takes to turn, leaving it turned as far as it is.
void cPlayer::SetLookDuration(float scale)
{
    if (scale != mLookDuration) {
        mLookTime *= scale / mLookDuration;
        mLookDuration = scale;
    }
}

// The player stops looking after so many seconds.
void cPlayer::SetLookTimeLeft(float value)
{
    mLookTimeLeft = value;
}

// Freezes the player's model or lets it move again. Frozen, the player drops every action and the
// animations playing on the body; let go with nothing to do, they stand.
void cPlayer::SetModelNoPose(int noPose)
{
    if (mModelNoPose != noPose) {
        if (noPose) {
            SetActions(0, 0);
            for (int i = 0; i < 3; i++) {
                cAnimationNode* node = mNodes618[i];
                node->ReleaseAnimations();
                node->StartState(0.0f, 0, 0);
            }
        }
        mModelNoPose = noPose;
        if (!noPose && !mActions) {
            cPlayerAction* action = TakePooledActions(1);
            action->StartStand();
            SetActions(action, 0);
        }
    }
}

// The player-to-player hook during the movement check is empty in retail.
void cPlayer::Unk8024A674(cPlayer*)
{
}

extern cFloatColor lbl_8068B558; // blue

static const COORD3 kUp = { 0.0f, 1.0f, 0.0f };

// Where the lines this file's authors drew to check the walls would have gone. This build draws
// none.
static inline void DrawWallLine(const COORD3&, const COORD3&, cFloatColor, float)
{
}

// Holds a fielder off the walls and fences. Out near them, three points around the fielder are
// tried, one straight out from second base and one to each side, further out for one who is
// running or holds the ball. When a wall is in the way of one the fielder is moved back from it.
void cPlayer::KeepOffWalls()
{
    const float foulX = -12.0f;
    const float foulZ = -12.0f;
    const float fairDistance = 2856.0f;
    const float foulDistance = 288.0f;
    const float fairSquared = fairDistance * fairDistance;
    const float foulSquared = foulDistance * foulDistance;
    COORD3 end = gZeroCoord3;
    mHeldOffWall = 0;
    COORD3 position = mPosition;
    if (position.x > foulX && position.z > foulZ) {
        float distance = position.x * position.x + position.z * position.z;
        if (distance < fairSquared)
            return;
    } else {
        float distance = position.x * position.x + position.z * position.z;
        if (distance < foulSquared)
            return;
    }
    float scale = 1.0f;
    float running = 0.0f;
    float alternate = 0.0f;
    float holding = 0.0f;
    if (IsAnimationCode20To27(this, 0)) {
        unsigned int kind = mNodes618[0]->mKindId;
        if (kind == 0x51A70327) {
            int value = mRecord734.GetInt(kValue35);
            if (value == 1 || value == 3 || value == 4 || value == 5 || value == 6 || value == 7
                || value == 8)
                scale = 0.1f;
            else if (value == 10 && mNodes618[0]->GetAnimationTime(0) < 0.35f)
                scale = 1.1f;
            else
                scale = 0.5f;
        } else if (kind == 0x5C53C627 || kind == 0xC0F46231 || kind == 0xE14981C4
                   || kind == 0x9D803AF7) {
            scale = 0.5f;
        } else if (kind == 0x61469778 || kind == 0x0B0B3C8F) {
            scale = 0.7f;
        }
    } else if (Unk8026DC5C(this, 0) || IsAnimationCode13To15(this, 0)) {
        if (mScene->mBall->mAttachedPlayer == this) {
            running = 18.0f;
            holding = 18.0f;
        } else if (Length(Subtract(GetPosition(), mScene->mBall->GetPosition())) > 180.0f) {
            running = 12.0f;
        }
    } else if (IsAnimationCode22Or25Alternate(this, 0)) {
        alternate = 1.2f * 12.0f;
    }
    const float reach = 38.4f;
    const float sideways = reach * 0.9396926;
    const float forwards = reach * 0.34202014;
    const float back = 9.6f;
    COORD3 centre = kBasePositions[1];
    COORD3 away = Normalize(Subtract(GetPosition(), centre));
    COORD3 up = kUp;
    COORD3 side = Normalize(CrossProduct(away, up));
    COORD3 from = GetWallCheckPosition();
    COORD3 move = Scale(Scale(away, running + reach + alternate), scale);
    move.y = 6.0f;
    COORD3 to = Add(GetPosition(), move);
    from = Add(GetWallCheckPosition(), move);
    DrawWallLine(from, to, lbl_8068B558, 0.5f);
    if (SlideAlongWalls(from, to, &end, 0, 0)) {
        SetPosition(Subtract(end, move));
        mHeldOffWall = 1;
    } else if (SlideAlongWalls(from, to, &end, 0, 0)) {
        // Never reached: this is the cast that has just hit nothing. The two at the sides start
        // the second one from the last position.
        move.y = 0.0f;
        COORD3 spot = Subtract(GetWallCheckPosition(), Scale(Normalize(move), back));
        SetPosition(spot);
        mWallCheckPosition = mPosition;
        mHeldOffWall = 1;
    }
    COORD3 sideMove = Scale(Add(Scale(away, running + forwards + alternate + holding),
                            Scale(side, running + sideways + alternate + holding)), scale);
    sideMove.y = 6.0f;
    COORD3 sideTo = Add(GetPosition(), sideMove);
    COORD3 sideFrom = Add(GetWallCheckPosition(), sideMove);
    from = GetWallCheckPosition();
    DrawWallLine(sideFrom, sideTo, cFloatColor(250, 0, 0, 255), 0.5f);
    if (SlideAlongWalls(sideFrom, sideTo, &end, 0, 0)) {
        SetPosition(Subtract(end, sideMove));
        mHeldOffWall = 1;
    } else if (SlideAlongWalls(from, sideTo, &end, 0, 0)) {
        sideMove.y = 0.0f;
        COORD3 spot = Subtract(GetWallCheckPosition(), Scale(Normalize(sideMove), back));
        SetPosition(spot);
        mWallCheckPosition = mPosition;
        mHeldOffWall = 1;
    }
    COORD3 otherMove = Scale(Subtract(Scale(away, running + forwards + alternate + holding),
                                      Scale(side, running + sideways + alternate + holding)), scale);
    otherMove.y = 6.0f;
    COORD3 otherTo = Add(GetPosition(), otherMove);
    COORD3 otherFrom = Add(GetWallCheckPosition(), otherMove);
    from = GetWallCheckPosition();
    DrawWallLine(otherFrom, otherTo, cFloatColor(0, 250, 250, 255), 0.5f);
    if (SlideAlongWalls(otherFrom, otherTo, &end, 0, 0)) {
        SetPosition(Subtract(end, otherMove));
        mHeldOffWall = 1;
    } else if (SlideAlongWalls(from, otherTo, &end, 0, 0)) {
        otherMove.y = 0.0f;
        COORD3 spot = Subtract(GetWallCheckPosition(), Scale(Normalize(otherMove), back));
        SetPosition(spot);
        mWallCheckPosition = mPosition;
        mHeldOffWall = 1;
    }
    mWallCheckPosition = mPosition;
}

// Moves from one point to another, sliding along the walls and fences in the way as a fielder does.
// end is where that leads. Returns whether anything was hit, and then the way the last surface
// faces and whether it was a wall.
int cPlayer::SlideAlongWalls(const COORD3& from, const COORD3& to, COORD3* end, COORD3* normal,
                             int* isWall)
{
    cCollider* collider = mScene->mCollider;
    if (!collider) {
        *end = to;
        return 0;
    }
    float fraction = 0.0f;
    float other = 0.0f;
    const float radius = 1.0f;
    COORD3 hit = gZeroCoord3;
    COORD3 facing = gZeroCoord3;
    COORD3 start = from;
    COORD3 finish = to;
    int hitWall = 0;
    int isMoving = 1;
    int wasHit = 0;
    float distance = Length(Subtract(start, finish));
    const float shortest = 0.1f;
    const float bounce = 1.1f;
    const float gap = 0.3f;
    for (int tries = 9; tries > 0; tries--) {
        if (distance < shortest)
            isMoving = 0;
        else if (collider->CastRay(&start, &finish, &fraction, &hit, &facing, &hitWall, &other,
                                   radius) != -1
                 || (hitWall && isWall)) {
            wasHit = 1;
            if (normal)
                *normal = facing;
            if (isWall)
                *isWall = hitWall;
            start = hit;
            start = Add(start, Scale(facing, radius + gap));
            COORD3 left = Subtract(finish, start);
            float into = DotProduct(left, facing);
            into *= -bounce;
            left = Add(Scale(facing, into), left);
            finish = Add(start, left);
            distance = Length(Subtract(start, finish));
        } else
            isMoving = 0;
        if (!isMoving)
            break;
    }
    *end = finish;
    return wasHit;
}

// Updates the field assignment and refreshes animation state when it changes.
void cPlayer::SetFieldSlot(int slot)
{
    if (slot == 13 || slot == -1)
        SetModelNoPose(1);
    if (mSlot != slot) {
        mSlot = slot;
        ClientSlot13();
    }
}

// Advances the +0x8D4 counter until it reaches its stored limit.
void cPlayer::AdvanceCounter8D4()
{
    if (mInt8D4 < mInt8D8)
        ++mInt8D4;
}

// Blends from the saved first value while its frame counter is active.
float cPlayer::BlendCounter8D4(float value)
{
    if (mInt8D4 < mInt8D8 && mInt8D8 > 0) {
        float elapsed = (float)mInt8D4 / (float)mInt8D8;
        float remaining = 1.0f - elapsed;
        float target = value * elapsed;
        target += mFloat8D0 * remaining;
        return target;
    }
    return value;
}

// Advances the +0x8E0 counter until it reaches its stored limit.
void cPlayer::AdvanceCounter8E0()
{
    if (mInt8E0 < mInt8E4)
        ++mInt8E0;
}

// Blends from the saved second value while its frame counter is active.
float cPlayer::BlendCounter8E0(float value)
{
    if (mInt8E0 < mInt8E4 && mInt8E4 > 0) {
        float elapsed = (float)mInt8E0 / (float)mInt8E4;
        float remaining = 1.0f - elapsed;
        float target = value * elapsed;
        target += mFloat8DC * remaining;
        return target;
    }
    return value;
}

// The body type that goes with a bone profile: each profile above LAST_FREE_BONE_PROFILE was made
// for one of the three.
int cPlayer::GetBodyType(unsigned int boneProfile)
{
    int bodyType = 1;
    if (boneProfile > LAST_FREE_BONE_PROFILE) {
        if (boneProfile <= 27)
            bodyType = 0;
        else
            bodyType = boneProfile <= 34 ? 1 : 2;
    }
    return bodyType;
}

// Refreshes the settings cached by the player's running, pitching and rating parts.
void cPlayer::Unk8024C0D0()
{
    RefreshRunScale();
    Unk802526D8();
    RefreshRunnerRatings();
    mBattingRatings.RefreshRatings();
}

// Asks for the players' textures to be built again.
extern "C" void fn_803296AC();

// The look of a player who is nobody on the roster: a head that is nobody's and no name, number or
// hair. The textures built for the player are then out of date.
void cPlayer::SetGenericAppearance()
{
    mAppearance.mFace = GENERIC_FACE;
    mAppearance.mFace2004Style = 0;
    strcpy(mAppearance.mLastName, "");
    mAppearance.mNameHash = HashString(mAppearance.mLastName, 0);
    mAppearance.mBoneProfile = 0;
    mAppearance.mJerseyNumber = 0;
    mAppearance.mHairStyle = 6;
    mAppearance.mSkinTone = 0;
    mAppearance.mHairColour = 0;
    mAppearance.mFacialHair = 0;
    mShownAppearance = mAppearance;
    fn_803296AC();
}

// Copies one of the names of a team's manager into output.
inline char* ReadManagerName(cInGameTeam* const& team, int part, char* output)
{
    return team->mManager.DatabaseWideRowIndex::ReadText(part, 0, output);
}

// Makes the player look like the manager of their team, from the manager's row in the database.
// Managers have no height, weight or hands there.
void cPlayer::LoadManagerAppearance()
{
    cInGameTeam* team = &mScene->mBackend->mGame.mState->mTeams[mInt708];
    mAppearance.mUniformFlagB4 = lbl_8061E978->GetTextureCache()->GetUnkB4(mInt708, 0);
    mAppearance.mOldUniform =
        fn_802C41A0(lbl_8061E978->GetTextureCache(), mInt708, mSlot, 0) <= 2003;
    mAppearance.mFace = team->GetManagerInt(MANAGER_FACE);
    mAppearance.mFace2004Style = team->GetManagerInt(MANAGER_FACE2004STYLE);
    OverrideHead();
    ReadManagerName(team, 1, mAppearance.mLastName);
    mAppearance.mNameHash = HashString(mAppearance.mLastName, 0);
    mAppearance.mJerseyNumber = team->GetManagerInt(MANAGER_JERSEYNUM);
    mAppearance.mBats = 0;
    mAppearance.mThrows = 0;
    SetModelScaleFromSize(72.0f);
    mAppearance.mWeight = 200;
    mAppearance.mCatcherMask = 0;
    mAppearance.mHairStyle = team->GetManagerInt(MANAGER_HAIRSTYLE);
    mAppearance.mSkinTone = team->GetManagerInt(MANAGER_SKINTONE);
    mAppearance.mHairColour = team->GetManagerInt(MANAGER_HAIRCOLOUR);
    mAppearance.mFieldGloveColour = 1;
    mAppearance.mBatColour = 0;
    mAppearance.mFacialHair = team->GetManagerInt(MANAGER_FACIALHAIR);
    mAppearance.mElbowGuard = 0;
    mAppearance.mShinGuard = 0;
    mAppearance.mWristband = 0;
    mAppearance.mBits38_0 = 0;
    mAppearance.mSocks = SOCKS_0;
    mAppearance.mBatGlove = 0;
    mAppearance.mBoneProfile = team->GetManagerInt(MANAGER_BONEPROFILE);
    if (mAppearance.mBoneProfile > LAST_FREE_BONE_PROFILE)
        mAppearance.mBodyType = GetBodyType(mAppearance.mBoneProfile);
    else
        mAppearance.mBodyType = 1;
    mShownAppearance = mAppearance;
}

// Makes the player look like themselves, from their row in the database. A few players have a
// different name on their shirt from the one on the roster, and nobody wears guards or batting
// gloves with a uniform from before 1975.
void cPlayer::LoadAppearance()
{
    mAppearance.mUniformFlagB4 = lbl_8061E978->GetTextureCache()->GetUnkB4(mInt708, 0);
    mAppearance.mOldUniform =
        fn_802C41A0(lbl_8061E978->GetTextureCache(), mInt708, mSlot, 0) <= 2003;
    mAppearance.mFace = Get(PLAYERATTRIB_FACE);
    mAppearance.mFace2004Style = Get(PLAYERATTRIB_FACE2004STYLE);
    OverrideHead();
    CopyRosterName(1, mAppearance.mLastName);
    switch (Get(PLAYERATTRIB_AUDIOID)) {
    case 17:
        strcpy(mAppearance.mLastName, "Alomar");
        break;
    case 34:
        strcpy(mAppearance.mLastName, "Armas");
        break;
    case 195:
        strcpy(mAppearance.mLastName, "Cruz");
        break;
    case 333:
        strcpy(mAppearance.mLastName, "Griffey");
        break;
    case 349:
        strcpy(mAppearance.mLastName, "Hairston");
        break;
    case 550:
        strcpy(mAppearance.mLastName, "Matthews");
        break;
    case 1263:
        strcpy(mAppearance.mLastName, "Ichiro");
        break;
    case 1927:
        strcpy(mAppearance.mLastName, "Raines");
        break;
    }
    mAppearance.mNameHash = HashString(mAppearance.mLastName, 0);
    mAppearance.mJerseyNumber = Get(PLAYERATTRIB_JERSEYNUM);
    mAppearance.mBats = Get(PLAYERATTRIB_BATS);
    mAppearance.mThrows = Get(PLAYERATTRIB_THROWS);
    SetModelScaleFromSize(GetBatterRecordFloat(0));
    mAppearance.mWeight = (int)GetBatterRecordFloat(1);
    if (mAppearance.mOldUniform)
        mAppearance.mCatcherMask = 0;
    else
        mAppearance.mCatcherMask = Get(PLAYERATTRIB_CATCHERMASK);
    mAppearance.mHairStyle = Get(PLAYERATTRIB_HAIRSTYLE);
    mAppearance.mSkinTone = Get(PLAYERATTRIB_SKIN_TONE);
    mAppearance.mHairColour = Get(PLAYERATTRIB_HAIRCOLOUR);
    mAppearance.mFieldGloveColour = Get(PLAYERATTRIB_FIELDGLOVECOLOUR) + 1;
    mAppearance.mBatColour = Get(PLAYERATTRIB_BATCOLOUR);
    mAppearance.mFacialHair = Get(PLAYERATTRIB_FACIALHAIR);
    if (fn_802C41A0(lbl_8061E978->GetTextureCache(), mInt708, mSlot, 0) <= 1974) {
        mAppearance.mElbowGuard = 0;
        mAppearance.mShinGuard = 0;
        mAppearance.mWristband = 0;
        mAppearance.mBatGlove = 0;
    } else {
        mAppearance.mWristband = Get(PLAYERATTRIB_WRISTBAND);
        mAppearance.mElbowGuard = Get(PLAYERATTRIB_ELBOWGUARD);
        mAppearance.mShinGuard = Get(PLAYERATTRIB_SHINGUARD);
        mAppearance.mBatGlove = Get(PLAYERATTRIB_BATGLOVE);
    }
    mAppearance.mBits38_0 = 0;
    mAppearance.mSocks = (eSocks)Get(PLAYERATTRIB_SOCKS);
    mAppearance.mBoneProfile = Get(PLAYERATTRIB_BONEPROFILE);
    if (mAppearance.mBoneProfile > LAST_FREE_BONE_PROFILE)
        mAppearance.mBodyType = GetBodyType(mAppearance.mBoneProfile);
    else
        mAppearance.mBodyType = Get(PLAYERATTRIB_BODYTYPE);
    mShownAppearance = mAppearance;
}

// Works out the hands the player throws and bats with. Catchers always throw right-handed. A player
// who can bat with both bats from the side away from the other team's pitcher, or left-handed when
// there are no teams. Where the pitcher is nobody on the roster, they throw with the hand the
// batter hits better against, and the batter who can bat with both takes the side of the better
// record.
void cPlayer::RefreshHands()
{
    int noTeam = 1;
    cTPScene* scene = mScene;
    if (scene && scene->mMode != 1 && mInt708 != 2)
        noTeam = mInt704 == 0;
    if (!noTeam) {
        int otherSide = mInt708 == 0;
        cInGameTeam* otherTeam = &scene->mBackend->mGame.mState->mTeams[otherSide];
        cInGameTeam* team = &scene->mBackend->mGame.mState->mTeams[mInt708];
        if (scene->GetRules()->mUnk74 && mInt460 == 0) {
            int batter = otherTeam->mLineup.mOrder.mValues[otherTeam->mLineup.mOrder.mPosition];
            if (otherTeam->GetHandRating(1, batter, 0) > otherTeam->GetHandRating(1, batter, 1))
                mThrowHand = 1;
            else
                mThrowHand = 0;
        } else {
            mThrowHand = mSlot == 1 ? 0 : mAppearance.mThrows;
        }
        if (otherTeam->mLineup.mPositions[POSITION_PITCHER] != NO_ROSTER_INDEX)
            mPitcherHand = otherTeam->mPlayers.mPlayerRatings.DatabaseExtendedMainRowIndex::ReadInt(
                PLAYERATTRIB_THROWS, otherTeam->mLineup.mPositions[POSITION_PITCHER]);
        else
            mPitcherHand = 1;
        mBatHand = mAppearance.mBats;
        if (mBatHand == 2) {
            if (scene->GetRules()->mUnk74 && mSlot == 9) {
                int batter = team->mLineup.mOrder.mValues[team->mLineup.mOrder.mPosition];
                if (team->GetHandRating(1, batter, 0) > team->GetHandRating(1, batter, 1))
                    mBatHand = 0;
                else
                    mBatHand = 1;
            } else {
                mBatHand = mPitcherHand == 1 ? 0 : 1;
            }
        }
    } else {
        mThrowHand = mSlot == 1 ? 0 : mAppearance.mThrows;
        mBatHand = mAppearance.mBats;
        if (mBatHand == 2)
            mBatHand = 1;
    }
}

// Looks for the names that turn a created player into a cheat player: the Patersons are small, hit
// for power and swing a big bat, Mark Curran, Les Kram and G Clark break their bats, and Avery
// Larmour is small with a big bat.
void cPlayer::CheckSpecialNames()
{
    char lastName[64] = "";
    char firstName[64] = "";
    if (mInt708 == 2)
        return;
    CopyRosterName(1, lastName);
    CopyRosterName(0, firstName);
    mBreakBatCheat = 0;
    mFlagB3C_5 = 0;
    mPowerHitterCheat = 0;
    mBigBatCheat = 0;
    if (strcasecmp(lastName, "paterson") == 0) {
        if (strcasecmp(firstName, "keegan") == 0) {
            mPowerHitterCheat = 1;
            mBigBatCheat = 1;
            SetModelScaleFromSize(57.0f);
        }
        if (strcasecmp(firstName, "jacob") == 0) {
            mPowerHitterCheat = 1;
            mBigBatCheat = 1;
            SetModelScaleFromSize(56.0f);
        }
        if (strcasecmp(firstName, "isaiah") == 0) {
            mPowerHitterCheat = 1;
            mBigBatCheat = 1;
            SetModelScaleFromSize(43.0f);
        }
        if (strcasecmp(firstName, "sean") == 0) {
            mPowerHitterCheat = 1;
            mBigBatCheat = 1;
            SetModelScaleFromSize(38.0f);
        }
    }
    if (strcasecmp(lastName, "curran") == 0 && strcasecmp(firstName, "mark") == 0)
        mBreakBatCheat = 1;
    if (strcasecmp(lastName, "kram") == 0 && strcasecmp(firstName, "les") == 0)
        mBreakBatCheat = 1;
    if (strcasecmp(lastName, "clark") == 0 && strcasecmp(firstName, "g") == 0)
        mBreakBatCheat = 1;
    if (strcasecmp(lastName, "larmour") == 0 && strcasecmp(firstName, "avery") == 0) {
        mFlagB3C_5 = 1;
        mBigBatCheat = 1;
        SetModelScaleFromSize(37.0f);
    }
}

// Makes the player look like nobody in particular: no name or number, average size and a clean
// uniform.
void cPlayer::SetDefaultAppearance()
{
    strcpy(mAppearance.mLastName, "");
    mAppearance.mNameHash = HashString(mAppearance.mLastName, 0);
    mAppearance.mJerseyNumber = 0;
    mAppearance.mBats = 0;
    mAppearance.mThrows = 0;
    SetModelScaleFromSize(72.0f);
    mAppearance.mWeight = 200;
    mAppearance.mCatcherMask = 0;
    mAppearance.mHairStyle = 0;
    mAppearance.mSkinTone = 0;
    mAppearance.mHairColour = 0;
    mAppearance.mFieldGloveColour = 1;
    mAppearance.mBatColour = 1;
    mAppearance.mFacialHair = 0;
    mAppearance.mElbowGuard = 0;
    mAppearance.mShinGuard = 0;
    mAppearance.mWristband = 0;
    mAppearance.mBits38_0 = 0;
    mAppearance.mFace = GENERIC_FACE;
    mAppearance.mFace2004Style = 0;
    OverrideHead();
    mAppearance.mBodyType = 1;
    mAppearance.mSocks = SOCKS_0;
    mAppearance.mBatGlove = 0;
    mAppearance.mBoneProfile = 31;
    mAppearance.mDirtLeftButt = 0;
    mAppearance.mDirtRightButt = 0;
    mAppearance.mDirtLeftQuad = 0;
    mAppearance.mDirtRightQuad = 0;
    mAppearance.mDirtLeftShin = 0;
    mAppearance.mDirtRightShin = 0;
    mAppearance.mDirtChest = 0;
    mAppearance.mRipBackLeft = 0;
    mAppearance.mRipBackRight = 0;
    mAppearance.mRipFrontLeft = 0;
    mAppearance.mRipFrontRight = 0;
    mAppearance.mUniformFlagB4 = 0;
    mAppearance.mOldUniform = 0;
    mShownAppearance = mAppearance;
}

// Uses the tuning curve for the side currently controlling this player.
float cPlayer::BlendControlTuningValues(int cpuSelector, int userSelector, float low, float high)
{
    float result;
    if (HasNoController())
        result = BlendTuningValues(cpuSelector, low, high);
    else
        result = BlendTuningValues(userSelector, low, high);
    return result;
}

// Blends the supplied endpoints using the current game's tuning.
float cPlayer::BlendTuningValues(int selector, float low, float high)
{
    return mScene->BlendTuningValues(selector, low, high);
}

// The current game's blend factor for the requested tuning value.
float cPlayer::GetTuningBlend(int selector)
{
    return mScene->GetTuningBlend(selector);
}

// Whether this player's team has a controller assigned.
int cPlayer::HasController()
{
    return !HasNoController();
}

// The scene uses -1 for a team without a controller.
int cPlayer::HasNoController()
{
    return mScene->GetControllerSlot(mInt708) == -1;
}

// Starts with an unset position when recording the player selected by the chooser.
void cPlayer::Unk8024D178(cPlayer* player)
{
    mPlayer918 = player;
    mPos91C = gNoCoords;
}

// Keeps the position supplied by the animation chooser.
void cPlayer::Unk8024D1A4(const COORD3& point)
{
    mPos8F8 = point;
}

// Looks for a kind-6 payload farther down the action queue if needed.
void* cPlayer::FindAction6Data()
{
    void* data = 0;
    for (cPlayerAction* action = GetFirstAction(); action != 0; action = action->mNext) {
        if (action->mKind == 6) {
            data = action->mPayload;
            break;
        }
    }
    return data;
}

// Returns data only if the first active action is of kind 6.
void* cPlayer::GetAction6Data()
{
    cPlayerAction* action = GetFirstAction();
    if (action)
        return action->mKind == 6 ? action->mPayload : 0;
    return 0;
}

// Whether a fielder is on a move that takes another player into account: one made around a player,
// a pickup in its mode for it, or a move alongside a player.
int cPlayer::IsMovingWithPlayer()
{
    if ((unsigned int)mSlot <= 8) {
        if (GetAction13Data())
            return 1;
        cUserPickupBallGoal* pickup = (cUserPickupBallGoal*)GetAction14Data();
        if (pickup && pickup->GetUnk60())
            return 1;
        cMoveGoal* move = (cMoveGoal*)GetAction10Data();
        if (move && move->GetUnk78())
            return 1;
    }
    return 0;
}

// Returns data only if the first active action is of kind 14.
void* cPlayer::GetAction14Data()
{
    cPlayerAction* action = GetFirstAction();
    if (action)
        return action->mKind == 14 ? action->mPayload : 0;
    return 0;
}

// Returns data only if the first active action is of kind 10.
void* cPlayer::GetAction10Data()
{
    cPlayerAction* action = GetFirstAction();
    if (action)
        return action->mKind == 10 ? action->mPayload : 0;
    return 0;
}

// Returns data only if the first active action is of kind 13.
void* cPlayer::GetAction13Data()
{
    cPlayerAction* action = GetFirstAction();
    if (action)
        return action->mKind == 13 ? action->mPayload : 0;
    return 0;
}

// Returns data only if the first active action is of kind 5.
cPlayerAction5Data* cPlayer::GetAction5Data()
{
    cPlayerAction* action = GetFirstAction();
    if (action)
        return action->mKind == 5 ? (cPlayerAction5Data*)action->mPayload : 0;
    return 0;
}

// Tests the six infield slots, including pitcher and catcher.
bool cPlayer::IsInfieldSlot() const
{
    return mSlot >= 0 && mSlot < NUM_INFIELDERS;
}

// Tests left field through right field, excluding the runners.
bool cPlayer::IsOutfieldSlot() const
{
    return mSlot >= NUM_INFIELDERS && mSlot < NUM_INFIELDERS + NUM_OUTFIELDERS;
}

// Whether the player is on their way into a slide and has not started it.
int cPlayer::IsHeadingIntoSlide()
{
    cPlayerAction* action = GetFirstAction();
    if (!IsAnimationCode14Or19(this, 0)) {
        cMoveGoal* move = action ? action->GetMoveGoal() : 0;
        if (move) {
            int mode = move->GetMode();
            return mode >= 11 && mode <= 16;
        }
    }
    return 0;
}

// Whether the player throws or catches to get warm: in the bullpen, or on the mound before the
// game or the half inning starts.
bool cPlayer::IsWarmingUp()
{
    if (IsBullpenCatcher() || IsBullpenPitcher())
        return true;
    switch (mScene->GetCurrentId()) {
    case kStateStartOfGame:
    case kStateHalfInningIntro:
        return true;
    }
    return false;
}

// The heading along the ground from an object to a point.
static inline float GetHeadingFrom(const cSceneObject* object, const COORD3& target)
{
    COORD3 here = object->GetGroundPosition();
    return atan2f(target.x - here.x, target.z - here.z);
}

// How far apart two headings are, in radians.
static inline float GetTurn(const float& from, const float& to)
{
    float turn = AngleBetween(from, to);
    return fabs(turn);
}

// Whether the player can dive for a ball at target, heading the way they are going and with the
// square of the distance still to go. A user's fielder dives when their button says so, and an
// infielder only for a ball over 124 feet away. A fielder nobody controls never dives when heavily
// built or closer than 44 feet, and an infielder not for a ball in front of them. A poor fielder
// won't dive for one behind them.
bool cPlayer::CanDive(int byUser, const COORD3* target, const float* heading,
                      const float* distanceSquared)
{
    if (mSlot == 0)
        return false;
    cTPScene* scene = mScene;
    if (byUser) {
        if (scene->mUnk700->mUnk8.mUnkC) {
            if (!mFlag71C_2000)
                return false;
            if (distanceSquared && IsInfieldSlot()) {
                const float farthest = 2238016.0f;
                if (*distanceSquared < farthest)
                    return false;
            }
        }
    } else {
        if (Get(PLAYERATTRIB_BODYTYPE) == 2)
            return false;
        if (distanceSquared) {
            const float closest = 278784.0f;
            if (*distanceSquared < closest)
                return false;
        }
        if (heading && target) {
            float bearing = GetHeadingFrom(this, *target);
            float angle = GetTurn(*heading, bearing);
            if (IsInfieldSlot() && angle < 60.0f * (3.141593f / 180.0f))
                return false;
            if (mFielding < 0.85f && angle > 120.0f * (3.141593f / 180.0f))
                return false;
        }
    }
    return true;
}

// Rolls whether the player gets a dive in, by their fielding and how hard the game is.
bool cPlayer::RollDive()
{
    if (gEverybodyCanAlwaysDive)
        return true;
    float fielding = mFielding;
    int band = GetFieldingBand(fielding);
    float chance = GetAttributeBlendTuning()->GetDiveChance(band);
    const float lowest = 0.0f;
    float highest[4] = { 2.0f, 2.4f, 2.6f, 2.8f };
    float scale = BlendTuningValues(TUNING_CPU_CATCH_EFFORT, lowest, highest[GetDifficulty()]);
    chance *= scale;
    chance = CLAMP(chance, 0.0f, 100.0f);
#line 12913 "/mvp2004/source/common/ai/player/player.cpp"
    float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    return roll <= chance;
}

// Whether a batter is stepping closer to the plate or back from it, once the step's animation is
// chosen. closer is set to 1 for a step toward the plate, and timeLeft to the seconds until the
// step ends.
int cPlayer::IsStepping(int* closer, float* timeLeft)
{
    int isStepping = 0;
    cPlayerAction* action = mActions;
    if (closer)
        *closer = 0;
    if (timeLeft)
        *timeLeft = 0.0f;
    if (action) {
        cActionGoal17* step = action->GetStep();
        if (step) {
            int direction = step->GetUnk48();
            if ((direction == 1 || direction == 2) && step->GetUnk4C()) {
                isStepping = 1;
                if (timeLeft) {
                    cChooseTarget start(this);
                    cAnimationNode* node = mNodes618[0];
                    float time;
                    if (node->PlayAhead(&start, node->mKindId, cEndWarp::TYPE_ID, &time, 0)
                            & 0x10000)
                        *timeLeft = time;
                }
                if (direction == 1 && closer)
                    *closer = 1;
            }
        }
    }
    return isStepping;
}

// The number of the batter's own home run celebration, for the 13 stars who have one. A star is
// known by their batting stance together with the name the announcer says; left-handers first.
bool cPlayer::GetSpecialSignature(int* signature)
{
    bool hasSignature = false;
    int stance = Get(PLAYERATTRIB_BATTINGSTANCE);
    int name = Get(PLAYERATTRIB_AUDIOID);
    if (SceneSlot4()) {
        if (stance == 37 && name == 461) {
            *signature = 2;
            hasSignature = true;
        } else if (stance == 17 && name == 333) {
            *signature = 3;
            hasSignature = true;
        } else if (stance == 15 && name == 302) {
            *signature = 4;
            hasSignature = true;
        } else if (stance == 26 && name == 660) {
            *signature = 13;
            hasSignature = true;
        } else if (stance == 0 && name == 240) {
            *signature = 14;
            hasSignature = true;
        }
    } else {
        if (stance == 35 && name == 830) {
            *signature = 5;
            hasSignature = true;
        } else if (stance == 9 && name == 832) {
            *signature = 6;
            hasSignature = true;
        } else if (stance == 36 && name == 96) {
            *signature = 7;
            hasSignature = true;
        } else if (stance == 52 && name == 1239) {
            *signature = 8;
            hasSignature = true;
        } else if (stance == 21 && name == 757) {
            *signature = 9;
            hasSignature = true;
        } else if (stance == 12 && name == 339) {
            *signature = 10;
            hasSignature = true;
        } else if (stance == 19 && name == 808) {
            *signature = 11;
            hasSignature = true;
        } else if (stance == 8 && name == 724) {
            *signature = 12;
            hasSignature = true;
        }
    }
    return hasSignature;
}

// The trace hook for changes such as bullpen assignments is empty in retail.
void cPlayer::TracePlayerEvent(const char*, int)
{
}

// The speed the player runs at starts from this one and blends to their own.
inline void cPlayer::StartSpeedBlend(float speed)
{
    mFloat8D0 = speed;
    mInt8D4 = 0;
    mInt8D8 = gSpeedBlendFrames;
}

// The same for how hard the player leans.
inline void cPlayer::StartLeanBlend(float lean)
{
    mFloat8DC = lean;
    mInt8E0 = 0;
    mInt8E4 = gLeanBlendFrames;
}

// A left or right step of an animation can say how fast the player is going and how hard they lean.
// The speed is a level from 1 for walking to 4 for running flat out, and a fraction blends the two
// rates it lies between. The player's speed and lean start from there and blend to what they are
// doing.
void cPlayer::OnAnimationEvent(int event, const float* values, int)
{
    float level = 0.0f;
    float lean = 0.0f;
    switch (event) {
    case ANIMEVENT_LEFT:
        level = values[1];
        lean = values[2];
        break;
    case ANIMEVENT_RIGHT:
        level = values[1];
        lean = values[2];
        break;
    }
    if (level >= 1.0f) {
        float rates[4];
        rates[0] = mFloat720;
        rates[1] = mFloat724;
        rates[2] = mFloat728;
        rates[3] = mFloat72C;
        int whole = (int)level;
        float part = level - (float)whole;
        float rest = 1.0f - part;
        float speed = 0.0f;
        switch (whole) {
        case 0:
            break;
        case 1:
            speed = rest * rates[0] + part * rates[1];
            break;
        case 2:
            speed = rest * rates[1] + part * rates[2];
            break;
        case 3:
            speed = rest * rates[2] + part * rates[3];
            break;
        case 4:
        default:
            speed = rates[3];
            break;
        }
        StartSpeedBlend(speed);
    }
    if (lean > 0.1f || lean < 0.1f) {
        float leaning = lean * 0.1f;
        StartLeanBlend(leaning);
    }
}

// Whether the pitching signature uses the stretch animation.
bool cPlayer::IsStretchSignature(int signature)
{
    if (signature == 17 || signature == 18 || signature == 30 || signature == 24)
        return true;
    return false;
}

// An actor of the given kind in scene, with nothing playing.
cPlayerActor::cPlayerActor(int kind, cTPScene* scene) : cAnimActor(kind, scene), mScene(scene)
{
    Init();
}

// Back to the origin, looking like nobody in particular, with no slot.
void cPlayerActor::Init()
{
    cAnimActor::Init();
    mAppearance.Reset();
    mShownAppearance.Reset();
    mIsNearMound = 0;
    mHeldBall = 0;
    mShownBall = 0;
    mSlot = -1;
    mShownSlot = -1;
    mInt460 = -1;
}

// Nobody in particular: no name or number, average size and a clean uniform. The debug menu's head
// when one is forced.
void cPlayerAppearance::Reset()
{
    mNameHash = HashString("", 0);
    mJerseyNumber = 0;
    mBats = 0;
    mThrows = 0;
    mHeight = 72;
    mWeight = 200;
    mCatcherMask = 0;
    mHairStyle = 0;
    mSkinTone = 0;
    mHairColour = 0;
    mFieldGloveColour = 0;
    mBatColour = 0;
    mFacialHair = 0;
    mElbowGuard = 0;
    mShinGuard = 0;
    mWristband = 0;
    mBits38_0 = 0;
    mFace = GENERIC_FACE;
    mFace2004Style = 0;
    if (gOverrideHead)
        mFace = gOverrideHeadIndex;
    mBodyType = 0;
    mSocks = SOCKS_0;
    mBatGlove = 0;
    mBoneProfile = 0;
    ClearDirt();
    mUniformFlagB4 = 0;
    mOldUniform = 0;
}

// Sets the textures that the player's face is drawn with.
void cPlayer::SetFaceTextures(AssetTextureCacheRecord* value)
{
    mFaceTextures = value;
}

// The player turns about the vertical axis only.
void cPlayer::SetHeading(float x, float heading, float z)
{
    Unk80244858(heading);
}

// Turns the player to the supplied angle in radians.
void cPlayer::SetHeading(float heading)
{
    Unk80244858(heading);
}

// Only the vertical component of the facing angles affects the player.
void cPlayer::SetHeading(const COORD3& angles)
{
    Unk80244858(angles.y);
}

// Returns the heading as the yaw of an otherwise unrotated orientation.
COORD3 cPlayer::GetHeadingAngles()
{
    COORD3 angles = gZeroCoord3;
    angles.y = mNodes618[0]->GetHeading();
    return angles;
}

// Exposes the state word initialized to zero when a player is reset.
int cPlayer::SceneSlot4()
{
    return mLeftHanded;
}

// Which hand the player throws with: 1 for the left.
int cPlayer::Unk80256A90()
{
    return Unk80256AC4();
}

// Reports the current player state through the scene virtual.
int cPlayer::Unk80256AC4()
{
    return SceneSlot4();
}

// Reports the current player state through the scene virtual.
int cPlayer::Unk80256AF8()
{
    return SceneSlot4();
}

// Gets the indexed value, initially set to the large sentinel in the constructor.
float cPlayer::GetUnk6D4(int slot)
{
    return mFloat6D4[slot];
}

// Replaces the indexed value without changing the other slots.
void cPlayer::SetUnk6D4(int slot, float value)
{
    mFloat6D4[slot] = value;
}

// Returns the index assigned to the Hips animation node.
int cPlayer::GetHipsNodeIndex()
{
    return lbl_806EF9C7;
}

// Returns the index assigned to the Trajectory animation node.
int cPlayer::GetTrajectoryNodeIndex()
{
    return lbl_806EF9C8;
}

// Returns the index assigned to the LConstraint animation node.
int cPlayer::GetLeftConstraintNodeIndex()
{
    return lbl_806EF9C4;
}

// The chooser gets back the value it gave.
int cPlayer::Unk80256B90(int value)
{
    return value;
}

// The chooser gets back the value it gave.
int cPlayer::Unk80256B98(int value)
{
    return value;
}

// Returns the signed index at the start of the chooser record.
int cPlayer::Unk80256BA0()
{
    return lbl_8061EC9C[0];
}

// Gives the animation chooser the best detail level the tracks show.
int cPlayer::Unk80256BB0()
{
    return GetBestChoicePriority();
}

// Tests the signed halfword of player state that the chooser reads.
int cPlayer::IsUnk71CPositive()
{
    return (short)mBits71C > 0;
}

// Gives the animation chooser the state returned by the scene virtual.
int cPlayer::Unk80256BFC()
{
    return SceneSlot4();
}

// Gives the animation chooser the hand the player is shown using in the second track.
int cPlayer::Unk80256C30()
{
    return SceneSlot5(1);
}

// The scale of the player's placed model.
const COORD3& cPlayer::GetModelScale() const
{
    return mScale;
}

// The common factor used on each model axis.
float cPlayer::GetModelScaleFactor() const
{
    return mModelScaleFactor;
}

// The model position in field coordinates.
const COORD3& cPlayer::GetModelPosition() const
{
    return mPosition;
}

// Applies the position supplied by the chooser through the scene object.
void cPlayer::SetChooserPosition(COORD3 position)
{
    SetPosition(position);
}

// Takes a value the animation chooser sets on the actor.
void cPlayer::Unk80256CB4(float value)
{
    SetFloat350(value);
}

// Supplies the first of the actor's auxiliary animation vectors.
COORD3 cPlayer::GetAnimVector320()
{
    return mVec320;
}

// Supplies the third auxiliary animation vector.
COORD3 cPlayer::GetAnimVector338()
{
    return mVec338;
}

// Supplies the second auxiliary animation vector.
COORD3 cPlayer::GetAnimVector32C()
{
    return mVec32C;
}

// Supplies the chooser with the transform of the player in the scene.
const EAGL::Transform* cPlayer::GetChooserTransform()
{
    return GetCachedTransform();
}

// Supplies the chooser with the separate pose transform.
const EAGL::Transform* cPlayer::GetPoseTransform()
{
    return GetPose()->GetCachedTransform();
}

// Returns the animation node's present heading in radians.
float cPlayer::GetHeading()
{
    return mNodes618[0]->GetHeading();
}

// Supplies the separately owned animation node when one is bound.
cLibNode* cPlayer::GetAuxiliaryAnimationNode()
{
    return mNodeAB8;
}

// Selects the animation node bound to this player at the requested index.
cLibNode* cPlayer::GetAnimationNode(int index)
{
    return mNodes618[index];
}

// Gives the chooser the selected slot's first point.
void cPlayer::GetChoicePoint0(COORD3* point)
{
    Unk8023ECD4(0, point);
}

// Gives the chooser the selected slot's second point.
void cPlayer::GetChoicePoint1(COORD3* point)
{
    Unk8023ECD4(1, point);
}

// Gives the chooser the selected slot's third point.
void cPlayer::GetChoicePoint2(COORD3* point)
{
    Unk8023ECD4(2, point);
}

// Gives the chooser the selected slot's fourth point.
void cPlayer::GetChoicePoint3(COORD3* point)
{
    Unk8023ECD4(3, point);
}

// The player supplies no value for this chooser query.
int cPlayer::Unk80256EBC()
{
    return 0;
}

// Keeps the primary animation node in step with the player's pose visibility.
void cPlayer::SetNoPose(int noPose)
{
    mNoPose = noPose;
    mNodes618[0]->SetPosing(noPose ^ 1);
}
