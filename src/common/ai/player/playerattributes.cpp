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
#include "common/ai/runner/runattrib.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/spline.h"

extern const float lbl_8061DC50;
extern "C" cBallTunables* lbl_8068BF0C;

extern "C" void fn_801BA4AC(cUmpireAI* umpire);
extern "C" float fn_80088EA4(DatabaseCountedRecords* pitches);
extern "C" float fn_80088E74(DatabaseCountedRecords* pitches);
extern int lbl_80620308;
extern float lbl_8062030C;
extern float lbl_80620310;
extern float lbl_80620314;
extern "C" void fn_801C2DEC(cBatterAI* batter, int force);

// The squared distance between a and b on the ground (x and z).
static inline float FlatDistanceSquared(const COORD3& a, const COORD3& b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

static inline float Abs(float value)
{
    return fabs(value);
}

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
    float speed = Length(mScene->mBall->Unk80189618(0.0f));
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
float cBattingRatings::GetBunting(cScene* scene, int team)
{
    float bunting = 0.0f;
    if (lbl_80620308) {
        bunting = lbl_80620314;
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
float cBattingRatings::GetPower(int hand, cScene* scene, int team, int onPaper)
{
    float power = 0.0f;
    if (lbl_80620308)
        power = lbl_8062030C;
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
        familiarity = fn_80088EA4(scene->mBackend->mConditions->mPitchLog);
        familiarity = CLAMP(familiarity, 1.0f, 1.25f);
        power *= familiarity;
    }
    power = CLAMP(power, 0.0f, 1.0f);
    return power;
}

// The player's contact hitting against a pitcher of one hand, 0 to 1.
float cBattingRatings::GetContact(int hand, cScene* scene, int team, int onPaper)
{
    float contact = 0.0f;
    if (lbl_80620308)
        contact = lbl_80620310;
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
        familiarity = fn_80088EA4(scene->mBackend->mConditions->mPitchLog);
        familiarity = CLAMP(familiarity, 1.0f, 1.25f);
        contact *= familiarity;
    }
    contact = CLAMP(contact, 0.0f, 1.0f);
    return contact;
}

// The chance out of 100 that the player chases a pitch of the group off the plate.
int cBattingRatings::GetChaseChance(int hand, cScene* scene, int group)
{
    float rest = 1.0f - fn_80088E74(scene->mBackend->mConditions->mPitchLog);
    return (int)(mRecords[hand].mChase[group] * rest);
}

// The chance out of 100 that the player takes a pitch of the group in the zone.
int cBattingRatings::GetTakeChance(int hand, cScene* scene, int group)
{
    float rest = 1.0f - fn_80088E74(scene->mBackend->mConditions->mPitchLog);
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

// Maps a raw rating to a value for the last three approach settings.
int Unk8024F59C(int rating)
{
    if (rating <= 15) {
        if (rating < 0)
            rating = 0;
    } else {
        rating = 15;
    }
    return lbl_8061D51C[rating];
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
    return lbl_8061D4DC[rating];
}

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
    mPlayer->mScene->mUnk700->mUnk3A4->mUnkE0.Unk801D865C();
    if (mPlayer->mScene->mUnk700->mUnk3A4->mUnkE0.mUnk18 != 0) {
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
    manager->mUnk3A4->mUnkE0.Unk801D865C();
    if (droppedStrike)
        fn_801C2DEC(manager->mUnk3A4, 1);
    if ((misplay == MISPLAY_WILD_PITCH && manager->mRunnerAI->HasStealStarted() == 1)
        || manager->mUnk3A4->mUnkE0.mUnk18 == 1
        || manager->mFielderAI->GetTrackedFielderSlot() == mPlayer->mInt460) {
        Unk8024FAE0(misplay);
        return;
    }
    for (int i = 0; i < 4; i++) {
        cPlayer* runner = mPlayer->mScene->GetPlayer(i + 9);
        if (runner != 0) {
            int outs = runner->mScene->mBackend->mGame.mState->mState.GetOuts();
            int comingOuts = runner->mScene->mUnk700->mUnk3A4->mUnkE0.mUnk34;
            if (droppedStrike && outs + comingOuts > 1) {
                cPlayerPart58C& part = *runner;
                part.SetRunningFlag(0);
                mRunners[i].Watch(runner, part.Unk8035E318());
            } else {
                mRunners[i].Watch(runner, runner->mTargetBase);
            }
            if (droppedStrike)
                manager->mUnk3A4->mUnkE0.mUnk38 = 1;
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
    mPlayer->mScene->mUnk700->mUnk3A4->mUnkE0.Unk801D865C();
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
    cScene* scene = player->mScene;
    int errors = 1;
    if (scene && scene->mBackend->mSettings && !scene->mBackend->mSettings->mFieldingErrors)
        errors = 0;
    if (errors == 1) {
        scene->mUnk700->mUnk3A4->mUnkE0.RecordRunnerDestination(mRunner, mBaseReached);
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
    mFloat64 = 0.0f;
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
    return GetThrowSpeed(lbl_8061DC50, distance, speed);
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
        base = speed - lbl_8068BF0C->mLowRangeThrowSpeed;
        base *= 17.6f;
    }
    base = MAX(base, lbl_8068BF0C->GetMinThrowSpeed() * 17.6f);
    float result = base;
    result += (lbl_8068BF0C->mLowRangeThrowSpeed + lbl_8068BF0C->mHighRangeThrowSpeed) * strength * 17.6f;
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
        fn_801BA4AC(player->mScene->mUnk700->mUmpireAI);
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
        float heading = ((cPlayerNode618*)mOwner->mNodes618[0])->GetHeading();
        float towardFirst = -1.5707964f;
        float turn = GetAngleApart(towardFirst, heading);
        COORD3 direction = Normalize(
            HeadingToDirection(((cPlayerNode618*)mOwner->mNodes618[0])->GetHeading()));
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
