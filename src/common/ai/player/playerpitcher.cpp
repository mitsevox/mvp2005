// playerpitcher.cpp: cPlayerPitcher, the player's pitching part (player.h).
// File: EA's path string "/mvp2004/source/common/ai/player/playerpitcher.cpp" (asserts' __FILE__),
// the last of the player object's files in path order (docs/filemap.md). Built inside
// player_all.cpp. Its start is open; its first __FILE__ reference is at 0x80252A94.
#include "common/ai/general/gameevent.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"
#include "common/frontend/fesettings.h"
#include "gamelib/gamelib.h"
#include "common/render/debugtext.h"

// The hook after entering pitching state 2 is empty in retail.
void cPlayerPitcher::OnFormReset()
{
}

// Reads the pitcher's ratings into the pitching part as they join the play.
void cPlayerPitcher::RefreshPitcherRatings()
{
    mForm = PITCHFORM_SHARP;
    OnFormReset();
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
        cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
        team->mPlayers.mPitcherRatings.DatabaseAuxiliaryMainRowIndex::WriteInt(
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
    if (mPlayer->mScene->mBackend->mSettings) {
        LimitSavedStamina();
        if (cFESettings::Get()->IsFranchise())
            mStamina = mPlayer->GetPitcherRating(PITCHATTRIB_CURRENT_STAMINA_NL);
        else
            mStamina = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    }
    RefreshStaminaFraction();
}

// The hook before the pitching update reads the new flag is empty in retail.
void cPlayerPitcher::OnPitchingChanged()
{
}

// The short names of the roles on the pitching staff, in ePitcherRole's order. Nothing reads them.
extern const char* const gPitcherRoleNames[] = { "SP", "MRP", "LRP", "SU", "CP", "NON PITCHER" };

// Marks the pitcher as pitching, or not, and rolls how well they are throwing today: the more
// stamina they have, the likelier sharp is and the less likely off.
void cPlayerPitcher::SetPitching(int pitching)
{
    mIsPitching = pitching;
    OnPitchingChanged();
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
        cBackend* game = mPlayer->mScene->mBackend;
        side = game->GetTeamIndex(side);
        mEntryLead = game->mGame.mState->GetTeam(side)->GetRuns();
        mEntryLead -= game->mGame.mState->GetTeam(cBackend::GetOtherSide(side))->GetRuns();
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

// Saves the reference player's identifier when another player is supplied.
void cPlayerPitcher::SetReferencePlayer(const cPlayer* player)
{
    mInt50 = player ? player->mInt704 : 0;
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
    gAttributeBoost.mActive = false;
    float rated = mPlayer->GetPitcherRating(PITCHATTRIB_STAMINA);
    gAttributeBoost.mActive = true;
    int left = (int)(rated * mStaminaFraction + 0.5f);
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    team->mPlayers.mPitcherRatings.DatabaseAuxiliaryMainRowIndex::WriteInt(
        PITCHATTRIB_CURRENT_STAMINA_NL, (unsigned char)mPlayer->mByte70C, left);
}

// Saves the mound visit boost and marks it active before logging the event.
void cPlayerPitcher::SetMoundVisitBoost(float boost)
{
    mMoundVisitBoost = boost;
    mFlag44_1 = 1;
    mPlayer->TracePlayerEvent("Mound Visit Boost:", 32);
}

// Whether the player is one of their team's pitchers.
bool cPlayerPitcher::HasPitchProfile() const
{
    return mRoleOrNone != PITCHERROLE_NONE;
}

// Finds a pitcher in their team's lists: starters, then middle and long relief, then the setup man
// and the closer. One in none of the lists keeps role.
static inline int FindRole(cInGameTeam* team, int player, int role)
{
    if (team->IsStarter(player))
        role = PITCHERROLE_STARTER;
    else if (team->IsMiddleReliever(player))
        role = PITCHERROLE_MIDDLE_RELIEF;
    else if (team->IsLongReliever(player))
        role = PITCHERROLE_LONG_RELIEF;
    else if (team->IsSetupMan(player))
        role = PITCHERROLE_SETUP;
    else if (team->IsCloser(player))
        role = PITCHERROLE_CLOSER;
    return role;
}

// The part the pitcher plays on their team's staff, or none. Outside a game, and on the umpires'
// side, there are no lists and everybody starts.
int cPlayerPitcher::GetRole(int none)
{
    if (mPlayer->mInt708 == 2 || !mPlayer->mInt704 || mPlayer->mScene->mMode != 0)
        return PITCHERROLE_STARTER;
    return FindRole(mPlayer->mScene->mBackend->mGame.mState->GetTeam(mPlayer->mInt708),
                    mPlayer->mInt704, none);
}

// Saves the inning the pitcher comes in.
void cPlayerPitcher::StartEntry()
{
    mEntryInning = mPlayer->mScene->mBackend->mGame.mState->mState.mInning;
    mInt38 = 0;
    // FAKEMATCH: nothing reads it; for the register of the 0 above.
    int unused = mEntryInning > mEntryLead ? mEntryInning : mEntryLead;
}

// Advances the counter and consumes the second flag if set.
void cPlayerPitcher::AdvanceCounter38()
{
    ++mInt38;
    if (mFlag44_1)
        mFlag44_1 = 0;
}

// The warm-up pitches each role needs, from the starters to the closer.
static const int kWarmUpPitches[] = { 20, 12, 15, 10, 7 };

// A role's place among the pitchers, a starter's for anybody else.
static inline int GetRoleIndex(int role)
{
    int index = 0;
    if (role >= PITCHERROLE_STARTER && role <= PITCHERROLE_CLOSER)
        index = role - PITCHERROLE_STARTER;
    return index;
}

// Counts pitches the pitcher has thrown without facing a batter. On the mound they stop counting
// once the pitcher is warm. In the bullpen they go on: a user's pitcher kept throwing past the
// grace period tires, unless the pitches are free. Back in the dugout the pitcher cools off.
void cPlayerPitcher::WarmUp(int pitches, int free)
{
    int needed = kWarmUpPitches[GetRoleIndex(mRole)];
    int slot = mPlayer->mSlot;
    float scale = 2.0f;
    float grace = mPlayer->BlendTuningValues(TUNING_BULLPEN_FATIGUE_GRACE_PERIOD, 0.0f, 10.0f);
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
    int needed = kWarmUpPitches[GetRoleIndex(mRole)];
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
    return mPlayer->IsLeftHandedPitcher() != 1;
}
