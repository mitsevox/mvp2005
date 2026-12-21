// playerpitcher.cpp: cPlayerPitcher, the player's pitching part (player.h).
// File: EA's path string "/mvp2004/source/common/ai/player/playerpitcher.cpp" (asserts' __FILE__),
// the last of the player object's files in path order (docs/filemap.md). Built inside
// player_all.cpp. Its start is open; its first __FILE__ reference is at 0x80252A94.
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/runner/runneraiprivate.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/frontend/fesettings.h"

// The roster routines read a stat for one player in the selected team record.
extern "C" {
int fn_80097620(cSceneTeam*, int, unsigned char, int);
int fn_8009764C(cSceneTeam*, int, unsigned char, int);
float fn_80097678(cSceneTeam*, int, unsigned char, int);
int fn_80097A9C(cSceneTeam*, int, unsigned char, int, int);
float fn_80097B60(cSceneTeam*, int, unsigned char, int, int);
int fn_80097EA4(cSceneTeam*, int, unsigned char, int, int);
float fn_80097F68(cSceneTeam*, int, unsigned char, int, int);
int fn_800983C8(cSceneTeam*, int, unsigned char);
int fn_8009841C(cSceneTeam*, int, unsigned char);
float fn_80098470(cSceneTeam*, int, unsigned char);
int fn_8009896C(cSceneTeam*, int, unsigned char, int);
float fn_800989C8(cSceneTeam*, int, unsigned char, int);
int fn_80098C68(cSceneTeam*, int, unsigned char, int);
float fn_80098CC4(cSceneTeam*, int, unsigned char, int);
// Whether the team's roster lists the pitcher as a starter, in long relief, in middle relief, as the
// setup man or as the closer.
int fn_80097318(cSceneTeam* team, int rosterId);
int fn_80097380(cSceneTeam* team, int rosterId);
int fn_800973E8(cSceneTeam* team, int rosterId);
int fn_80097450(cSceneTeam* team, int rosterId);
int fn_800974B8(cSceneTeam* team, int rosterId);
}

// The hook after entering pitching state 2 is empty in retail.
void cPlayerPitcher::Unk802526D4()
{
}

// Reads the pitcher's ratings into the pitching part as they join the play.
void cPlayerPitcher::Unk802526D8()
{
    mForm = PITCHFORM_SHARP;
    Unk802526D4();
    RefreshStamina();
    mPitchingSignature = mPlayer->GetPitcherRating(PITCHATTRIB_PITCHER_DELIVERY);
    mPitchControl[0] = mPlayer->GetPitcherRating(PITCHATTRIB_FASTBALL_CONTROL);
    mPitchControl[1] = mPlayer->GetPitcherRating(PITCHATTRIB_PITCH2_CONTROL);
    mPitchControl[2] = mPlayer->GetPitcherRating(PITCHATTRIB_PITCH3_CONTROL);
    mPitchControl[3] = mPlayer->GetPitcherRating(PITCHATTRIB_PITCH4_CONTROL);
    mPitchControl[4] = mPlayer->GetPitcherRating(PITCHATTRIB_PITCH5_CONTROL);
    mPickoff = mPlayer->GetPitcherNormalized(PITCHATTRIB_PICKOFF);
    LimitSavedStamina();
    RefreshStaminaFraction();
}

// The stamina a pitcher has left is kept in their row of the database. It can't be more than their
// stamina rating.
void cPlayerPitcher::LimitSavedStamina()
{
    float capacity = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    float stamina = mPlayer->GetPitcherRating(PITCHATTRIB_CURRENT_STAMINA_NL);
    if (stamina > capacity) {
        int boost = gAttributeBoost.AdjustPitcherAttribute(PITCHATTRIB_CURRENT_STAMINA_NL, 0, 0);
        cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
        team->mPitcherRecords.DatabaseAuxiliaryMainRowIndex::WriteInt(
            PITCHATTRIB_CURRENT_STAMINA_NL, (unsigned char)mPlayer->mByte70C,
            (int)(stamina - boost + 0.5f));
    }
}

// Refreshes the fraction of the pitcher's rated stamina capacity.
void cPlayerPitcher::RefreshStaminaFraction()
{
    float capacity = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    mStaminaFraction = capacity > 0.0f ? mStamina / capacity : 0.0f;
}

// A pitcher carries their tiredness from game to game in a franchise, and starts fresh in any other
// mode.
void cPlayerPitcher::RefreshStamina()
{
    if (mPlayer->mScene->mUnk6F8->mGameOptions) {
        LimitSavedStamina();
        if (cFESettings::Get()->IsFranchise())
            mStamina = mPlayer->GetPitcherRating(PITCHATTRIB_CURRENT_STAMINA_NL);
        else
            mStamina = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    }
    RefreshStaminaFraction();
}

// The hook before the pitching update reads the new flag is empty in retail.
void cPlayerPitcher::Unk80252A90()
{
}

// Marks the pitcher as pitching, or not, and rolls how well they are throwing today: the more
// stamina they have, the likelier sharp is and the less likely off.
void cPlayerPitcher::SetPitching(int pitching)
{
    mIsPitching = pitching;
    Unk80252A90();
    RefreshEntryLead();
    if (mPlayer->mScene->mMode != 8) {
#line 196 "/mvp2004/source/common/ai/player/playerpitcher.cpp"
        float roll = mPlayer->mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        float offChance = Interpolate(0.3f, mPlayer->GetEffectiveStamina(), 0.1f);
        float sharpChance = Interpolate(0.01f, mPlayer->GetEffectiveStamina(), 0.3f);
        mForm = PITCHFORM_NORMAL;
        if (pitching) {
            if (roll < offChance)
                mForm = PITCHFORM_OFF;
            else if (roll > 1.0f - sharpChance)
                mForm = PITCHFORM_SHARP;
        }
    }
}

// Saves how many runs the pitcher's team is ahead by.
void cPlayerPitcher::RefreshEntryLead()
{
    mEntryLead = 0;
    if (HasPitchProfile()) {
        int side = mPlayer->mInt708;
        cSceneUnk6F8* game = mPlayer->mScene->mUnk6F8;
        side = game->GetTeamIndex(side);
        mEntryLead = game->mRoster->GetTeam(side)->GetScore();
        mEntryLead -= game->mRoster->GetTeam(cSceneUnk6F8::GetOtherSide(side))->GetScore();
    }
}

void cPlayerPitcher::Reset()
{
    mEntryInning = -1;
    mPitchingSignature = 0;
    mStaminaFraction = 0.0f;
    mStamina = 0.0f;
    mPitchControl[0] = 0.0f;
    mPickoff = 0.0f;
    mPitchControl[4] = 0.0f;
    mPitchControl[3] = 0.0f;
    mPitchControl[2] = 0.0f;
    mPitchControl[1] = 0.0f;
    mMoundVisitBoost = 0.0f;
    mIsPitching = 0;
    mFlag44_1 = 0;
    mFlag44_2 = 0;
    mWarmUpPitches = 0;
    mBullpenPitches = 0;
    mEntryLead = 0;
    mInt38 = 0;
    mInt50 = 0;
    mRole = GetRole(PITCHERROLE_STARTER);
    mRoleOrNone = GetRole(PITCHERROLE_NONE);
}

// Leaves the pitcher with a fraction of their stamina, then tires them by nothing to save it.
void cPlayerPitcher::SetStaminaFraction(float fraction)
{
    fraction = ClampToUnit(fraction);
    float capacity = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    float stamina = capacity * fraction;
    mStamina = stamina;
    Tire(0.0f);
}

// Takes amount off the pitcher's stamina, more or less of it by the fatigue setting, and saves what
// is left in their row of the database.
void cPlayerPitcher::Tire(float amount)
{
    const float low = 0.5f;
    const float high = 1.5f;
    const float base = 0.1f;
    float rate = mPlayer->BlendControlTuningValues(TUNING_CPU_PITCHER_FATIGUE,
                                                   TUNING_USER_PITCHER_FATIGUE, low, high);
    rate += base;
    mStamina -= amount * rate;
    if (mStamina < 0.0f)
        mStamina = 0.0f;
    float capacity = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    if (capacity <= 0.0f) {
        mStaminaFraction = 0.0f;
    } else {
        mStaminaFraction = mStamina / capacity;
        mStaminaFraction = ClampToUnit(mStaminaFraction);
    }
    gAttributeBoost.mActive = 0;
    float rated = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    gAttributeBoost.mActive = 1;
    cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
    team->mPitcherRecords.DatabaseAuxiliaryMainRowIndex::WriteInt(
        PITCHATTRIB_CURRENT_STAMINA_NL, (unsigned char)mPlayer->mByte70C,
        (int)(rated * mStaminaFraction + 0.5f));
}

// Saves the reference player's identifier when another player is supplied.
void cPlayerPitcher::SetReferencePlayer(const cPlayer* player)
{
    mInt50 = player ? player->mInt704 : 0;
}

// Whether the player is one of their team's pitchers.
bool cPlayerPitcher::HasPitchProfile() const
{
    return mRoleOrNone != PITCHERROLE_NONE;
}

// Saves the mound visit boost and marks it active before logging the event.
void cPlayerPitcher::SetMoundVisitBoost(float boost)
{
    mMoundVisitBoost = boost;
    mFlag44_1 = 1;
    mPlayer->TracePlayerEvent("Mound Visit Boost:", 32);
}

// Finds a pitcher in their team's lists: starters, then middle and long relief, then the setup man
// and the closer. One in none of the lists keeps role.
static inline int FindRole(cSceneTeam* team, int player, int role)
{
    if (fn_80097318(team, player))
        role = PITCHERROLE_STARTER;
    else if (fn_800973E8(team, player))
        role = PITCHERROLE_MIDDLE_RELIEF;
    else if (fn_80097380(team, player))
        role = PITCHERROLE_LONG_RELIEF;
    else if (fn_80097450(team, player))
        role = PITCHERROLE_SETUP;
    else if (fn_800974B8(team, player))
        role = PITCHERROLE_CLOSER;
    return role;
}

// The part the pitcher plays on their team's staff, or none. Outside a game, and on the umpires'
// side, there are no lists and everybody starts.
int cPlayerPitcher::GetRole(int none)
{
    if (mPlayer->mInt708 == 2 || !mPlayer->mInt704 || mPlayer->mScene->mMode != 0)
        return PITCHERROLE_STARTER;
    return FindRole(mPlayer->mScene->mUnk6F8->mRoster->GetTeam(mPlayer->mInt708),
                    mPlayer->mInt704, none);
}

// Saves the inning the pitcher comes in.
void cPlayerPitcher::StartEntry()
{
    mEntryInning = mPlayer->mScene->mUnk6F8->mRoster->mState.mInning;
    mInt38 = 0;
}

// Advances the counter and consumes the second flag if set.
void cPlayerPitcher::AdvanceCounter38()
{
    ++mInt38;
    if (mFlag44_1)
        mFlag44_1 = 0;
}

// The warm-up pitches each role needs, from the starters to the closer.
extern const int kWarmUpPitches[5];

// A role's place among the pitchers, a starter's for anybody else.
static inline int GetRoleIndex(int role)
{
    int index = 0;
    if (role >= PITCHERROLE_STARTER && role <= PITCHERROLE_CLOSER)
        index = role - PITCHERROLE_STARTER;
    return index;
}

static inline int GetWarmUpPitches(int role)
{
    return kWarmUpPitches[GetRoleIndex(role)];
}

// Counts pitches the pitcher has thrown without facing a batter. On the mound they stop counting
// once the pitcher is warm. In the bullpen they go on: a user's pitcher kept throwing past the
// grace period tires, unless the pitches are free. Back in the dugout the pitcher cools off.
void cPlayerPitcher::WarmUp(int pitches, int free)
{
    int needed = GetWarmUpPitches(mRole);
    int slot = mPlayer->mSlot;
    float scale = 2.0f;
    float grace = mPlayer->BlendTuningValues(0.0f, 10.0f, TUNING_BULLPEN_FATIGUE_GRACE_PERIOD);
    int extra = (int)(scale * grace);
    if (slot == 0) {
        if (mWarmUpPitches < needed) {
            mWarmUpPitches += pitches;
            mWarmUpPitches = mWarmUpPitches > needed + extra ? needed + extra : mWarmUpPitches;
        }
    } else if (slot == 13) {
        if (mPlayer->mScene->GetLineupPlayer(mPlayer->mInt708, 0) != mPlayer)
            mWarmUpPitches--;
        if (mWarmUpPitches < 0)
            mWarmUpPitches = 0;
    } else if (slot == 15) {
        mWarmUpPitches += pitches;
        mBullpenPitches += pitches;
        if (!free) {
            int most = needed + extra;
            if (mWarmUpPitches > most) {
                if (mPlayer->mScene->GetControllerSlot(mPlayer->mInt708) != -1) {
                    float rate = mPlayer->GetTuningBlend(TUNING_BULLPEN_FATIGUE_RATE);
                    float amount = rate * needed / kWarmUpPitches[0];
                    Tire(amount);
                }
                mWarmUpPitches = mWarmUpPitches > most ? most : mWarmUpPitches;
            }
        }
    }
}

// How warm the pitcher's arm is, 0 to 1.
float cPlayerPitcher::GetWarmth()
{
    if (!HasPitchProfile())
        return 0.0f;

    int pitches = mWarmUpPitches;
    pitches += mInt38 * 5;
    if (pitches < 0)
        pitches = 0;
    int needed = GetWarmUpPitches(mRole);
    if (mPlayer->mIsPitching || mFlag44_2 || pitches >= needed)
        return 1.0f;
    float warmth = (float)pitches / needed;
    return ClampToUnit(warmth);
}

// A cold arm costs the pitcher up to seven tenths of their stamina; a mound visit gives some back.
float cPlayerPitcher::GetEffectiveStamina()
{
    if (!HasPitchProfile())
        return 0.0f;

    float stamina = mStaminaFraction + mMoundVisitBoost;
    float warmth = GetWarmth();
    warmth = ClampToUnit(warmth);
    if (warmth < 1.0f) {
        float penalty = (1.0f - warmth) * 0.7f;
        stamina -= penalty;
    }
    stamina = ClampToUnit(stamina);
    return stamina;
}

// Whether the pitcher throws right-handed; so does nobody at all.
int cPlayerPitcher::IsRightHanded()
{
    if (!mPlayer)
        return 1;
    return mPlayer->Unk80256A90() != 1;
}

// The difficulty the player's team plays at: its user's choice, or the game's when nobody controls
// it. Batting practice is always on Pro.
int cPlayer::GetDifficulty()
{
    if (mScene->mMode == 1)
        return 1;
    if (mScene->GetControllerSlot(mInt708) == -1)
        return fn_801A6DB8(mScene)->mDifficulty;
    return mScene->mUnk6F8->mGameOptions->GetDifficulty(mInt708);
}

// The difficulty this player gives a user: the other team's choice when nobody controls this one.
int cPlayer::GetUserDifficulty()
{
    if (mScene->mMode == 1)
        return 1;
    if (mScene->GetControllerSlot(mInt708) != -1)
        return GetDifficulty();
    int side = mInt708;
    if (side == 0)
        side = 1;
    else if (side == 1)
        side = 0;
    return mScene->mUnk6F8->mGameOptions->GetDifficulty(side);
}

// How much help the user gets in lining up a fielder.
float cPlayer::GetUserAssistTime()
{
    float time = cSkillTunables::GetUserAssistTime(GetDifficulty());
    return time;
}

// How hard a fielder nobody controls throws.
float cPlayer::GetCPUFielderThrowPower()
{
    float power = cSkillTunables::GetCPUFielderThrowPower(GetUserDifficulty());
    return power;
}

// Credits the player with a chance to make an out in the field.
void cPlayerStatistics::CreditFieldingChance()
{
    cFieldingChanceEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    fn_8037893C(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
}

// Credits the player with putting runner out.
void cPlayerStatistics::CreditPutOut(cPlayer* runner)
{
    cPutOutEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    data.SetRunner(runner->mInt460);
    fn_8037893C(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
    CreditFieldingChance();
}

// Credits the player with an assist on the out fielder made on runner.
void cPlayerStatistics::CreditAssist(cPlayer* runner, cPlayer* fielder)
{
    cAssistEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    data.SetRunner(runner->mInt460);
    data.SetPutOutFielder(fielder->mInt460);
    fn_8037893C(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
    CreditFieldingChance();
}

// Charges the player with an error that let runner reach a base.
void cPlayerStatistics::ChargeError(cPlayer* runner)
{
    cErrorEvent data;
    data.SetTime(mPlayer->mScene->GetFrameTime());
    data.SetFielder(mPlayer->mInt460);
    data.SetRunner(runner->mInt460);
    fn_8037893C(&mPlayer->mScene->mSceneEventNode, data.mCode, &data, 0, 0);
    CreditFieldingChance();
}

// Charges the pitcher with a wild pitch that let a runner move up.
void cPlayerStatistics::ChargeWildPitch(cPlayer* runner)
{
    fn_8037893C(&mPlayer->mScene->mSceneEventNode, STATEVENT_PITCH_WILD, 0, 0, 0);
}

// Charges the catcher with a passed ball that let a runner move up.
void cPlayerStatistics::ChargePassedBall(cPlayer* runner)
{
    fn_8037893C(&mPlayer->mScene->mSceneEventNode, STATEVENT_PITCH_PASSEDBALL, 0, 0, 0);
}

// Finds the columns of one of the pitcher's five pitches, by its place in their row or by its type.
// Returns 0 when they don't throw it.
int cPlayerRatings::FindPitch(const int* index, const int* type, cPitchColumns* pitch)
{
    const cPitchColumns columns[5] = {
        { -1, PITCHATTRIB_FASTBALL_CONTROL, PITCHATTRIB_FASTBALL_MOVEMENT,
          PITCHATTRIB_FASTBALL_VELOCITY, PITCHATTRIB_FASTBALL_DESCRIPTION, 0 },
        { PITCHATTRIB_PITCH2_TYPE, PITCHATTRIB_PITCH2_CONTROL, PITCHATTRIB_PITCH2_MOVEMENT,
          PITCHATTRIB_PITCH2_VELOCITY, PITCHATTRIB_PITCH2_DESCRIPTION, 1 },
        { PITCHATTRIB_PITCH3_TYPE, PITCHATTRIB_PITCH3_CONTROL, PITCHATTRIB_PITCH3_MOVEMENT,
          PITCHATTRIB_PITCH3_VELOCITY, PITCHATTRIB_PITCH3_DESCRIPTION, 2 },
        { PITCHATTRIB_PITCH4_TYPE, PITCHATTRIB_PITCH4_CONTROL, PITCHATTRIB_PITCH4_MOVEMENT,
          PITCHATTRIB_PITCH4_VELOCITY, PITCHATTRIB_PITCH4_DESCRIPTION, 3 },
        { PITCHATTRIB_PITCH5_TYPE, PITCHATTRIB_PITCH5_CONTROL, PITCHATTRIB_PITCH5_MOVEMENT,
          PITCHATTRIB_PITCH5_VELOCITY, PITCHATTRIB_PITCH5_DESCRIPTION, 4 }
    };
    int found = 0;
    if (index) {
        *pitch = columns[*index];
        found = 1;
    } else if (type) {
        for (int i = 0; i <= 4; i++) {
            int thrown;
            if (i == 0)
                thrown = 15;
            else
                thrown = GetPitcherRating(columns[i].mType);
            if (thrown == *type) {
                *pitch = columns[i];
                found = 1;
                break;
            }
        }
    }
    return found;
}

// Reads an integer stat from the selected roster split.
int cPlayerRatings::Unk80253DB0(int category, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097620(team, category, (unsigned char)player->mByte70C, split);
}

// Reads a second family of integer stats from the selected roster split.
int cPlayerRatings::Unk80253DF4(int category, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_8009764C(team, category, (unsigned char)player->mByte70C, split);
}

// Reads a floating-point stat from the selected roster split.
float cPlayerRatings::Unk80253E38(int category, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097678(team, category, (unsigned char)player->mByte70C, split);
}

// Reads an integer stat from the selected record group and split.
int cPlayerRatings::Unk80253E7C(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097A9C(team, category, (unsigned char)player->mByte70C, group, split);
}

// Reads a floating-point stat from the selected record group and split.
float cPlayerRatings::Unk80253EC4(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097B60(team, category, (unsigned char)player->mByte70C, group, split);
}

// Reads a second family of integer stats from the selected record group and split.
int cPlayerRatings::Unk80253F0C(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097EA4(team, category, (unsigned char)player->mByte70C, group, split);
}

// Reads a second family of floating-point stats from the selected record group and split.
float cPlayerRatings::Unk80253F54(int category, int group, int split)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80097F68(team, category, (unsigned char)player->mByte70C, group, split);
}

// Adds the integer stat across both roster splits.
int cPlayerRatings::Unk80253F9C(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_800983C8(team, category, (unsigned char)player->mByte70C);
}

// Adds the second family's integer stat across both roster splits.
int cPlayerRatings::Unk80253FDC(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_8009841C(team, category, (unsigned char)player->mByte70C);
}

// Reads a floating-point stat using both roster splits.
float cPlayerRatings::Unk8025401C(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80098470(team, category, (unsigned char)player->mByte70C);
}

// Adds the selected record group's integer stat across both roster splits.
int cPlayerRatings::Unk8025405C(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_8009896C(team, category, (unsigned char)player->mByte70C, group);
}

// Reads the selected record group's floating-point stat using both roster splits.
float cPlayerRatings::Unk802540A0(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_800989C8(team, category, (unsigned char)player->mByte70C, group);
}

// Adds the second family's integer stat for the selected group across both roster splits.
int cPlayerRatings::Unk802540E4(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80098C68(team, category, (unsigned char)player->mByte70C, group);
}

// Reads the second family's floating-point stat for the selected group across both roster splits.
float cPlayerRatings::Unk80254128(int category, int group)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return fn_80098CC4(team, category, (unsigned char)player->mByte70C, group);
}

// The rating with the menu's override, the minor-league boost and the team's own change applied.
int cPlayerRatings::Get(int attribute)
{
    cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
    int value = team->mBatterRecords.DatabaseExtendedMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    return value;
}

// A batting rating against a left- or right-handed pitcher, with the menu's override, the minor-league
// boost and the team's own change applied.
int cPlayerRatings::GetBatterRating(int attribute, int hand)
{
    cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
    int value = fn_80099570(team, attribute, (unsigned char)mPlayer->mByte70C, hand);
    gAttributeOverride.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    return value;
}

// Copies the requested part of the player's name from the roster entry.
char* cPlayerRatings::CopyRosterName(int part, char* output)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return team->mBatterRecords.DatabaseExtendedMainRowIndex::ReadText(part, (unsigned char)player->mByte70C, output);
}

// Reads the selected floating-point value from the batter roster collection.
float cPlayerRatings::GetBatterRecordFloat(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return team->mBatterRecords.DatabaseExtendedMainRowIndex::ReadFloat(category, (unsigned char)player->mByte70C);
}

// A pitching rating with the same changes applied.
int cPlayerRatings::GetPitcherRating(int attribute)
{
    cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
    int value = team->mPitcherRecords.DatabaseAuxiliaryMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    return value;
}

// Reads the selected floating-point value from the pitcher roster collection.
float cPlayerRatings::GetPitcherRecordFloat(int category)
{
    cPlayer* player = mPlayer;
    cSceneTeam* team = &player->mScene->mUnk6F8->mRoster->mTeams[player->mInt708];
    return team->mPitcherRecords.DatabaseAuxiliaryMainRowIndex::ReadFloat(category, (unsigned char)player->mByte70C);
}

// GetBatterRating as a fraction of the most the column can hold.
float cPlayerRatings::GetBatterNormalized(int attribute, int hand)
{
    cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
    int value = fn_80099570(team, attribute, (unsigned char)mPlayer->mByte70C, hand);
    gAttributeOverride.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyBatterAttribute(attribute, &value, mPlayer->mInt708, 0);
    return NormalizeDatabaseFieldValue(team->mBatterHandRecords[hand], attribute, value);
}

// Get as a fraction of the most the column can hold.
float cPlayerRatings::GetNormalized(int attribute)
{
    cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
    int value = team->mBatterRecords.DatabaseExtendedMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPlayerAttribute(attribute, &value, mPlayer->mInt708, 0);
    return NormalizeDatabaseFieldValue(&team->mBatterRecords, attribute, value);
}

// GetPitcherRating as a fraction of the most the column can hold.
float cPlayerRatings::GetPitcherNormalized(int attribute)
{
    cSceneTeam* team = &mPlayer->mScene->mUnk6F8->mRoster->mTeams[mPlayer->mInt708];
    int value = team->mPitcherRecords.DatabaseAuxiliaryMainRowIndex::ReadInt(
        attribute, (unsigned char)mPlayer->mByte70C);
    gAttributeOverride.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    gAttributeBoost.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    team->mAttributeModifier.ModifyPitcherAttribute(attribute, &value, mPlayer->mInt708, 0);
    return NormalizeDatabaseFieldValue(&team->mPitcherRecords, attribute, value);
}

void cPlayerPart58C::Reset()
{
    mFloat14 = 0.0f;
    mFlag04_0 = 0;
    mFlag04_1 = 0;
    mFlag04_2 = 0;
    mFlag04_3 = 0;
    mFloat0C = 0.0f;
    mFloat08 = 0.0f;
    mFloat48 = 0.0f;
    mFloat18 = 0.0f;
    mInt1C = -1;
    mInt20 = 0;
    mInt10 = -1;
    mInt24 = 0;
    mInt3C = -1;
    mTargetBase = -1;
    mInt34 = -1;
    mInt5B4 = 26;
    mInt30 = -1;
    mInt2C = -1;
    mInt40 = -1;
    mInt44 = 0;
    mFloat4C = 1.0f;
    mTunables50 = GetBlownCallTunables();
}

// Reloads the movement multiplier from this player's adjusted rating.
void cPlayerPart58C::RefreshRunScale()
{
    mFloat4C = mPlayer->GetNormalized(13);
}

// Saves the base calculated for this runner and the requested state bit.
void cPlayerPart58C::SaveCurrentBase(bool enabled)
{
    mInt2C = mPlayer->Unk80254EA4(0);
    mFlag04_2 = enabled;
}

// The base after the runner's current slot or after its active target.
int cPlayerPart58C::GetNextBase(bool fromSlot)
{
    return NextBase(fromSlot ? Unk8035E318() : mTargetBase);
}

inline int cPlayerPart58C::Unk8035E318()
{
    return RunnerSlotToBase(mPlayer->mSlot);
}

// Tests the home-base animation while both of the batter-runner's base indices are home.
int cPlayerPart58C::IsBatterAnimationAtHome()
{
    int active = 0;
    if (mPlayer && mPlayer->mSlot == 9) {
        cPlayerPart58C& movement = *mPlayer;
        if (movement.mTargetBase == 0 && movement.mInt30 == 0 && IsAnimationCode15(mPlayer, 0))
            active = 1;
    }
    return active;
}

// Whether the runner is off the bases: they have scored or are out.
int cPlayerPart58C::IsDoneRunning()
{
    return HasScored() || IsOut();
}

// An eligible runner can be tracked once it has a base or leaves the home-base animation.
int cPlayerPart58C::CanTrackBase()
{
    int canTrack;
    if (Unk80254984()) {
        canTrack = 1;
        if (mInt34 == -1)
            canTrack = !IsBatterAnimationAtHome();
    } else {
        canTrack = 0;
    }
    return canTrack;
}

// Tests tracking eligibility before asking whether the AI has a base command.
bool cPlayerPart58C::Unk80254B60()
{
    if (CanTrackBase()) {
        if (mFloat08 == 0.0f || mInt30 != mInt3C) {
            if (mInt40 == -1) {
                cPlayer& runner = (cPlayer&)*this;
                return mPlayer->mScene->mUnk700->mRunnerAI->HasBaseCommand(&runner) == false;
            }
        }
    }
    return false;
}

// Asks the runner AI which base this player can advance to.
int cPlayerPart58C::Unk80255028()
{
    return mPlayer->mScene->mUnk700->mRunnerAI->GetAdvanceBase(mPlayer);
}

// The runner side of the player-to-player movement hook is empty in retail.
void cPlayerPart58C::Unk80255058()
{
}

extern "C" void fn_8017BA50(cAIManager* manager, cPlayer* player, int base, int event);

// Records the runner's target base and tells the AI manager about the change.
extern "C" void SetRunnerTargetBaseAndNotify(cPlayerPart58C* movement, int base, int update)
{
    movement->mTargetBase = base;
    movement->SetTargetBase(base, update);
    cPlayer* player = movement->mPlayer;
    fn_8017BA50(player->mScene->mUnk700, player, base, 7);
}

// Looks ahead for a tracked runner assigned the requested base.
int cPlayerPart58C::HasRunnerAheadForBase(int base)
{
    cPlayer* runner = mPlayer->mScene->mUnk700->mRunnerAI->Unk80257DFC(mPlayer, false);
    int found = 0;
    while (runner != 0) {
        cPlayerPart58C& other = *runner;
        if (other.Unk80254984() && other.mInt3C == base) {
            found = 1;
            break;
        }
        runner = mPlayer->mScene->mUnk700->mRunnerAI->Unk80257DFC(runner, false);
    }
    return found;
}

// Sets a time for the runner action relative to the current frame.
void cPlayerPart58C::SetTimedRunAction(float delay)
{
    mFloat48 = mPlayer->mScene->GetFrameTime() + delay;
}

// Returns the first stored run time with the umpire's window applied.
float cPlayerPart58C::GetUnk0CWithWindow()
{
    if (mFloat0C != 0.0f)
        return mFloat0C - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

// Returns the second stored run time with the umpire's window applied.
float cPlayerPart58C::GetUnk14WithWindow()
{
    if (mFloat14 != 0.0f)
        return mFloat14 - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

// Returns the third stored run time with the umpire's window applied.
float cPlayerPart58C::GetUnk18WithWindow()
{
    if (mFloat18 != 0.0f)
        return mFloat18 - mTunables50->mTimeWindowSecs;
    return -1.0f;
}

extern "C" {
void fn_80255784(cPlayerPart58C* movement, int enabled, int base, int state);
void fn_802554BC(cPlayerPart58C* movement, int enabled, int base);
void fn_8025561C(cPlayerPart58C* movement, int enabled);
}

// Clears the timing state and all three runner timers.
void cPlayerPart58C::ClearRunTimers()
{
    mInt24 = 0;
    fn_80255784(this, 0, -1, 0);
    fn_802554BC(this, 0, -1);
    fn_8025561C(this, 0);
}

// Stores the move to use when the runner state is next examined.
void cPlayerPart58C::SetMoveId(int move)
{
    mInt5B4 = move;
}
