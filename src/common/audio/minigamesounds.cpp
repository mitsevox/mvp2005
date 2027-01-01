// The sounds of the home run derby and of the batting, pitching and fielding minigames, and the link
// between a scene and its sounds. The file's name is ours.
#include "common/audio/minigamesounds.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/animationmarkers.h"
#include "common/audio/crowd.h"
#include "common/frontend/ingame/feshowdownscore.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gc/exception/gameloop.h"
#include "common/audio/audio.h"
#include "common/render/scenerender.h"
#include "common/render/stadiumanims.h"

enum
{
    HIGH_SCORE = 4000
};

// The crowd's reactions to a play of the side that it is against.
static const int gOpposingCrowdKinds[NUM_CROWD_KINDS] = {
    CROWD_CHEER_APPLAUSE, // CROWD_OH_BOO
    CROWD_OH,             // CROWD_OH_CHEER
    CROWD_OH,             // CROWD_OH_APPLAUSE
    CROWD_CHEER_APPLAUSE, // CROWD_OH
    CROWD_APPLAUSE,       // CROWD_BOO
    CROWD_OH,             // CROWD_CHEER_APPLAUSE
    CROWD_OH,             // CROWD_CHEER_SHORT_APPLAUSE
    CROWD_OH,             // CROWD_CHEER
    CROWD_OH,             // CROWD_APPLAUSE
    CROWD_ANGRY,
    CROWD_ANTICIPATION,
    CROWD_NO_EVENT,
};

// The crowd of a minigame is for the player who has a controller. When the other side is at bat, it takes
// everything the other way.
int SceneSounds::GetCrowdKind(int scene, int kind)
{
    switch (mMode) {
    case 2:
        return kind;
    case 3:
        return gOpposingCrowdKinds[kind];
    case 4:
    case 6:
    case 7:
    case 8: {
        cBackend* backend = mScenes[scene]->mBackend;
        int controller = backend->mSettings->GetController(0);
        int otherController = backend->mSettings->GetController(1);
        bool battingSide = false;
        if (backend->mGame.mState->mState.mBattingSide) {
            battingSide = true;
        }
        if (controller == -1 && otherController != -1) {
            if (battingSide != true) {
                kind = gOpposingCrowdKinds[kind];
            }
        } else if (battingSide) {
            kind = gOpposingCrowdKinds[kind];
        }
        return kind;
    }
    }
    return kind;
}

// What is done when the time of each cue has come.
DerbySounds::CueInfo DerbySounds::sCues[NUM_CUE_HANDLERS] = {
    { CUE_HIT_REACTION, &DerbySounds::PlayHitReaction },
    { CUE_HIT, &DerbySounds::PlayHit },
    { CUE_STRIKE, &DerbySounds::PlayStrikeReaction },
    { CUE_STRIKEOUT, &DerbySounds::PlayStrikeoutReaction },
    { CUE_START, &DerbySounds::Start }
};

// Starts without scenes.
DerbySounds::DerbySounds(int mode) : SceneSounds(mode)
{
    mReady = false;
    mUnk12C = 0;
    mGames = 0;
    mScenesEntered = 0;
    mStarted = false;
    mMusicOn = false;
    mUnk140 = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        mHitHeard[i] = false;
        mReacted[i] = false;
        mOverWall[i] = false;
        mStruck[i] = false;
        mBallActors[i] = 0;
        mCrowdScenes[i] = -1;
        mStrikes[i] = 0;
        mBalls[i] = 0;
        mHitByPitch[i] = false;
    }
    if (AudioSystem::Get()->IsModeReady(AUDIOMODE_SPLITSCREENDERBY) == true) {
        mReady = true;
    }
}

// Stops the music and the crowd.
DerbySounds::~DerbySounds()
{
    SongPlayer::Get()->Stop(SONG_SOURCE_STREAM);
    CrowdSounds::Get()->StopNoise(true);
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            mScenes[i] = 0;
        }
    }
}

// Listens to another scene. Returns the number to call it by, or -1.
int DerbySounds::AddScene(cTPScene* scene)
{
    int index = -1;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (!mScenes[i]) {
            index = i;
            mScenes[i] = scene;
            mCrowdScenes[i] = CrowdSounds::Get()->AddScene(scene);
            if (mLastScene < index) {
                mLastScene = index;
            }
            break;
        }
    }
    return index;
}

// Stops listening to a scene.
void DerbySounds::RemoveScene(int scene)
{
    if (mScenes[scene]) {
        CrowdSounds::Get()->RemoveScene(mCrowdScenes[scene]);
        mScenes[scene] = 0;
        for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
            if (mScenes[i]) {
                mLastScene = i;
            }
        }
    }
}

// Starts the crowd and the music in half a second.
void DerbySounds::StartLater(int scene)
{
    if (!mStarted) {
        AddCue(CUE_START, 30, scene);
    }
}

// Starts the crowd and the music.
void DerbySounds::Start(int cue)
{
    if (!mStarted) {
        StreamPlayer::Get()->ReopenStreams(AUDIOMODE_SPLITSCREENDERBY);
        float intensity = 0.45f;
        if (mScenes[0]) {
            intensity = mScenes[0]->mUnk700->mEmotions.CalculateBaseIntensity();
        }
        CrowdSounds::Get()->Reload(AUDIOMODE_SPLITSCREENDERBY);
        CrowdSounds::Get()->SetIntensity(intensity, false);
        CrowdSounds::Get()->RaiseIntensity(intensity);
        CrowdSounds::Get()->SetTension(0.0f);
        CrowdSounds::Get()->StartNoise(AUDIOMODE_SPLITSCREENDERBY);
        CrowdSounds::Get()->RaiseIntensity(intensity);
        mStarted = true;
        SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
        mMusicOn = true;
    }
}

// The number of scenes it listens to.
int DerbySounds::CountScenes()
{
    int count = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            ++count;
        }
    }
    return count;
}

// Something has happened in a scene.
void DerbySounds::OnEvent(int scene, int event, cGameEvent* payload, int value)
{
    if (mScenes[scene]) {
        int speed = 0;
        cOverWallEvent* overWall = 0;
        switch (event) {
        case ANIMEVENT_AUDIOTRIGGER:
            OnAudioTrigger(scene, payload);
            break;
        case ANIMEVENT_STARTSWING:
            if (!mScenes[scene]->mUnk700->mUnk3A4->IsBatterKind()) {
                PlayBatSwing(mScenes[scene]);
            }
            break;
        case BALLEVENT_PITCH_RELEASED:
            mBallActors[scene] = mScenes[scene]->mBall;
            speed = (int)mBallActors[scene]->GetPitchSpeed();
            PlayThrow(mScenes[scene], mBallActors[scene], true, speed);
            mHitHeard[scene] = false;
            mReacted[scene] = false;
            mOverWall[scene] = false;
            mStruck[scene] = false;
            break;
        case BALLEVENT_HIT:
            if (!mHitHeard[scene]) {
                AddCue(CUE_HIT, 5, scene);
            }
            if (!mReacted[scene]) {
                AddCue(CUE_HIT_REACTION, 20, scene);
            }
            if (!mUnk12C) {
                cShowdownScore* score =
                        cOverlayManager::sManager->GetShowdownScore(mScenes[scene]);
                if (score && score->GetDistance() > HIGH_SCORE) {
                    mUnk12C = 1;
                }
            }
            break;
        case BALLEVENT_FOUL:
            if (!mHitHeard[scene]) {
                AddCue(CUE_HIT, 5, scene);
            }
            if (!mReacted[scene]) {
                AddCue(CUE_HIT_REACTION, 20, scene);
            }
            break;
        case PLAYEREVENT_CAUGHT:
            OnCatch(scene, payload);
            break;
        case BALLEVENT_STRIKE:
            mStruck[scene] = true;
            ++mStrikes[scene];
            AddCue(CUE_STRIKE, 2, scene);
            break;
        case BALLEVENT_STRIKEOUT:
            mStruck[scene] = true;
            ++mStrikes[scene];
            AddCue(CUE_STRIKEOUT, 2, scene);
            break;
        case BALLEVENT_BALL:
            ++mBalls[scene];
            break;
        case UMPIREEVENT_WALK:
            OnWalk(scene, payload);
            break;
        case BALLEVENT_COLLIDE:
            OnBallCollide(scene);
            break;
        case BALLEVENT_OVER_WALL: {
            overWall = GAME_EVENT(cOverWallEvent, payload, event);
            if (overWall->mRuling == cOverWallEvent::RULING_HOME_RUN) {
                cBallActor* ball = mBallActors[scene];
                float time = ball->mLandingTime - ball->mFlightTime;
                COORD3 landing = ball->GetPositionAfter(time);
                if (landing.x >= 0.0f && landing.z >= 0.0f) {
                    CrowdSounds::React(GetCrowdKind(scene, CROWD_CHEER_APPLAUSE), CROWD_HIGH, 0);
                    OnFairHomeRun();
                }
            } else if (overWall->mRuling == cOverWallEvent::RULING_FOUL) {
                COORD3 position = Scale(mBallActors[scene]->GetPosition(), 1.0f / 12.0f);
                // FAKEMATCH: a test that does nothing, for the registers of the copy above.
                if (position.x < 0.0f) {
                    overWall = 0;
                }
            }
            mOverWall[scene] = true;
            break;
        }
        case BASEBALLEVENT_ENTER_GAME:
            ++mScenesEntered;
            if (mScenesEntered == CountScenes() && !mStarted) {
                StartLater(scene);
            }
            break;
        case PLAYEREVENT_NEW_BATTER:
            mStrikes[scene] = 0;
            mBalls[scene] = 0;
            mHitByPitch[scene] = 0;
            break;
        case BASEBALLEVENT_END_OF_GAME:
            --mScenesEntered;
            break;
        case UMPIREEVENT_SIGNAL:
            OnUmpireSignal(scene, payload);
            break;
        case BASEBALLEVENT_START_OF_PLAY:
        case BASEBALLEVENT_END_OF_PLAY:
            break;
        }
    }
}

// The batter is given first base, by four balls or by a pitch that hits them.
void DerbySounds::OnWalk(int scene, cGameEvent* payload)
{
    cWalkEvent* walk = GAME_EVENT(cWalkEvent, payload, UMPIREEVENT_WALK);
    mHitByPitch[scene] = walk->mHitByPitch;
    ++mBalls[scene];
    if (mBalls[scene] > 4) {
        mBalls[scene] = 4;
    }
    if (mHitByPitch[scene] == true) {
        PlayHitByPitch(mScenes[scene], 90);
    }
}

// An animation has come to the moment of its sound. The umpire's become a signal of theirs.
void DerbySounds::OnAudioTrigger(int scene, cGameEvent* payload)
{
    cAudioTrigger* trigger = (cAudioTrigger*)payload;
    int type = trigger->mTriggerType;
    cUmpire* umpire = (cUmpire*)trigger->mPlayer;
    if (type == AUDIO_TRIGGER_UMPIRE_SAFE || type == AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE
        || type == AUDIO_TRIGGER_UMPIRE_OUT_CLOSE || type == AUDIO_TRIGGER_UMPIRE_BALL
        || type == AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING || type == AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING
        || type == AUDIO_TRIGGER_UMPIRE_WALK) {
        cUmpireSignalEvent event;
        int signal;
        if (type == AUDIO_TRIGGER_UMPIRE_SAFE) {
            signal = UMPIRE_SIGNAL_SAFE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE) {
            signal = UMPIRE_SIGNAL_SAFE_CLOSE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_BALL) {
            signal = UMPIRE_SIGNAL_BALL;
        } else if (type == AUDIO_TRIGGER_UMPIRE_WALK) {
            signal = UMPIRE_SIGNAL_WALK;
        } else {
            signal = UMPIRE_SIGNAL_OUT_CLOSE;
        }
        event.Set(umpire, signal);
        RaiseEvent(&umpire->mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    }
}

// The umpire gives a signal, and calls it out.
void DerbySounds::OnUmpireSignal(int scene, cGameEvent* payload)
{
    cUmpireSignalEvent* event = GAME_EVENT(cUmpireSignalEvent, payload, UMPIREEVENT_SIGNAL);
    int call = -1;
    cUmpire* umpire = event->mUmpire;
    switch (event->mSignal) {
    case UMPIRE_SIGNAL_STRIKE_LOOKING:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mStrikes[scene] == 1) {
                call = UMPIRE_CALL_STRIKE_ONE;
            } else if (mStrikes[scene] == 2) {
                call = UMPIRE_CALL_STRIKE_TWO;
            }
            if (call != -1) {
                PlayUmpireCall(mScenes[scene], umpire, call);
            }
        }
        break;
    case UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_STRIKE_THREE);
        }
        break;
    case UMPIRE_SIGNAL_BALL:
        if (!mHitByPitch[scene] && !mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mBalls[scene] <= 3) {
                call = UMPIRE_CALL_BALL;
            } else if (mBalls[scene] == 4) {
                call = UMPIRE_CALL_BALL_FOUR;
            }
            if (call != -1) {
                PlayUmpireCall(mScenes[scene], umpire, call);
            }
        }
        break;
    case UMPIRE_SIGNAL_WALK:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall() && !mHitByPitch[scene]) {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_BALL_FOUR);
        }
        break;
    case UMPIRE_SIGNAL_OUT_CLOSE:
        if (mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mStrikes[scene] >= *gStrikesForOut) {
                PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_STRIKE_THREE);
            } else if (umpire->GetUmpireIndex()) {
                PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_SWUNG);
            }
        } else if (mStrikes[scene] >= *gStrikesForOut) {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_STRIKE_THREE);
        } else {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_OUT);
        }
        break;
    case UMPIRE_SIGNAL_SAFE:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            switch (umpire->GetNearestBase(0)) {
            case BASE_FIRST:
                call = UMPIRE_CALL_FIRST_BASE;
                break;
            case BASE_SECOND:
                call = UMPIRE_CALL_SECOND_BASE;
                break;
            case BASE_THIRD:
                call = UMPIRE_CALL_THIRD_BASE;
                break;
            case BASE_HOME:
                call = UMPIRE_CALL_HOME_PLATE;
                break;
            }
            PlayUmpireCall(mScenes[scene], umpire, call);
        } else {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_CHECKED);
        }
        break;
    case UMPIRE_SIGNAL_SAFE_CLOSE:
        switch (umpire->GetNearestBase(0)) {
        case BASE_FIRST:
            call = UMPIRE_CALL_FIRST_BASE;
            break;
        case BASE_SECOND:
            call = UMPIRE_CALL_SECOND_BASE;
            break;
        case BASE_THIRD:
            call = UMPIRE_CALL_THIRD_BASE;
            break;
        case BASE_HOME:
            call = UMPIRE_CALL_HOME_PLATE;
            break;
        }
        PlayUmpireCall(mScenes[scene], umpire, call);
        break;
    case UMPIRE_SIGNAL_CHECK_SWING_SWUNG:
        PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_SWUNG);
        break;
    case UMPIRE_SIGNAL_CHECK_SWING_CHECKED:
        PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_CHECKED);
        break;
    case UMPIRE_SIGNAL_FOUL_LEFT:
    case UMPIRE_SIGNAL_FOUL_RIGHT:
        break;
    }
}

// Someone catches the ball. The crowd is sorry when it is the catcher, after a strike.
void DerbySounds::OnCatch(int scene, cGameEvent* payload)
{
    cCaughtEvent* event = GAME_EVENT(cCaughtEvent, payload, PLAYEREVENT_CAUGHT);
    cPlayer* player = event->mPlayer;
    int position = player->mInt460;
    if (event->mCaught == true) {
        cBallActor* ball = mScenes[scene]->mBall;
        float time = ball->mFlightTime - 1.0f / 60.0f;
        float speed = Length(ball->mFlight->SampleVelocity(time)) * (1.0f / 17.6f);
        int volume = (int)(float)floor(speed) + 12;
        PlayCatch(mScenes[scene], position, 2, volume);
    }
    if (player && position == POSITION_CATCHER && mStruck[scene] == true) {
        CrowdSounds::React(GetCrowdKind(scene, CROWD_OH), CROWD_HIGH, 0);
    }
}

// Nothing more is heard for a home run.
void DerbySounds::OnFairHomeRun()
{
}

// The ball hits something. The crowd is sorry for a pitch over the plate that nobody hit.
void DerbySounds::OnBallCollide(int scene)
{
    if (!mReacted[scene]) {
        COORD2 point = mBallActors[scene]->mZonePoint;
        if (point.x <= 1.0f && point.x >= -1.0f && point.y <= 1.0f && point.y >= -1.0f) {
            CrowdSounds::React(GetCrowdKind(scene, CROWD_OH), CROWD_HIGH, 0);
        }
    }
}

// The derby's crowd does not follow the intensity.
void DerbySounds::SetIntensity(int scene, float intensity)
{
}

// Not used.
void DerbySounds::UnusedSoundHook(int scene, float value)
{
}

// Does the things whose time has come.
void DerbySounds::Update()
{
    if (mReady == true && mNumCues) {
        for (int i = 0; i < NUM_SOUND_CUES; ++i) {
            if (mCues[i].mTicks) {
                if (--mCues[i].mTicks == 0) {
                    for (int j = 0; j < NUM_CUE_HANDLERS; ++j) {
                        if (sCues[j].mAction == mCues[i].mAction) {
                            (this->*sCues[j].mFunction)(i);
                            break;
                        }
                    }
                    --mNumCues;
                }
            }
        }
    }
}

// A new game starts. Both scenes tell of theirs, and only the first of the two counts.
void DerbySounds::StartGame()
{
    if ((mGames & 1) == 0 && mStarted == true) {
        mUnk12C = 0;
        if (mGames == 0) {
            SongPlayer::Get()->Play(SONG_SOURCE_UNK2);
        }
        CrowdSounds::Get()->Reload(AUDIOMODE_SPLITSCREENDERBY);
    }
    for (int i = 0; i < NUM_SOUND_CUES; ++i) {
        mCues[i].mTicks = 0;
    }
    mNumCues = 0;
    ++mGames;
}

// The bat meets the ball.
void DerbySounds::PlayHit(int cue)
{
    float azimuth = 0.0f;
    float elevation = 0.0f;
    float speed = 0.0f;
    int scene = mCues[cue].mScene;
    if (!mHitHeard[scene]) {
        mHitHeard[scene] = true;
        mBallActors[scene]->GetLaunchParameters(azimuth, elevation, speed);
        speed *= 1.0f / 17.6f;
        PlayBatHit(mScenes[scene], (int)speed);
    }
}

// The crowd sees how far the ball is going.
void DerbySounds::PlayHitReaction(int cue)
{
    int scene = mCues[cue].mScene;
    if (!mReacted[scene]) {
        mReacted[scene] = true;
        float time = mBallActors[scene]->mLandingTime - mBallActors[scene]->mFlightTime;
        float left = mBallActors[scene]->GetRemainingTime();
        COORD3 landing = mBallActors[scene]->GetPositionAfter(time);
        float distance = FlatLength(landing) * (1.0f / 12.0f);
        if (left < time) {
            distance = distance * time / left * 0.83f;
        }
        if (landing.x >= 0.0f && landing.z >= 0.0f) {
            if (distance >= 180.0f) {
                if (distance <= 250.0f) {
                    CrowdSounds::React(GetCrowdKind(scene, CROWD_APPLAUSE), CROWD_MED, 0);
                } else if (distance <= 320.0f) {
                    CrowdSounds::React(GetCrowdKind(scene, CROWD_CHEER_APPLAUSE), CROWD_MED, 0);
                } else {
                    CrowdSounds::React(GetCrowdKind(scene, CROWD_CHEER_APPLAUSE), CROWD_HIGH, 0);
                }
            }
        } else if ((landing.x > -5.0f && landing.z > 320.0f)
                   || (landing.z > -5.0f && landing.x > 320.0f)) {
            CrowdSounds::React(GetCrowdKind(scene, CROWD_OH_APPLAUSE), CROWD_MED, 0);
        } else {
            CrowdSounds::React(GetCrowdKind(scene, CROWD_OH), CROWD_MED, 0);
        }
    }
}

// The crowd is sorry for a strike.
void DerbySounds::PlayStrikeReaction(int cue)
{
    int scene = mCues[cue].mScene;
    if (!mHitHeard[scene]) {
        CrowdSounds::React(GetCrowdKind(scene, CROWD_OH), CROWD_HIGH, 0);
    }
}

// The crowd is sorry for a strikeout.
void DerbySounds::PlayStrikeoutReaction(int cue)
{
    int scene = mCues[cue].mScene;
    if (!mHitHeard[scene]) {
        CrowdSounds::React(GetCrowdKind(scene, CROWD_OH), CROWD_HIGH, 0);
    }
}

// What is done when the time of each cue has come.
BattingSounds::CueInfo BattingSounds::sCues[NUM_CUE_HANDLERS] = {
    { CUE_HIT_REACTION, &BattingSounds::PlayHitReaction },
    { CUE_HIT, &BattingSounds::PlayHit },
    { CUE_STRIKE, &BattingSounds::PlayStrikeReaction },
    { CUE_STRIKEOUT, &BattingSounds::PlayStrikeoutReaction },
    { CUE_START, &BattingSounds::Start }
};

// Where the foul poles stand.
static COORD2 sLeftFoulPole = { 4642.594f, -716.3998f };
static COORD2 sRightFoulPole = { -716.52026f, 4642.208f };

// Starts without scenes.
BattingSounds::BattingSounds(int mode) : SceneSounds(mode)
{
    mReady = false;
    mUnk12C = 0;
    mGames = 0;
    mScenesEntered = 0;
    mStarted = false;
    mMusicOn = false;
    mUnk14C = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        mHitHeard[i] = false;
        mOverWall[i] = false;
        mStruck[i] = false;
        mBallActors[i] = 0;
        mCrowdScenes[i] = -1;
        mStrikes[i] = 0;
        mBalls[i] = 0;
        mHitByPitch[i] = false;
    }
    if (AudioSystem::Get()->IsModeReady(AUDIOMODE_BMG) == true) {
        mReady = true;
    }
    mPropSlots = new int[NUM_SOUND_PROPS];
    mPropSounds = new int[NUM_SOUND_PROPS];
}

// Stops everything that goes on by itself.
BattingSounds::~BattingSounds()
{
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            mScenes[i] = 0;
        }
    }
    SongPlayer::Get()->Stop(SONG_SOURCE_STREAM);
    SoundBankManager::Get()->StopEvent(SOUND_ambience, mAmbienceSlot, 0, 0, 0, 0);
    SoundBankManager::Get()->StopEvent(mPropSounds[0], mPropSlots[0], 0, 0, 0, 0);
    SoundBankManager::Get()->StopEvent(mPropSounds[1], mPropSlots[1], 0, 0, 0, 0);
    SoundBankManager::Get()->StopEvent(mPropSounds[2], mPropSlots[2], 0, 0, 0, 0);
    delete[] mPropSounds;
    delete[] mPropSlots;
}

// Listens to another scene. Returns the number to call it by, or -1.
int BattingSounds::AddScene(cTPScene* scene)
{
    int index = -1;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (!mScenes[i]) {
            ConnectLibNodes(this, &scene->mSceneEventNode);
            mScenes[i] = scene;
            index = i;
            if (mLastScene < index) {
                mLastScene = index;
            }
            break;
        }
    }
    return index;
}

// Stops listening to a scene.
void BattingSounds::RemoveScene(int scene)
{
    if (mScenes[scene]) {
        CrowdSounds::Get()->RemoveScene(mCrowdScenes[scene]);
        mScenes[scene] = 0;
        for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
            if (mScenes[i]) {
                mLastScene = i;
            }
        }
    }
}

// Starts the music in half a second.
void BattingSounds::StartLater(int scene)
{
    if (!mStarted) {
        AddCue(CUE_START, 30, scene);
    }
}

// Starts the music and the noise of the place.
void BattingSounds::Start(int cue)
{
    if (!mStarted) {
        float intensity = 0.45f;
        if (mScenes[0]) {
            intensity = mScenes[0]->mUnk700->mEmotions.CalculateBaseIntensity();
        }
        mStarted = true;
        SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
        mMusicOn = true;
        mAmbienceSlot = SoundBankManager::Get()->Play(SOUND_ambience, 0, 0, 0, 0);
        mPropSounds[0] = SOUND_lawnmower1;
        mPropSounds[1] = SOUND_lawnmower2;
        mPropSounds[2] = SOUND_lawnmower3;
        mPropSlots[0] = -1;
        mPropSlots[1] = -1;
        mPropSlots[2] = -1;
    }
}

// The number of scenes it listens to.
int BattingSounds::CountScenes()
{
    int count = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            ++count;
        }
    }
    return count;
}

// Something has happened in a scene.
void BattingSounds::OnEvent(int scene, int event, cGameEvent* payload, int value)
{
    if (mScenes[scene]) {
        int speed = 0;
        switch (event) {
        case ANIMEVENT_AUDIOTRIGGER:
            OnAudioTrigger(scene, payload);
            break;
        case ANIMEVENT_STARTSWING:
            if (!mScenes[scene]->mUnk700->mUnk3A4->IsBatterKind()) {
                PlayBatSwing(mScenes[scene]);
            }
            break;
        case BALLEVENT_PITCH_RELEASED:
            mBallActors[scene] = mScenes[scene]->mBall;
            speed = (int)mBallActors[scene]->GetPitchSpeed();
            PlayThrow(mScenes[scene], mBallActors[scene], true, speed);
            mHitHeard[scene] = false;
            mOverWall[scene] = false;
            mStruck[scene] = false;
            break;
        case BALLEVENT_HIT:
            if (!mHitHeard[scene]) {
                AddCue(CUE_HIT, 5, scene);
            }
            if (!mUnk12C) {
                cShowdownScore* score =
                        cOverlayManager::sManager->GetShowdownScore(mScenes[scene]);
                if (score && score->GetDistance() > HIGH_SCORE) {
                    mUnk12C = 1;
                }
            }
            break;
        case BALLEVENT_FOUL:
            if (!mHitHeard[scene]) {
                AddCue(CUE_HIT, 5, scene);
            }
            break;
        case PLAYEREVENT_CAUGHT:
            OnCatch(scene, payload);
            break;
        case BALLEVENT_STRIKE:
            mStruck[scene] = true;
            ++mStrikes[scene];
            AddCue(CUE_STRIKE, 2, scene);
            break;
        case BALLEVENT_STRIKEOUT:
            mStruck[scene] = true;
            ++mStrikes[scene];
            AddCue(CUE_STRIKEOUT, 2, scene);
            break;
        case BALLEVENT_BALL:
            ++mBalls[scene];
            break;
        case UMPIREEVENT_WALK:
            OnWalk(scene, payload);
            break;
        case BALLEVENT_COLLIDE:
            OnBallCollide(scene, payload);
            break;
        case BASEBALLEVENT_ENTER_GAME:
            ++mScenesEntered;
            if (mScenesEntered == CountScenes() && !mStarted) {
                StartLater(scene);
            }
            break;
        case PLAYEREVENT_NEW_BATTER:
            mStrikes[scene] = 0;
            mBalls[scene] = 0;
            mHitByPitch[scene] = 0;
            break;
        case BASEBALLEVENT_END_OF_GAME:
            --mScenesEntered;
            break;
        case UMPIREEVENT_SIGNAL:
            OnUmpireSignal(scene, payload);
            break;
        case BATTINGMINIMODEEVENT_TARGET_COLLISION:
            OnTargetCollision(scene, payload);
            break;
        case BASEBALLEVENT_START_OF_PLAY:
        case BASEBALLEVENT_END_OF_PLAY:
            break;
        }
    }
}

// The ball hits something, which sounds by what it is made of.
void BattingSounds::OnTargetCollision(int scene, cGameEvent* payload)
{
    cTPScene* target = mScenes[scene];
    cBallActor* ball = target->mBall;
    cTargetCollisionEvent* event =
        GAME_EVENT(cTargetCollisionEvent, payload, BATTINGMINIMODEEVENT_TARGET_COLLISION);
    int distance;
    int angle;
    COORD3 position = ball->GetPosition();
    float time = ball->mFlightTime - 1.0f / 60.0f;
    COORD3 velocity = ball->mFlight->SampleVelocity(time);
    int speed = (int)(Length(velocity) * (1.0f / 17.6f));
    GetDirection(target, &distance, &angle, position);
    switch (event->mSurface) {
    case TARGET_GROUND:
        SoundBankManager::Get()->Play(SOUND_ball_hit_ground, distance, angle,
                                      (int)(Abs(velocity.y) * (1.0f / 17.6f)), 0);
        break;
    case TARGET_WALL: {
        bool past = false;
        float leftPole = atan2f(sLeftFoulPole.x, sLeftFoulPole.y);
        float rightPole = atan2f(sRightFoulPole.x, sRightFoulPole.y);
        float heading = atan2f(position.x, position.z);
        float standsTime = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
        if (standsTime > 0.0f) {
            COORD3 stands = ball->GetPositionAfter(standsTime - ball->mFlightTime);
            float ballDistance = FlatLength(position);
            float standsDistance = FlatLength(stands);
            past = ballDistance > standsDistance;
        }
        if (rightPole <= heading && heading <= leftPole) {
            if (past) {
                SoundBankManager::Get()->Play(SOUND_ball_hit_ground, distance, angle, speed, 0);
            } else {
                SoundBankManager::Get()->Play(SOUND_chainlinkfence_impact, distance, angle, speed, 0);
            }
        } else if (!past) {
            SoundBankManager::Get()->Play(SOUND_foul_wall, distance, angle, speed, 0);
        }
        break;
    }
    case TARGET_FENCE:
        SoundBankManager::Get()->Play(SOUND_chainlinkfence_impact, distance, angle, speed, 0);
        break;
    case TARGET_1000:
    case TARGET_50:
    case TARGET_100:
    case TARGET_100_B:
    case TARGET_200:
    case TARGET_400:
    case TARGET_UNK_D:
        SoundBankManager::Get()->Play(SOUND_metal_impact, distance, angle, speed, 0);
        break;
    case TARGET_HARD_WALL:
    case TARGET_PLAIN_WALL:
    case TARGET_UNK_3:
        SoundBankManager::Get()->Play(SOUND_wood_impact, distance, angle, speed, 0);
        break;
    case TARGET_TRAMPOLINE:
        SoundBankManager::Get()->Play(SOUND_trampoline_impact, distance, angle, speed, 0);
        break;
    case TARGET_RIGHT_FOUL_POLE:
    case TARGET_LEFT_FOUL_POLE:
        SoundBankManager::Get()->Play(SOUND_foul_pole_batmini, distance, angle, speed, 0);
        break;
    }
}

// The batter is given first base, by four balls or by a pitch that hits them.
void BattingSounds::OnWalk(int scene, cGameEvent* payload)
{
    cWalkEvent* walk = GAME_EVENT(cWalkEvent, payload, UMPIREEVENT_WALK);
    mHitByPitch[scene] = walk->mHitByPitch;
    ++mBalls[scene];
    if (mBalls[scene] > 4) {
        mBalls[scene] = 4;
    }
    if (mHitByPitch[scene] == true) {
        PlayHitByPitch(mScenes[scene], 90);
    }
}

// An animation has come to the moment of its sound. The umpire's become a signal of theirs.
void BattingSounds::OnAudioTrigger(int scene, cGameEvent* payload)
{
    cAudioTrigger* trigger = (cAudioTrigger*)payload;
    int type = trigger->mTriggerType;
    cUmpire* umpire = (cUmpire*)trigger->mPlayer;
    if (type == AUDIO_TRIGGER_UMPIRE_SAFE || type == AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE
        || type == AUDIO_TRIGGER_UMPIRE_OUT_CLOSE || type == AUDIO_TRIGGER_UMPIRE_BALL
        || type == AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING || type == AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING
        || type == AUDIO_TRIGGER_UMPIRE_WALK) {
        cUmpireSignalEvent event;
        int signal;
        if (type == AUDIO_TRIGGER_UMPIRE_SAFE) {
            signal = UMPIRE_SIGNAL_SAFE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE) {
            signal = UMPIRE_SIGNAL_SAFE_CLOSE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_BALL) {
            signal = UMPIRE_SIGNAL_BALL;
        } else if (type == AUDIO_TRIGGER_UMPIRE_WALK) {
            signal = UMPIRE_SIGNAL_WALK;
        } else {
            signal = UMPIRE_SIGNAL_OUT_CLOSE;
        }
        event.Set(umpire, signal);
        RaiseEvent(&umpire->mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    }
}

// The umpire gives a signal, and calls it out.
void BattingSounds::OnUmpireSignal(int scene, cGameEvent* payload)
{
    cUmpireSignalEvent* event = GAME_EVENT(cUmpireSignalEvent, payload, UMPIREEVENT_SIGNAL);
    int call = -1;
    cUmpire* umpire = event->mUmpire;
    switch (event->mSignal) {
    case UMPIRE_SIGNAL_STRIKE_LOOKING:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mStrikes[scene] == 1) {
                call = UMPIRE_CALL_STRIKE_ONE;
            } else if (mStrikes[scene] == 2) {
                call = UMPIRE_CALL_STRIKE_TWO;
            }
            if (call != -1) {
                PlayUmpireCall(mScenes[scene], umpire, call);
            }
        }
        break;
    case UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_STRIKE_THREE);
        }
        break;
    case UMPIRE_SIGNAL_BALL:
        if (!mHitByPitch[scene] && !mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mBalls[scene] <= 3) {
                call = UMPIRE_CALL_BALL;
            } else if (mBalls[scene] == 4) {
                call = UMPIRE_CALL_BALL_FOUR;
            }
            if (call != -1) {
                PlayUmpireCall(mScenes[scene], umpire, call);
            }
        }
        break;
    case UMPIRE_SIGNAL_WALK:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall() && !mHitByPitch[scene]) {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_BALL_FOUR);
        }
        break;
    case UMPIRE_SIGNAL_OUT_CLOSE:
        if (mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mStrikes[scene] >= *gStrikesForOut) {
                PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_STRIKE_THREE);
            } else if (umpire->GetUmpireIndex()) {
                PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_SWUNG);
            }
        } else if (mStrikes[scene] >= *gStrikesForOut) {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_STRIKE_THREE);
        } else {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_OUT);
        }
        break;
    case UMPIRE_SIGNAL_SAFE:
        if (!mScenes[scene]->mUnk700->mUmpireAI->GetBlownCall()) {
            switch (umpire->GetNearestBase(0)) {
            case BASE_FIRST:
                call = UMPIRE_CALL_FIRST_BASE;
                break;
            case BASE_SECOND:
                call = UMPIRE_CALL_SECOND_BASE;
                break;
            case BASE_THIRD:
                call = UMPIRE_CALL_THIRD_BASE;
                break;
            case BASE_HOME:
                call = UMPIRE_CALL_HOME_PLATE;
                break;
            }
            PlayUmpireCall(mScenes[scene], umpire, call);
        } else {
            PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_CHECKED);
        }
        break;
    case UMPIRE_SIGNAL_SAFE_CLOSE:
        switch (umpire->GetNearestBase(0)) {
        case BASE_FIRST:
            call = UMPIRE_CALL_FIRST_BASE;
            break;
        case BASE_SECOND:
            call = UMPIRE_CALL_SECOND_BASE;
            break;
        case BASE_THIRD:
            call = UMPIRE_CALL_THIRD_BASE;
            break;
        case BASE_HOME:
            call = UMPIRE_CALL_HOME_PLATE;
            break;
        }
        PlayUmpireCall(mScenes[scene], umpire, call);
        break;
    case UMPIRE_SIGNAL_CHECK_SWING_SWUNG:
        PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_SWUNG);
        break;
    case UMPIRE_SIGNAL_CHECK_SWING_CHECKED:
        PlayUmpireCall(mScenes[scene], umpire, UMPIRE_CALL_CHECKED);
        break;
    case UMPIRE_SIGNAL_FOUL_LEFT:
    case UMPIRE_SIGNAL_FOUL_RIGHT:
        break;
    }
}

// Someone catches the ball.
void BattingSounds::OnCatch(int scene, cGameEvent* payload)
{
    cCaughtEvent* event = GAME_EVENT(cCaughtEvent, payload, PLAYEREVENT_CAUGHT);
    int position = event->mPlayer->mInt460;
    if (event->mCaught == true) {
        cBallActor* ball = mScenes[scene]->mBall;
        float time = ball->mFlightTime - 1.0f / 60.0f;
        float speed = Length(ball->mFlight->SampleVelocity(time)) * (1.0f / 17.6f);
        int volume = (int)(float)floor(speed) + 12;
        PlayCatch(mScenes[scene], position, 2, volume);
    }
}

// Nothing is heard here. OnTargetCollision tells what the ball hit.
void BattingSounds::OnBallCollide(int scene, cGameEvent* payload)
{
}

// There is no crowd to follow the intensity.
void BattingSounds::SetIntensity(int scene, float intensity)
{
}

// Not used.
void BattingSounds::UnusedSoundHook(int scene, float value)
{
}

// Moves the sounds of the things that go around the ballpark, and does what waits for its time.
void BattingSounds::Update()
{
    if (mReady == true) {
        cTPScene* scene = gFirstGameLoop->mScenes[0];
        cGeometryAnims* things = scene->mGeometryAnims;
        cGeometryAnimRecord* props[NUM_SOUND_PROPS];
        props[0] = things->Find("bernie");
        props[1] = things->Find("lawn");
        props[2] = things->Find("bli1");
        for (int i = 0; i < NUM_SOUND_PROPS; ++i) {
            if (props[i]) {
                cAnimActor* actor = props[i]->mActor;
                if (!actor->mModelNoPose) {
                    int distance;
                    int angle;
                    COORD3 position = actor->GetPosition();
                    GetDirection(scene, &distance, &angle, position);
                    if (mPropSlots[i] == -1) {
                        mPropSlots[i] =
                            SoundBankManager::Get()->Play(mPropSounds[i], distance, angle, 50, 0);
                    } else {
                        SoundBankManager::Get()->UpdateEvent(mPropSounds[i], mPropSlots[i], distance, angle,
                                                             50, 0);
                    }
                }
            }
        }
        if (mNumCues) {
            for (int i = 0; i < NUM_SOUND_CUES; ++i) {
                if (mCues[i].mTicks) {
                    if (--mCues[i].mTicks == 0) {
                        for (int j = 0; j < NUM_CUE_HANDLERS; ++j) {
                            if (sCues[j].mAction == mCues[i].mAction) {
                                (this->*sCues[j].mFunction)(i);
                                break;
                            }
                        }
                        --mNumCues;
                    }
                }
            }
        }
    }
}

// A new game starts.
void BattingSounds::StartGame()
{
    if ((mGames & 1) == 0 && mStarted == true) {
        if (mGames == 0) {
            SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
        }
        mUnk12C = 0;
    }
    for (int i = 0; i < NUM_SOUND_CUES; ++i) {
        mCues[i].mTicks = 0;
    }
    mNumCues = 0;
    ++mGames;
}

// The bat meets the ball.
void BattingSounds::PlayHit(int cue)
{
    float azimuth = 0.0f;
    float elevation = 0.0f;
    float speed = 0.0f;
    int scene = mCues[cue].mScene;
    if (!mHitHeard[scene]) {
        mHitHeard[scene] = true;
        mBallActors[scene]->GetLaunchParameters(azimuth, elevation, speed);
        speed *= 1.0f / 17.6f;
        PlayBatHit(mScenes[scene], (int)speed);
    }
}

// There is no crowd to see how far the ball goes.
void BattingSounds::PlayHitReaction(int cue)
{
}

// There is no crowd to be sorry for a strike.
void BattingSounds::PlayStrikeReaction(int cue)
{
}

// There is no crowd to be sorry for a strikeout.
void BattingSounds::PlayStrikeoutReaction(int cue)
{
}

// What is done when the time of each cue has come.
PitchingSounds::CueInfo PitchingSounds::sCues[NUM_CUE_HANDLERS] = {
    { CUE_START, &PitchingSounds::Start }
};

// Starts without scenes.
PitchingSounds::PitchingSounds(int mode) : SceneSounds(mode)
{
    mAmbienceSlot = -1;
    mGames = 0;
    mScenesEntered = 0;
    mReady = false;
    mStarted = false;
    mMusicOn = false;
    mUnkE0 = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        mBallActors[i] = 0;
    }
    if (AudioSystem::Get()->IsModeReady(AUDIOMODE_PMG) == true) {
        mReady = true;
    }
}

// Stops the music and the noise of the crowd.
PitchingSounds::~PitchingSounds()
{
    SongPlayer::Get()->Stop(SONG_SOURCE_STREAM);
    if (mAmbienceSlot != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_crowd_ambience_pitchmini, mAmbienceSlot, 0, 0, 0, 0);
    }
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            mScenes[i] = 0;
        }
    }
}

// Listens to another scene. Returns the number to call it by, or -1.
int PitchingSounds::AddScene(cTPScene* scene)
{
    int index = -1;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (!mScenes[i]) {
            mScenes[i] = scene;
            index = i;
            if (mLastScene < index) {
                mLastScene = index;
            }
            break;
        }
    }
    return index;
}

// Stops listening to a scene.
void PitchingSounds::RemoveScene(int scene)
{
    if (mScenes[scene]) {
        mScenes[scene] = 0;
        for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
            if (mScenes[i]) {
                mLastScene = i;
            }
        }
    }
}

// Starts the crowd and the music in half a second.
void PitchingSounds::StartLater(int scene)
{
    if (!mStarted) {
        AddCue(CUE_START, 30, scene);
    }
}

// Starts the crowd and the music.
void PitchingSounds::Start(int cue)
{
    if (!mStarted) {
        float intensity = 0.45f;
        if (mScenes[0]) {
            intensity = mScenes[0]->mUnk700->mEmotions.CalculateBaseIntensity();
        }
        mStarted = true;
        if (mAmbienceSlot == -1) {
            mAmbienceSlot = SoundBankManager::Get()->Play(SOUND_crowd_ambience_pitchmini, 0, 0, 0, 0);
        }
        SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
        mMusicOn = true;
    }
}

// The number of scenes it listens to.
int PitchingSounds::CountScenes()
{
    int count = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            ++count;
        }
    }
    return count;
}

// Something has happened in a scene. Most of what the other minigames listen to is listed, but has no sound
// here.
void PitchingSounds::OnEvent(int scene, int event, cGameEvent* payload, int value)
{
    if (mScenes[scene]) {
        switch (event) {
        case ANIMEVENT_AUDIOTRIGGER:
            OnAudioTrigger(scene, payload);
            break;
        case BALLEVENT_PITCH_RELEASED:
            mBallActors[scene] = mScenes[scene]->mBall;
            PlayPitch(mScenes[scene], mBallActors[scene], (int)mBallActors[scene]->GetPitchSpeed());
            break;
        case PLAYEREVENT_CAUGHT:
            OnCatch(scene, payload);
            break;
        case BASEBALLEVENT_ENTER_GAME:
            ++mScenesEntered;
            if (mScenesEntered == CountScenes() && !mStarted) {
                StartLater(scene);
            }
            break;
        case BASEBALLEVENT_END_OF_GAME:
            --mScenesEntered;
            break;
        case ANIMEVENT_STARTSWING:
        case BASEBALLEVENT_START_OF_PLAY:
        case BASEBALLEVENT_END_OF_PLAY:
        case UMPIREEVENT_WALK:
        case UMPIREEVENT_SIGNAL:
        case BALLEVENT_COLLIDE:
        case BALLEVENT_STRIKEOUT:
        case BALLEVENT_STRIKE:
        case BALLEVENT_HIT:
        case BALLEVENT_FOUL:
        case BALLEVENT_BALL:
        case PLAYEREVENT_NEW_BATTER:
            break;
        }
    }
}

// An animation has come to the moment of its sound. The umpire's become a signal of theirs.
void PitchingSounds::OnAudioTrigger(int scene, cGameEvent* payload)
{
    cAudioTrigger* trigger = (cAudioTrigger*)payload;
    int type = trigger->mTriggerType;
    cUmpire* umpire = (cUmpire*)trigger->mPlayer;
    if (type == AUDIO_TRIGGER_UMPIRE_SAFE || type == AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE
        || type == AUDIO_TRIGGER_UMPIRE_OUT_CLOSE || type == AUDIO_TRIGGER_UMPIRE_BALL
        || type == AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING || type == AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING
        || type == AUDIO_TRIGGER_UMPIRE_WALK) {
        cUmpireSignalEvent event;
        int signal;
        if (type == AUDIO_TRIGGER_UMPIRE_SAFE) {
            signal = UMPIRE_SIGNAL_SAFE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE) {
            signal = UMPIRE_SIGNAL_SAFE_CLOSE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_BALL) {
            signal = UMPIRE_SIGNAL_BALL;
        } else if (type == AUDIO_TRIGGER_UMPIRE_WALK) {
            signal = UMPIRE_SIGNAL_WALK;
        } else {
            signal = UMPIRE_SIGNAL_OUT_CLOSE;
        }
        event.Set(umpire, signal);
        RaiseEvent(&umpire->mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    }
}

// Someone catches the ball.
void PitchingSounds::OnCatch(int scene, cGameEvent* payload)
{
    cCaughtEvent* event = GAME_EVENT(cCaughtEvent, payload, PLAYEREVENT_CAUGHT);
    int position = event->mPlayer->mInt460;
    if (event->mCaught == true) {
        cBallActor* ball = mScenes[scene]->mBall;
        float time = ball->mFlightTime - 1.0f / 60.0f;
        float speed = Length(ball->mFlight->SampleVelocity(time)) * (1.0f / 17.6f);
        int volume = (int)(float)floor(speed) + 12;
        PlayCatch(mScenes[scene], position, 2, volume);
    }
}

// A pitch leaves the hand. Any ball but the one in play is heard from close by.
void PitchingSounds::PlayPitch(cTPScene* scene, cAnimActor* ball, int speed)
{
    int distance;
    int angle;
    GetDirection(scene, &distance, &angle, ball->GetPosition());
    if (ball != scene->mBall) {
        distance = 10;
    }
    SoundBankManager::Get()->Play(SOUND_pitcher_throw_ptcmini, distance, angle, speed, 0);
}

// The noise of the crowd does not follow the intensity.
void PitchingSounds::SetIntensity(int scene, float intensity)
{
}

// Not used.
void PitchingSounds::UnusedSoundHook(int scene, float value)
{
}

// Does the things whose time has come.
void PitchingSounds::Update()
{
    if (mReady == true && mNumCues) {
        for (int i = 0; i < NUM_SOUND_CUES; ++i) {
            if (mCues[i].mTicks) {
                if (--mCues[i].mTicks == 0) {
                    for (int j = 0; j < NUM_CUE_HANDLERS; ++j) {
                        if (sCues[j].mAction == mCues[i].mAction) {
                            (this->*sCues[j].mFunction)(i);
                            break;
                        }
                    }
                    --mNumCues;
                }
            }
        }
    }
}

// A new game starts.
void PitchingSounds::StartGame()
{
    if ((mGames & 1) == 0 && mStarted == true && mGames == 0) {
        SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
    }
    for (int i = 0; i < NUM_SOUND_CUES; ++i) {
        mCues[i].mTicks = 0;
    }
    mNumCues = 0;
    ++mGames;
}

// What is done when the time of each cue has come.
FieldingSounds::CueInfo FieldingSounds::sCues[NUM_CUE_HANDLERS] = {
    { CUE_START, &FieldingSounds::Start }
};

// Starts without scenes.
FieldingSounds::FieldingSounds(int mode) : SceneSounds(mode)
{
    mAmbienceSlot = -1;
    mGames = 0;
    mScenesEntered = 0;
    mReady = false;
    mStarted = false;
    mMusicOn = false;
    mButtonHeld = false;
    if (AudioSystem::Get()->IsModeReady(AUDIOMODE_FMG) == true) {
        mReady = true;
    }
}

// Stops the music and the noise of the crowd.
FieldingSounds::~FieldingSounds()
{
    SongPlayer::Get()->Stop(SONG_SOURCE_STREAM);
    if (mAmbienceSlot != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_crowd_ambience_pitchmini, mAmbienceSlot, 0, 0, 0, 0);
    }
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            mScenes[i] = 0;
        }
    }
}

// Listens to another scene. Returns the number to call it by, or -1.
int FieldingSounds::AddScene(cTPScene* scene)
{
    int index = -1;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (!mScenes[i]) {
            mScenes[i] = scene;
            index = i;
            if (mLastScene < index) {
                mLastScene = index;
            }
            break;
        }
    }
    return index;
}

// Stops listening to a scene.
void FieldingSounds::RemoveScene(int scene)
{
    if (mScenes[scene]) {
        mScenes[scene] = 0;
        for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
            if (mScenes[i]) {
                mLastScene = i;
            }
        }
    }
}

// Starts the crowd and the music in half a second.
void FieldingSounds::StartLater(int scene)
{
    if (!mStarted) {
        AddCue(CUE_START, 30, scene);
    }
}

// Starts the crowd and the music.
void FieldingSounds::Start(int cue)
{
    if (!mStarted) {
        float intensity = 0.45f;
        if (mScenes[0]) {
            intensity = mScenes[0]->mUnk700->mEmotions.CalculateBaseIntensity();
        }
        mStarted = true;
        if (mAmbienceSlot == -1) {
            mAmbienceSlot = SoundBankManager::Get()->Play(SOUND_crowd_ambience_pitchmini, 0, 0, 0, 0);
        }
        SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
        mMusicOn = true;
    }
}

// The number of scenes it listens to.
int FieldingSounds::CountScenes()
{
    int count = 0;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        if (mScenes[i]) {
            ++count;
        }
    }
    return count;
}

// Something has happened in a scene.
void FieldingSounds::OnEvent(int scene, int event, cGameEvent* payload, int value)
{
    if (mScenes[scene]) {
        switch (event) {
        case PLAYEREVENT_CAUGHT:
            OnCatch(scene, payload);
            break;
        case BASEBALLEVENT_ENTER_GAME:
            ++mScenesEntered;
            if (mScenesEntered == CountScenes() && !mStarted) {
                StartLater(scene);
            }
            break;
        case BASEBALLEVENT_END_OF_GAME:
            --mScenesEntered;
            break;
        case BASEBALLEVENT_START_OF_PLAY:
        case BASEBALLEVENT_END_OF_PLAY:
        case BALLEVENT_COLLIDE:
        case BALLEVENT_HIT:
        case BALLEVENT_FOUL:
        case BALLEVENT_OVER_WALL:
            break;
        }
    }
}

// Someone catches the ball.
void FieldingSounds::OnCatch(int scene, cGameEvent* payload)
{
    cCaughtEvent* event = GAME_EVENT(cCaughtEvent, payload, PLAYEREVENT_CAUGHT);
    int position = event->mPlayer->mInt460;
    if (event->mCaught == true) {
        cBallActor* ball = mScenes[scene]->mBall;
        float time = ball->mFlightTime - 1.0f / 60.0f;
        float speed = Length(ball->mFlight->SampleVelocity(time)) * (1.0f / 17.6f);
        int volume = (int)(float)floor(speed) + 12;
        PlayCatch(mScenes[scene], position, 2, volume);
    }
}

// The noise of the crowd does not follow the intensity.
void FieldingSounds::SetIntensity(int scene, float intensity)
{
}

// Not used.
void FieldingSounds::UnusedSoundHook(int scene, float value)
{
}

// Lets the first controller change the music, and does the things whose time has come.
void FieldingSounds::Update()
{
    if (mReady == true) {
        if (mMusicOn && IsControllerControlActive(0, 0x107)) {
            SongPlayer::Get()->PlayNext(SONG_SOURCE_STREAM);
        }
        if (IsControllerControlActive(0, 0x108)) {
            if (!mButtonHeld) {
                if (mMusicOn == true) {
                    SongPlayer::Get()->Stop(SONG_SOURCE_STREAM);
                } else {
                    SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
                }
                mMusicOn ^= true;
                mButtonHeld = true;
            }
        } else {
            mButtonHeld = false;
        }
        if (mNumCues) {
            for (int i = 0; i < NUM_SOUND_CUES; ++i) {
                if (mCues[i].mTicks) {
                    if (--mCues[i].mTicks == 0) {
                        for (int j = 0; j < NUM_CUE_HANDLERS; ++j) {
                            if (sCues[j].mAction == mCues[i].mAction) {
                                (this->*sCues[j].mFunction)(i);
                                break;
                            }
                        }
                        --mNumCues;
                    }
                }
            }
        }
    }
}

// A new game starts.
void FieldingSounds::StartGame()
{
    if ((mGames & 1) == 0 && mStarted == true && mGames == 0) {
        SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
    }
    for (int i = 0; i < NUM_SOUND_CUES; ++i) {
        mCues[i].mTicks = 0;
    }
    mNumCues = 0;
    ++mGames;
}

// The scene is not listened to before its first game starts.
GameSoundsClient::GameSoundsClient(cTPScene* scene)
{
    mSlot = -1;
    mScene = scene;
    mAdded = false;
}

// Takes the scene off again.
GameSoundsClient::~GameSoundsClient()
{
    if (mAdded == true) {
        GameSounds::Get()->Remove(mSlot);
    }
}

// Passes on what happens in the scene.
void GameSoundsClient::OnEvent(int event, cGameEvent* payload, int value)
{
    GameSounds::Get()->OnEvent(mSlot, event, payload, value);
}

// Passes on how tense the game is.
void GameSoundsClient::SetIntensity(float intensity)
{
    GameSounds::Get()->SetIntensity(mSlot, intensity);
}

// A new game starts in the scene.
void GameSoundsClient::Start()
{
    if (!mAdded) {
        mSlot = GameSounds::Get()->Add(this, mScene);
        mAdded = true;
    }
    GameSounds::Get()->StartGame(mSlot);
}
