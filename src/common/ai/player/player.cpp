// player.cpp: the player object, and the attribute modifiers that adjust the ratings players
// read from the database.
// File: EA's path string "/mvp2004/source/common/ai/player/player.cpp" (asserts' __FILE__), the
// first of the player object's files in path order, which the object's code follows
// (docs/filemap.md). Built inside player_all.cpp. Its start is the object's first function
// (0x8023BD88); its end is open.
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/fielder/fieldercoords.h"
#include "gamelib/gamelib.h"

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
        mInt628[i] = 0;
        mRec65C[i].mInt4 = 4;
        mRec65C[i].mInt0 = 4;
        mRec65C[i].mInt8 = 0;
        mInt6A4[i] = 0;
        mFloat6D4[i] = 1e13f;
        mInt6EC[i] = 0;
        mInt640[i] = 0;
    }
    mInt658 = 0;
    mNodeAB8 = 0;
    mIntB58 = 0;
    mIntB5C = 0;
    mIntB60 = 0;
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
    cPlayerPairs734* pairs = &mRecord734.mPairs;
    pairs->mPair000.Set(0.0f);
    pairs->mPair008.Set(mFloat728);
    pairs->mPair010.Set(0.0f);
    pairs->mPair018.Set(2);
    pairs->mPair020.Set(0.0f);
    pairs->mPair028.Set(0.0f);
    pairs->mPair030.Set(0.0f);
    pairs->mPair038.Set(0.0f);
    pairs->mCatchDirection.Set(0.0f);
    pairs->mPair048.Set(-1.0f);
    pairs->mPair050.Set(-1.0f);
    pairs->mPair058.Set(0);
    pairs->mPair060.Set(0.0f);
    pairs->mPair068.Set(1);
    pairs->mPair078.Set(0);
    pairs->mPair080.Set(0.0f);
    pairs->mPair088.Set(0.0f);
    pairs->mPair090.Set(0);
    pairs->mPair098.Set(0.0f);
    pairs->mPair0A0.Set(0);
    pairs->mPair0A8.Set(0);
    pairs->mPair0B0.Set(0.0f);
    pairs->mPair0B8.Set(0.0f);
    pairs->mPair0C0.Set(0.0f);
    pairs->mPair0C8.Set(0);
    pairs->mPair0D0.Set(0.0f);
    pairs->mPair0D8.Set(1.0f);
    pairs->mStepDirection.Set(0.0f);
    pairs->mStepFacing.Set(0.0f);
    pairs->mPair0F0.Set(0);
    pairs->mMedDistDirection.Set(0.0f);
    pairs->mStrafeDirection.Set(0.0f);
    pairs->mPair110.Set(0.0f);
    pairs->mPair118.Set(0);
    pairs->mPair120.Set(0);
    pairs->mPair128.Set(0);
    pairs->mPair130.Set(0.0f);
    pairs->mPair138.Set(5);
    pairs->mDiveDirection.Set(0.0f);
    pairs->mPair148.Set(0);
    pairs->mPair150.Set(0);
    pairs->mPair158.Set(0);
    pairs->mPair160.Set(0);
    pairs->mPair168.Set(0);
    pairs->mPair170.Set(-1000.0f);
    pairs->mPair178.Set(-1000.0f);
    pairs->mPair180.Set(0.0f);
    pairs->mPair188.Set(0);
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
    mInt910 = 0;
    mInt914 = 0;
    mInt918 = 0;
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
        cSceneTeam* team = &scene->mUnk6F8->mTeams[mInt708];
        int int1A0 = team->mInt1A0;
        if (int1A0 != 0 && int1A0 == mInt704)
            Unk8024C220();
        else {
            Unk8024C4F0();
            Unk8024C0D0();
            Unk8024CC08();
        }
    }
    Unk802491D8();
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
            sActionPool[i].mInt0C = 0;
        }
        sActionPool[79].mNext = 0;
        sFreeActions = sActionPool;
    }
}

void cPlayer::Unk80242E28(float value)
{
    float old = mFloat8EC;
    mFloat8EC = value;
    if (old != mFloat8EC)
        Unk802491D8();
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
