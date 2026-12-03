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

extern float lbl_8061D674[4];
extern float lbl_8061D684[4];
extern float lbl_8061D7D8[4];
extern float lbl_8061D7E8[4];
extern "C" void fn_801BA4AC(cUmpireAI* umpire);

// Reads one of the two rating tables for the caller's selected band.
float cPlayer::GetRatingBandValue(int band, int selector)
{
    if (selector == 1) {
        GetRatingThresholdTuning();
        return lbl_8061D674[band];
    }
    GetRatingThresholdTuning();
    return lbl_8061D684[band];
}

// Inverts the player's decision for the indexed situation.
bool cPlayer::Unk8024E194(int index)
{
    return !Unk8024E1B8(index);
}

// Reads the rating scale used by the throw meter.
float cPlayer::GetThrowRatingScale()
{
    float rating = cPlayerRunnerWatch::mFloat60;
    int band = GetThrowRatingBand(rating);
    GetThrowRatingTuning();
    float scale = lbl_8061D7E8[band];
    return scale;
}

// Selects one of four scale bands from a normalized throw rating.
int cPlayer::GetThrowRatingBand(float rating)
{
    float percent = rating * 100.0f;
    for (int band = 0; band <= 2; ++band) {
        GetThrowRatingTuning();
        float threshold = lbl_8061D7D8[band];
        if (!(percent >= threshold))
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

void cRunnerWatch::Unk8024FC94()
{
    int i;
    cWatchedRunner* runner = mRunners;
    for (i = 0; i < 4; i++, runner++)
        if (runner->mState == 2)
            break;
    if (i < 4) {
        runner->Unk8024FE4C(mActive);
        Reset();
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
    mFloat5C = mOwner->GetNormalized(15);
    mFloat60 = mOwner->GetNormalized(14);
    mFloat68 = mOwner->GetNormalized(16);
    mFloat6C = mOwner->GetNormalized(17);
}

void cPlayerRunnerWatch::Reset()
{
    cRunnerWatch::Reset();
    mFloat5C = 0.0f;
    SetFloat74(0.0f);
    mFloat60 = 0.0f;
    mFloat68 = 0.0f;
    mFloat6C = 0.0f;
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
    float ordinaryWindow = 0.2f;
    float animationWindow = 0.4f;
    float window = ordinaryWindow;
    if (IsAnimationCode13(mOwner, 0))
        window = animationWindow;
    return mOwner->mScene->mFrameCount * (1.0f / 60.0f) - mFloat74 < window;
}

// Remembers the selected slot for the next fifth of a second.
void cPlayerRunnerWatch::SetTimedSlot(int slot)
{
    float duration = 0.2f;
    mInt88 = 0;
    mInt84 = slot;
    mFloat80 = duration + mOwner->mScene->mFrameCount * (1.0f / 60.0f);
}

// Opens the half-second window for a selection with no slot.
void cPlayerRunnerWatch::StartEmptySlotWindow()
{
    float duration = 0.5f;
    mInt84 = -1;
    mInt88 = 1;
    mFloat80 = duration + mOwner->mScene->mFrameCount * (1.0f / 60.0f);
}

// Returns the current timed slot, or -1 once its window expires.
int cPlayerRunnerWatch::GetTimedSlot()
{
    if (mOwner->mScene->mFrameCount * (1.0f / 60.0f) < mFloat80 && mInt84 != -1)
        return mInt84;
    return -1;
}

// Tests whether the window opened with no slot is still active.
bool cPlayerRunnerWatch::HasEmptySlotWindow()
{
    if (mOwner->mScene->mFrameCount * (1.0f / 60.0f) < mFloat80 && mInt88 == 1)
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
        mFloatA0 = mOwner->mScene->mFrameCount * (1.0f / 60.0f);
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
