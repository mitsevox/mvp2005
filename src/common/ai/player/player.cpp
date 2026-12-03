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
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"
#include "gamelib/gamelib.h"
#include <math.h>

// x limited to lo..hi; x is evaluated up to three times.
#define CLAMP(x, lo, hi) ((x) > (hi) ? (hi) : (x) < (lo) ? (lo) : (x))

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
      cPlayerPart580(this), cPlayerRatings(this), cPlayerPart58C(this), mInt704(int704),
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
        mInt6C4[i] = 0;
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
    mInt9FC = 0;
    mIntA00 = 0;
    mIntA04 = 0;
    mIntA08 = 0;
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
    mFlagB3C_4 = 0;
    mFlagB3C_5 = 0;
    mFlagB3C_6 = 0;
    mFlagB3C_7 = 0;
    mFloatB40 = 0.0f;
    mFloatB44 = 0.0f;
    mIntB48 = 0;
    mFixedBattingSignature = 0;
    mFixedPitchingSignature = 0;
    mIntB54 = 0;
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
    Unk8024CE90();
    cScene* scene = mScene;
    if (scene->mMode != 1 && mInt708 != 2 && mInt704 != 0) {
        cSceneTeam* team = &scene->mUnk6F8->mRoster->mTeams[mInt708];
        int int1A0 = team->mInt1A0;
        if (int1A0 != 0 && int1A0 == mInt704)
            Unk8024C220();
        else {
            Unk8024C4F0();
            Unk8024C0D0();
            Unk8024CC08();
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
bool cPlayer::HasAnimationSelection()
{
    return mAnim360.mAnim < NO_ANIM;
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
    unsigned int frame = mScene->mFrameCount;
    mIntAE8 = 1;
    mFloatAE4 = frame * (1.0f / 60.0f);
    Unk80249750();
}

// Asks the scene's runner AI to complete this player's lead with the given style.
void cPlayer::CompleteRunnerLead(int style)
{
    mScene->mUnk700->mRunnerAI->CompleteLead(this, style);
}

// Returns the horizontal unit vector for the primary animation node's heading.
COORD3 cPlayer::GetHeadingVector()
{
    float heading = ((cPlayerNode618*)mNodes618[0])->GetHeading();
    COORD3 forward;
    forward.x = sinf(heading);
    forward.y = 0.0f;
    forward.z = cosf(heading);
    return forward;
}

extern "C" cActorModelPart* fn_80319330(cActorModel*, int);

// Looks up and caches model part 24 when the player first needs it.
cActorModelPart* cPlayer::GetModelPart24()
{
    if (!mModelPart24)
        mModelPart24 = fn_80319330(&mModel, 24);
    return mModelPart24;
}

// Looks up and caches model part 25 when the player first needs it.
cActorModelPart* cPlayer::GetModelPart25()
{
    if (!mModelPart25)
        mModelPart25 = fn_80319330(&mModel, 25);
    return mModelPart25;
}

// Looks up and caches model part 26 when the player first needs it.
cActorModelPart* cPlayer::GetModelPart26()
{
    if (!mModelPart26)
        mModelPart26 = fn_80319330(&mModel, 26);
    return mModelPart26;
}

// Refreshes the player's current reference speed and its three scaled rates.
void cPlayer::RefreshRunRates()
{
    cScene* scene = mScene;
    if (scene && scene->mMode != 1 && mInt708 != 2 && mInt704 != 0) {
        cSceneTeam* team = &scene->mUnk6F8->mRoster->mTeams[mInt708];
        if (mInt704 != team->mInt1A0)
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

extern "C" void fn_80378A34(cLibNode*, cLibNode*);

// Stores an animation node in the requested slot and links it to this player.
void cPlayer::SetAnimationNode(cLibNode* node, int index)
{
    mNodes618[index] = node;
    fn_80378A34(this, node);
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
        mFloat90C = delay + mScene->mFrameCount * (1.0f / 60.0f);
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
    if (mIntB0C > 6)
        return active;
    if (mIntB0C >= 1)
        active = 1;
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

// Groups animation selections by the ranges used in the player's animation record.
int cPlayer::GetAnimationGroup(unsigned int animation)
{
    int group = 1;
    if (animation > 25) {
        if (animation <= 27)
            group = 0;
        else
            group = animation <= 34 ? 1 : 2;
    }
    return group;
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

extern "C" int fn_8014E498(COORD3 position, float* distanceSquared);

// Finds the nearest base in the field plane, with optional squared distance.
int cPlayer::GetNearestBase(float* distanceSquared)
{
    return fn_8014E498(mPosition, distanceSquared);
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

extern "C" void fn_8023EC24(cPlayer* player);
extern "C" int fn_8023DDD0(cPlayer* player);
extern "C" void fn_8023E448(cPlayer* player);

// Refreshes the animation state, the current role check, and the placement height.
void cPlayer::ClientSlot13()
{
    fn_8023EC24(this);
    mIntB54 = fn_8023DDD0(this);
    fn_8023E448(this);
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
    mAnim360.mInt30 = (int)sizeInches;
    cPlayerModelScaleTuning* tuning = GetModelScaleTuning();
    mMatrixValid = 0;
    mModelScaleFactor = (unsigned int)mAnim360.mInt30 / (tuning->sReferenceSizeFeet * 12.0f);
    mScale.x = mScale.y = mScale.z = mModelScaleFactor;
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
int cPlayer::GetUnkA08()
{
    return mIntA08;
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

struct SHAPE;
extern "C" void fn_802C959C(cPlayerChoice628*, SHAPE*);

// Releases this choice from every slot and clears its applied texture.
void cPlayer::ClearAnimationChoice(cPlayerChoice628* choice)
{
    for (int slot = 0; slot < 6; ++slot) {
        if (mChoices628[slot] == choice) {
            mChoices628[slot] = 0;
            --choice->mRefCount;
        }
    }
    fn_802C959C(choice, 0);
}

// Releases every occupied choice slot when clearing its recorded owner.
void cPlayer::ClearAnimationChoicesForOwner(cPlayerUnk658* owner)
{
    if (mUnk658 != owner)
        return;

    mUnk658 = 0;
    for (int slot = 0; slot < 6; ++slot) {
        cPlayerChoice628* choice = mChoices628[slot];
        if (choice) {
            fn_802C959C(choice, 0);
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

// Back to the origin with both animation records empty and no slot.
void cPlayerActor::Init()
{
    cAnimActor::Init();
    mAnim360.Reset();
    mAnim3D4.Reset();
    mInt448 = 0;
    mInt450 = 0;
    mInt454 = 0;
    mSlot = -1;
    mInt45C = -1;
    mInt460 = -1;
}

// No animation chosen; the debug setting's animation when one is forced.
void cPlayerAnim::Reset()
{
    mNameHash = HashString("", 0);
    mBits24 = 0;
    mInt28 = 0;
    mInt2C = 0;
    mInt30 = 72;
    mInt34 = 200;
    mBits38a = 0;
    mBits38b = 0;
    mBits38c = 0;
    mAnim = NO_ANIM;
    mFlag3C0 = 0;
    if (gForceAnim)
        mAnim = gForcedAnim;
    mFlag3C1 = 0;
    mFlag3C2 = 0;
    mFlag3C3 = 0;
    mFlag3C4 = 0;
    mFlag3C5 = 0;
    mBits3C = 0;
    mInt40 = 0;
    mInt44 = 0;
    mInt48 = 0;
    mInt4C = 0;
    mInt50 = 0;
    mInt54 = 0;
    mInt58 = 0;
    mInt64 = 0;
    mInt68 = 0;
    mInt5C = 0;
    mInt60 = 0;
    mInt6C = 0;
    mInt70 = 0;
}
