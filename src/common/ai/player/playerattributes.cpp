// playerattributes.cpp: the player object's second file (player.h).
// File: EA's path string "/mvp2004/source/common/ai/player/playerattributes.cpp" (asserts'
// __FILE__), between player.cpp and playerinjuries.cpp in path order (docs/filemap.md). Built
// inside player_all.cpp. Its __FILE__ references run from 0x8024DF00 to 0x8024E94C. Its end is
// open: the code after 0x8024E94C, up to the injuries file's first reference (0x80250B84), is
// kept here, as player.cpp keeps cPlayerActor, until a reference places it.
#include "common/ai/player/player.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/spline.h"

extern const char* lbl_8061D5FC;
extern cSpline lbl_8068CD00;

extern const float lbl_8061DC50;

extern "C" void fn_801BA4AC(cUmpireAI* umpire);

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
    if (!mScene || (mScene->mUnk6F8->mGameOptions && !mScene->mUnk6F8->mGameOptions->mFieldingErrors))
        return true;
    float speed = Length(mScene->mBall->Unk80189618(0.0f));
    const float slowest = 352.0f;
    if (speed < slowest)
        return true;

    float fielding = mFielding;
    int band = GetFieldingBand(fielding);
    bool easy = mFlag71C_4000 && !mScene->mUnk6F8->mGameOptions->IsMode2();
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
    if (!mScene || (mScene->mUnk6F8->mGameOptions && !mScene->mUnk6F8->mGameOptions->mFieldingErrors))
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
    if (!mScene || (mScene->mUnk6F8->mGameOptions && !mScene->mUnk6F8->mGameOptions->mFieldingErrors))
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
bool cPlayer::RollPickoff()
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

cPlayerPartA0C::cPlayerPartA0C(cPlayer* player) : mPlayer(player)
{
    Reset();
}

void cPlayerPartA0C::Reset()
{
    mFloat98 = 0.0f;
    mFloat9C = 0.0f;
    mRecords[0].Reset();
    mRecords[1].Reset();
}

// Refreshes both records and the two additional cached rating values.
void cPlayerPartA0C::RefreshRatings()
{
    Unk8024EBE0(0);
    Unk8024EBE0(1);
    mFloat98 = mPlayer->GetNormalized(12);
    mFloat9C = mPlayer->GetNormalized(19);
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

// Installs the stock throw-meter tuning record.
cThrowMeterTunables::cThrowMeterTunables() : cTunables(0x4DACE415)
{
}

// The shared error curve outlives individual tuning records.
cThrowMeterTunables::~cThrowMeterTunables()
{
}

// Registers the error curve over the normalized throw-meter time and error ranges.
void cThrowMeterTunables::Register()
{
    SetTag("ai");
    AddParsable("splinedata", "Error_Spline", &lbl_8068CD00, "Time,0,1,Error,0,1");
}

// Uses the name the game looks up for the shared throw settings.
const char* cThrowMeterTunables::GetName()
{
    return lbl_8061D5FC;
}

// Identifies records for the throw meter in the tuning list.
unsigned int cThrowMeterTunables::GetTypeId()
{
    return 0x4DACE415;
}

// Allocates a throw-meter record from the game's main heap.
cTunables* cThrowMeterTunables::Create()
{
    return new (gMainHeap) cThrowMeterTunables;
}

// The throw meter has no extra work for this tuning hook.
void cThrowMeterTunables::Slot8()
{
}

// Discards the throw-meter error curve when the game resets its tuning.
void ResetThrowErrorSpline()
{
    lbl_8068CD00.Clear();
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

void cRunnerWatch::Unk8024FAE0(int active)
{
    if (mActive != 0)
        return;
    mPlayer->mScene->mUnk700->mUnk3A4->mUnkE0.Unk801D865C();
    for (int i = 0; i < 4; i++) {
        cPlayer* runner = mPlayer->mScene->GetPlayer(i + 9);
        if (runner != 0 && runner->Unk80254984() == 1) {
            cPlayerPart58C& part = *runner;
            if (part.mFloat08 != 0.0f) {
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

void cRunnerWatch::Unk8024FBEC(int arg)
{
    bool active = false;
    for (int i = 0; i < 4; i++)
        active |= mRunners[i].Unk8024FD38(arg) != 0;
    if (!active)
        mActive = 0;
}

void cRunnerWatch::Unk8024FC74(int unused)
{
    Reset();
}

// Charges whoever let the runner reach a base with an error, a wild pitch or a passed ball, when the
// game plays with fielding errors. It is the watching player, or a teammate the watch names.
void cWatchedRunner::ChargeMisplay(int misplay)
{
    cPlayer* player = mWatch->mPlayer;
    cScene* scene = player->mScene;
    int errors = 1;
    if (scene && scene->mUnk6F8->mGameOptions && !scene->mUnk6F8->mGameOptions->mFieldingErrors)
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

void cWatchedRunner::Reached(int base)
{
    mBaseReached = base;
    mState = 2;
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

void cPlayerRunnerWatch::Unk80250244()
{
    mInt84 = -1;
    mInt88 = 0;
    mFloat80 = 0.0f;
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

// Uses the zero-offset setting for the same calculation as the three-input form.
float cPlayerRunnerWatch::Unk802503B0(float distance, float value)
{
    return Unk802503E8(lbl_8061DC50, distance, value);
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
