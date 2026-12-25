// The sounds of the crowd in the stands: the noise that never stops, the reactions to the plays, and
// what the people there do meanwhile. It also decides when the hecklers and the chants are heard. The
// file's name is ours.
#include "common/audio/crowd.h"

#include "common/ai/scenes/scene.h"
#include "gamelib/gamelib.h"
#include "common/audio/tpevents.h"

#include <stdlib.h>

void LoadUnk802B9098(const char* path);
void ReleaseUnk802B90EC();

// The files of the crowd database.
const char* gCrowdNewBatterPath = "NEWBATER.CSV";
const char* gCrowdLookingStrikePath = "LKSTRIKE.CSV";
const char* gCrowdSwingingStrikePath = "SWNGSTRK.CSV";
const char* gCrowdLookingStrikeoutPath = "LKSTRIKO.CSV";
const char* gCrowdSwingingStrikeoutPath = "SWNGSTKO.CSV";
const char* gCrowdBallPath = "BALL.CSV";
const char* gCrowdWalkPath = "WALK.CSV";
const char* gCrowdFoulContactPath = "FOULCONT.CSV";
const char* gCrowdHitContactPath = "HITCONT.CSV";
const char* gCrowdForceOutPath = "FORCEOUT.CSV";
const char* gCrowdCatchOutPath = "CATCHOUT.CSV";
const char* gCrowdLandFairPath = "LANDFAIR.CSV";
const char* gCrowdLandFoulPath = "LANDFOUL.CSV";
const char* gCrowdRunScoredPath = "RUNSCORD.CSV";
const char* gCrowdHitResultPath = "HITRESLT.CSV";
const char* gCrowdHomeRunPath = "HOMERUN.CSV";
const char* gCrowdStealPath = "STEAL.CSV";
const char* gCrowdHitByPitchPath = "HTBYPICH.CSV";
const char* gCrowdHecklesPath = "HECKEVNT.CSV";
const char* gCrowdGeneralHecklesPath = "HECKGEN.CSV";
const char* gCrowdChantsPath = "CHANTS.CSV";
const char* gCrowdDatabasePath = "AUDIO/CROWDDB/AUDIOCSV.BIG";

// The debug menu's switches. Nothing changes the last two.
bool gEnableCrowd = true;
bool gRollChants = true;
bool gRollHeckles = true;

int gCrowdAnimation = CROWD_ANIM_IDLE;
cTPScene* gCrowdScenes[2] = {0, 0};
int gCrowdAnimationFrames = 0;
int gLastCrowdStrength = CROWD_LOW;
int gLastCrowdKind = CROWD_NO_EVENT;
int gLastCrowdScene = -1;
int gForcedCrowdAnimation = 0;

CrowdSounds* gCrowdSounds = 0;
bool gCrowdSoundsReady = false;

// The tables start empty: no reaction to any play, and no shouts.
CrowdSounds::CrowdSounds()
{
    mEnabled = false;
    mState = AUDIO_STATE_NONE;
    mFadeDelay = 6;
    mLoaded = false;
    mNoiseSlot = -1;
    mGameStartSlot = -1;
    mIntensity = 0;
    mTension = 0;
    mBaseIntensity = 300;
    mFullCountSlot = -1;
    mKeepExcited = false;
    mRollChants = true;
    mRollHeckles = true;
    mNoiseMode = -1;
    for (int mode = 0; mode < NUM_AUDIO_MODES; ++mode) {
        mModeStates[mode] = AUDIO_STATE_NONE;
        mPlayers[mode] = 0;
    }

    mBall.Clear();
    mLookingStrike.Clear();
    mSwingingStrike.Clear();
    mNewBatter.Clear();
    mWalk.Clear();
    mLookingStrikeout.Clear();
    mSwingingStrikeout.Clear();
    mCatchOut.Clear();
    mLandFair.Clear();
    mLandFoul.Clear();
    mHitContact.Clear();
    mFoulContact.Clear();
    mRunScored.Clear();
    mForceOut.Clear();
    mHitResult.Clear();
    mHomeRun.Clear();
    mSteal.Clear();
    mHitByPitch.Clear();

    for (int i = 0; i < NUM_CROWD_HECKLES; ++i) {
        mHeckles.mShouts[i].mEvent = -1;
        mHeckles.mShouts[i].mMaxLead = 0;
        mHeckles.mShouts[i].mMinLead = 0;
        mHeckles.mShouts[i].mMaxIntensity = 0;
        mHeckles.mShouts[i].mMinIntensity = 0;
        mHeckles.mShouts[i].mChance = 0;
    }
    for (int i = 0; i < NUM_CROWD_GENERAL_HECKLES; ++i) {
        mGeneralHeckles.mShouts[i].mEvent = -1;
        mGeneralHeckles.mShouts[i].mMaxLead = 0;
        mGeneralHeckles.mShouts[i].mMinLead = 0;
        mGeneralHeckles.mShouts[i].mMaxIntensity = 0;
        mGeneralHeckles.mShouts[i].mMinIntensity = 0;
        mGeneralHeckles.mShouts[i].mChance = 0;
    }
    for (int i = 0; i < NUM_CROWD_CHANTS; ++i) {
        mChants.mShouts[i].mEvent = -1;
        mChants.mShouts[i].mMaxLead = 0;
        mChants.mShouts[i].mMinLead = 0;
        mChants.mShouts[i].mMaxIntensity = 0;
        mChants.mShouts[i].mMinIntensity = 0;
        mChants.mShouts[i].mChance = 0;
    }
}

// The crowd is made when it is first asked for.
CrowdSounds* CrowdSounds::Get()
{
    if (!gCrowdSounds) {
        gCrowdSounds = new ((cMemHeap*)0) CrowdSounds;
    }
    return gCrowdSounds;
}

// Nothing to let go of.
CrowdSounds::~CrowdSounds()
{
}

// Loads the crowd database.
void CrowdSounds::Start()
{
    CrowdDatabaseReader reader;
    LoadUnk802B9098(gCrowdDatabasePath);
    reader.LoadCountTable(mBall, gCrowdBallPath, 1, 3, 0, 2);
    reader.LoadCountTable(mLookingStrike, gCrowdLookingStrikePath, 0, 3, 1, 2);
    reader.LoadCountTable(mSwingingStrike, gCrowdSwingingStrikePath, 0, 3, 1, 2);
    reader.LoadRunnersTable(mWalk, gCrowdWalkPath);
    reader.LoadRunnersTable(mNewBatter, gCrowdNewBatterPath);
    reader.LoadStrikeoutTable(mLookingStrikeout, gCrowdLookingStrikeoutPath, 1, 3);
    reader.LoadStrikeoutTable(mSwingingStrikeout, gCrowdSwingingStrikeoutPath, 1, 3);
    reader.LoadCatchOutTable(mCatchOut, gCrowdCatchOutPath, 1, 3);
    reader.LoadLandFairTable(mLandFair, gCrowdLandFairPath);
    reader.LoadLandFoulTable(mLandFoul, gCrowdLandFoulPath);
    reader.LoadHitContactTable(mHitContact, gCrowdHitContactPath);
    reader.LoadFoulContactTable(mFoulContact, gCrowdFoulContactPath);
    reader.LoadRunScoredTable(mRunScored, gCrowdRunScoredPath);
    reader.LoadForceOutTable(mForceOut, gCrowdForceOutPath, 1, 3);
    reader.LoadHitResultTable(mHitResult, gCrowdHitResultPath, 1, 3);
    reader.LoadHomeRunTable(mHomeRun, gCrowdHomeRunPath, 1, 4);
    reader.LoadFlagTable(mSteal, gCrowdStealPath);
    reader.LoadFlagTable(mHitByPitch, gCrowdHitByPitchPath);
    reader.LoadChants(mChants, gCrowdChantsPath);
    reader.LoadGeneralHeckles(mGeneralHeckles, gCrowdGeneralHecklesPath);
    reader.LoadHeckles(mHeckles, gCrowdHecklesPath);
    ReleaseUnk802B90EC();
}

// Brings the crowd back to its everyday state.
bool CrowdSounds::Load()
{
    mLoaded = true;
    mFadeDelay = 6;
    StopFullCount();
    StopAnimation();
    StopKeepExcited();
    gLastCrowdStrength = CROWD_LOW;
    gLastCrowdKind = CROWD_NO_EVENT;
    if (mBaseIntensity > mIntensity) {
        mIntensity = mBaseIntensity;
    }
    Set_gIntensity(mBaseIntensity);
    return mLoaded;
}

// Leaves every mode and frees the crowd.
void CrowdSounds::Destroy()
{
    if (gCrowdSoundsReady == true) {
        for (int mode = 0; mode < NUM_AUDIO_MODES; ++mode) {
            LeaveMode(mode);
        }
    }
    Unload();
    if (gCrowdSounds) {
        delete gCrowdSounds;
        gCrowdSounds = 0;
    }
}

// Gets the crowd ready for a part of the game.
int CrowdSounds::EnterMode(int mode)
{
    if (!mEnabled) {
        mModeStates[mode] = AUDIO_STATE_OFF;
    } else if (mModeStates[mode] < 0) {
        if (mLoaded == true || Load() == true) {
            if (CreatePlayer(mode) == true) {
                mModeStates[mode] = AUDIO_STATE_LOADED;
                UpdateReady();
            }
        } else {
            mModeStates[mode] = AUDIO_STATE_FAILED;
        }
    }
    return ToReportedState(mModeStates[mode]);
}

// Lets go of what the part of the game needed.
void CrowdSounds::LeaveMode(int mode)
{
    mModeStates[mode] = AUDIO_STATE_NONE;
    for (int i = 0; i < 2; ++i) {
        if (gCrowdScenes[i]) {
            gCrowdScenes[i] = 0;
        }
    }
    gLastCrowdScene = -1;
    DestroyPlayer(mode);
    UpdateReady();
}

// Brings the intensity down again, a little every few frames, and ends what the people do in time.
void CrowdSounds::Update()
{
    if (gCrowdSoundsReady == true) {
        if (mKeepExcited) {
            UpdateExcitement();
        } else if (mFadeDelay > 0) {
            --mFadeDelay;
            if (mFadeDelay == 0) {
                if (mIntensity > mBaseIntensity) {
                    mIntensity -= 2;
                    if (mIntensity < mBaseIntensity) {
                        mIntensity = mBaseIntensity;
                    }
                    if (mIntensity < 0) {
                        mIntensity = 0;
                    }
                    Set_gIntensity(mIntensity);
                }
                mFadeDelay = 6;
            }
        }
        if (gForcedCrowdAnimation) {
            gCrowdAnimation = gForcedCrowdAnimation - 1;
            for (int i = 0; i <= gLastCrowdScene; ++i) {
                if (gCrowdScenes[i]) {
                    gCrowdScenes[i]->mCrowd->SetAnimation(gCrowdAnimation);
                }
            }
            gCrowdAnimationFrames = 10;
        } else if (gCrowdAnimationFrames > 0) {
            --gCrowdAnimationFrames;
            if (gCrowdAnimationFrames == 0) {
                StopAnimation();
            }
        }
    }
}

// Starts the noise of the crowd, and in a ballpark the sound of the start of the game.
void CrowdSounds::StartNoise(int mode)
{
    if (gCrowdSoundsReady == true) {
        if (mNoiseSlot < 0) {
            SetTension(0.0f);
            if (mode == AUDIOMODE_BASEBALL || mode == AUDIOMODE_CREATE_BALLPARK) {
                if (mGameStartSlot < 0) {
                    mGameStartSlot = SoundBankManager::Get()->Play(SOUND_game_start, 0, 0, 0, 0);
                }
            }
            mNoiseSlot = SoundBankManager::Get()->Play(SOUND_crowds, 0, 0, 0, 0);
        }
        mNoiseMode = mode;
    }
}

// The crowd has to be loaded again before it is heard.
void CrowdSounds::Unload()
{
    mLoaded = false;
    UpdateReady();
}

// Unloads and loads the crowd.
void CrowdSounds::Reload(int mode)
{
    Unload();
    if (Load() == true) {
        UpdateReady();
    }
}

// Stops the noise of the crowd, and the sound of the start of the game if asked.
void CrowdSounds::StopNoise(bool stopGameStart)
{
    if (gCrowdSoundsReady == true) {
        if (mNoiseSlot >= 0) {
            SoundBankManager::Get()->StopEvent(SOUND_crowds, mNoiseSlot, 0, 0, 0, 0);
            Set_gCrowdstream_on_or_off(1);
            mNoiseSlot = -1;
        }
        if (stopGameStart && mGameStartSlot >= 0) {
            SoundBankManager::Get()->StopEvent(SOUND_game_start, mGameStartSlot, 0, 0, 0, 0);
            mGameStartSlot = -1;
        }
    }
}

// Makes the crowd louder, never softer. The intensity is a part of 1.
void CrowdSounds::RaiseIntensity(float intensity)
{
    if (gCrowdSoundsReady == true && intensity >= 0.0f && intensity <= 1.0f) {
        int value = (int)(intensity * 1000.0f);
        if (value > mIntensity) {
            mIntensity = value;
            Set_gIntensity(value);
            mFadeDelay = 6;
        }
    }
}

// Sets the intensity that the crowd goes back to, and the present one if asked.
void CrowdSounds::SetIntensity(float intensity, bool apply)
{
    if (gCrowdSoundsReady == true) {
        mBaseIntensity = (int)(intensity * 1000.0f);
        if (apply) {
            mIntensity = mBaseIntensity;
            Set_gIntensity(mIntensity);
        }
    }
}

// Sets how tense the crowd is, a part of 1.
void CrowdSounds::SetTension(float tension)
{
    if (gCrowdSoundsReady == true && tension >= 0.0f && tension <= 1.0f) {
        mTension = (int)(tension * 1000.0f);
        Set_gTension(mTension);
    }
}

// The crowd can be heard while a mode uses it, once its data and the list of sound events are loaded.
void CrowdSounds::UpdateReady()
{
    mState = AUDIO_STATE_NONE;
    for (int mode = 0; mode < NUM_AUDIO_MODES; ++mode) {
        if (mModeStates[mode] >= 0) {
            mState = AUDIO_STATE_PARTIAL;
            break;
        }
    }
    gCrowdSoundsReady = mEnabled == true && mLoaded == true && mState >= 0
        && SoundBankManager::Get()->AreInterfacesRegistered() == true;
}

// The crowd reacts. The anticipation of where a ball comes down lasts longer the farther it goes.
void CrowdSounds::React(int kind, int strength, unsigned int flightTicks)
{
    if (gCrowdSoundsReady == true) {
        if (kind != CROWD_ANTICIPATION) {
            SoundBankManager::Get()->Play(gCrowdKinds[kind].mSound, strength, 0, 0, 0);
            Animate(kind, strength);
        } else {
            unsigned int parm = flightTicks;
            if (parm > 600) {
                parm = 600;
            }
            if (flightTicks == 0) {
                parm = 300;
            }
            SoundBankManager::Get()->Play(SOUND_anticipation, parm, 0, 0, 0);
        }
        gLastCrowdKind = kind;
        gLastCrowdStrength = strength;
    }
}

// The people in the stands do what goes with a reaction.
void CrowdSounds::Animate(int kind, int strength)
{
    int animation = gCrowdKinds[kind].mAnimation;
    if (animation) {
        if (animation == CROWD_ANIM_CHEER && kind != CROWD_CHEER_SHORT_APPLAUSE && strength == CROWD_HIGH) {
            animation = CROWD_ANIM_CHEER_HIGH;
        }
        if (CanAnimate(animation)) {
            SetAnimation(animation, gCrowdKinds[kind].mSeconds[strength]);
        }
    }
}

// The people in the stands do something for a time.
void CrowdSounds::SetAnimation(int animation, int seconds)
{
    for (int i = 0; i <= gLastCrowdScene; ++i) {
        if (gCrowdScenes[i]) {
            gCrowdScenes[i]->mCrowd->SetAnimation(animation);
        }
    }
    gCrowdAnimation = animation;
    gCrowdAnimationFrames = seconds * 60;
}

// The people in the stands sit down.
void CrowdSounds::StopAnimation()
{
    for (int i = 0; i <= gLastCrowdScene; ++i) {
        gCrowdScenes[i]->mCrowd->SetAnimation(CROWD_ANIM_IDLE);
    }
    gCrowdAnimation = CROWD_ANIM_IDLE;
    gCrowdAnimationFrames = 0;
}

// Whether the people in the stands can go from what they are doing to something else. They don't calm
// down before their time is up.
bool CrowdSounds::CanAnimate(int animation)
{
    bool can = false;
    switch (animation) {
    case CROWD_ANIM_IDLE:
        break;
    case CROWD_ANIM_CHEER_HIGH:
        if (gCrowdAnimation == CROWD_ANIM_CHEER_HIGH || gCrowdAnimation == CROWD_ANIM_IDLE
            || gCrowdAnimation == CROWD_ANIM_CHEER || gCrowdAnimation == CROWD_ANIM_APPLAUD) {
            can = true;
        }
        break;
    case CROWD_ANIM_CHEER:
        if (gCrowdAnimation == CROWD_ANIM_CHEER || gCrowdAnimation == CROWD_ANIM_IDLE
            || gCrowdAnimation == CROWD_ANIM_APPLAUD) {
            can = true;
        }
        break;
    case CROWD_ANIM_APPLAUD:
        if (gCrowdAnimation == CROWD_ANIM_APPLAUD || gCrowdAnimation == CROWD_ANIM_IDLE) {
            can = true;
        }
        break;
    }
    return can;
}

// The object that makes the crowd react in a mode.
CrowdPlayer* CrowdSounds::GetPlayer(int mode)
{
    return mPlayers[mode];
}

// Makes the object for a mode. Only the modes with a ballpark have one.
bool CrowdSounds::CreatePlayer(int mode)
{
    bool created = true;
    if (mode >= 0 && mode < NUM_AUDIO_MODES) {
        if (!mPlayers[mode]) {
            switch (mode) {
            case AUDIOMODE_FE:
            case AUDIOMODE_BMG:
            case AUDIOMODE_SPLITSCREENDERBY:
            case AUDIOMODE_FE_TITLE:
                break;
            case AUDIOMODE_BASEBALL:
            case AUDIOMODE_CREATE_BALLPARK:
                mPlayers[mode] = new ((cMemHeap*)0) BaseballCrowd;
                if (!mPlayers[mode]) {
                    created = false;
                }
                break;
            }
        }
    } else {
        created = false;
    }
    return created;
}

// Frees the object of a mode, and stops the noise.
void CrowdSounds::DestroyPlayer(int mode)
{
    if (mPlayers[mode]) {
        StopNoise(true);
        delete mPlayers[mode];
        mPlayers[mode] = 0;
    }
}

// The crowd claps while the count is full.
void CrowdSounds::StartFullCount(int parm)
{
    if (mFullCountSlot == -1) {
        mFullCountSlot = SoundBankManager::Get()->Play(SOUND_full_count, parm, 0, 0, 0);
        SetAnimation(CROWD_ANIM_APPLAUD, 6 * 60 * 60 * 1000);
    }
}

// The clapping ends.
void CrowdSounds::StopFullCount()
{
    if (mFullCountSlot > -1) {
        SoundBankManager::Get()->StopEvent(SOUND_full_count, mFullCountSlot, 0, 0, 0, 0);
        StopAnimation();
    }
    mFullCountSlot = -1;
}

// The intensity stays up after a cheer.
void CrowdSounds::KeepExcited()
{
    mKeepExcited = true;
}

// The intensity can go down again.
void CrowdSounds::StopKeepExcited()
{
    mKeepExcited = false;
    gLastCrowdStrength = CROWD_LOW;
    gLastCrowdKind = CROWD_NO_EVENT;
}

// Keeps the intensity up while the last reaction was a cheer. Any other reaction ends it.
void CrowdSounds::UpdateExcitement()
{
    switch (gLastCrowdKind) {
    case CROWD_CHEER_APPLAUSE:
    case CROWD_CHEER_SHORT_APPLAUSE:
    case CROWD_CHEER:
        switch (gLastCrowdStrength) {
        case CROWD_LOW:
            RaiseIntensity(0.65f);
            break;
        case CROWD_MED:
            RaiseIntensity(0.7f);
            break;
        case CROWD_HIGH:
            RaiseIntensity(0.75f);
            break;
        }
        break;
    case CROWD_OH_BOO:
    case CROWD_OH_CHEER:
    case CROWD_OH_APPLAUSE:
    case CROWD_OH:
    case CROWD_BOO:
    case CROWD_ANGRY:
        mKeepExcited = false;
        break;
    }
}

// Adds a scene whose stands show the crowd, and tells its place in the list.
int CrowdSounds::AddScene(cTPScene* scene)
{
    int index = -1;
    for (int i = 0; i < 2; ++i) {
        if (!gCrowdScenes[i]) {
            gCrowdScenes[i] = scene;
            index = i;
            if (gLastCrowdScene < i) {
                gLastCrowdScene = i;
            }
            break;
        }
    }
    return index;
}

// Takes a scene out of the list.
void CrowdSounds::RemoveScene(int index)
{
    if (gCrowdScenes[index]) {
        gCrowdScenes[index] = 0;
        for (int i = 0; i < 2; ++i) {
            if (gCrowdScenes[i]) {
                gLastCrowdScene = i;
            }
        }
    }
}

// Changes how full the ballpark sounds.
void CrowdSounds::SetCrowdLevel(int crowdLevel)
{
    if (gCrowdSoundsReady == true) {
        if (SoundBankManager::Get()->GetCommonCrowdLevel() != crowdLevel) {
            if (mNoiseSlot >= 0) {
                CrowdSounds::Get()->StopNoise(true);
            }
            SoundBankManager::Get()->LoadBankForCrowd(bnk_common_crowd, crowdLevel);
            CrowdSounds::Get()->StartNoise(mNoiseMode);
        }
    }
}

// Starts or stops the noise as the debug menu says.
void CrowdSounds::UpdateEnabled()
{
    if (gCrowdSoundsReady == true) {
        if (gEnableCrowd) {
            CrowdSounds::Get()->StartNoise(mNoiseMode);
        } else {
            CrowdSounds::Get()->StopNoise(false);
        }
    }
}

// Whether the hecklers shout at something that happened. The table is read up to the first line for the
// event that fits the lead and the intensity, and its chance decides.
bool CrowdSounds::ChooseHeckle(int event, int lead, float intensity)
{
    bool found = false;
    bool shout = false;
    int chance = 0;
    for (int i = 0; i < NUM_CROWD_HECKLES; ++i) {
        if (event == mHeckles.mShouts[i].mEvent && lead >= mHeckles.mShouts[i].mMinLead
            && lead <= mHeckles.mShouts[i].mMaxLead
            && intensity >= (unsigned int)mHeckles.mShouts[i].mMinIntensity
            && intensity <= (unsigned int)mHeckles.mShouts[i].mMaxIntensity) {
            chance = mHeckles.mShouts[i].mChance;
            found = true;
            break;
        }
    }
    if (found == true && (!mRollHeckles || !gRollHeckles || rand() % 100 <= chance)) {
        shout = true;
    }
    return shout;
}

// Whether the hecklers shout, by a chance in percent.
bool CrowdSounds::RollHeckle(int chance)
{
    bool shout = false;
    if (!mRollHeckles || !gRollHeckles || rand() % 100 <= chance) {
        shout = true;
    }
    return shout;
}

// Whether the hecklers shout with no special reason.
bool CrowdSounds::ChooseGeneralHeckle(int event, int lead, float intensity)
{
    bool found = false;
    bool shout = false;
    int chance = 0;
    for (int i = 0; i < NUM_CROWD_GENERAL_HECKLES; ++i) {
        if (event == mGeneralHeckles.mShouts[i].mEvent && lead >= mGeneralHeckles.mShouts[i].mMinLead
            && lead <= mGeneralHeckles.mShouts[i].mMaxLead
            && intensity >= (unsigned int)mGeneralHeckles.mShouts[i].mMinIntensity
            && intensity <= (unsigned int)mGeneralHeckles.mShouts[i].mMaxIntensity) {
            chance = mGeneralHeckles.mShouts[i].mChance;
            found = true;
            break;
        }
    }
    if (found == true && (!mRollHeckles || !gRollHeckles || rand() % 100 <= chance)) {
        shout = true;
    }
    return shout;
}

// Whether the crowd starts a chant.
bool CrowdSounds::ChooseChant(int event, int lead, float intensity)
{
    bool found = false;
    bool shout = false;
    int chance = 0;
    for (int i = 0; i < NUM_CROWD_CHANTS; ++i) {
        if (event == mChants.mShouts[i].mEvent && lead >= mChants.mShouts[i].mMinLead
            && lead <= mChants.mShouts[i].mMaxLead
            && intensity >= (unsigned int)mChants.mShouts[i].mMinIntensity
            && intensity <= (unsigned int)mChants.mShouts[i].mMaxIntensity) {
            chance = mChants.mShouts[i].mChance;
            found = true;
            break;
        }
    }
    if (found == true && (!mRollChants || !gRollChants || rand() % 100 <= chance)) {
        shout = true;
    }
    return shout;
}
