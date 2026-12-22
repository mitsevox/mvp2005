// player.cpp: the player object, and the attribute modifiers that adjust the ratings players
// read from the database.
// File: EA's path string "/mvp2004/source/common/ai/player/player.cpp" (asserts' __FILE__), the
// first of the player object's files in path order, which the object's code follows
// (docs/filemap.md). Built inside player_all.cpp. Its start is the object's first function
// (0x8023BD88); its end is open.
#include "common/ai/player/player.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/bench/benchai.h"
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"
#include "common/assetmanager/assetmanager.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gamelib/gamelib.h"
#include "gc/exception/basepositions.h"
#include <math.h>

// The highest rating, and the highest level of a rating kept on the level scale.
#define MAX_RATING 99
#define MAX_LEVEL 15

// The rating each level starts at, lowest first. The last entry is past any rating.
static const int sLevelRatings[] = {
    0, 10, 20, 30, 40, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 99, 101
};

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

// Builds the player's parts, counts it, makes sure the shared action pool exists, clears the
// per-slot tables and resets the player for play.
cPlayer::cPlayer(cScene* scene, int int704, int int708, char byte70C)
    : cPlayerActor(3, scene), cPlayerPitcher(this), cPlayerRunnerWatch(this),
      cPlayerStatistics(this), cPlayerRatings(this), cPlayerPart58C(this), mInt704(int704),
      mInt708(int708), mByte70C(byte70C), mPartA0C(this)
{
    gPlayerCount++;
    mActions = 0;
    InitPool();
    for (int i = 0; i < 3; i++)
        mNodes618[i] = 0;
    for (int i = 0; i < 6; i++) {
        mChoices628[i] = 0;
        mRec65C[i].mInt4 = 4;
        mRec65C[i].mInt0 = 4;
        mRec65C[i].mInt8 = 0;
        mInt6A4[i] = 0;
        mFloat6D4[i] = 1e13f;
        mInt6EC[i] = 0;
        mInt640[i] = 0;
    }
    mUnk658 = 0;
    mNodeAB8 = 0;
    mModelPart24 = 0;
    mModelPart25 = 0;
    mModelPart26 = 0;
    Init();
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

void cPlayer::Init()
{
    cPlayerActor::Init();
    cPlayerPitcher::Reset();
    cPlayerRunnerWatch::Reset();
    cPlayerPart58C::Reset();
    mPartA0C.Reset();
    m5F4.Reset();
    mFloat614 = 0.0f;
    mFlag71C_1000 = 0;
    SetActions(0, 0);
    mFloat624 = 0.0f;
    mInt6BC = 3;
    mInt6C0 = 4;
    for (int i = 0; i < 4; i++)
        mArea[i] = 0;
    mPos710 = gZeroCoord3;
    mBits71C = 0;
    mFlag71C_8000 = 0;
    mFlag71C_4000 = 0;
    mFlag71C_2000 = 0;
    mFlag71C_400 = 0;
    mFlag71C_200 = 0;
    mFloat720 = 65.26f;
    mFloat724 = 157.7f;
    mFloat728 = 220.7f;
    mFloat72C = 263.2f;
    mInt730 = -1;
    cPlayerRecord734* rec = &mRecord734;
    rec->Set(kValue00, 0.0f);
    rec->Set(kValue01, mFloat728);
    rec->Set(kValue02, 0.0f);
    rec->Set(kValue03, 2);
    rec->Set(kValue04, 0.0f);
    rec->Set(kValue05, 0.0f);
    rec->Set(kValue06, 0.0f);
    rec->Set(kValue07, 0.0f);
    rec->Set(kValueCatchDirection, 0.0f);
    rec->Set(kValue09, -1.0f);
    rec->Set(kValue10, -1.0f);
    rec->Set(kValue11, 0);
    rec->Set(kValue12, 0.0f);
    rec->Set(kValue13, 1);
    rec->Set(kValue15, 0);
    rec->Set(kValue16, 0.0f);
    rec->Set(kValue17, 0.0f);
    rec->Set(kValue18, 0);
    rec->Set(kValue19, 0.0f);
    rec->Set(kValue20, 0);
    rec->Set(kValue21, 0);
    rec->Set(kValue22, 0.0f);
    rec->Set(kValue23, 0.0f);
    rec->Set(kValue24, 0.0f);
    rec->Set(kValue25, 0);
    rec->Set(kValue26, 0.0f);
    rec->Set(kValue27, 1.0f);
    rec->Set(kValueStepDirection, 0.0f);
    rec->Set(kValueStepFacing, 0.0f);
    rec->Set(kValue30, 0);
    rec->Set(kValueMedDistDirection, 0.0f);
    rec->Set(kValueStrafeDirection, 0.0f);
    rec->Set(kValue34, 0.0f);
    rec->Set(kValue35, 0);
    rec->Set(kValue36, 0);
    rec->Set(kValue37, 0);
    rec->Set(kValue38, 0.0f);
    rec->Set(kValue39, 5);
    rec->Set(kValueDiveDirection, 0.0f);
    rec->Set(kValue41, 0);
    rec->Set(kValue42, 0);
    rec->Set(kValue43, 0);
    rec->Set(kValue44, 0);
    rec->Set(kValue45, 0);
    rec->Set(kValue46, -1000.0f);
    rec->Set(kValue47, -1000.0f);
    rec->Set(kValue48, 0.0f);
    rec->Set(kValue49, 0);
    mFloat8D0 = 0.0f;
    mInt8D4 = 0;
    mInt8D8 = 0;
    mFloat8E8 = 0.0f;
    mFloat8EC = 1.0f;
    mInt8F0 = 0;
    mInt8F4 = 0;
    mPos8F8 = gZeroCoord3;
    mFloat904 = 0.0f;
    mInt908 = 0;
    mFloat90C = 0.0f;
    mCatchGoal910 = 0;
    mInt914 = 0;
    mPlayer918 = 0;
    mPos91C = gNoCoords;
    mInt928 = 0;
    mInt92C = 15;
    mInt930 = 0;
    mInt938 = 0;
    mPos93C = gZeroCoord3;
    mPos93C.y = -1000.0f;
    mPos948 = gZeroCoord3;
    mPos948.y = -1000.0f;
    mFloat954 = 0.0f;
    mInt958 = 0;
    mInt95C = 0;
    mPos960 = gZeroCoord3;
    mFloat96C = 0.0f;
    mFloat970 = 0.0f;
    mInt974 = 0;
    mInt978 = 0;
    for (int i = 0; i < 8; i++) {
        mInt97C[i] = 0;
        mPos99C[i] = gZeroCoord3;
    }
    mBatHand = 0;
    mThrowHand = 0;
    mIntA04 = 0;
    mLeftHanded = 0;
    mFloatABC = 0.0f;
    mFloatAC0 = 0.0f;
    mIntAC4 = 0;
    mFloatAC8 = -1.0f;
    mFloatACC = -1.0f;
    mFloatAD0 = -1.0f;
    mPosAD4 = gZeroCoord3;
    mIntAE0 = 0;
    mFloatAE4 = -1.0f;
    mIntAE8 = 0;
    mPosAEC = gZeroCoord3;
    mPosAEC.y = -1000.0f;
    mPosAF8 = gZeroCoord3;
    mIntB04 = 0;
    mIntB08 = 0;
    mIntB0C = 8;
    mFlagB3C_0 = 0;
    mFloatB10 = 0.0f;
    mFloatB14 = 0.0f;
    mFloatB18 = -1.0f;
    mIntB1C = 0;
    mPosB20 = gZeroCoord3;
    mPosB2C = gZeroCoord3;
    mFloatB38 = 0.0f;
    mFlagB3C_1 = 0;
    mFlagB3C_2 = 0;
    mFlagB3C_3 = 0;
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
    for (int i = 0; i < 3; i++) {
        if (mNodes618[i])
            mNodes618[i]->Unk803814A4(0.0f, 0, 0);
    }
    SetDefaultAppearance();
    cScene* scene = mScene;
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

// Whether an animation ID precedes the reserved no-animation value.
bool cPlayer::HasOwnFace()
{
    return mAppearance.mFace < GENERIC_FACE;
}

void cPlayer::Unk80242E28(float value)
{
    float old = mFloat8EC;
    mFloat8EC = value;
    if (old != mFloat8EC)
        RefreshRunRates();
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

// An action-list hook left empty at both points where a list returns to the pool.
void cPlayer::Unk80244A60(cPlayerActionLink*)
{
}

// Clears the state owned by the player's baserunning part.
void cPlayer::ResetRunningState()
{
    cPlayerPart58C::Reset();
}

// Sets the flag for one slot in the six-entry state array.
void cPlayer::MarkSlot6A4(int slot)
{
    mInt6A4[slot] = 1;
}

// Returns the stored +0x6C0 value for the player interface.
int cPlayer::GetSlot6C0() const
{
    return mInt6C0;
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

// Copies the player's position when its current animation is of batter kind.
bool cPlayer::GetBatterAnimationPosition(COORD3* position)
{
    if (((cPlayerNode618*)mNodes618[0])->mKindId == 0x94C34DBD) {
        *position = mPosition;
        return true;
    }
    return false;
}

// Sets up the transition using the ball currently owned by the scene.
void cPlayer::SetSceneBallTransition(float duration, int options)
{
    fn_80249B40(this, mScene->mBall, duration, options, 1);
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

// Records the start time before running the player's pending update.
void cPlayer::BeginPendingUpdate(int mode)
{
    mIntAE0 = mode;
    mFloatAE4 = mScene->GetFrameTime();
    mIntAE8 = 1;
    Unk80249750();
}

// Asks the scene's runner AI to complete this player's lead with the given style.
void cPlayer::CompleteRunnerLead(int style)
{
    mScene->mUnk700->mRunnerAI->CompleteLead(this, style);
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
    float heading = ((cPlayerNode618*)mNodes618[0])->GetHeading();
    COORD3 forward = HeadingToDirection(heading);
    return forward;
}

// Looks up and caches model part 24 when the player first needs it.
cActorModelPart* cPlayer::GetModelPart24()
{
    if (!mModelPart24)
        mModelPart24 = mModel.FindPart(24);
    return mModelPart24;
}

// Looks up and caches model part 25 when the player first needs it.
cActorModelPart* cPlayer::GetModelPart25()
{
    if (!mModelPart25)
        mModelPart25 = mModel.FindPart(25);
    return mModelPart25;
}

// Looks up and caches model part 26 when the player first needs it.
cActorModelPart* cPlayer::GetModelPart26()
{
    if (!mModelPart26)
        mModelPart26 = mModel.FindPart(26);
    return mModelPart26;
}

// Refreshes the player's current reference speed and its three scaled rates.
void cPlayer::RefreshRunRates()
{
    cScene* scene = mScene;
    if (scene && scene->mMode != 1 && mInt708 != 2 && mInt704 != 0) {
        cInGameTeam* team = &scene->mBackend->mGame.mState->mTeams[mInt708];
        if (mInt704 != team->mRecord.mManagerID)
            RefreshRunScale();
    }
    float speed = Unk80249070();
    mFloat72C = speed;
    mFloat728 = speed * 0.838f;
    mFloat724 = speed * 0.599f;
    mFloat720 = speed * 0.248f;
}

extern "C" bool fn_8027CFA8(cPlayerAction*, cPlayerAction*, cPlayer*, cChooseTarget*);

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
                if (fn_8027CFA8(oldAction, newAction, this, 0)) {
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
            char* firstData = mActions->mKind == 2 ? mActions->mPayload : 0;
            if (firstData) {
                SetActions(actions, keep);
            } else {
                cPlayerAction* last = (cPlayerAction*)FindActionChainLast(mActions);
                char* lastData = last->mKind == 2 ? last->mPayload : 0;
                if (lastData) {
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

// Stores an animation node in the requested slot and links it to this player.
void cPlayer::SetAnimationNode(cLibNode* node, int index)
{
    mNodes618[index] = node;
    ConnectLibNodes(this, node);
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

// Finds the first queued action whose header is not marked to skip.
cPlayerAction* cPlayer::GetFirstAction()
{
    cPlayerAction* action = mActions;
    while (action != 0 && action->mSkip == 1)
        action = action->mNext;
    return action;
}

// Updates all the values in the record that Init clears at +0x5F4.
void cPlayer::SetRecord5F4(float value, int value4, int value8, int valueC, int value10,
                           int value14, int value18, int value1C)
{
    m5F4.mFloat0 = value;
    m5F4.mInt4 = value4;
    m5F4.mInt8 = value8;
    m5F4.mIntC = valueC;
    m5F4.mInt10 = value10;
    m5F4.mInt14 = value14;
    m5F4.mInt18 = value18;
    m5F4.mInt1C = value1C;
}

// Updates the value at +0xB18 independently of the paired state at +0xB10 and +0xB14.
void cPlayer::SetFloatB18(float value)
{
    mFloatB18 = value;
}

// Advances the +0x8D4 counter until it reaches its stored limit.
void cPlayer::AdvanceCounter8D4()
{
    if (mInt8D4 < mInt8D8)
        ++mInt8D4;
}

// Advances the +0x8E0 counter until it reaches its stored limit.
void cPlayer::AdvanceCounter8E0()
{
    if (mInt8E0 < mInt8E4)
        ++mInt8E0;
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
void* cPlayer::GetAction5Data()
{
    cPlayerAction* action = GetFirstAction();
    if (action)
        return action->mKind == 5 ? action->mPayload : 0;
    return 0;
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

extern const int lbl_8061D420[15];

// Looks up the setting stored in the player's action record.
int cPlayer::Unk8023EB80(int index)
{
    return lbl_8061D420[index];
}

// Scales the current reference run speed for animation playback.
float cPlayer::GetScaledRunSpeed(float scale)
{
    float low = 0.0f;
    float high = Unk80249070();
    float speed = low + scale * (high - low);
    return speed;
}

// Refreshes the settings cached by the player's running, pitching and rating parts.
void cPlayer::Unk8024C0D0()
{
    RefreshRunScale();
    Unk802526D8();
    RefreshRunnerRatings();
    mPartA0C.RefreshRatings();
}

// The year of the uniform a side's player wears.
extern "C" int fn_802C41A0(cAssetTextureCache* textures, int side, int slot, int useOverride);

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
// there are no teams. Where the pitcher is nobody on the roster, they throw with the hand the batter
// hits better against, and the batter who can bat with both takes the side of the better record.
void cPlayer::RefreshHands()
{
    int noTeam = 1;
    cScene* scene = mScene;
    if (scene && scene->mMode != 1 && mInt708 != 2)
        noTeam = mInt704 == 0;
    if (!noTeam) {
        int otherSide = mInt708 == 0;
        cInGameTeam* otherTeam = &scene->mBackend->mGame.mState->mTeams[otherSide];
        cInGameTeam* team = &scene->mBackend->mGame.mState->mTeams[mInt708];
        if (fn_801A6DB8(scene)->mUnk74 && mInt460 == 0) {
            int batter = otherTeam->mLineup.mOrder.mValues[otherTeam->mLineup.mOrder.mPosition];
            if (otherTeam->GetHandRating(1, batter, 0) > otherTeam->GetHandRating(1, batter, 1))
                mThrowHand = 1;
            else
                mThrowHand = 0;
        } else {
            mThrowHand = mSlot == 1 ? 0 : mAppearance.mThrows;
        }
        if (otherTeam->mLineup.mPositions[POSITION_PITCHER] != NO_ROSTER_INDEX)
            mIntA04 = otherTeam->mPlayers.mPlayerRatings.DatabaseExtendedMainRowIndex::ReadInt(
                PLAYERATTRIB_THROWS, otherTeam->mLineup.mPositions[POSITION_PITCHER]);
        else
            mIntA04 = 1;
        mBatHand = mAppearance.mBats;
        if (mBatHand == 2) {
            if (fn_801A6DB8(scene)->mUnk74 && mSlot == 9) {
                int batter = team->mLineup.mOrder.mValues[team->mLineup.mOrder.mPosition];
                if (team->GetHandRating(1, batter, 0) > team->GetHandRating(1, batter, 1))
                    mBatHand = 0;
                else
                    mBatHand = 1;
            } else {
                mBatHand = mIntA04 == 1 ? 0 : 1;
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

// Runs the player's pending update when the state at +0xAE8 is active.
void cPlayer::Unk80249724()
{
    if (mIntAE8 != 0)
        Unk80249750();
}

// Tests the player states that the runner permits at this transition.
int cPlayer::IsModeB0CInRange()
{
    int active = 0;
    switch (mIntB0C) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        active = 1;
        break;
    }
    return active;
}

// Changes the flag before refreshing the player's state.
void cPlayer::SetFlagB3C3(int enabled)
{
    mFlagB3C_3 = enabled;
    Unk80249D64(enabled);
}

// Moves the player's current mode between enabled and disabled states.
void cPlayer::Unk80249D64(int enabled)
{
    if (enabled) {
        switch (mIntB0C) {
        case 2:
            mIntB0C = 1;
            break;
        case 0:
            mIntB0C = 1;
            mFloatB10 = 0.0f;
            break;
        }
    } else {
        switch (mIntB0C) {
        case 1:
        case 4:
        case 5:
            mIntB0C = 2;
            break;
        case 3:
            mIntB0C = 2;
            mFloatB10 = mFloatB14;
            break;
        case 6:
            mIntB0C = 0;
            break;
        }
    }
}

// Keeps the rate proportional when the reference scale changes.
void cPlayer::ScaleRateB10(float scale)
{
    if (scale != mFloatB14) {
        mFloatB10 *= scale / mFloatB14;
        mFloatB14 = scale;
    }
}

// The player-to-player hook during the movement check is empty in retail.
void cPlayer::Unk8024A674(cPlayer*)
{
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

// Blends the supplied endpoints using the current game's tuning.
float cPlayer::BlendTuningValues(float low, float high, int selector)
{
    return mScene->BlendTuningValues(low, high, selector);
}

// Uses the tuning curve for the side currently controlling this player.
float cPlayer::BlendControlTuningValues(int cpuSelector, int userSelector, float low, float high)
{
    float result;
    if (HasNoController())
        result = BlendTuningValues(low, high, cpuSelector);
    else
        result = BlendTuningValues(low, high, userSelector);
    return result;
}

extern cPlayerFieldingTuning lbl_8068CCDC;
extern cThrowMeterTunables lbl_8068CCE4;
extern cPlayerRatingThresholdTuning lbl_8068CCE8;
extern cPlayerAttributeBlendTuning lbl_8068CCEC;
extern cPlayerThrowRatingTuning lbl_8068CCF4;
extern cPlayerTuningUnkCCF8 lbl_8068CCF8;
extern cPlayerInjuryTuning lbl_8068CCFC;

// Finds the nearest base in the field plane, with optional squared distance.
int cPlayer::GetNearestBase(float* distanceSquared)
{
    return FindNearestBase(mPosition, distanceSquared);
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

// Returns the player to its initial state and refreshes its animation client.
void cPlayer::ResetPlayer()
{
    Init();
    ClientSlot13();
}

// Refreshes which hand the player uses, when they are updated and the height of the ground.
void cPlayer::ClientSlot13()
{
    RefreshHandedness();
    mUpdateHalf = GetUpdateHalf();
    RefreshGroundHeight();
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

// Works out whether the player is left-handed now: a player of the team at bat bats, one of the
// team in the field throws, and one warming up in the bullpen always throws.
void cPlayer::RefreshHandedness()
{
    int leftHanded = 0;
    cScene* scene = mScene;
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

// Whether the player is left-handed in the pose a track is showing.
int cPlayer::SceneSlot5(int track)
{
    return GetTrack(track)->mFlag;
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
    if (mInt6BC == 0) {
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

    if (mInt6BC == 0) {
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

extern int lbl_8061E9F4;

// The detail level of the choice a track showed this frame, 4 when it showed none.
int cPlayer::Unk802419E0(int track)
{
    if (track != -1) {
        cPlayerChoice628* choice = mChoices628[track];
        int level = 4;
        if (choice && choice->mLastShown[track] == lbl_8061E9F4)
            level = choice->mPriority;
        return level;
    }
    return mInt6BC;
}

// The model position in field coordinates.
const COORD3& cPlayer::GetModelPosition() const
{
    return mPosition;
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

extern cPlayerModelScaleTuning lbl_8068CCE0;

// Scales the model uniformly from the player's size in inches.
void cPlayer::SetModelScaleFromSize(float sizeInches)
{
    mAppearance.mHeight = (int)sizeInches;
    cPlayerModelScaleTuning* tuning = GetModelScaleTuning();
    mModelScaleFactor = (unsigned int)mAppearance.mHeight / (tuning->sReferenceSizeFeet * 12.0f);
    SetScale(mModelScaleFactor, mModelScaleFactor, mModelScaleFactor);
}

// Identifies the player's shared model-scale tuning record.
cPlayerModelScaleTuning* cPlayer::GetModelScaleTuning()
{
    return &lbl_8068CCE0;
}

// Returns the heading as the yaw of an otherwise unrotated orientation.
COORD3 cPlayer::GetHeadingAngles()
{
    COORD3 angles = gZeroCoord3;
    angles.y = ((cPlayerNode618*)mNodes618[0])->GetHeading();
    return angles;
}

// Returns the animation node's present heading in radians.
float cPlayer::GetHeading()
{
    return ((cPlayerNode618*)mNodes618[0])->GetHeading();
}

// Wraps the requested facing angle to within half a turn of zero.
void cPlayer::Unk80244858(float angle)
{
    float heading = AngleBetween(angle, 0.0f);
    ((cPlayerNode618*)mNodes618[0])->SetHeading(heading);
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

// Sets the record used by the player's current animation selection.
void cPlayer::SetUnk658(cPlayerUnk658* value)
{
    mUnk658 = value;
}

// Exposes the state word initialized to zero when a player is reset.
int cPlayer::SceneSlot4()
{
    return mLeftHanded;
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

extern signed char lbl_806EF9C7;
extern signed char lbl_806EF9C8;
extern signed char lbl_806EF9C4;
extern signed char lbl_8061EC9C[];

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

// Returns the signed index at the start of the chooser record.
int cPlayer::Unk80256BA0()
{
    return lbl_8061EC9C[0];
}

// Applies the position supplied by the chooser through the scene object.
void cPlayer::SetChooserPosition(const COORD3& position)
{
    SetPosition(position);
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

// Supplies the first of the actor's auxiliary animation vectors.
COORD3 cPlayer::GetAnimVector320()
{
    return mVec320;
}

// Supplies the second auxiliary animation vector.
COORD3 cPlayer::GetAnimVector32C()
{
    return mVec32C;
}

// Supplies the third auxiliary animation vector.
COORD3 cPlayer::GetAnimVector338()
{
    return mVec338;
}

// Tests the signed halfword of player state that the chooser reads.
int cPlayer::IsUnk71CPositive()
{
    return (short)mBits71C > 0;
}

// Gives the chooser a point from the best occupied slot, or zero without a scene or choice.
void cPlayer::Unk8023ECD4(int index, COORD3* point)
{
    cScene* scene = mScene;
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
void cPlayer::ClearAnimationChoicesForOwner(cPlayerUnk658* owner)
{
    int slot = 0;
    if (mUnk658 != owner)
        return;

    mUnk658 = 0;
    for (; slot < 6; ++slot) {
        cPlayerChoice628* choice = mChoices628[slot];
        if (choice) {
            choice->SetFaceTexture(0);
            mChoices628[slot] = 0;
            --choice->mRefCount;
        }
    }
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

// This actor hook leaves player state alone.
void cPlayer::Unk8023F298()
{
}

// The player supplies no value for this chooser query.
int cPlayer::Unk80256EBC()
{
    return 0;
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

// Which hand the player throws with: 1 for the left.
int cPlayer::Unk80256A90()
{
    return Unk80256AC4();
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

// Gives the animation chooser the best detail level the tracks show.
int cPlayer::Unk80256BB0()
{
    return GetBestChoicePriority();
}

// Gives the animation chooser the hand the player is shown using in the second track.
int cPlayer::Unk80256C30()
{
    return SceneSlot5(1);
}

// Takes a value the animation chooser sets on the actor.
void cPlayer::Unk80256CB4(float value)
{
    SetFloat350(value);
}

// Gives the animation chooser the state returned by the scene virtual.
int cPlayer::Unk80256BFC()
{
    return SceneSlot4();
}

extern "C" void fn_8037EB3C(cPlayerNode618* node, int enabled);

// Keeps the primary animation node in step with the player's pose visibility.
void cPlayer::SetNoPose(int noPose)
{
    mNoPose = noPose;
    fn_8037EB3C((cPlayerNode618*)mNodes618[0], noPose ^ 1);
}

// Selects the animation node bound to this player at the requested index.
cLibNode* cPlayer::GetAnimationNode(int index)
{
    return mNodes618[index];
}

// Supplies the separately owned animation node when one is bound.
cLibNode* cPlayer::GetAuxiliaryAnimationNode()
{
    return mNodeAB8;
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

// Supplies the settings shared by the fielder's position and pursuit checks.
cPlayerFieldingTuning* cPlayer::GetFieldingTuning()
{
    return &lbl_8068CCDC;
}

// Supplies the settings used by the player's rating threshold checks.
cPlayerRatingThresholdTuning* cPlayer::GetRatingThresholdTuning()
{
    return &lbl_8068CCE8;
}

// Supplies the settings associated with the player's attribute blend.
cPlayerAttributeBlendTuning* cPlayer::GetAttributeBlendTuning()
{
    return &lbl_8068CCEC;
}

// Supplies the shared throw-rating settings.
cPlayerThrowRatingTuning* cPlayer::GetThrowRatingTuning()
{
    return &lbl_8068CCF4;
}

// Supplies the shared settings consulted by the pitching adjustment.
cPlayerTuningUnkCCF8* cPlayer::GetPitchingAdjustmentTuning()
{
    return &lbl_8068CCF8;
}

// Supplies the shared registration for player injury settings.
cPlayerInjuryTuning* cPlayer::GetInjuryTuning()
{
    return &lbl_8068CCFC;
}

// Returns the shared throw-meter settings for this player.
cThrowMeterTunables* cPlayer::GetThrowMeterTunables()
{
    return &lbl_8068CCE4;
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

// The trace hook for changes such as bullpen assignments is empty in retail.
void cPlayer::TracePlayerEvent(const char*, int)
{
}

// Whether the pitching signature uses the stretch animation.
bool cPlayer::IsStretchSignature(int signature)
{
    if (signature == 17 || signature == 18 || signature == 30 || signature == 24)
        return true;
    return false;
}

// Tests the six infield slots, including pitcher and catcher.
bool cPlayer::IsInfieldSlot() const
{
    return mSlot >= 0 && mSlot < NUM_INFIELDERS;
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
    cScene* scene = mScene;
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
    float scale = BlendTuningValues(lowest, highest[GetDifficulty()], TUNING_CPU_CATCH_EFFORT);
    chance *= scale;
    chance = CLAMP(chance, 0.0f, 100.0f);
#line 12913
    float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    return roll <= chance;
}

// Tests left field through right field, excluding the runners.
bool cPlayer::IsOutfieldSlot() const
{
    return mSlot >= NUM_INFIELDERS && mSlot < NUM_INFIELDERS + NUM_OUTFIELDERS;
}

// An actor of the given kind in scene, with nothing playing.
cPlayerActor::cPlayerActor(int kind, cScene* scene) : cAnimActor(kind, scene), mScene(scene)
{
    Init();
}

// Back to the origin, looking like nobody in particular, with no slot.
void cPlayerActor::Init()
{
    cAnimActor::Init();
    mAppearance.Reset();
    mShownAppearance.Reset();
    mInt448 = 0;
    mInt450 = 0;
    mInt454 = 0;
    mSlot = -1;
    mInt45C = -1;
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
