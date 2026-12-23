// playerattributes.cpp: the player object's second file (player.h).
// File: EA's path string "/mvp2004/source/common/ai/player/playerattributes.cpp" (asserts'
// __FILE__), between player.cpp and playerinjuries.cpp in path order (docs/filemap.md). Built
// inside player_all.cpp. Its __FILE__ references run from 0x8024DF00 to 0x8024E94C. Its end is
// open: the code after 0x8024E94C, up to the injuries file's first reference (0x80250B84), is
// kept here, as player.cpp keeps cPlayerActor, until a reference places it.
#include "common/ai/player/player.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/balltuning.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/spline.h"

extern cBallTunables* gBallTuning;

extern bool gOverrideBatterAttributes;
extern float gOverriddenPower;
extern float gOverriddenContact;
extern float gOverriddenBuntingAbility;

// The turn from one heading to another, in radians, from -pi to pi.
static inline float GetTurnBetween(float from, float to)
{
    float turn = AngleBetween(to, from);
    turn = turn > 3.1415927f ? 3.1415927f : turn < -3.1415927f ? -3.1415927f : turn;
    return turn;
}

// How far apart two headings are, in radians.
static inline float GetAngleApart(float from, float to)
{
    return Abs(GetTurnBetween(from, to));
}

// Rolls the band a fielder of a rating band reacts like this time.
int cPlayer::RollReactionBand(int band)
{
    float low = 0.0f;
    float high = 0.0f;
#line 111 "/mvp2004/source/common/ai/player/playerattributes.cpp"
    float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    const float* chances = GetRatingThresholdTuning()->GetOdds(band);
    for (int i = 0; i < 4; i++) {
        float odds = chances[i];
        high += odds;
        if (roll >= low && roll < high)
            return i;
        low = high;
    }
    return 3;
}

// The band a fielder's rating is in, 0 for the worst.
int cPlayer::GetReactionBand(float percent)
{
    for (int band = 0; band <= 2; ++band) {
        float limit = GetRatingThresholdTuning()->GetBandLimits()[band];
        if (percent < limit)
            return band;
    }
    return 3;
}

// How long a fielder of a band waits before moving, in seconds.
float cPlayer::GetRatingBandValue(int band, int selector)
{
    if (selector == 1)
        return GetRatingThresholdTuning()->GetAlternateDelays()[band];
    return GetRatingThresholdTuning()->GetDelays()[band];
}

// Rolls how long this fielder waits before moving to a batted ball: a better one waits less, and a
// slow ball makes anyone better.
float cPlayer::RollReactionDelay(const cBallReaction* reaction)
{
    float rating = mFielding;
    rating *= 100.0f;
    if (reaction->mPassingBall == 1)
        rating += GetRatingThresholdTuning()->GetPassingBallBonus();
    if (reaction->mSlowBall == 1)
        rating += GetRatingThresholdTuning()->GetSlowBallBonus();
    if (reaction->mFastBall == 1)
        rating += GetRatingThresholdTuning()->GetFastBallBonus();
    float delay = GetRatingBandValue(RollReactionBand(GetReactionBand(rating)),
                                     reaction->mAlternate);
    return delay;
}

// Rolls whether the ball glances off the glove of a fielder about to catch it.
bool cPlayer::RollCatchTip(int catchKind)
{
    return !RollCleanCatch(catchKind);
}

// Rolls whether the fielder holds on to the ball. Slow balls and games without fielding errors
// never beat them.
bool cPlayer::RollCleanCatch(int catchKind)
{
    if (!mScene || (mScene->mBackend->mSettings && !mScene->mBackend->mSettings->mFieldingErrors))
        return true;
    float speed = Length(mScene->mBall->GetVelocityAfter(0.0f));
    const float slowest = 352.0f;
    if (speed < slowest)
        return true;

    float fielding = mFielding;
    int band = GetFieldingBand(fielding);
    bool easy = mFlag71C_4000 && !mScene->mBackend->mSettings->IsMode2();
    float chance = 0.0f;
    if (easy)
        chance = GetAttributeBlendTuning()->GetEasyTipChance(band, catchKind);
    else
        chance = GetAttributeBlendTuning()->GetTipChance(band, catchKind);
    float scale = BlendControlTuningValues(TUNING_CPU_CATCH_ERRORS, TUNING_USER_CATCH_ERRORS, 0.0f,
                                           2.0f);
    chance *= scale;
    chance = CLAMP(chance, 0.0f, 100.0f);
#line 276
    float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    return roll > chance;
}

// The band a fielding rating of 0 to 1 is in for misplays and dives, 0 for the worst.
int cPlayer::GetFieldingBand(float fielding)
{
    float percent = fielding * 100.0f;
    for (int band = 0; band <= 2; ++band) {
        float limit = GetAttributeBlendTuning()->GetBandLimits()[band];
        if (percent < limit)
            return band;
    }
    return 3;
}

// Rolls a chance that falls from 95 percent for the worst fielder to 50 for the best.
bool cPlayer::Unk8024E468()
{
    const float low = 0.5f;
    const float high = 0.95f;
    float clumsiness = 1.0f - mFielding;
    float chance = Interpolate(low, clumsiness, high);
#line 313
    return mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance;
}

// Rolls whether the fielder bobbles a ball hit to them.
bool cPlayer::RollBobble()
{
    if (!mScene || (mScene->mBackend->mSettings && !mScene->mBackend->mSettings->mFieldingErrors))
        return false;
    float fielding = mFielding;
    int band = GetFieldingBand(fielding);
    float chance = GetAttributeBlendTuning()->GetBobbleChance(band);
    float scale = BlendControlTuningValues(TUNING_CPU_CATCH_ERRORS, TUNING_USER_CATCH_ERRORS, 0.0f,
                                           2.0f);
    chance *= scale;
    chance = CLAMP(chance, 0.0f, 100.0f);
#line 348
    return mScene->RandomFloat(100.0f, __FILE__, __LINE__) < chance;
}

// Rolls whether the fielder drops a ball hit to them.
bool cPlayer::RollDrop()
{
    if (!mScene || (mScene->mBackend->mSettings && !mScene->mBackend->mSettings->mFieldingErrors))
        return false;
    float fielding = mFielding;
    int band = GetFieldingBand(fielding);
    float chance = GetAttributeBlendTuning()->GetDropChance(band);
    float scale = BlendControlTuningValues(TUNING_CPU_CATCH_ERRORS, TUNING_USER_CATCH_ERRORS, 0.0f,
                                           2.0f);
    chance *= scale;
    chance = CLAMP(chance, 0.0f, 100.0f);
#line 383
    return mScene->RandomFloat(100.0f, __FILE__, __LINE__) < chance;
}

// Reads the rating scale used by the throw meter.
float cPlayer::GetThrowRatingScale()
{
    float rating = mThrowStrength;
    int band = GetThrowRatingBand(rating);
    float scale = GetThrowRatingTuning()->GetScales()[band];
    return scale;
}

// Selects one of four scale bands from a normalized throw rating.
int cPlayer::GetThrowRatingBand(float rating)
{
    float percent = rating * 100.0f;
    for (int band = 0; band <= 2; ++band) {
        float limit = GetThrowRatingTuning()->GetBandLimits()[band];
        if (percent < limit)
            return band;
    }
    return 3;
}

// Rolls whether the pitcher throws over to hold a runner; a better pickoff rating does it more.
bool cPlayer::RollPickoff(int)
{
    float pickoff = mPickoff;
    int band = GetPickoffBand(pickoff);
    float chance = GetPitchingAdjustmentTuning()->GetPickoffChances()[band];
#line 455
    float roll = mScene->RandomFloat(100.0f, __FILE__, __LINE__);
    return chance > roll;
}

// The band a pickoff rating of 0 to 1 is in, 0 for the worst.
int cPlayer::GetPickoffBand(float pickoff)
{
    float percent = pickoff * 100.0f;
    for (int band = 0; band <= 2; ++band) {
        float limit = GetPitchingAdjustmentTuning()->GetBandLimits()[band];
        if (percent < limit)
            return band;
    }
    return 3;
}

cBattingRatings::cBattingRatings(cPlayer* player) : mPlayer(player)
{
    Reset();
}

void cBattingRatings::Reset()
{
    mBunting = 0.0f;
    mPlateDiscipline = 0.0f;
    mRecords[0].Reset();
    mRecords[1].Reset();
}

// Refreshes both records and the two additional cached rating values.
void cBattingRatings::RefreshRatings()
{
    RefreshHand(0);
    RefreshHand(1);
    mBunting = mPlayer->GetNormalized(12);
    mPlateDiscipline = mPlayer->GetNormalized(19);
}

// Reads the player's ratings against pitchers of one hand from the roster.
void cBattingRatings::RefreshHand(int hand)
{
    int split = 1;
    if (hand == 1)
        split = 0;
    cInGameTeam* team = &mPlayer->mScene->mBackend->mGame.mState->mTeams[mPlayer->mInt708];
    int batter = (unsigned char)mPlayer->mByte70C;
    mRecords[hand].mHitChances.mLeftField = team->GetHandRating(LRATTRIB_LF_PCT, batter, split) * 0.01f;
    mRecords[hand].mHitChances.mCenterField = team->GetHandRating(LRATTRIB_CF_PCT, batter, split) * 0.01f;
    mRecords[hand].mHitChances.mRightField = team->GetHandRating(LRATTRIB_RF_PCT, batter, split) * 0.01f;
    mRecords[hand].mHitChances.mHomeRun = team->GetHandRating(LRATTRIB_HR_PCT, batter, split) * 0.01f;
    mRecords[hand].mHitChances.mFlyBall = team->GetHandRating(LRATTRIB_FB_PCT, batter, split) * 0.01f;
    mRecords[hand].mHitChances.mLineDrive = team->GetHandRating(LRATTRIB_LD_PCT, batter, split) * 0.01f;
    mRecords[hand].mHitChances.mGroundBall = team->GetHandRating(LRATTRIB_GB_PCT, batter, split) * 0.01f;
    mRecords[hand].mPower = mPlayer->GetBatterNormalized(LRATTRIB_POWER, split);
    mRecords[hand].mContact = mPlayer->GetBatterNormalized(LRATTRIB_CONTACT, split);
    mRecords[hand].mChase[0] = Unk8024F5CC(team->GetHandRating(LRATTRIB_CHASEFB, batter, split));
    mRecords[hand].mChase[1] = Unk8024F5CC(team->GetHandRating(LRATTRIB_CHASEHARDBREAK, batter, split));
    mRecords[hand].mChase[2] = Unk8024F5CC(team->GetHandRating(LRATTRIB_CHASESLOWBREAK, batter, split));
    mRecords[hand].mTake[0] = Unk8024F5CC(team->GetHandRating(LRATTRIB_TAKEFB, batter, split));
    mRecords[hand].mTake[1] = Unk8024F5CC(team->GetHandRating(LRATTRIB_TAKESLOWBREAK, batter, split));
    mRecords[hand].mTake[2] = Unk8024F5CC(team->GetHandRating(LRATTRIB_TAKEHARDBREAK, batter, split));
    mRecords[hand].mMiss[0] = Unk8024F59C(team->GetHandRating(LRATTRIB_MISSFB, batter, split));
    mRecords[hand].mMiss[1] = Unk8024F59C(team->GetHandRating(LRATTRIB_MISSSLOWBREAK, batter, split));
    mRecords[hand].mMiss[2] = Unk8024F59C(team->GetHandRating(LRATTRIB_MISSHARDBREAK, batter, split));
}

// How well the player bunts, 0 to 1, with the bunting slider for whoever controls the team.
float cBattingRatings::GetBunting(cTPScene* scene, int team)
{
    float bunting = 0.0f;
    if (gOverrideBatterAttributes) {
        bunting = gOverriddenBuntingAbility;
    } else {
        bunting = mBunting;
        float tuning;
        if (scene->GetControllerSlot(team) == -1)
            tuning = mPlayer->GetTuningBlend(TUNING_CPU_BUNTING_ABILITY);
        else
            tuning = mPlayer->GetTuningBlend(TUNING_BUNTING_ABILITY);
        tuning = Interpolate(0.8f, tuning, 1.2f);
        bunting *= tuning;
    }
    bunting = CLAMP(bunting, 0.0f, 1.0f);
    return bunting;
}

// The player's power against a pitcher of one hand, 0 to 1.
float cBattingRatings::GetPower(int hand, cTPScene* scene, int team, int onPaper)
{
    float power = 0.0f;
    if (gOverrideBatterAttributes)
        power = gOverriddenPower;
    else
        power = mRecords[hand].mPower;
    float familiarity = 1.0f;
    if (!onPaper) {
        float tuning;
        if (scene->GetControllerSlot(team) == -1) {
            tuning = mPlayer->GetTuningBlend(TUNING_CPU_POWER);
            const float bonus[4] = { 0.0f, 0.0f, 0.05f, 0.1f };
            tuning += bonus[mPlayer->GetDifficulty()];
        } else {
            tuning = mPlayer->GetTuningBlend(TUNING_POWER);
        }
        tuning = Interpolate(0.8f, tuning, 1.2f);
        power *= tuning;
        familiarity = scene->mBackend->mConditions->mPitchLog->GetPitchRepetitionFactor();
        familiarity = CLAMP(familiarity, 1.0f, 1.25f);
        power *= familiarity;
    }
    power = CLAMP(power, 0.0f, 1.0f);
    return power;
}

// The player's contact hitting against a pitcher of one hand, 0 to 1.
float cBattingRatings::GetContact(int hand, cTPScene* scene, int team, int onPaper)
{
    float contact = 0.0f;
    if (gOverrideBatterAttributes)
        contact = gOverriddenContact;
    else
        contact = mRecords[hand].mContact;
    float familiarity = 1.0f;
    if (!onPaper) {
        float tuning;
        if (scene->GetControllerSlot(team) == -1) {
            tuning = mPlayer->GetTuningBlend(TUNING_CPU_CONTACT);
            const float bonus[4] = { 0.0f, 0.0f, 0.05f, 0.1f };
            tuning += bonus[mPlayer->GetDifficulty()];
        } else {
            tuning = mPlayer->GetTuningBlend(TUNING_CONTACT);
        }
        tuning = Interpolate(0.8f, tuning, 1.2f);
        contact *= tuning;
        contact = CLAMP(contact, 0.0f, 1.0f);
        familiarity = scene->mBackend->mConditions->mPitchLog->GetPitchRepetitionFactor();
        familiarity = CLAMP(familiarity, 1.0f, 1.25f);
        contact *= familiarity;
    }
    contact = CLAMP(contact, 0.0f, 1.0f);
    return contact;
}

// The chance out of 100 that the player chases a pitch of the group off the plate.
int cBattingRatings::GetChaseChance(int hand, cTPScene* scene, int group)
{
    float rest = 1.0f - scene->mBackend->mConditions->mPitchLog->GetPitchRepetition();
    return (int)(mRecords[hand].mChase[group] * rest);
}

// The chance out of 100 that the player takes a pitch of the group in the zone.
int cBattingRatings::GetTakeChance(int hand, cTPScene* scene, int group)
{
    float rest = 1.0f - scene->mBackend->mConditions->mPitchLog->GetPitchRepetition();
    return (int)(mRecords[hand].mTake[group] * rest);
}

// Groups pitches for the batter response and pitcher selection tables.
int GetPitchGroup(int pitch)
{
    int group = 0;
    switch (pitch) {
    case 1:
    case 2:
    case 3:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        group = 2;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        group = 1;
        break;
    case 8:
    case 9:
    case 15:
        group = 0;
        break;
    case 0:
    case 16:
        break;
    }
    return group;
}

// What the settings of a batter's approach are worth at each of the 16 levels of a rating.
int gUnk8061D4DC[] = {
    5, 10, 13, 16, 19, 22, 25, 28, 31, 34, 37, 40, 45, 50, 55, 60
};
int gUnk8061D51C[] = {
    2, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 35, 40, 45, 50
};

// Maps a raw rating to a value for the last three approach settings.
int Unk8024F59C(int rating)
{
    if (rating <= 15) {
        if (rating < 0)
            rating = 0;
    } else {
        rating = 15;
    }
    return gUnk8061D51C[rating];
}

// Maps a raw rating to a value for the preceding six approach settings.
int Unk8024F5CC(int rating)
{
    if (rating <= 15) {
        if (rating < 0)
            rating = 0;
    } else {
        rating = 15;
    }
    return gUnk8061D4DC[rating];
}

// The settings of the classes in player.h, in the order of the records player.cpp makes of them.
float cPlayerFieldingTuning::sUnkD55C = 1.0f;
float cPlayerFieldingTuning::sUnkD560 = 5.0f;
float cPlayerFieldingTuning::sUnkD564 = 6.0f;
float cPlayerFieldingTuning::sUnkD568 = 10.0f;
float cPlayerFieldingTuning::sUnkD56C = 12.0f;
float cPlayerFieldingTuning::sUnkD570 = 0.2f;
float cPlayerFieldingTuning::sAssistTimeScale = 1.0f;
float cPlayerFieldingTuning::sUnkD578 = 70.0f;
float cPlayerFieldingTuning::sUnkD57C = 8.0f;
float cPlayerFieldingTuning::sUnkD580 = 3.0f;
float cPlayerFieldingTuning::sUnkD584 = 10.0f;
float cPlayerFieldingTuning::sUnkD588 = 0.7071f;
float cPlayerFieldingTuning::sUnkD58C = 6.5f;
float cPlayerFieldingTuning::sUnkD590 = 12.0f;
float cPlayerFieldingTuning::sUnkD594 = 5.0f;
float cPlayerFieldingTuning::sUnkD598 = 10.0f;
float cPlayerFieldingTuning::sUnkD59C = 12.0f;
float cPlayerFieldingTuning::sUnkD5A0 = 8.0f;
float cPlayerFieldingTuning::sUnkD5A4 = 10.0f;
float cPlayerFieldingTuning::sUnkD5A8 = 0.1f;
float cPlayerFieldingTuning::sUnkD5AC = 30.0f;
float cPlayerFieldingTuning::sStickAimCosine = 0.7071f;
float cPlayerFieldingTuning::sUnkD5B4 = 0.5f;
float cPlayerFieldingTuning::sPlayTimeLimit = 20.0f;
float cPlayerFieldingTuning::sUnkD5BC = 2.0f;
float cPlayerFieldingTuning::sUnkD5C0 = 4.0f;
float cPlayerFieldingTuning::sUnkD5C4 = 1.5f;
float cPlayerFieldingTuning::sUnkD5C8 = 1.0f;
float cPlayerFieldingTuning::sUnkD5CC = 2.0f;
float cPlayerFieldingTuning::sUnkD5D0 = 60.0f;
float cPlayerFieldingTuning::sUnkD5D4 = 210.0f;
float cPlayerFieldingTuning::sUnkD5D8 = 4.3f;
float cPlayerFieldingTuning::sUnkD5DC = 90.0f;
float cPlayerFieldingTuning::sUnkD5E0 = 230.0f;
float cPlayerFieldingTuning::sUnkD5E4 = 4.3f;
float cPlayerFieldingTuning::sUnkD5E8 = 30.0f;
float cPlayerFieldingTuning::sUnkD5EC = 150.0f;
float cPlayerFieldingTuning::sUnkD5F0 = 100.0f;
float cPlayerFieldingTuning::sRelayFeet = 130.0f;

float cPlayerModelScaleTuning::sReferenceSizeFeet = 5.75f;

const char* cThrowMeterTunables::sClassName = "Throw_Meter";
float cThrowMeterTunables::sUnkD600 = 0.35f;
float cThrowMeterTunables::sUnkD604 = 0.9f;
float cThrowMeterTunables::sUnkD608 = 0.2f;
float cThrowMeterTunables::sUnkD60C = 1.0f;
float cThrowMeterTunables::sUnkD610 = 0.6f;
float cThrowMeterTunables::sUnkD614 = 0.0f;
float cThrowMeterTunables::sUnkD618 = 0.0f;
float cThrowMeterTunables::sUnkD61C = 4.0f;
float cThrowMeterTunables::sUnkD620 = 4.0f;
float cThrowMeterTunables::sUnkD624 = 13.5f;
float cThrowMeterTunables::sUnkD628 = 0.0f;
float cThrowMeterTunables::sUnkD62C = 11.0f;
float cThrowMeterTunables::sHighestMeter = 1.2f;

float cPlayerRatingThresholdTuning::sOdds[4][4] = {
    { 70.0f, 20.0f, 10.0f, 0.0f },
    { 20.0f, 60.0f, 20.0f, 0.0f },
    { 10.0f, 20.0f, 60.0f, 10.0f },
    { 0.0f, 20.0f, 50.0f, 30.0f }
};
float cPlayerRatingThresholdTuning::sAlternateDelays[] = { 0.2f, 0.15f, 0.1f, 0.05f };
float cPlayerRatingThresholdTuning::sDelays[] = { 0.2f, 0.15f, 0.1f, 0.05f };
float cPlayerRatingThresholdTuning::sBandLimits[] = { 59.0f, 79.0f, 89.0f, 100.0f };
float cPlayerRatingThresholdTuning::sPassingBallBonus = 0.0f;
float cPlayerRatingThresholdTuning::sSlowBallBonus = 5.0f;
float cPlayerRatingThresholdTuning::sFastBallBonus = 0.0f;

float cPlayerAttributeBlendTuning::sBandLimits[] = { 49.0f, 69.0f, 89.0f, 100.0f };
float cPlayerAttributeBlendTuning::sTipChances[4][5] = {
    { 0.3591f, 0.72675f, 2.85f, 6.0515f, 40.375f },
    { 0.0855f, 0.171f, 1.2065f, 2.4225f, 20.14f },
    { 0.0342f, 0.072675f, 0.95f, 1.7765f, 17.1f },
    { 0.012825f, 0.029925f, 0.57f, 1.2065f, 12.065f }
};
float cPlayerAttributeBlendTuning::sEasyTipChances[4][5] = {
    { 0.3591f, 0.72675f, 2.85f, 6.0515f, 12.825f },
    { 0.0855f, 0.171f, 1.2065f, 2.4225f, 6.46f },
    { 0.0342f, 0.072675f, 0.95f, 1.7765f, 4.75f },
    { 0.012825f, 0.029925f, 0.57f, 1.2065f, 4.0375f }
};
float cPlayerAttributeBlendTuning::sMisplayChances[4][2] = {
    { 2.0f, 4.0f },
    { 1.6f, 3.2f },
    { 1.2f, 2.4f },
    { 0.8f, 1.6f }
};
float cPlayerAttributeBlendTuning::sDiveChances[] = { 30.0f, 45.0f, 60.0f, 75.0f };

float cPlayerTuningUnkCCF0::sUnkD790 = 1.0f;
float cPlayerTuningUnkCCF0::sUnkD794 = 0.2f;
float cPlayerTuningUnkCCF0::sUnkD798 = 0.3f;
float cPlayerTuningUnkCCF0::sUnkD79C = 0.11f;
float cPlayerTuningUnkCCF0::sUnkD7A0 = 0.1f;
float cPlayerTuningUnkCCF0::sUnkD7A4 = 0.2f;
float cPlayerTuningUnkCCF0::sUnkD7A8[] = { 39.0f, 69.0f, 89.0f, 100.0f };
float cPlayerTuningUnkCCF0::sUnkD7B8[] = { 0.08f, 0.09f, 0.1f, 0.11f };
float cPlayerTuningUnkCCF0::sUnkD7C8[] = { 100.0f, 95.0f, 90.0f, 85.0f };

float cPlayerThrowRatingTuning::sBandLimits[] = { 59.0f, 74.0f, 88.0f, 100.0f };
float cPlayerThrowRatingTuning::sScales[] = { 0.82f, 0.88f, 0.94f, 1.0f };

float cPlayerTuningUnkCCF8::sBandLimits[] = { 39.0f, 69.0f, 89.0f, 100.0f };
float cPlayerTuningUnkCCF8::sPickoffChances[] = { 25.0f, 30.0f, 35.0f, 40.0f };

float cPlayerInjuryTuning::sMajorChance = 30.0f;
float cPlayerInjuryTuning::sLongAbsenceChance = 40.0f;
int cPlayerInjuryTuning::sMinDays[] = {
    1, 1, 1, 2, 10, 10, 5, 5, 10, 3, 3, 7, 10, 1, 3, 1, 1, 7, 7, 7, 1, 3, 1, 1, 3, 40, 40, 10, 10,
    14, 14, 14, 21, 21, 21, 21, 14, 30, 21, 1, 15, 60, 30, 30, 40, 50, 50, 50, 40, 0
};
int cPlayerInjuryTuning::sMaxDays[] = {
    1, 15, 15, 15, 20, 20, 10, 10, 15, 14, 14, 10, 15, 3, 14, 14, 3, 15, 15, 15, 15, 15, 15, 4, 7,
    60, 60, 21, 21, 20, 20, 20, 28, 40, 40, 28, 20, 60, 40, 28, 30, 100, 50, 50, 60, 100, 100, 80,
    60, 0
};
int cPlayerInjuryTuning::sLongMinDays[] = {
    1, 15, 15, 15, 20, 20, 10, 10, 15, 14, 14, 10, 15, 3, 14, 14, 3, 15, 15, 15, 15, 15, 15, 2, 7,
    365, 365, 22, 22, 21, 21, 21, 29, 29, 29, 29, 21, 61, 60, 29, 31, 61, 51, 51, 51, 61, 61, 61,
    61, 0
};
int cPlayerInjuryTuning::sLongMaxDays[] = {
    1, 15, 15, 15, 20, 20, 10, 10, 15, 14, 14, 10, 15, 3, 14, 14, 3, 15, 15, 15, 15, 15, 15, 5, 7,
    365, 365, 35, 35, 28, 28, 28, 40, 40, 40, 40, 28, 120, 365, 65, 60, 365, 70, 70, 70, 365, 365,
    365, 365, 0
};
float cPlayerInjuryTuning::sWeights[] = {
    0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 0.0f
};
float cPlayerInjuryTuning::sBaseRunning = 0.25f;
float cPlayerInjuryTuning::sFeetFirstSliding = 0.25f;
float cPlayerInjuryTuning::sHeadFirstSliding = 0.25f;
float cPlayerInjuryTuning::sDoublePlayThrow = 5.0f;
float cPlayerInjuryTuning::sPitcherStamina = 2.0f;
float cPlayerInjuryTuning::sPitcherThrow = 0.01f;
float cPlayerInjuryTuning::sComebackerHead = 50.0f;
float cPlayerInjuryTuning::sComebackerBody = 7.0f;
float cPlayerInjuryTuning::sComebackerLimbs = 5.0f;
float cPlayerInjuryTuning::sDiveCatch = 1.0f;
float cPlayerInjuryTuning::sNearWall = 0.0f;
float cPlayerInjuryTuning::sNearDugout = 0.1f;
float cPlayerInjuryTuning::sHomeTag = 5.0f;
float cPlayerInjuryTuning::sWallCatch = 1.0f;
float cPlayerInjuryTuning::sHitByPitch = 3.0f;
float cPlayerInjuryTuning::sBrawl = 10.0f;
float cPlayerInjuryTuning::sHitByFoulBall = 1.5f;

float gUnk8061DC4C = 1.0f; // nothing reads it
float gLowestThrowMeter = 0.0f;

int gForceInjuries = 0; // the debug menu's switch: every injury roll succeeds

// Installs the stock throw-meter tuning record.
cThrowMeterTunables::cThrowMeterTunables() : cTunables(0x4DACE415)
{
}

// Registers the error curve over the normalized throw-meter time and error ranges.
void cThrowMeterTunables::Register()
{
    SetTag("ai");
    AddParsable("splinedata", "Error_Spline", &sThrowErrorSpline, "Time,0,1,Error,0,1");
}

// Allocates a throw-meter record from the game's main heap.
cTunables* cThrowMeterTunables::Create()
{
    return new (gMainHeap) cThrowMeterTunables;
}

// Discards the throw-meter error curve when the game resets its tuning.
void ResetThrowErrorSpline()
{
    sThrowErrorSpline.Clear();
}

// Initializes the shared settings record used by the player setup.
cPlayerTuningUnkCCF0::cPlayerTuningUnkCCF0()
{
}

// Initializes the shared settings consulted by throw-rating queries.
cPlayerThrowRatingTuning::cPlayerThrowRatingTuning()
{
}

// Initializes the shared settings consulted by the pitching adjustment.
cPlayerTuningUnkCCF8::cPlayerTuningUnkCCF8()
{
}

// Initializes the shared player injury settings record.
cPlayerInjuryTuning::cPlayerInjuryTuning()
{
}

cRunnerWatch::cRunnerWatch(cPlayer* player) : mPlayer(player)
{
    for (int i = 0; i < 4; i++)
        mRunners[i].SetWatch(this);
    Reset();
}

void cRunnerWatch::Reset()
{
    mActive = 0;
    for (int i = 0; i < 4; i++)
        mRunners[i].Reset();
}

void cRunnerWatch::Unk8024F810(int active, int unused, int slot, int mode)
{
    if (mActive != 0)
        return;
    mPlayer->mScene->mUnk700->mUnk3A4->mOutcome.RecordBatterTarget();
    if (mPlayer->mScene->mUnk700->mUnk3A4->mOutcome.mRunnerPutOut != 0) {
        Unk8024FAE0(active);
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (i + 9 == slot) {
            cPlayer* runner = mPlayer->mScene->GetPlayer(slot);
            if (mode == 1)
                mRunners[i].Watch(runner, runner->Unk8035E318());
            else
                mRunners[i].Watch(runner, runner->mTargetBase);
            mActive = active;
        } else {
            mRunners[i].Reset();
        }
    }
}

// Starts watching after a misplay by this player. When a steal is under way, the batter's side says
// so or the ball is this player's to field, every live runner is watched to the base they can
// reach. Otherwise each is watched to the base they are going for; on a dropped third strike with
// too many outs for it to count, the runner is stopped and watched from their own base.
void cRunnerWatch::WatchRunners(int misplay, int droppedStrike)
{
    if (mActive != 0)
        return;
    cAIManager* manager = mPlayer->mScene->mUnk700;
    manager->mUnk3A4->mOutcome.RecordBatterTarget();
    if (droppedStrike)
        manager->mUnk3A4->CheckForSacrificeFly(1);
    if ((misplay == MISPLAY_WILD_PITCH && manager->mRunnerAI->HasStealStarted() == 1)
        || manager->mUnk3A4->mOutcome.mRunnerPutOut == 1
        || manager->mFielderAI->GetTrackedFielderSlot() == mPlayer->mInt460) {
        Unk8024FAE0(misplay);
        return;
    }
    for (int i = 0; i < 4; i++) {
        cPlayer* runner = mPlayer->mScene->GetPlayer(i + 9);
        if (runner != 0) {
            int outs = runner->mScene->mBackend->mGame.mState->mState.GetOuts();
            int missedOuts = runner->mScene->mUnk700->mUnk3A4->mOutcome.mMissedOuts;
            if (droppedStrike && outs + missedOuts > 1) {
                cPlayerPart58C& part = *runner;
                part.SetRunningFlag(0);
                mRunners[i].Watch(runner, part.Unk8035E318());
            } else {
                mRunners[i].Watch(runner, runner->mTargetBase);
            }
            if (droppedStrike)
                manager->mUnk3A4->mOutcome.mReachedOnMisplay = 1;
            mActive = misplay;
        } else {
            mRunners[i].Reset();
        }
    }
}

void cRunnerWatch::Unk8024FAE0(int active)
{
    if (mActive != 0)
        return;
    mPlayer->mScene->mUnk700->mUnk3A4->mOutcome.RecordBatterTarget();
    for (int i = 0; i < 4; i++) {
        cPlayer* runner = mPlayer->mScene->GetPlayer(i + 9);
        if (runner != 0 && runner->IsLiveRunner() == 1) {
            cPlayerPart58C& part = *runner;
            if (part.mSafeTime != 0.0f) {
                mRunners[i].Watch(runner, part.mTargetBase);
                mActive = active;
            } else {
                mRunners[i].Watch(runner, part.Unk80255028());
                mActive = active;
            }
        } else {
            mRunners[i].Reset();
        }
    }
}

void cRunnerWatch::Unk8024FBEC(int stopped)
{
    bool active = false;
    for (int i = 0; i < 4; i++)
        active |= mRunners[i].Update(stopped) != 0;
    if (!active)
        mActive = 0;
}

void cRunnerWatch::Unk8024FC74(int unused)
{
    Reset();
}

void cRunnerWatch::Unk8024FC94()
{
    for (int i = 0; i < 4; i++) {
        cWatchedRunner* runner = &mRunners[i];
        if (runner->mState == 2) {
            runner->ChargeMisplay(mActive);
            Reset();
            break;
        }
    }
}

void cWatchedRunner::SetWatch(cRunnerWatch* watch)
{
    mWatch = watch;
}

void cWatchedRunner::Reset()
{
    mState = 0;
    mRunner = 0;
    mBase = -1;
    mBaseReached = -1;
}

void cWatchedRunner::Watch(cPlayer* runner, int base)
{
    if (base > 2)
        return;
    mState = 1;
    mRunner = runner;
    mBase = base;
}

// Follows the runner. They have reached a base once they go for one past the base they were watched
// to, unless a force still waits for them short of it. When the play has stopped, a runner standing
// at the watched base with nowhere further to go, or on foot there, is let go.
int cWatchedRunner::Update(int stopped)
{
    if (mState == 1) {
        cPlayer* runner = mRunner;
        cPlayerPart58C& part = *runner;
        if (part.mFlag04_2) {
            Reset();
        } else {
            int target = part.mTargetBase;
            int force = part.GetForceBase(0);
            if (target > mBase && (force == -1 || force >= target)) {
                Reached(target);
            } else if (stopped == 1) {
                int nearest = runner->GetNearestBase(0);
                int advance = part.Unk80255028();
                if (nearest == mBase) {
                    if (advance == nearest)
                        Reset();
                    else if (IsAnimationCode3_4_7Or16(runner, 0)
                             && !IsAnimationCode14Or19(runner, 0))
                        Reset();
                }
            }
        }
    }
    return mState;
}

void cWatchedRunner::Reached(int base)
{
    mBaseReached = base;
    mState = 2;
}

// Charges whoever let the runner reach a base with an error, a wild pitch or a passed ball, when the
// game plays with fielding errors. It is the watching player, or a teammate the watch names.
void cWatchedRunner::ChargeMisplay(int misplay)
{
    cPlayer* player = mWatch->mPlayer;
    cTPScene* scene = player->mScene;
    int errors = 1;
    if (scene && scene->mBackend->mSettings && !scene->mBackend->mSettings->mFieldingErrors)
        errors = 0;
    if (errors == 1) {
        scene->mUnk700->mUnk3A4->mOutcome.RecordRunnerDestination(mRunner, mBaseReached);
        cPlayer* fielder;
        if (player->mInt94 != -1 && player->mInt94 != player->mInt460)
            fielder = scene->GetLineupPlayer(player->mInt708, player->mInt94);
        else
            fielder = player;
        switch (misplay) {
        case MISPLAY_NONE:
            break;
        case MISPLAY_ERROR:
            fielder->ChargeError(mRunner);
            break;
        case MISPLAY_WILD_PITCH:
            fielder->ChargeWildPitch(mRunner);
            break;
        case MISPLAY_PASSED_BALL:
            fielder->ChargePassedBall(mRunner);
            break;
        }
    }
}

// Refreshes the four ratings used when watching runners.
void cPlayerRunnerWatch::RefreshRunnerRatings()
{
    mThrowAccuracy = mOwner->GetNormalized(15);
    mThrowStrength = mOwner->GetNormalized(14);
    mFielding = mOwner->GetNormalized(16);
    mRange = mOwner->GetNormalized(17);
}

void cPlayerRunnerWatch::Reset()
{
    cRunnerWatch::Reset();
    mThrowAccuracy = 0.0f;
    SetFloat74(0.0f);
    mThrowStrength = 0.0f;
    mFielding = 0.0f;
    mRange = 0.0f;
    mFloatA0 = 0.0f;
    mThrowSpeed = 0.0f;
    mFloat80 = 0.0f;
    mInt9C = -1;
    mInt94 = -1;
    mInt70 = 0;
    mInt78 = 0;
    mInt7C = 0;
    Unk80250244();
    mFloat8C = 0.0f;
}

// Clears the selected slot and the owner's pending run selection.
void cPlayerRunnerWatch::ResetSelection()
{
    Unk80250244();
    mInt94 = -1;
    cRunnerWatch::Reset();
    mInt78 = 0;
    mInt70 = 0;
    SetFloat74(0.0f);
    mOwner->Unk802456C8(0.0f, 0, 0);
    SetUnk9C(4);
    mOwner->mInt730 = -1;
}

// Tests the elapsed time against the window allowed by the current animation.
bool cPlayerRunnerWatch::IsSelectionWindowOpen()
{
    const float ordinaryWindow = 0.2f;
    const float animationWindow = 0.4f;
    float window = ordinaryWindow;
    if (IsAnimationCode13(mOwner, 0) == true)
        window = animationWindow;
    return mOwner->mScene->GetFrameTime() - mFloat74 < window;
}

// Remembers the selected slot for the next fifth of a second.
void cPlayerRunnerWatch::SetTimedSlot(int slot)
{
    const float duration = 0.2f;
    mFloat80 = mOwner->mScene->GetFrameTime() + duration;
    mInt84 = slot;
    mInt88 = 0;
}

// Opens the half-second window for a selection with no slot.
void cPlayerRunnerWatch::StartEmptySlotWindow()
{
    const float duration = 0.5f;
    mFloat80 = mOwner->mScene->GetFrameTime() + duration;
    mInt88 = 1;
    mInt84 = -1;
}

void cPlayerRunnerWatch::Unk80250244()
{
    mInt84 = -1;
    mInt88 = 0;
    mFloat80 = 0.0f;
}

// Returns the current timed slot, or -1 once its window expires.
int cPlayerRunnerWatch::GetTimedSlot()
{
    if (mOwner->mScene->GetFrameTime() < mFloat80 && mInt84 != -1)
        return mInt84;
    return -1;
}

// Tests whether the window opened with no slot is still active.
bool cPlayerRunnerWatch::HasEmptySlotWindow()
{
    if (mOwner->mScene->GetFrameTime() < mFloat80 && mInt88 == 1)
        return true;
    return false;
}

// How fast the player throws over distance with the meter at its highest.
float cPlayerRunnerWatch::GetHardestThrowSpeed(float distance, float speed)
{
    static float sMeter = mOwner->GetThrowMeterTunables()->GetHighestMeter();
    return GetThrowSpeed(sMeter, distance, speed);
}

// The same with the meter at its lowest.
float cPlayerRunnerWatch::GetSoftestThrowSpeed(float distance, float speed)
{
    return GetThrowSpeed(gLowestThrowMeter, distance, speed);
}

// How fast the player throws, in inches a second. meter is how far the throw meter got, distance is
// how far the throw goes in inches, and speed is a speed to build on in miles an hour, which only
// counts above 10. The player's arm and the game's tuning scale the throw, and one of 50 feet or
// more gets all of it but one of 10 feet or less only half.
float cPlayerRunnerWatch::GetThrowSpeed(float meter, float distance, float speed)
{
    float power = meter;
    if (power > mOwner->GetThrowMeterTunables()->GetHighestMeter())
        power = mOwner->GetThrowMeterTunables()->GetHighestMeter();
    float strength = power * mOwner->GetThrowRatingScale();
    if (mOwner->HasNoController() == 1)
        strength *= mOwner->GetCPUFielderThrowPower();
    const float nearest = 120.0f;
    const float farthest = 600.0f;
    const float least = 0.5f;
    const float most = 1.0f;
    float scale = RangePosition(nearest, distance, farthest);
    scale = scale > 1.0f ? 1.0f : scale < 0.0f ? 0.0f : scale;
    scale = Interpolate(least, scale, most);
    float base = 0.0f;
    if (speed > 10.0f) {
        base = speed - gBallTuning->mLowRangeThrowSpeed;
        base *= 17.6f;
    }
    base = MAX(base, gBallTuning->GetMinThrowSpeed() * 17.6f);
    float result = base;
    result += (gBallTuning->mLowRangeThrowSpeed + gBallTuning->mHighRangeThrowSpeed) * strength *
              17.6f;
    int selector = TUNING_USER_THROW_SPEED;
    if (mOwner->HasNoController() == 1)
        selector = TUNING_CPU_THROW_SPEED;
    float tuning = mOwner->GetTuningBlend(selector);
    tuning = Interpolate(0.8f, tuning, 1.2f);
    return result * scale * tuning;
}

// Records when the watch's +0x9C selection changes.
void cPlayerRunnerWatch::SetUnk9C(int value)
{
    if (value != mInt9C) {
        mInt9C = value;
        mFloatA0 = mOwner->mScene->GetFrameTime();
    }
}

// Marks a fielding event on this watch and forwards it to its owner's umpire AI.
void cPlayerRunnerWatch::NotifyFieldingEvent()
{
    cPlayer* player = mOwner;
    mInt98 = 1;
    if (player != 0)
        player->mScene->mUnk700->mUmpireAI->OnFieldingEvent();
}

// Which side of second base the player is on as they turn a double play: 1 on the bag, 2 past it and
// 3 short of it, going by the way they step or, with the ball in hand, by where the ball is. 0 when
// they are not turning one, or are over 6 feet from the bag.
int cPlayerRunnerWatch::GetPivotSide()
{
    float distance = FlatDistanceSquared(kBasePositions[1], mOwner->mPosition);
    const float nearBag = 72.0f * 72.0f;
    if (!(IsAnimationCode32(mOwner, 0) || IsAnimationCode20(mOwner, 0)) || !(distance <= nearBag))
        return 0;
    if (!IsAnimationCode20(mOwner, 0)) {
        float heading = mOwner->mNodes618[0]->GetHeading();
        float towardFirst = -1.5707964f;
        float turn = GetAngleApart(towardFirst, heading);
        COORD3 direction = Normalize(
            HeadingToDirection(mOwner->mNodes618[0]->GetHeading()));
        const float widest = 60.0f * (3.141593f / 180.0f);
        if (!IsAnimationCode20(mOwner, 0) && turn < widest)
            return 1;
        if (direction.z >= 0.0f)
            return 2;
        return 3;
    } else {
        COORD3 ball = mOwner->mScene->mBall->mPosition;
        float offset = ball.z - kBasePositions[1].z;
        const float onBag = 12.0f;
        if (Abs(offset) < onBag)
            return 1;
        return offset < 0.0f ? 3 : 2;
    }
}
