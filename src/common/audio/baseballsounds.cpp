// The sounds of a full game: follows the play, keeps what the commentary needs to know about it, and has
// the crowd, the people in the ballpark and the commentators react. The file's name is ours.
#include "common/audio/baseballsounds.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/bat.h"
#include "common/ai/physics/collider.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/animation/animationmarkers.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/catchgoal.h"
#include "common/camera/presentationcamera.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fesettings.h"
#include "common/ai/scenes/scenestates.h"
#include "common/script/scriptevent.h"
#include "common/script/scriptmanager.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gc/exception/basepositions.h"
#include "gc/exception/gameloop.h"
#include "gc/exception/positioniterator.h"
#include "common/audio/ambientmixer.h"
#include "common/audio/audio.h"
#include "common/render/scenerender.h"
#include "common/audio/speechdb.h"
#include "common/audio/speechparms.h"
#include "common/audio/speechstate.h"
#include "common/debug/debugsettings.h"

// A spot on the mound, on the ground, in inches: 13 inches behind the one where the pitcher stands.
static const COORD3 kMoundSpot = { 522.5f, 0.0f, 522.5f };

// How far a ball on the ground has gone when it is past the mound, in feet.
static const float kPastMoundDistance = Length(kMoundSpot) * (1.0f / 12.0f);

// The record of cAmbientAudioMixer that the game uses.
static const unsigned int kAmbientAudioNameHash = HashString("ambient", 0);

// What a full game's listener does for each event.
BaseballSounds::Handler BaseballSounds::sEvents[NUM_EVENT_HANDLERS] = {
    { ANIMEVENT_STARTSWING, &BaseballSounds::OnStartSwing },
    { ANIMEVENT_SWING_BREAKS_STRIKEPLANE, &BaseballSounds::OnSwing },
    { ANIMEVENT_SLIDE, &BaseballSounds::OnSlide },
    { BALLEVENT_PITCH_RELEASED, &BaseballSounds::OnPitchReleased },
    { BALLEVENT_COLLIDE, &BaseballSounds::OnBallCollide },
    { BALLEVENT_STRIKE, &BaseballSounds::OnStrike },
    { BALLEVENT_HIT, &BaseballSounds::OnHit },
    { BALLEVENT_FOUL, &BaseballSounds::OnFoul },
    { BALLEVENT_BALL, &BaseballSounds::OnBall },
    { UMPIREEVENT_WALK, &BaseballSounds::OnWalk },
    { BALLEVENT_OVER_WALL, &BaseballSounds::OnOverWall },
    { BALLEVENT_INFIELDFLY, &BaseballSounds::OnInfieldFly },
    { BALLEVENT_PITCH_WILD, &BaseballSounds::OnWildPitch },
    { BALLEVENT_PITCH_PASSEDBALL, &BaseballSounds::OnWildPitch },
    { UMPIREEVENT_RUNNEROUT, &BaseballSounds::OnRunnerOut },
    { PLAYEREVENT_THROW, &BaseballSounds::OnThrow },
    { PLAYEREVENT_CANCEL_THROW, &BaseballSounds::OnCancelThrow },
    { PLAYEREVENT_CAUGHT, &BaseballSounds::OnCaught },
    { PLAYEREVENT_PITCH_INITIATED, &BaseballSounds::OnPitchInitiated },
    { PLAYEREVENT_NEW_BATTER, &BaseballSounds::OnNewBatter },
    { PLAYEREVENT_NEW_PITCHER, &BaseballSounds::OnNewPitcher },
    { PLAYEREVENT_RUNNER_EXTRA_BASE, &BaseballSounds::OnRunnerExtraBase },
    { PLAYEREVENT_RUNNER_SCORES, &BaseballSounds::OnRunnerScores },
    { PLAYEREVENT_RUNNER_REACHED_BASE, &BaseballSounds::OnRunnerReachedBase },
    { PLAYEREVENT_RUNNER_LEADOFF, &BaseballSounds::OnRunnerLeadoff },
    { PLAYEREVENT_RUNNERRETREAT, &BaseballSounds::OnRunnerRetreat },
    { PLAYEREVENT_RUNNERSTOP, &BaseballSounds::OnRunnerStop },
    { PLAYEREVENT_BATTER_SWING_MISS, &BaseballSounds::OnSwingMiss },
    { PLAYEREVENT_BATTER_MISEXECUTE_SWING, &BaseballSounds::OnSwingMisexecuted },
    { PLAYEREVENT_PICK_OFF_THROW, &BaseballSounds::OnPickoffThrow },
    { PLAYEREVENT_STEAL_THROW, &BaseballSounds::OnStealThrow },
    { PLAYEREVENT_ATTEMPTS_STOLENBASE, &BaseballSounds::OnStealAttempt },
    { PLAYEREVENT_STOLENBASE, &BaseballSounds::OnStolenBase },
    { PLAYEREVENT_DOUBLE_PLAY_POSSIBLE, &BaseballSounds::OnDoublePlayPossible },
    { PLAYEREVENT_SKIP_SCRIPT, &BaseballSounds::OnSkipScript },
    { PLAYEREVENT_CHASE_RUNNER, &BaseballSounds::OnChaseRunner },
    { PLAYEREVENT_WILD_THROW, &BaseballSounds::OnWildThrow },
    { PLAYEREVENT_RELAY_THROW, &BaseballSounds::OnRelayThrow },
    { PLAYEREVENT_DROPPED_BALL, &BaseballSounds::OnDroppedBall },
    { PLAYEREVENT_HOMEPLATECOLLISION, &BaseballSounds::OnHomePlateCollision },
    { PLAYEREVENT_HIT_BY_BALL, &BaseballSounds::OnHitByBall },
    { PLAYEREVENT_INJURY, &BaseballSounds::OnInjury },
    { PLAYEREVENT_INJURY_AUDIO, &BaseballSounds::OnInjuryAudio },
    { PLAYEREVENT_STATISTIC_ERROR, &BaseballSounds::OnError },
    { PLAYEREVENT_DODGE_PITCH, &BaseballSounds::OnDodgePitch },
    { PLAYEREVENT_CHECKSWING, &BaseballSounds::OnCheckSwing },
    { PLAYEREVENT_EJECTION_AUDIO, &BaseballSounds::OnEjection },
    { PLAYEREVENT_BALK, &BaseballSounds::OnBalk },
    { PLAYEREVENT_HITRESULT, &BaseballSounds::OnHitResult },
    { PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE, &BaseballSounds::OnDroppedThirdStrike },
    { PLAYEREVENT_BATTER_BUNT_ABORT, &BaseballSounds::OnBuntAbort },
    { PLAYEREVENT_RUNNER_TAGGED_UP, &BaseballSounds::OnRunnerTaggedUp },
    { PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY, &BaseballSounds::OnBreakUpSlide },
    { PLAYEREVENT_BATTING_MILESTONE, &BaseballSounds::OnBattingMilestone },
    { PLAYEREVENT_PITCHING_MILESTONE, &BaseballSounds::OnPitchingMilestone },
    { BASEBALLEVENT_ENTER_GAME, &BaseballSounds::OnEnterGame },
    { BASEBALLEVENT_START_OF_INNING, &BaseballSounds::StartInning },
    { BASEBALLEVENT_START_OF_HALF_INNING, &BaseballSounds::StartInning },
    { BASEBALLEVENT_START_OF_PLAY, &BaseballSounds::OnStartOfPlay },
    { BASEBALLEVENT_CLEANUP_PLAY, &BaseballSounds::OnCleanupPlay },
    { BASEBALLEVENT_END_OF_PLAY, &BaseballSounds::OnEndOfPlay },
    { BASEBALLEVENT_END_OF_HALF_INNING, &BaseballSounds::OnEndOfInning },
    { BASEBALLEVENT_END_OF_INNING, &BaseballSounds::OnEndOfInning },
    { BASEBALLEVENT_END_OF_GAME, &BaseballSounds::OnEndOfGame },
    { BASEBALLEVENT_POSSIBLE_PLAY_END, &BaseballSounds::OnPossiblePlayEnd },
    { BASEBALLEVENT_POSSIBLE_PLAY_RESTART, &BaseballSounds::OnPlayRestart },
    { UMPIREEVENT_SIGNAL, &BaseballSounds::OnUmpireSignal },
    { UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS, &BaseballSounds::OnTeamsWarned },
    { SCRIPTEVENT_SCRIPTSTART, &BaseballSounds::OnScriptStart },
    { BATEVENT_COLLISIONWITHGROUND, &BaseballSounds::OnBatDrop },
    { BATEVENT_BROKEN_BAT, &BaseballSounds::OnBrokenBat },
    { TEAMEVENT_PLAYER_SUBSTITUTION, &BaseballSounds::OnSubstitution },
    { TEAMEVENT_PLAYER_DOUBLESWITCH, &BaseballSounds::OnDoubleSwitch },
    { TEAMEVENT_FIELDER_SWITCH, &BaseballSounds::OnFielderSwitch },
    { TEAMEVENT_NEW_DEFENSIVE_STRATEGY, &BaseballSounds::OnDefenseChange },
    { TEAMEVENT_MOUND_VISIT, &BaseballSounds::OnMoundVisit },
    { TEAMEVENT_MANAGER_APPROACHES_UMP, &BaseballSounds::OnManagerApproach },
    { TEAMEVENT_MANAGER_KICKS_IT_UP_A_NOTCH, &BaseballSounds::OnManagerHeat },
    { TEAMEVENT_MANAGER_ARGUES_CALL_WITH_UMP, &BaseballSounds::OnManagerArgues },
    { TEAMEVENT_BULLPENPLAYERCHANGE, &BaseballSounds::OnBullpenChange },
    { FE_EVENT_RETURNING_TO_INGAME, &BaseballSounds::SayLineupChanges },
    { FE_EVENT_RETURN_FROM_PAUSE_MENU, &BaseballSounds::OnReturnFromPause },
    { SCRIPTEVENT_SCRIPTOVERLAY, &BaseballSounds::OnScriptOverlay }
};

// What it does when the time of each cue has come.
BaseballSounds::Handler BaseballSounds::sCues[NUM_CUE_HANDLERS] = {
    { CUE_JUDGE_HIT, &BaseballSounds::JudgeHit },
    { CUE_NEW_BATTER, &BaseballSounds::PlayNewBatter },
    { CUE_CHECK_NEXT_BATTER, &BaseballSounds::CheckNextBatter },
    { CUE_BALL, &BaseballSounds::SayBall },
    { CUE_STRIKE, &BaseballSounds::SayStrike },
    { CUE_STRIKEOUT, &BaseballSounds::SayStrikeout },
    { CUE_PLAY_SETTLED, &BaseballSounds::QueueNextPlay },
    { CUE_NEXT_PLAY, &BaseballSounds::GoToNextPlay },
    { CUE_CHECK_PLAY_END, &BaseballSounds::CheckPlayEnd },
    { CUE_BALL_THROUGH, &BaseballSounds::CheckBallThrough },
    { CUE_WALK, &BaseballSounds::SayWalk },
    { CUE_FINISH_WALK, &BaseballSounds::FinishWalk },
    { CUE_SAVE_OUTFIELDERS, &BaseballSounds::SaveOutfielders },
    { CUE_UNUSED, &BaseballSounds::OnUnusedCue },
    { CUE_THROW, &BaseballSounds::SayThrow },
    { CUE_BAD_THROW, &BaseballSounds::SayBadThrow },
    { CUE_START_PLAY, &BaseballSounds::StartPlay },
    { CUE_HOME_RUN_FLIGHT, &BaseballSounds::SayHomeRunFlight },
    { CUE_HOME_RUN_END, &BaseballSounds::SayHomeRunEnd },
    { CUE_SAVE_PITCH_SPEED, &BaseballSounds::SavePitchSpeed },
    { CUE_START_INNING, &BaseballSounds::StartInning },
    { CUE_RUNNER_RETURN, &BaseballSounds::SayRunnerReturn },
    { CUE_FLY_OUT, &BaseballSounds::SayFlyOut },
    { CUE_BALL_IN_FLIGHT, &BaseballSounds::SayBallInFlight },
    { CUE_STEAL_ATTEMPT, &BaseballSounds::SayStealAttempt },
    { CUE_STOLEN_BASE, &BaseballSounds::SayStolenBase },
    { CUE_SUBSTITUTION, &BaseballSounds::KeepSubstitution },
    { CUE_DOUBLE_SWITCH, &BaseballSounds::KeepDoubleSwitch },
    { CUE_RUNNERS_GOING, &BaseballSounds::SayRunnersGoing },
    { CUE_RUN_SCORED, &BaseballSounds::SayRunScored },
    { CUE_PAST_MOUND, &BaseballSounds::SayPastMound },
    { CUE_GAME_OVER, &BaseballSounds::SayGameOver },
    { CUE_HOME_RUN_DITTY, &BaseballSounds::PlayHomeRunDitty },
    { CUE_CALL_FOR_BALL, &BaseballSounds::CallForBall },
    { CUE_FIELDER_SWITCH, &BaseballSounds::KeepFielderSwitch },
    { CUE_INNING_BREAK, &BaseballSounds::PlayInningBreak },
    { CUE_LATE_CALL, &BaseballSounds::PlayLateCall },
    { CUE_BULLPEN_CHANGE, &BaseballSounds::KeepBullpenChange },
    { CUE_MOUND_CHARGE, &BaseballSounds::ReactToMoundCharge },
    { CUE_EJECTION_CALL, &BaseballSounds::PlayEjectionCall },
    { CUE_MISSED_DIVE, &BaseballSounds::SayMissedDive },
    { CUE_MISSED_JUMP, &BaseballSounds::SayMissedJump },
    { CUE_MISSED_FOUL, &BaseballSounds::SayMissedFoul },
    { CUE_TAG_UP, &BaseballSounds::SayTagUp },
    { CUE_FOUL, &BaseballSounds::OnFoul },
    { CUE_FOUL_GROUNDER, &BaseballSounds::SayFoulGrounder },
    { CUE_CLOSE_AT_FIRST, &BaseballSounds::OnCloseAtFirst },
    { CUE_BUNT_ABORT, &BaseballSounds::SayBuntAbort },
    { CUE_RUNNER_COLLISION, &BaseballSounds::PlayRunnerCollision },
    { CUE_FORCE_PLAY, &BaseballSounds::SayForcePlay }
};

// Starts with nothing known about the game.
BaseballSounds::BaseballSounds()
    : SceneSounds(0),
      mBackend(0),
      mEmotions(0),
      mCrowd(0),
      mReady(false),
      mUnkD8(0),
      mUnkDC(0),
      mUnkE0(0),
      mUnkE4(0),
      mUnkE8(1),
      mUnkEC(0),
      mUnkF0(0),
      mUnkF8(1),
      mUnkFC(0),
      mUnk100(0),
      mUnk104(0),
      mUnk108(0),
      mUnk10C(0),
      mUnk110(0),
      mUnk114(0),
      mUnk118(0),
      mUnk11C(0),
      mUnk120(0),
      mInningFrame(0),
      mPlayFrame(0),
      mAmbience(0),
      mHitTime(0.0f),
      mUnk6D0(0),
      mIntentional(0),
      mUnk6D8(0),
      mHitByPitch(0),
      mUnk6E0(0),
      mUnk6E4(0),
      mUnk6E8(0),
      mUnk6EC(0),
      mUnk6F0(0),
      mUnk6F4(0),
      mUnk6F5(0),
      mUnk6F8(0),
      mUnk6FC(0),
      mUnk700(0),
      mUnk704(0),
      mUnk708(0),
      mUnk710(0),
      mUnk714(0),
      mUnk718(0),
      mUnk71C(0),
      mLastHitPlayer(0),
      mUnk724(0),
      mUnk770(-1.0f),
      mStealer(0),
      mStolenBase(-1)
{
    mScorer = 0;
    mFlyOut = 0;
    mStrikeout = 0;
    mPlayerOut = 0;
    mPlayerIn = 0;
    mUnk7AC = 0;
    mSwitchedFirst = 0;
    mSwitchedSecond = 0;
    mWarmupPitcher = 0;
    mLastFielder = 0;
    mThrower = 0;
    mReceiver = 0;
    mUnk7C8 = -1;
    mUnk7CC = 0;
    mSwitchPlace = 0;
    mLateUmpire = 0;
    mLateCall = -1;
    mUnk7DC = -1;
    mUnk7E0 = 0;
    for (int i = 0; i < 3; ++i) {
        mStealers[i] = 0;
        mStealBases[i] = -1;
    }
    if (AudioSystem::Get()->IsModeReady(AUDIOMODE_BASEBALL) == true) {
        mReady = true;
        mCrowd = (BaseballCrowd*)CrowdSounds::Get()->GetPlayer(AUDIOMODE_BASEBALL);
    } else if (AudioSystem::Get()->IsModeReady(AUDIOMODE_CREATE_BALLPARK) == true) {
        mReady = true;
        mCrowd = (BaseballCrowd*)CrowdSounds::Get()->GetPlayer(AUDIOMODE_CREATE_BALLPARK);
    }
    mSavedBall = new ((cMemHeap*)0) SavedBall;
    mAmbience = cAmbientAudioMixer::Find(kAmbientAudioNameHash);
    mUnk6F8 = 0;
}

// Ends the commentary, the music and the crowd.
BaseballSounds::~BaseballSounds()
{
    Commentary::Get()->Stop();
    StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_SPEECH, 300);
    StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 300);
    StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_AMBIENT, 300);
    CrowdSounds::Get()->StopNoise(true);
    mScenes[0] = 0;
    mBackend = 0;
    mEmotions = 0;
    mCrowd = 0;
    DetachLinks();
    delete mSavedBall;
}

// Listens to the scene of the game. There is only one. Returns 0, or -1 when there is a scene already.
int BaseballSounds::AddScene(cTPScene* scene)
{
    int index = -1;
    if (mLastScene < 0) {
        mLastScene = 0;
        mScenes[mLastScene] = scene;
        CrowdSounds::Get()->AddScene(scene);
        index = mLastScene;
        mBackend = scene->mBackend;
        mEmotions = &scene->mUnk700->mEmotions;
        ConnectLibNodes(this, &scene->mSceneEventNode);
        ConnectLibNodes(this, scene->mBat);
        int away = mBackend->mGame.mState->mTeams[TEAM_AWAY].mRecord.mKey;
        int home = mBackend->mGame.mState->mTeams[TEAM_HOME].mRecord.mKey;
        mAmbience->Start(scene);
        mAmbience->SetBatter(scene->GetCurrentBatter());
        mAmbience->SetPitcher(scene->GetLineupPlayer(scene->mBackend->mGame.mState->mState.GetFieldingSide(), POSITION_PITCHER));
        mAmbience->SetTeam(0, home);
        mAmbience->SetTeam(1, away);
    }
    return index;
}

// Stops listening to the scene.
void BaseballSounds::RemoveScene(int scene)
{
    if (scene == 0) {
        DisconnectLibNodes(this, mScenes[scene]->GetLayerCamera(cTPScene::kMainLayer));
        DisconnectLibNodes(this, mScenes[scene]->mBat);
        CrowdSounds::Get()->RemoveScene(0);
        mScenes[scene] = 0;
        mBackend = 0;
        mEmotions = 0;
        mLastScene = -1;
        mAmbience->Stop();
    }
}

// Something has happened in the scene. Only the ball that hits a foul pole matters here: the events of the
// play come through the other OnEvent.
void BaseballSounds::OnEvent(int scene, int event, cGameEvent* payload, int value)
{
    if (event == BALLEVENT_FOUL_POLE_COLLISION) {
        cFoulPoleCollisionEvent* collision = GAME_EVENT(cFoulPoleCollisionEvent, payload, event);
        COORD3 position = collision->GetPosition();
        cTPScene* source = mScenes[scene];
        int speed = (int)collision->mSpeed;
        int distance;
        int angle;
        GetDirection(source, &distance, &angle, position);
        SoundBankManager::Get()->Play(SOUND_foul_pole, distance, angle, speed, 0);
    }
}

// The pitcher starts to throw: remembers where the fielders stand.
void BaseballSounds::OnPitchInitiated()
{
    mState.ClampLastPitch();
    mUnk700 = 0;
    float time = mScenes[0]->GetLastFrameTime();
    Say(SITUATION_PITCH_INITIATED, time);
    for (int i = POSITION_PITCHER; i <= POSITION_RIGHT_FIELD; ++i) {
        cPlayer* player = mScenes[0]->GetLineupPlayer(mState.mPitcher->mInt708, i);
        if (player) {
            mState.mFielders[i] = player->GetPosition();
        }
    }
}

// The pitch leaves the hand. Its place among the last pitches is taken, and what is known of it now is kept.
void BaseballSounds::OnPitchReleased()
{
    cBallActor* ball = mScenes[0]->mBall;
    ++mState.mUnk278;
    if (mScenes[0]->mUnk700->mPitcherAI->IsGoodAimInTargetIn()) {
        ++mState.mAimedInside[mState.mBattingSide ? 0 : 1];
    }
    mState.mLastPitch = (mState.mLastPitch + 1) & 7;
    mState.mPitches[mState.mLastPitch].mPitchout = mScenes[0]->mUnk700->mPitcherAI->mDelivery.mPitchout;
    if (mUnk714 == 1 && mState.mPitches[mState.mLastPitch].mPitchout == 0) {
        mUnk714 = 0;
    }
    mState.mPitches[mState.mLastPitch].mUnk4 = 0;
    mState.mPitches[mState.mLastPitch].mAimedOutside = 0;
    COORD2 target = mScenes[0]->mUnk700->mPitcherAI->GetPitchTarget();
    target.x = Abs(target.x * ball->mZoneHalfWidth) - ball->mZoneHalfWidth;
    target.y = Abs(target.y * (ball->mZoneHalfHeight * ball->GetBatterScale())) -
               ball->mZoneHalfHeight * ball->GetBatterScale();
    if (target.x >= 9.0f || target.y >= 9.0f) {
        mState.mPitches[mState.mLastPitch].mAimedOutside = 1;
    }
    mState.mPitches[mState.mLastPitch].mUnkC = 0;
    mState.mPitches[mState.mLastPitch].mType = ball->mPitch;
    mState.mPitches[mState.mLastPitch].mSpeed = 0;
    if (mState.mUnk284 > 0 && (mState.mUnk278 & 3) == 0) {
        --mState.mUnk284;
    }
    mState.SavePitchLocation(ball);
    mUnkFC = 1;
    mState.mUnk3BC = 0;
    mState.mBrokeBat = 0;
    mState.mUnk40C = 0;
    mState.mUnk414 = 0;
    mState.mUnk410 = 0;
    mTargetSaved = 0;
    PlayThrow(mScenes[0], ball, true, (int)ball->GetPitchSpeed());
    mSavedBall->mKind = ball->GetAction();
    mSavedBall->mPoseState = ball->GetPoseState();
    AddCue(CUE_SAVE_PITCH_SPEED, 5, 0);
    mAmbience->PlayPitch();
}

// Works out how fast the pitch will be at the plate, for the commentary.
void BaseballSounds::SavePitchSpeed()
{
    cBallActor* ball = mScenes[0]->mBall;
    float plateTime = ball->GetPlateTime();
    float now = ball->mFlightTime;
    COORD3 velocity = ball->GetVelocityAfter(plateTime - now);
    float speed = Length(velocity) * (1.0f / 17.6f);
    mState.mBallSpeed = (int)(speed / ball->mTimeScale + 0.5f);
    mState.mPitches[mState.mLastPitch].mSpeed = mState.mBallSpeed;
}

// The bat meets the ball. What the hit is worth is told in ten ticks.
void BaseballSounds::OnHit()
{
    for (int i = 0; i < mState.mRunnerCount; ++i) {
        mState.mRunners[i].mUnk14 = -1;
    }
    mHitTime = mScenes[0]->GetFrameTime();
    SaveLaunch();
    AddCue(CUE_JUDGE_HIT, 10, 0);
    mUnkDC = 1;
    SavePitchTarget();
}

// Remembers where the pitcher aimed, unless it is known.
void BaseballSounds::SavePitchTarget()
{
    if (!mTargetSaved) {
        COORD2 target = mScenes[0]->mUnk700->mPitcherAI->GetPitchTarget();
        mState.mPitches[mState.mLastPitch].mTarget = target;
        mState.mPitches[mState.mLastPitch].mTargetFromBatter = target;
        if (mState.mBatter->IsLeftHandedBatter()) {
            mState.mPitches[mState.mLastPitch].mTargetFromBatter.x = -target.x;
        }
        mTargetSaved = 1;
    }
}

// The ball is foul. When the hit has not been judged yet, this waits for it.
void BaseballSounds::OnFoul()
{
    ++mState.mFouls;
    if (mState.mStrikes == 2) {
        ++mState.mTwoStrikeFouls;
    }
    if (FindCue(CUE_JUDGE_HIT, 0, 0) == true) {
        AddCue(CUE_FOUL, 1, 0);
    } else if (!mHitByPitch && !mUnkE0) {
        mUnkE0 = 1;
        if (mState.mFair && mState.mHitType == 0) {
            mCrowd->PlayFoulContact(mState.mBattingSide, 0, GetCrowdArea(mState.mHitDepth, mState.mInStands), 1,
                                    mState.mCatchable, mState.mFlightTicks, GetCrowdSituation());
        }
        if (mState.mObviousFoul && mCrowd) {
            mCrowd->PlayFoulContact(mState.mBattingSide, mState.mHitType,
                                    GetCrowdArea(mState.mHitDepth, mState.mInStands), mState.mObviousFoul,
                                    mState.mCatchable, mState.mFlightTicks, GetCrowdSituation());
        }
        if (mState.mHitType == 0) {
            AddCue(CUE_FOUL_GROUNDER, 20, 0);
        } else {
            Say(SITUATION_FOUL, mScenes[0]->GetLastFrameTime());
        }
        bool behindPlate = mState.mLanding.x < 0.0f && mState.mLanding.z < 0.0f && mState.mHitDepth > 1
            && !mState.mCatchable;
        bool inStands = (mState.mLanding.x < 0.0f || mState.mLanding.z < 0.0f) && mState.mHitDepth > 1
            && !mState.mCatchable && mState.mInStands == 1;
        float heading = GetHeading(mState.mLanding) * 57.295773f;
        if (heading < -30.0f || heading > 120.0f) {
            mAmbience->PlayFoul(mState.mCatchable, behindPlate, mState.mFlightTicks, inStands);
        }
    }
}

// The commentators tell of a foul ball on the ground.
void BaseballSounds::SayFoulGrounder()
{
    Say(SITUATION_FOUL, mScenes[0]->GetLastFrameTime());
}

// The time of its cue has come, but nothing is told then.
void BaseballSounds::OnCloseAtFirst()
{
}

// Tells of a fly ball while it is still in the air.
void BaseballSounds::SayBallInFlight()
{
    Say(SITUATION_BALL_IN_FLIGHT, mScenes[0]->GetLastFrameTime());
}

// Remembers how the ball left the bat, and plays the sound of it.
void BaseballSounds::SaveLaunch()
{
    float azimuth;
    float elevation;
    float speed;
    mScenes[0]->mBall->GetLaunchParameters(azimuth, elevation, speed);
    speed *= 1.0f / 17.6f;
    mState.mUnk3BC = 1;
    mState.mBatShare = mScenes[0]->mUnk700->mUnk3A4->mSwing.mBatShare;
    mState.mUnk3C0 = mScenes[0]->GetLastFrameTime();
    mState.mBallSpeed = (int)speed;
    PlayBatHit(mScenes[0], (int)speed);
    StopFullCount();
}

// Not used. EA's own builds may have shown the masks.
void BaseballSounds::ShowHitMasks(int direction, int gap, int kind)
{
}

// Tells how a ground ball comes to the infielder who will have it at this time: by how often it bounces.
void PlayState::CountBounces(cPlayer* fielder, float time)
{
    if (fielder && fielder->IsInfieldSlot() && (mHitKind == HIT_WEAK_LINE_DRIVE || mHitKind == HIT_GROUNDER)) {
        cBallActor* ball = mPitcher->mScene->mBall;
        int bounces = 0;
        float rollTime = ball->FindNextEventTime(FLIGHT_STARTS_ROLLING, 0.0f);
        if (rollTime < time) {
            mHitKind = HIT_ROLLER;
        } else {
            float from = 0.0f;
            for (int i = 0; i <= 4; ++i) {
                float bounceTime = ball->FindNextEventTime(FLIGHT_GROUND, from);
                if (bounceTime < time) {
                    ++bounces;
                    from = bounceTime + 0.001f;
                } else {
                    break;
                }
            }
            if (bounces == 0) {
                mHitKind = HIT_GROUNDER;
            } else if (bounces == 1) {
                mHitKind = HIT_ONE_HOPPER;
            } else if (bounces == 2) {
                mHitKind = HIT_TWO_HOPPER;
            }
        }
    }
}

// Remembers how the batter took the pitch.
void BaseballSounds::SaveSwing()
{
    mState.mOfferKind = mScenes[0]->mUnk700->mUnk3A4->GetOfferKind();
}

// Judges the hit: what kind it is, where it comes down and who can get to it. The crowd and the
// commentators react.
void BaseballSounds::JudgeHit()
{
    cBallActor* ball = mScenes[0]->mBall;
    cAIManager* manager = mScenes[0]->mUnk700;
    cBatterAI* batterAI = manager->mUnk3A4;
    float flightTime = ball->mLandingTime - ball->mFlightTime;
    float peak = 0.0f;
    if (ball->mAction == 1) {
        peak = ball->GetPeakHeight() * (1.0f / 12.0f);
    }
    float azimuth;
    float elevation;
    float speed;
    ball->GetLaunchParameters(azimuth, elevation, speed);
    speed *= 1.0f / 17.6f;
    azimuth *= 57.295773f;
    elevation *= 57.295773f;
    bool canSay = true;
    float catchTime = ball->GetFirstSelectedEventTime(0) - ball->GetFlightTime();
    mState.mLanding = ball->GetPositionAfter(catchTime);
    if (!manager->mFielderAI->GetLiveBallCatchPoint(&mState.mCatchPoint) ||
        !manager->mFielderAI->PassesRunnerLivePlayCheck()) {
        mState.mCatchPoint = mState.mLanding;
    }
    ScaleBy(mState.mLanding, 1.0f / 12.0f);
    ScaleBy(mState.mCatchPoint, 1.0f / 12.0f);
    mState.mFielderTime = mScenes[0]->mUnk700->mFielderAI->GetFielderTimeLeft();
    mState.mFielder = mScenes[0]->mUnk700->mFielderAI->GetSelectedFielder();
    if (mState.mFielder) {
        mState.mUnk464 = ball->GetTimeUntilBelowSixFeet()
                - mScenes[0]->mUnk700->mFielderAI->EstimateFielderTravelTime(mState.mFielder)
            < 0.5f;
    }
    SaveSwing();
    mState.mSwingTiming = batterAI->GetTimingBand();
    mState.mObviousFoul = ball->IsFoul();
    mState.mUnk3D8 = ball->IsHomeRun();
    mState.mHitDistance = FlatLength(mState.mLanding);
    mState.mFlightTicks = (unsigned int)(flightTime * 60.0f);
    mState.mHitType = GetHitType(mState.mLanding, mState.IsBunt(), elevation, peak);
    mState.mHitSide = GetHitDirection(mState.mLanding, mState.mHitType == 0, azimuth);
    mState.mHitDepth = GetHitDepth(mState.mLanding, mState.mHitSide);
    mState.mCatchDepth = GetHitDepth(mState.mCatchPoint, mState.mHitSide);
    mState.mLandingArea = GetLandingArea(mState.mObviousFoul, mState.mLanding, mState.mHitSide, mState.mHitDepth, azimuth,
                                         mScenes[0]);
    mState.mHitKind = GetHitKind(mState.mLanding, azimuth, elevation, speed, peak, mState.mHitType,
                                 mState.mBatter->IsLeftHandedBatter(), mState.mHitDepth);
    mState.mHitStrength = GetHitStrength(mState.mHitType, mState.mBallSpeed);
    mState.mFair = mState.mLanding.x >= 0.0f && mState.mLanding.z >= 0.0f;
    mState.CountBounces(mState.mFielder, mState.mFielderTime);
    if (mState.mHitSide == 0 || mState.mHitSide == 1) {
        mState.mUnk3F4 = mState.mHitDistance > mUnk6C4;
    } else {
        mState.mUnk3F4 = mState.mHitDistance > mUnk6C0;
    }
    mState.mNearLine = (Abs(mState.mLanding.z) < 4.0f && mState.mLanding.x > 0.0f)
        || (Abs(mState.mLanding.x) < 4.0f && mState.mLanding.z > 0.0f);
    float margin = 10.0f;
    if (mScenes[0]->mBall->FindNextEventTime(FLIGHT_FOUL_POLE, 0.0f) >= 0.0f) {
        mState.mUnk3EC = 1;
        mState.mUnk3F0 = 1;
    } else {
        mState.mUnk3F0 = 0;
        mState.mUnk3EC = 0;
        if (mState.mUnk3F4) {
            if ((mState.mLanding.x < margin && mState.mLanding.x > -margin)
                || (mState.mLanding.z < margin && mState.mLanding.z > -margin)) {
                mState.mUnk3F0 = 1;
            }
        }
    }
    if (mState.mUnk3D8 && (mState.mLanding.z < margin || mState.mLanding.x < margin)) {
        mState.mUnk3D8 = 0;
    }
    mSavedBall->mKind = ball->GetAction();
    mSavedBall->mPoseState = ball->GetPoseState();
    mAmbience->PlayContact();
    FindCatcher(peak, flightTime);
    float fenceTime = ball->FindNextEventTime(FLIGHT_BALLPARK, 0.0f);
    float groundTime = ball->FindNextEventTime(FLIGHT_GROUND, 0.0f);
    float standsTime = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
    mState.mUnk550 = mState.mFielderTime > groundTime;
    if (mState.mFielderTime > 0.0f && !mState.mUnk550
        && (mState.mHitKind == HIT_WEAK_LINE_DRIVE || mState.mHitKind == HIT_GROUNDER
            || mState.mHitKind == HIT_ROLLER)) {
        mState.mHitKind = HIT_LINE_DRIVE;
    }
    if (standsTime > 0.0f && (groundTime < 0.0f || standsTime < groundTime)) {
        mState.mInStands = 1;
    } else if (groundTime > 0.0f && fenceTime > 0.0f) {
        if (fenceTime < groundTime) {
            mState.mAtWall = 1;
            mState.mCloseToWall = 1;
            mUnk6EC = 1;
        } else {
            COORD3 fence = ball->GetPositionAfter(fenceTime - ball->GetFlightTime());
            float fenceDistance = Length(fence) * (1.0f / 12.0f);
            if (fenceDistance > mState.mHitDistance
                && fenceDistance - mState.mHitDistance <= mTuning->GetNearWallDist()) {
                COORD3 bounce = ball->GetPositionAfter(groundTime - ball->GetFlightTime());
                float groundDistance = Length(bounce) * (1.0f / 12.0f);
                if (fenceDistance - groundDistance < mTuning->GetNearWallDist()) {
                    mState.mAtWall = 1;
                    if (fenceDistance - mState.mHitDistance <= 7.0f) {
                        mState.mCloseToWall = 1;
                    }
                }
            }
        }
    }
    if (mState.mHitType == 2 || mState.mHitType == 3 ||
        (mState.mHitType == 1 && ball->mLandingTime > 1.7f)) {
        AddCue(CUE_BALL_IN_FLIGHT, (int)(flightTime * 20.0f), 0);
    }
    if (mState.mFair == 1 && mState.mUnk410 == 1 && canSay) {
        Say(SITUATION_UNCATCHABLE, mScenes[0]->GetLastFrameTime() + 0.2f);
        canSay = false;
    }
    if ((mState.mHitType == 0 || mState.mHitType == 1 || mState.mHitKind == HIT_WEAK_LINE_DRIVE)
        && mState.mFair == 1) {
        if (mState.mLandingArea == 5 && canSay) {
            float time = FindBallTime(kPastMoundDistance);
            AddCue(CUE_PAST_MOUND, (unsigned int)(time * 60.0f), 0);
            canSay = false;
        }
        float time = FindPastInfieldTime();
        if (time > 0.0f) {
            AddCue(CUE_BALL_THROUGH, (unsigned int)(time * 60.0f), 0);
        }
    }
    float sayTime = mScenes[0]->GetLastFrameTime() + 0.4f;
    if (mState.mCatchable == 1 && mState.mHitDepth == 0) {
        sayTime = mScenes[0]->GetLastFrameTime() + 0.2f;
    } else if ((mState.mHitDepth == 1 || mState.mHitDepth == 2 || mState.mHitDepth == 3) && mState.mHitType <= 1) {
        sayTime = mScenes[0]->GetLastFrameTime() + FindPastInfieldTime();
    }
    if (mState.mInStands && mState.mNearLine && canSay) {
        Say(SITUATION_LONG_FOUL, sayTime);
        canSay = false;
        mUnkE0 = 1;
    }
    if (!mState.mObviousFoul) {
        if (mCrowd) {
            mCrowd->PlayHitContact(mState.mBattingSide, mState.mHitType, GetCrowdDepth(mState.mHitDepth),
                                   mState.mCatchable, mState.mFlightTicks, GetCrowdSituation());
            CrowdSounds::Get()->KeepExcited();
        }
        if (canSay) {
            Say(SITUATION_HIT, sayTime);
        }
        mAmbience->PlayBallInPlay();
    } else if (!mUnkE0 && !mState.mFielder) {
        mUnkE0 = 1;
        if (mCrowd) {
            mCrowd->PlayFoulContact(mState.mBattingSide, mState.mHitType,
                                    GetCrowdArea(mState.mHitDepth, mState.mInStands), mState.mObviousFoul,
                                    mState.mCatchable, mState.mFlightTicks, GetCrowdSituation());
        }
        if (mState.mHitType == 0) {
            AddCue(CUE_FOUL_GROUNDER, 20, 0);
        } else if (mState.mObviousFoul) {
            Say(SITUATION_FOUL, mScenes[0]->GetLastFrameTime());
        } else {
            Say(SITUATION_FOUL, mScenes[0]->GetLastFrameTime() + catchTime - 0.2f);
        }
        bool behindPlate = mState.mLanding.x < 0.0f && mState.mLanding.z < 0.0f && mState.mHitDepth > 1
            && !mState.mCatchable;
        bool inStands = (mState.mLanding.x < 0.0f || mState.mLanding.z < 0.0f) && mState.mHitDepth > 1
            && !mState.mCatchable && mState.mInStands == 1;
        float heading = GetHeading(mState.mLanding) * 57.295773f;
        if (heading < -30.0f || heading > 120.0f) {
            mAmbience->PlayFoul(mState.mCatchable, behindPlate, mState.mFlightTicks, inStands);
        }
    }
    if ((mState.mFair || !mState.mObviousFoul) && mState.mHitDepth == 3 && mCrowd) {
        if (mState.mBattingSide == 0) {
            mCrowd->StartExcited();
        } else {
            mCrowd->StartAngry();
        }
    }
    ShowHitMasks(HitDirectionToMask(mState.mHitDepth, mState.mLandingArea, mState.mHitSide,
                                    mState.mAtWall, mState.mCloseToWall, mScenes[0]),
                 InfieldGapToMask(mState.mHitDepth, mState.mCatchDepth, mState.mLandingArea,
                                  mState.mHitType, mState.mHitKind, mScenes[0], &mState.mUnk468,
                                  &mState.mUnk474, &mState.mUnk480),
                HitKindToMask(mState.mHitKind));
}

// When the ball has gone six feet past the second baseman, or past the infielder who can catch it.
float BaseballSounds::FindPastInfieldTime()
{
    float distance = Length(mScenes[0]->GetLineupPlayer(4, POSITION_SECOND_BASE)->GetPosition()) * (1.0f / 12.0f) + 6.0f;
    if (mUnk718) {
        if (mUnk718->mInt460 >= POSITION_FIRST_BASE && mUnk718->mInt460 <= POSITION_SHORTSTOP) {
            distance = Length(mUnk718->GetPosition()) * (1.0f / 12.0f);
            distance += 6.0f;
        }
    }
    return FindBallTime(distance);
}

// When the ball will be this many feet away from the plate, or -1 when it never will.
float BaseballSounds::FindBallTime(float distance)
{
    cBallActor* ball = mScenes[0]->mBall;
    bool found = false;
    float ballDistance = 0.0f;
    float time = 0.3f;
    float end = ball->GetRemainingTime();
    do {
        ballDistance = Length(ball->GetPositionAfter(time)) * (1.0f / 12.0f);
        if (ballDistance >= distance) {
            found = true;
            break;
        }
        time += 0.1f;
    } while (time < end);
    if (!found) {
        time = -1.0f;
    } else {
        time += 0.1f;
    }
    return time;
}

// Keeps for the commentators what a fielder did with a ball that was not caught.
void BaseballSounds::SaveMiss(cCaughtEvent* event)
{
    mLastFielder = event->mPlayer;
    mDetails.mMiss.mPlayer = event->mPlayer;
    mDetails.mMiss.mDistance = event->mDistance;
    mDetails.mMiss.mDifficulty = event->mDifficulty;
    mDetails.mMiss.mIsJuggle = event->mIsJuggle;
    mDetails.mMiss.mIsBareHand = event->mIsBareHand;
    mDetails.mMiss.mIsBackHand = event->mIsBackHand;
    mDetails.mMiss.mIsOverShoulder = event->mIsOverShoulder;
    mDetails.mMiss.mKind = event->mKind;
    mDetails.mMiss.mIsKind6 = mDetails.mMiss.mKind == 6;
}

// Keeps for the commentators how a fielder caught the ball.
void BaseballSounds::SaveCatch(cCaughtEvent* event)
{
    mDetails.mCatch.mPlayer = event->mPlayer;
    mDetails.mCatch.mUnk14 = event->mUnk24;
    mDetails.mCatch.mDifficulty = event->mDifficulty;
    mDetails.mCatch.mIsJuggle = event->mIsJuggle;
    mDetails.mCatch.mIsBareHand = event->mIsBareHand;
    mDetails.mCatch.mIsBackHand = event->mIsBackHand;
    mDetails.mCatch.mIsOverShoulder = event->mIsOverShoulder;
    mDetails.mCatch.mKind = event->mKind;
    mDetails.mCatch.mUnk0C = 0;
    mDetails.mCatch.mRunnerForced = 0;
    mDetails.mCatch.mBallKind = mSavedBall->mKind;
    mDetails.mCatch.mIsOut = event->mIsOut;
    if (mDetails.mCatch.mKind == 6 || mDetails.mCatch.mKind == 8) {
        mDetails.mCatch.mIsOverShoulder = 0;
        mUnk108 = 1;
    } else if (mDetails.mCatch.mKind == 3 || mDetails.mCatch.mKind == 5) {
        mUnk108 = 1;
    }
    cPlayer* player = event->mPlayer;
    if (player && player->IsInfieldSlot() && mSavedBall->mKind == 3 && event->mNearestBase != -1
        && player->mScene->mUnk700->mRunnerAI->FindRunnerForMovementBase(event->mNearestBase)) {
        mDetails.mCatch.mRunnerForced = 1;
        if (event->mOutBase == -1) {
            mDetails.mCatch.mUnk0C = 1;
        }
    }
}

// A fielder catches the ball, or does not. The commentators tell of it when there is something to tell, and
// the crowd and the ballpark's own speakers react.
void BaseballSounds::OnCaught()
{
    cCaughtEvent* event = GAME_EVENT(cCaughtEvent, mPayload, PLAYEREVENT_CAUGHT);
    mCatch = *event;
    mUnk770 = mState.mPitcher->mScene->GetFrameTime();
    float difficulty = event->mDifficulty;
    int kind = event->mKind;
    cPlayer* player = event->mPlayer;
    int position = player->mInt460;
    cBallActor* ball = player->mHeldBall;
    if (event->mCaught == 1) {
        if (mScenes[0]->mBall == ball) {
            if (FindCue(CUE_MISSED_DIVE, 0, 0) == true) {
                RemoveCue(CUE_MISSED_DIVE, 0);
            }
            if (FindCue(CUE_MISSED_JUMP, 0, 0) == true) {
                RemoveCue(CUE_MISSED_JUMP, 0);
            }
            mLastFielder = 0;
            mUnk710 = 0;
            if (kind == 5 && player->GetNearestBase(0) == 0) {
                float batterDistance = FlatLength(Subtract(mState.mBatter->GetPosition(), kBasePositions[0])) * (1.0f / 12.0f);
                float fielderDistance = FlatLength(Subtract(player->GetPosition(), kBasePositions[0])) * (1.0f / 12.0f);
                if (batterDistance <= 15.0f && fielderDistance <= 5.0f) {
                    AddCue(CUE_CLOSE_AT_FIRST, 20, 0);
                }
            }
            if (!mUnk100) {
                SaveCatch(event);
                mDetails.mCatch.mAfterWall = 0;
                const cBallFlightEntry* last = ball->FindPreviousEvent(ball->mFlightTime);
                if (last && last->mKind == 11 &&
                    (last->GetPoseState() == 3 || last->GetPoseState() == 4)) {
                    if (ball->mFlightTime - last->mTime < 1.0f) {
                        float distance = FlatDistanceSquared(last->mPosition, player->GetPosition());
                        if (distance <= 9216.0f) {
                            mDetails.mCatch.mAfterWall = 1;
                        }
                    }
                }
                cFielderAI* fielderAI = mScenes[0]->mUnk700->mFielderAI;
                float fieldTime;
                float throwTime;
                float runTime = mState.mBatter->GetRunTime(kBasePositions[0], 4, 8);
                fielderAI->EstimateFieldingTimesAtBase(0, &fieldTime, &throwTime, -1);
                mState.mUnk554 = fieldTime < runTime;
                Say(SITUATION_CATCH, mScenes[0]->GetLastFrameTime());
                if (mDetails.mCatch.mRunnerForced && mDetails.mCatch.mUnk0C) {
                    mUnk7DC = player->GetNearestBase(0);
                    AddCue(CUE_FORCE_PLAY, 20, 0);
                }
            }
            if (mSavedBall->mPoseState == 3 || mSavedBall->mPoseState == 4) {
                float time = ball->mFlightTime - 1.0f / 60.0f;
                float speed = Length(ball->mFlight->SampleVelocity(time)) * (1.0f / 17.6f);
                int mph = (int)(float)floor(speed);
                PlayCatch(mScenes[0], position, mSavedBall->mKind, mph);
            }
            switch (mSavedBall->mKind) {
            case 1:
                if (mSavedBall->mPoseState != 3) {
                    int fielderPosition = event->mPlayer->mInt460;
                    if ((mState.mHitType == 0 || mState.mHitKind == HIT_WEAK_LINE_DRIVE)
                        && (fielderPosition >= POSITION_PITCHER && fielderPosition <= POSITION_SHORTSTOP)
                        && mState.mFair == 1 && !mUnkE0) {
                        mDetails.mStop.mPlayer = event->mPlayer;
                        mDetails.mStop.mDifficulty = event->mDifficulty;
                        mDetails.mStop.mIsJuggle = event->mIsJuggle;
                        mDetails.mStop.mIsBareHand = event->mIsBareHand;
                        mDetails.mStop.mIsBackHand = event->mIsBackHand;
                        mDetails.mStop.mIsOverShoulder = event->mIsOverShoulder;
                        mDetails.mStop.mKind = event->mKind;
                        mDetails.mStop.mOutBase = event->mOutBase;
                        Say(SITUATION_GROUND_BALL_STOP, mScenes[0]->GetLastFrameTime());
                    }
                    if ((mState.mHitType == 0 || mState.mHitType == 1) && (difficulty > 0.5f || kind == 6)) {
                        if (mState.mBattingSide == 1) {
                            CrowdSounds::React(CROWD_CHEER, CROWD_MED, 0);
                        } else {
                            CrowdSounds::React(CROWD_OH, CROWD_MED, 0);
                        }
                    }
                    if ((mState.mHitType == 2
                         || (fielderPosition >= POSITION_LEFT_FIELD && fielderPosition <= POSITION_RIGHT_FIELD))
                        && mScenes[0]->mBackend->mSettings->GetController(mState.mBattingSide == 0) != -1) {
                        AddCue(CUE_CALL_FOR_BALL, 2, 0);
                    }
                }
                break;
            case 2:
                if (position == POSITION_CATCHER) {
                    cPlayerAction* action = event->mPlayer->mActions;
                    if (action) {
                        cCatchGoal* goal = action->GetCatch();
                        if (goal && goal->GetAnimation() == kCatchPitchBlock) {
                            Say(SITUATION_PITCH_BLOCKED, mScenes[0]->GetLastFrameTime());
                        }
                    }
                    mAmbience->SingWaitingChant();
                }
                StopFullCount();
                break;
            case 3:
                break;
            case 4:
                StopFullCount();
                break;
            }
            mSavedBall->mKind = ball->GetAction();
            mSavedBall->mPoseState = ball->GetPoseState();
            mUnkF0 = 1;
            if (mState.mBattingSide == 1 && (kind == 3 || kind == 6)) {
                mAmbience->ChooseChantForCatch(event->mPlayer);
            }
            if (mScenes[0]->mBackend->mSettings->GetController(event->mPlayer->mInt708) != -1) {
                int base = event->mOutBase;
                if (base >= 0 && base <= 3) {
                    for (int i = 0; i < mState.mRunnerCount; ++i) {
                        cPlayer* runner = mState.mRunners[i].mPlayer;
                        if (!runner->GetFlag04_2() && runner->GetForceBase(0) == -1) {
                            int from = mState.mRunners[i].mBase;
                            if (from == base - 1) {
                                float ahead = DistanceSquaredToBase(runner, base);
                                float behind = DistanceSquaredToBase(runner, from);
                                if (ahead > 90000.0f && behind > 90000.0f && runner != mUnk71C) {
                                    mUnk71C = runner;
                                }
                            }
                        }
                    }
                }
            }
        } else if (IsHeard(mScenes[0], ball, player)) {
            PlayWarmupCatch(mScenes[0], player);
        }
    } else {
        int play = event->mPlay;
        if (play == 1 && !mState.mInStands) {
            cBallActor* sceneBall = mScenes[0]->mBall;
            float distance = Length(Subtract(player->GetPosition(), sceneBall->GetPosition())) * (1.0f / 12.0f);
            if (event->mPlayer->mInt460 != POSITION_CATCHER && distance <= 15.0f && !mUnk110) {
                mUnk110 = 1;
                if (mState.mFair == 1 && !mUnkE0) {
                    SaveMiss(event);
                    if (kind == 6) {
                        mLastFielder = event->mPlayer;
                        AddCue(CUE_MISSED_DIVE, 20, 0);
                    } else if (kind == 5 || kind == 7) {
                        mLastFielder = event->mPlayer;
                        AddCue(CUE_MISSED_JUMP, 20, 0);
                    } else {
                        Say(SITUATION_MISSED_BALL, mScenes[0]->GetLastFrameTime());
                    }
                } else if (sceneBall->mPoseState == 3) {
                    SaveMiss(event);
                    if (kind >= 5 && kind <= 7) {
                        mLastFielder = event->mPlayer;
                        AddCue(CUE_MISSED_FOUL, 20, 0);
                    } else {
                        Say(SITUATION_MISSED_BALL, mScenes[0]->GetLastFrameTime());
                    }
                }
            }
        } else if (play >= 2 && play <= 4) {
            if (mCrowd) {
                mCrowd->PlayCatch(mState.mBattingSide, GetCrowdSituation());
            }
            mDetails.mLoss.mIsOverhead = event->mIsOverhead;
            mDetails.mLoss.mPlayer = event->mPlayer;
            mDetails.mLoss.mThrower = event->mThrower;
            mDetails.mLoss.mPlay = play;
            Say(SITUATION_LOOSE_BALL, mScenes[0]->GetLastFrameTime());
        }
    }
    mPayload = 0;
}

// Whether a ball that is not in play is close enough to be heard: only the one the picture shows is.
bool BaseballSounds::IsHeard(cTPScene* scene, cBallActor* ball, cPlayer* player)
{
    bool heard;
    if (scene->mBall == ball) {
        heard = true;
    } else if (scene->IsScriptHeld()) {
        heard = scene->mManagerMenuSide == player->mInt708;
    } else if (scene->GetLayerPlayback(cTPScene::kMainLayer)->IsPlayingBullpen()) {
        heard = true;
    } else {
        heard = player->mSlot >= 0 && player->mSlot <= 1;
    }
    return heard;
}

// The pitcher throws to a base to keep the runner close.
void BaseballSounds::OnPickoffThrow()
{
    cPickoffThrowEvent* event = GAME_EVENT(cPickoffThrowEvent, mPayload, PLAYEREVENT_PICK_OFF_THROW);
    int base = event->mBase;
    mPayload = 0;
    if (base >= 0 && base <= 2 && mState.mBases[base].mPlayer) {
        mDetails.mBase = base;
        ++mState.mUnk284;
        ++mState.mUnk60[base];
        mState.mUnk418 = 0;
        Say(SITUATION_PICKOFF_THROW, mScenes[0]->GetLastFrameTime());
        if (mCrowd) {
            mCrowd->PlayPickoffThrow(mState.mBattingSide, mState.mUnk284);
        }
        if (mState.mBattingSide == 0) {
            mAmbience->PlayPickoffs(mState.mUnk284);
        }
        mAmbience->PlayPickoffAttempt();
    }
    mUnk6D0 = 1;
}

// A throw goes past the fielder that it was for.
void BaseballSounds::OnWildThrow()
{
    cWildThrowEvent* event = GAME_EVENT(cWildThrowEvent, mPayload, PLAYEREVENT_WILD_THROW);
    mDetails.mWildThrow.mUnk00 = event->mUnk8;
    mDetails.mWildThrow.mUnk04 = event->mUnkC;
    Say(SITUATION_WILD_THROW, mScenes[0]->GetLastFrameTime());
    mUnk710 = 1;
    mPayload = 0;
}

// The next throw is to a fielder who will throw it on.
void BaseballSounds::OnRelayThrow()
{
    mUnk114 = 1;
}

// Nothing to do: the throw itself is told.
void BaseballSounds::OnStealThrow()
{
}

// A fielder throws the ball. The commentators tell of it one tick later.
void BaseballSounds::OnThrow()
{
    mLastHitPlayer = 0;
    cThrowEvent* event = GAME_EVENT(cThrowEvent, mPayload, PLAYEREVENT_THROW);
    cBallActor* ball = event->mBall;
    mState.mBallSpeed = (int)ball->GetPitchSpeed();
    cPlayer* thrower = event->mPlayer;
    if (ball == mScenes[0]->mBall) {
        PlayThrow(mScenes[0], ball, false, mState.mBallSpeed);
        mState.mFlightTicks = (unsigned int)((ball->mLandingTime - ball->mFlightTime) * 60.0f);
        ++mState.mThrows;
        mThrower = thrower;
        mReceiver = event->mReceiver;
        mSavedBall->mKind = ball->GetAction();
        mSavedBall->mPoseState = ball->GetPoseState();
        if (event->mIsTracked) {
            mUnk114 = 1;
        }
        AddCue(CUE_THROW, 1, 0);
    } else if (mScenes[0]->IsScriptHeld() || mScenes[0]->GetLayerPlayback(cTPScene::kMainLayer)->IsPlayingBullpen()) {
        if (IsHeard(mScenes[0], ball, thrower)) {
            PlayThrow(mScenes[0], ball, false, mState.mBallSpeed);
        }
    }
    mPayload = 0;
}

// The fielder thinks better of a throw.
void BaseballSounds::OnCancelThrow()
{
    Say(SITUATION_CANCEL_THROW, mScenes[0]->GetLastFrameTime());
}

// The commentators tell of a throw.
void BaseballSounds::SayThrow()
{
    if (!(mUnk100 || FindCue(CUE_CHECK_PLAY_END, 0, 0) || FindCue(CUE_PLAY_SETTLED, 0, 0)) || mIntentional == 1) {
        if (mUnk710 == 1) {
            int ticks = mState.mFlightTicks / 4;
            if (ticks > 60) {
                ticks = 60;
            }
            AddCue(CUE_BAD_THROW, ticks, 0);
        }
        if (!mUnk6D0) {
            mDetails.mThrow.mSpeed = mState.mBallSpeed;
            mDetails.mThrow.mThrower = mThrower;
            mDetails.mThrow.mReceiver = mReceiver;
            if (mIntentional) {
                mDetails.mThrow.mUnk0C = 1;
                if (mState.mBases[mDetails.mThrow.mReceiver->GetNearestBase(0)].mPlayer) {
                    Say(SITUATION_BASE_THROW, mScenes[0]->GetLastFrameTime());
                }
            } else if (mScenes[0]->mUnk700->GetBatterRunning()) {
                mDetails.mThrow.mUnk0C = 1;
            } else {
                mDetails.mThrow.mUnk0C = 0;
            }
            Say(SITUATION_THROW, mScenes[0]->GetLastFrameTime());
            if (mUnk114) {
                mDetails.mPosition = mReceiver->mInt460;
                Say(SITUATION_RELAY_THROW, mScenes[0]->GetLastFrameTime());
                mUnk114 = 0;
            }
        }
    }
    mUnk6D0 = 0;
}

// The commentators tell of a throw that missed, while it is still on its way.
void BaseballSounds::SayBadThrow()
{
    if (mScenes[0]->mBall->mAction == 3) {
        Say(SITUATION_BAD_THROW, mScenes[0]->GetLastFrameTime());
    }
}

// The ball hits the ground or a wall. What a hit does the first time is told.
void BaseballSounds::OnBallCollide()
{
    cBallActor* ball = mScenes[0]->mBall;
    Say(SITUATION_BALL_BOUNCE, mScenes[0]->GetLastFrameTime());
    if (mSavedBall->mKind == 1) {
        if (mUnkF8 == 1 && !mState.mInStands) {
            COORD3 position = Scale(ball->GetPosition(), 1.0f / 12.0f);
            if (position.x >= 0.0f && position.z >= 0.0f) {
                if (mUnk6EC == 1 && !mLastHitPlayer) {
                    Say(SITUATION_HIT_WALL, mScenes[0]->GetLastFrameTime());
                    if (mCrowd) {
                        mCrowd->PlayLandFair(mState.mBattingSide, GetCrowdDepth(mState.mHitDepth), GetCrowdSituation());
                    }
                } else if (mState.mHitType >= 1 && mState.mHitType <= 3) {
                    if (mCrowd && !mUnk10C && !mUnk708) {
                        if (mState.mAtWall == 1) {
                            Say(SITUATION_SHORT_OF_WALL, mScenes[0]->GetLastFrameTime());
                        } else {
                            mCrowd->PlayLandFair(mState.mBattingSide, GetCrowdDepth(mState.mHitDepth), GetCrowdSituation());
                            Say(SITUATION_LANDED_FAIR, mScenes[0]->GetLastFrameTime());
                        }
                    }
                }
            } else if (mState.mHitType != 0 && mState.mHitType != 4) {
                Say(SITUATION_LANDED_FOUL, mScenes[0]->GetLastFrameTime());
                if (mCrowd) {
                    mCrowd->PlayLandFoul(mState.mBattingSide, mState.mHitType,
                                         GetCrowdArea(mState.mHitDepth, mState.mInStands), mState.mObviousFoul);
                }
            }
        }
    } else if (mSavedBall->mKind == 2) {
        StopFullCount();
    }
    mSavedBall->mKind = ball->GetAction();
    mSavedBall->mPoseState = ball->GetPoseState();
    mUnkF8 = 0;
}

// Starts the sounds of the ballpark, once for a game.
void BaseballSounds::Start()
{
    MEM_validateclasses();
    if (!mUnk704) {
        Commentary::Get()->Stop();
        int mode = AUDIOMODE_BASEBALL;
        CrowdSounds::Get()->StopNoise(true);
        if (mBackend->mConditions->mPark == PARK_OWNER) {
            mode = AUDIOMODE_CREATE_BALLPARK;
        }
        StreamPlayer::Get()->ReopenStreams(mode);
        CrowdSounds::Get()->Reload(mode);
        CrowdSounds::Get()->SetIntensity(mEmotions->CalculateBaseIntensity(), false);
        CrowdSounds::Get()->RaiseIntensity(mEmotions->CalculateBaseIntensity());
        CrowdSounds::Get()->SetTension(0.0f);
        CrowdSounds::Get()->StartNoise(mode);
        CrowdSounds::Get()->RaiseIntensity(mEmotions->CalculateBaseIntensity());
        Commentary::Get()->StartGame();
        mUnk704 = 1;
    }
    MEM_validateclasses();
}

// Does nothing, and nothing adds its cue.
void BaseballSounds::OnUnusedCue()
{
}

// The game begins.
void BaseballSounds::OnEnterGame()
{
    Reset();
}

// Remembers how far out the outfielders stand, for the next hit.
void BaseballSounds::SaveOutfielders()
{
    COORD3 left = mScenes[0]->GetLineupPlayer(mScenes[0]->mBackend->mGame.mState->mState.GetFieldingSide(), POSITION_LEFT_FIELD)->GetPosition();
    COORD3 center = mScenes[0]->GetLineupPlayer(mScenes[0]->mBackend->mGame.mState->mState.GetFieldingSide(), POSITION_CENTER_FIELD)->GetPosition();
    COORD3 right = mScenes[0]->GetLineupPlayer(mScenes[0]->mBackend->mGame.mState->mState.GetFieldingSide(), POSITION_RIGHT_FIELD)->GetPosition();
    SetOutfielders(left, center, right);
}

// A runner or the batter is out. Works out how close the play was, and has the crowd, the people in the
// ballpark and the commentators react to it.
void BaseballSounds::OnRunnerOut()
{
    int i;
    cRunnerOutEvent* event = GAME_EVENT(cRunnerOutEvent, mPayload, UMPIREEVENT_RUNNEROUT);
    int out = mState.mOuts;
    mUnkD8 = 1;
    ++mState.mOutsOnPlay;
    mState.mOuts = out + 1;
    if (mState.mOuts == 3 && !mScenes[0]->mBackend->IsGameOver()) {
        AddCue(CUE_INNING_BREAK, 120, 0);
    }
    mState.mUnk10C = -1;
    mState.mUnk108 = 0;
    for (i = mState.mRunnerCount - 1; i >= 0; --i) {
        if (!mState.mRunners[i].mPlayer->GetFlag04_2()) {
            ++mState.mUnk108;
            mState.mUnk10C = i;
        }
    }
    mState.mPlayOuts[out].mKind = event->mKind;
    mState.mPlayOuts[out].mRunner = 0;
    if (event->mRunnerIndex != NO_ROSTER_INDEX) {
        mState.mPlayOuts[out].mRunner = mScenes[0]->GetRosterPlayer(mState.mBattingSide, event->mRunnerIndex);
    }
    mState.mPlayOuts[out].mFielder = 0;
    if (event->mFielderIndex != NO_ROSTER_INDEX) {
        mState.mPlayOuts[out].mFielder = mScenes[0]->GetRosterPlayer(mState.mBattingSide == 0, event->mFielderIndex);
    }
    mState.mPlayOuts[out].mBase = event->mBase;
    float distance = 1000.0f;
    if (mState.mPlayOuts[out].mBase != -1) {
        distance = FlatLength(Subtract(mState.mPlayOuts[out].mRunner->GetPosition(),
                                       kBasePositions[mState.mPlayOuts[out].mBase])) * (1.0f / 12.0f);
    }
    if (mUnk724 == mState.mPlayOuts[out].mRunner) {
        mDetails.mFlag = 1;
        Say(SITUATION_COLLISION_END, mScenes[0]->GetLastFrameTime());
    }
    mState.mPlayOuts[out].mClose = 0;
    mState.mPlayOuts[out].mEasy = 0;
    if (mState.mPlayOuts[out].mKind >= OUT_TAGGED && mState.mPlayOuts[out].mKind <= OUT_AT_BASE) {
        if (distance <= mTuning->GetClosePlayOutDist()) {
            int justCaught = 0;
            if (mCatch.GetPlayer() == mState.mPlayOuts[out].mFielder && mCatch.GetNearestBase() == mState.mPlayOuts[out].mBase) {
                float held = mState.mPitcher->mScene->GetLastFrameTime() - mUnk770;
                justCaught = held > mTuning->GetClosePlayOutCatchTimeDelta();
            }
            if (!justCaught) {
                for (i = mState.mRunnerCount - 1; i >= 0; --i) {
                    if (mState.mRunners[i].mPlayer == mState.mPlayOuts[out].mRunner) {
                        if (mState.mRunners[i].mBase < mState.mPlayOuts[out].mBase
                            || mState.mPlayOuts[out].mKind != OUT_TAGGED) {
                            mState.mPlayOuts[out].mClose = 1;
                        }
                        break;
                    }
                }
            }
        }
        if (!mState.mPlayOuts[out].mClose && distance >= mTuning->GetEasyPlayOutDist()) {
            mState.mPlayOuts[out].mEasy = 1;
        }
        if (mState.mHitType == 0 && mState.mBatter == mState.mPlayOuts[out].mRunner) {
            mAmbience->PlayPoorRunner(mState.mBatter);
        }
    }
    int putOut = 0;
    switch (mState.mPlayOuts[out].mKind) {
    case OUT_TAGGED:
        putOut = 1;
        if (mCrowd) {
            mCrowd->PlayForceOut(mState.mBattingSide, mState.mOuts, mState.mPlayOuts[out].mClose, GetGameState(),
                                 mState.mRunsScored > 0, GetCrowdSituation());
        }
        mDetails.mOut.mIndex = out;
        mDetails.mOut.mUnk04 = 0;
        if (mState.mPlayOuts[out].mBase != -1) {
            float runnerDistance = Length(Subtract(mState.mPlayOuts[out].mRunner->GetPosition(),
                                                       kBasePositions[mState.mPlayOuts[out].mBase])) * (1.0f / 12.0f);
            if (runnerDistance > 5.0f) {
                mState.mPlayOuts[out].mBase = -1;
            }
        }
        if (mScenes[0]->mBall->mAttachedPlayer->mInt460 == POSITION_CATCHER) {
            Say(SITUATION_FORCE_OUT, mScenes[0]->GetLastFrameTime() + 0.2f);
        } else {
            Say(SITUATION_FORCE_OUT, mScenes[0]->GetLastFrameTime());
        }
        break;
    case OUT_AT_BASE:
        putOut = 1;
        if (mCrowd) {
            mCrowd->PlayForceOut(mState.mBattingSide, mState.mOuts, mState.mPlayOuts[out].mClose, GetGameState(),
                                 mState.mRunsScored > 0, GetCrowdSituation());
        }
        if (mState.mOutsOnPlay != 1 || !mUnk6E4 || mState.mUnk38 || mState.mPlayOuts[out].mBase == 3) {
            if (IsBallAtBase(mState.mPlayOuts[out].mRunner, mState.mPlayOuts[out].mBase) == 1) {
                mDetails.mOut.mIndex = out;
                mDetails.mOut.mUnk04 = 1;
                if (mState.mPlayOuts[out].mClose) {
                    Say(SITUATION_FORCE_OUT, mScenes[0]->GetLastFrameTime() + 0.9f);
                } else {
                    Say(SITUATION_FORCE_OUT, mScenes[0]->GetLastFrameTime());
                }
            }
            if (mSavedBall->mKind == 3 && mSavedBall->mPoseState == 4) {
                mDetails.mPlayer = mState.mPlayOuts[out].mFielder;
                if (mState.mPlayOuts[out].mClose) {
                    Say(SITUATION_BOUNCED_THROW, mScenes[0]->GetLastFrameTime() + 0.9f);
                } else {
                    Say(SITUATION_BOUNCED_THROW, mScenes[0]->GetLastFrameTime());
                }
            }
        }
        if (FindCue(CUE_FORCE_PLAY, 0, 0) && mState.mPlayOuts[out].mBase == mUnk7DC) {
            RemoveCue(CUE_FORCE_PLAY, 0);
        }
        break;
    case OUT_PICKED_OFF:
        if (mCrowd) {
            mCrowd->PlayForceOut(mState.mBattingSide, mState.mOuts, mState.mPlayOuts[out].mClose, GetGameState(),
                                 mState.mRunsScored > 0, GetCrowdSituation());
        }
        mDetails.mOut.mIndex = out;
        Say(SITUATION_PICKED_OFF, mScenes[0]->GetLastFrameTime());
        break;
    case OUT_CAUGHT_STEALING:
        if (mCrowd) {
            mCrowd->PlaySteal(mState.mBattingSide, 0, GetCrowdSituation());
        }
        mDetails.mOut.mIndex = out;
        if (mScenes[0]->mBall->mAttachedPlayer->mInt460 == POSITION_CATCHER) {
            Say(SITUATION_TAGGED_OUT, mScenes[0]->GetLastFrameTime() + 0.2f);
        } else {
            Say(SITUATION_TAGGED_OUT, mScenes[0]->GetLastFrameTime());
        }
        ++mUnk6F4;
        break;
    case OUT_FLY:
        if (!mState.IsBunt() || mState.mStrikes <= 1 || mState.mFair) {
            mFlyOut = out;
            AddCue(CUE_FLY_OUT, 1, 0);
        }
        putOut = 1;
        break;
    case OUT_STRIKEOUT:
        putOut = 1;
        SaveThirdStrike();
        mStrikeout = out;
        if (mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            Say(SITUATION_CHECKED_SWING, mScenes[0]->GetLastFrameTime());
        } else if (mState.mUnk40C) {
            cUmpireSignalEvent signal;
            signal.Set(mScenes[0]->GetUmpire(0), UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING);
            RaiseEvent(&mScenes[0]->mSceneEventNode, signal.GetCode(), &signal, 0, 0);
            AddCue(CUE_STRIKEOUT, 1, 0);
        } else {
            AddCue(CUE_STRIKEOUT, 8, 0);
        }
        break;
    }
    mAmbience->SetRunners(GetRunnerOnFirst(mScenes[0]) != 0, GetRunnerOnSecond(mScenes[0]) != 0,
                          GetRunnerOnThird(mScenes[0]) != 0);
    mAmbience->SetScore(mBackend->mGame.mState->mTeams[TEAM_HOME].GetRuns(), mBackend->mGame.mState->mTeams[TEAM_AWAY].GetRuns());
    int unknown = mState.mPlayOuts[out].mKind == OUT_CAUGHT_STEALING && mState.mPlayOuts[out].mRunner != mUnk71C;
    if (unknown) {
        unknown = 0;
        for (i = 0; i < mState.mRunnerCount; ++i) {
            const PlayRunner& runner = mState.mRunners[i];
            if (runner.mPlayer == mState.mPlayOuts[out].mRunner) {
                if (!runner.mUnk20) {
                    unknown = 1;
                }
                break;
            }
        }
    }
    mAmbience->PlayOut(mState.mOuts, putOut, mState.mPlayOuts[out].mRunner, mState.mPlayOuts[out].mClose, unknown,
                       mState.mPlayOuts[out].mBase, mState.mThrows);
    cPlayer* thrower = mScenes[0]->mBall->mThrower;
    if (thrower && (thrower->mInt460 >= POSITION_LEFT_FIELD && thrower->mInt460 <= POSITION_RIGHT_FIELD)) {
        mAmbience->PlayGreatThrow();
    }
    if (mCrowd) {
        mCrowd->StopWaiting();
    }
    mPayload = 0;
}

// The break between two half innings starts.
void BaseballSounds::PlayInningBreak()
{
    mAmbience->PlayInningBreak();
}

// Tells of a fly ball that was caught, and of the runners who may tag up.
void BaseballSounds::SayFlyOut()
{
    if (mCrowd) {
        mCrowd->PlayCatchOut(mState.mBattingSide, mState.mOuts, mCatch.mDifficulty <= 0.7f, GetGameState(),
                             GetCrowdSituation());
    }
    mDetails.mOut.mIndex = mFlyOut;
    Say(SITUATION_FLY_OUT, mScenes[0]->GetLastFrameTime());
    for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
        if (mState.mBases[base].mPlayer && mState.mBases[base].mPlayer->mTagUpBase == -1) {
            mUnk7C8 = base;
            mUnk7CC = mState.mBases[base].mPlayer;
            if (mState.mRunnersOn == 1) {
                AddCue(CUE_TAG_UP, 15, 0);
            } else if (mState.mRunnersOn > 1) {
                AddCue(CUE_TAG_UP, 45, 0);
            }
        }
    }
    if (mUnk108 == 1) {
        mAmbience->PlayGreatCatch();
    }
}

// A run scores.
void BaseballSounds::OnRunnerScores()
{
    int side = mState.mBattingSide == 0;
    ++mState.mLead;
    ++mState.mRunsScored;
    ++mState.mInningRuns[side][0];
    ++mState.mPitcherRuns[side];
    cRunnerScoresEvent* event = GAME_EVENT(cRunnerScoresEvent, mPayload, PLAYEREVENT_RUNNER_SCORES);
    cPlayer* runner = mScenes[0]->GetRosterPlayer(mState.mBattingSide, event->mRunnerIndex);
    int tied = mBackend->mGame.mState->mTeams[TEAM_HOME].GetRuns() == mBackend->mGame.mState->mTeams[TEAM_AWAY].GetRuns();
    int gameOver = mScenes[0]->mBackend->IsGameOver();
    int hasOuts = mState.mOutsOnPlay > 0;
    if (mCrowd) {
        mCrowd->PlayRunScored(mState.mBattingSide, GetScoringKind(runner), tied, gameOver, hasOuts,
                              GetCrowdSituation());
    }
    mScorer = runner;
    AddCue(CUE_RUN_SCORED, 1, 0);
    mAmbience->SetScore(mBackend->mGame.mState->mTeams[TEAM_HOME].GetRuns(), mBackend->mGame.mState->mTeams[TEAM_AWAY].GetRuns());
    mAmbience->PlayRunScored();
    mPayload = 0;
}

// Tells of the batter pulling back from a bunt, unless they are the kind that IsBatterKind picks.
void BaseballSounds::SayBuntAbort()
{
    if (!mScenes[0]->mUnk700->mUnk3A4->IsBatterKind()) {
        Say(SITUATION_BUNT_ABORT, mScenes[0]->GetLastFrameTime());
    }
}

// Two players run into each other.
void BaseballSounds::PlayRunnerCollision()
{
    if (mUnk724) {
        PlayCollision(mScenes[0], mUnk724);
    }
}

// Tells of the runner that the fielder with the ball can force out, unless the ball is dead.
void BaseballSounds::SayForcePlay()
{
    cBallActor* ball = mScenes[0]->mBall;
    if (ball->mAction != 1 || ball->mPoseState != 3) {
        Say(SITUATION_FOOT_OFF_BAG, mScenes[0]->GetLastFrameTime());
    }
}

// Tells who scored. The batter does with a home run.
void BaseballSounds::SayRunScored()
{
    if (!mUnk10C) {
        if (mScorer == mState.mBatter && mState.mPlayErrors <= 0) {
            mDetails.mPlayer = mScorer;
            Say(SITUATION_INSIDE_PARK_HOME_RUN, mScenes[0]->GetLastFrameTime());
            CountHit();
            ++mState.mUnk8;
        } else {
            mDetails.mPlayer = mScorer;
            Say(SITUATION_RUN_SCORED, mScenes[0]->GetLastFrameTime());
        }
    }
}

// The batter swings and misses.
void BaseballSounds::OnSwingMiss()
{
    mState.mUnk40C = 1;
    mState.mSwingTiming = mScenes[0]->mUnk700->mUnk3A4->GetTimingBand();
}

// The batter's swing goes wrong.
void BaseballSounds::OnSwingMisexecuted()
{
    mState.mUnk414 = 1;
}

// A new half inning is about to start. Waits until what is said about the last one is over.
void BaseballSounds::StartInning()
{
    if (!mUnk120) {
        RemoveCue(CUE_PLAY_SETTLED, 0);
        RemoveCue(CUE_NEXT_PLAY, 0);
        RemoveCue(CUE_CHECK_PLAY_END, 0);
        mState.mPitcher = mScenes[0]->GetLineupPlayer(cBackend::GetOtherTeam(mScenes[0]->mBackend->GetBattingSide()), POSITION_PITCHER);
        if (mScenes[0]->mFrameCount >= mInningFrame && mScenes[0]->mFrameCount >= mPlayFrame) {
            mInningFrame = 0;
            mUnk120 = 1;
            ResetHalfInning();
            ++mState.mUnk2F8[mState.mBattingSide == 0];
            if (mScenes[0]->mBackend->mGame.mState->mState.mBattingSide == 1) {
                mAmbience->SetInning(mBackend->mGame.mState->mState.mInning + 1, mBackend->mSettings->mInningLimit);
                Say(SITUATION_START_OF_INNING, mScenes[0]->GetLastFrameTime());
            }
        } else {
            AddCue(CUE_START_INNING, 1, 0);
        }
    }
    for (int i = 0; i < 4; ++i) {
        mState.mUnk60[i] = 0;
    }
}

// A half inning is over.
void BaseballSounds::OnEndOfInning()
{
    if (!mUnk11C) {
        mUnk11C = 1;
        mInningFrame = mScenes[0]->mFrameCount + 2;
        FinishPlay();
        if (mScenes[0]->mBackend->mGame.mState->mState.mBattingSide == 1) {
            Say(SITUATION_END_OF_INNING, mScenes[0]->GetLastFrameTime());
        } else {
            Say(SITUATION_END_OF_HALF_INNING, mScenes[0]->GetLastFrameTime());
        }
    }
}

// The players get ready for the next play. Nothing is heard of it.
void BaseballSounds::OnCleanupPlay()
{
}

// The pitcher may throw. The next play starts now, or as soon as what is said about the last one is over.
void BaseballSounds::OnStartOfPlay()
{
    Commentary::Get()->GetSpeechDB()->RecordPlay(1);
    if (!mUnk6F0) {
        AddCue(CUE_SAVE_OUTFIELDERS, 2, 0);
        Start();
    }
    mUnk7E0 = 0;
    mUnk6F0 = 1;
    bool found = FindCue(CUE_PLAY_SETTLED, 0, 0);
    unsigned int frame = mScenes[0]->mFrameCount;
    if (found || frame < mPlayFrame) {
        if (found) {
            FinishPlay();
        }
        int ticks = 1;
        if (frame < mPlayFrame) {
            ticks = mPlayFrame - frame;
        }
        AddCue(CUE_START_PLAY, ticks, 0);
    } else {
        StartPlay();
    }
    cTPScene* scene = mScenes[0];
    cPlayer* left = scene->GetLineupPlayer(scene->mBackend->mGame.mState->mState.GetFieldingSide(), POSITION_LEFT_FIELD);
    cPlayer* center = scene->GetLineupPlayer(scene->mBackend->mGame.mState->mState.GetFieldingSide(), POSITION_CENTER_FIELD);
    cPlayer* right = scene->GetLineupPlayer(scene->mBackend->mGame.mState->mState.GetFieldingSide(), POSITION_RIGHT_FIELD);
    mState.mUnk468 = left->GetPosition();
    mState.mUnk474 = center->GetPosition();
    mState.mUnk480 = right->GetPosition();
}

// A play starts, unless the one before it has to be finished first.
void BaseballSounds::StartPlay()
{
    if (FindCue(CUE_NEXT_PLAY, 0, 0)) {
        AddCue(CUE_START_PLAY, 1, 0);
    } else if (mScenes[0]->mFrameCount < mPlayFrame) {
        AddCue(CUE_START_PLAY, mPlayFrame - mScenes[0]->mFrameCount, 0);
    } else {
        mPlayFrame = 0;
        cBallActor* ball = mScenes[0]->mBall;
        mUnk11C = 0;
        mUnk120 = 0;
        if (mInningFrame) {
            StartInning();
            mUnk120 = 0;
        }
        ResetPlay();
        mUnk118 = 0;
        mSavedBall->mKind = ball->mAction;
        mSavedBall->mPoseState = ball->mPoseState;
        mAmbience->SetPitcher(mState.mPitcher);
        mAmbience->SetRunners(GetRunnerOnFirst(mScenes[0]) != 0, GetRunnerOnSecond(mScenes[0]) != 0,
                              GetRunnerOnThird(mScenes[0]) != 0);
        mAmbience->SetScore(mBackend->mGame.mState->mTeams[TEAM_HOME].GetRuns(), mBackend->mGame.mState->mTeams[TEAM_AWAY].GetRuns());
        mAmbience->SetInning(mBackend->mGame.mState->mState.mInning + 1, mBackend->mSettings->mInningLimit);
        mAmbience->StartPlay();
        Say(SITUATION_START_OF_PLAY, mScenes[0]->GetLastFrameTime());
        mScenes[0]->GetLayerPlayback(cTPScene::kMainLayer)->mQueue.StartRecordingReasons();
        mScenes[0]->GetLayerPlayback(cTPScene::kMainLayer)->mQueue.ClearRecordedReasons();
    }
}

// The play goes on after it seemed to be over.
void BaseballSounds::OnPlayRestart()
{
    if (!FindCue(CUE_CHECK_PLAY_END, 0, 0)) {
        if (!mUnk118 && !mUnk104) {
            Say(SITUATION_PLAY_RESTART, mScenes[0]->GetLastFrameTime());
            AddCue(CUE_RUNNERS_GOING, 70, 0);
        }
        mUnk104 = 1;
    }
}

// Ends a play. The checks for the end of the play are dropped, and everything else that still waits for its
// time happens now.
void BaseballSounds::FinishPlay()
{
    if (FindCue(CUE_CHECK_PLAY_END, 0, 0) == true) {
        RemoveCue(CUE_CHECK_PLAY_END, 0);
    }
    if (FindCue(CUE_PLAY_SETTLED, 0, 0) == true) {
        RemoveCue(CUE_PLAY_SETTLED, 0);
    }
    if (mNumCues) {
        for (int i = 0; i < NUM_SOUND_CUES; ++i) {
            if (mCues[i].mTicks) {
                mCues[i].mTicks = 0;
                for (int j = 0; j < NUM_CUE_HANDLERS; ++j) {
                    if (sCues[j].mID == mCues[i].mAction) {
                        (this->*sCues[j].mFunction)();
                        break;
                    }
                }
                if (--mNumCues == 0) {
                    break;
                }
            }
        }
    }
    if (!mUnk100) {
        SayHitResult();
    }
    mUnk100 = 1;
    AddCue(CUE_NEXT_PLAY, 4, 0);
    mUnk700 = 0;
}

// A play is over.
void BaseballSounds::OnEndOfPlay()
{
    CrowdSounds::Get()->StopKeepExcited();
    Say(SITUATION_PLAY_END, mScenes[0]->GetLastFrameTime());
    mAmbience->EndPlay();
    FinishPlay();
    if (mCrowd) {
        mCrowd->StopWaiting();
    }
}

// The play has seemed to be over long enough.
void BaseballSounds::QueueNextPlay()
{
    AddCue(CUE_NEXT_PLAY, 4, 0);
}

// Goes on from one play to the next, or stops when that was the last one.
void BaseballSounds::GoToNextPlay()
{
    if (mScenes[0] && mScenes[0]->mBackend->IsGameOver() && !mUnk7F4) {
        if (!FindCue(CUE_GAME_OVER, 0, 0)) {
            RemoveCue(CUE_CHECK_PLAY_END, 0);
            RemoveCue(CUE_PLAY_SETTLED, 0);
            mUnk6FC = 0;
        }
    } else {
        SettlePlay();
    }
}

// Tells of the end of a play, once nothing else about it waits for its time.
void BaseballSounds::SettlePlay()
{
    if (!mUnk100) {
        AddCue(CUE_PLAY_SETTLED, 30, 0);
        if (!FindCue(CUE_CHECK_PLAY_END, 0, 0)) {
            OnPossiblePlayEnd();
        }
    } else if (FindCue(CUE_CHECK_PLAY_END, 0, 0) == true) {
        AddCue(CUE_PLAY_SETTLED, 30, 0);
    } else if (++mUnk118 <= 1) {
        mPlayFrame = mScenes[0]->mFrameCount + 2;
        mScenes[0]->GetLayerPlayback(cTPScene::kMainLayer)->mQueue.StopRecordingReasons();
        Say(SITUATION_END_OF_PLAY, mScenes[0]->GetLastFrameTime());
    }
    if (mState.mOutsOnPlay == 2) {
        mAmbience->PlayDoublePlay();
    }
}

// The play may be over.
void BaseballSounds::OnPossiblePlayEnd()
{
    if (!mUnk100) {
        mUnk100 = 1;
        AddCue(CUE_CHECK_PLAY_END, 35, 0);
    }
}

// The play is over when the runners have stopped, or else this looks again in a moment.
void BaseballSounds::CheckPlayEnd()
{
    if (mUnk100 == 1 && mScenes[0]->mUnk700->mRunnerAI->mUnkC == 1) {
        SayHitResult();
        if (!mUnk104) {
            Say(SITUATION_PLAY_RESULT, mScenes[0]->GetLastFrameTime());
        }
    } else {
        AddCue(CUE_CHECK_PLAY_END, 45, 0);
    }
}

// The game is over. One of a series may not be the last.
void BaseballSounds::OnEndOfGame()
{
    int regular = 1;
    FinishPlay();
    if (cFESettings::Get()->IsFranchise()) {
        cFESeries series = cFESettings::Get()->mSeries;
        regular = series.mRound == -1;
    }
    mAmbience->PlayEndOfGame(regular);
    if (mCrowd) {
        mCrowd->StopWaiting();
    }
}

// The bat starts to move.
void BaseballSounds::OnStartSwing()
{
    if (mScenes[0]->mUnk700->mUnk3A4->IsBatterKind()) {
        mState.mUnk40C = 1;
    } else {
        PlayBatSwing(mScenes[0]);
    }
}

// The bat reaches the plate.
void BaseballSounds::OnSwing()
{
    mState.mUnk40C = 1;
    mState.mSwingTiming = mScenes[0]->mUnk700->mUnk3A4->GetTimingBand();
}

// The batter stops a swing.
void BaseballSounds::OnCheckSwing()
{
    mState.mUnk410 = 1;
}

// A runner slides.
void BaseballSounds::OnSlide()
{
    PlaySlide(mScenes[0]);
}

// Counts the third strike, and where the pitcher aimed it.
void BaseballSounds::SaveThirdStrike()
{
    ++mState.mStrikes;
    int side = mState.mBattingSide == 0;
    cPitcherAI* pitcherAI = mScenes[0]->mUnk700->mPitcherAI;
    if (pitcherAI->IsGoodAimOutTargetOut()) {
        CountDown(&mState.mUnk298[side]);
        CountDown(&mState.mUnk2D0[side]);
        CountDown(&mState.mUnk2C0[side]);
        CountDown(&mState.mUnk2E0[side]);
    }
    if (pitcherAI->IsAimInTargetOut() && !mState.mPitches[mState.mLastPitch].mPitchout) {
        CountUp(&mState.mUnk2A0[side], 20);
        ++mState.mUnk2A8[side];
    }
    if (pitcherAI->IsAimOnEdgeTargetOut()) {
        CountUp(&mState.mUnk2B0[side], 20);
        CountDown(&mState.mUnk2D8[side]);
        ++mState.mUnk2B8[side];
    }
    if (pitcherAI->IsGoodAimInTargetIn()) {
        ++mState.mUnk2C8[side];
        CountDown(&mState.mUnk2A0[side]);
        CountDown(&mState.mUnk2C0[side]);
        CountDown(&mState.mUnk2E0[side]);
    }
    if (pitcherAI->IsAimOutTargetIn()) {
        CountUp(&mState.mUnk2D0[side], 15);
    }
    if (pitcherAI->IsCloseOnEdgeTargetIn()) {
        CountUp(&mState.mUnk2D8[side], 15);
        CountDown(&mState.mUnk2B0[side]);
    }
    if (pitcherAI->IsExtremeTargetOut() && !mState.mPitches[mState.mLastPitch].mPitchout) {
        CountUp(&mState.mUnk2C0[side], 15);
    }
    if (pitcherAI->IsExtremeTargetIn()) {
        CountUp(&mState.mUnk2E0[side], 15);
    }
    SaveSwing();
    if (mState.mStrikes > *gStrikesForOut) {
        mState.mStrikes = *gStrikesForOut;
    }
}

// Tells of a strikeout.
void BaseballSounds::SayStrikeout()
{
    int strikeouts = mState.mBatter->GetBattingSplitStat(BATTING_STRIKEOUTS, ALL_STAT_SPLITS, STATS_THIS_GAME);
    if (mCrowd) {
        if (mState.mUnk40C) {
            mCrowd->PlaySwingingStrikeout(mState.mBattingSide, mState.mOuts, GetGameState(), GetCrowdSituation());
        } else {
            mCrowd->PlayLookingStrikeout(mState.mBattingSide, mState.mOuts, GetGameState(), GetCrowdSituation());
        }
    }
    mDetails.mOut.mIndex = mStrikeout;
    mDetails.mOut.mUnk04 = mState.mUnk40C;
    Say(SITUATION_STRIKEOUT, mScenes[0]->GetLastFrameTime());
    int checkedSwing = 0;
    cPitcherAI* pitcherAI = mScenes[0]->mUnk700->mPitcherAI;
    COORD2 target = pitcherAI->GetPitchTarget();
    if (!pitcherAI->IsWithin(&target, 1.0f) && mState.mUnk410) {
        checkedSwing = 1;
    }
    mAmbience->PlayStrikeout(mState.mUnk40C, strikeouts, checkedSwing,
                             mScenes[0]->mBall->IsOnZoneEdge());
}

// A strike that is not the last one.
void BaseballSounds::OnStrike()
{
    mState.mPitches[mState.mLastPitch].mUnkC = 1;
    ++mState.mStrikes;
    int side = mState.mBattingSide == 0;
    ++mState.mThrownStrikes[side];
    ++mState.mInningStrikes[side][0];
    cPitcherAI* pitcherAI = mScenes[0]->mUnk700->mPitcherAI;
    if (pitcherAI->IsGoodAimOutTargetOut()) {
        CountDown(&mState.mUnk298[side]);
        CountDown(&mState.mUnk2D0[side]);
        CountDown(&mState.mUnk2C0[side]);
        CountDown(&mState.mUnk2E0[side]);
    }
    if (pitcherAI->IsAimInTargetOut() && !mState.mPitches[mState.mLastPitch].mPitchout) {
        CountUp(&mState.mUnk2A0[side], 20);
        ++mState.mUnk2A8[side];
    }
    if (pitcherAI->IsAimOnEdgeTargetOut()) {
        CountUp(&mState.mUnk2B0[side], 20);
        CountDown(&mState.mUnk2D8[side]);
        ++mState.mUnk2B8[side];
    }
    if (pitcherAI->IsGoodAimInTargetIn()) {
        ++mState.mUnk2C8[side];
        CountDown(&mState.mUnk2A0[side]);
        CountDown(&mState.mUnk2C0[side]);
        CountDown(&mState.mUnk2E0[side]);
    }
    if (pitcherAI->IsAimOutTargetIn()) {
        CountUp(&mState.mUnk2D0[side], 15);
    }
    if (pitcherAI->IsCloseOnEdgeTargetIn()) {
        CountUp(&mState.mUnk2D8[side], 15);
        CountDown(&mState.mUnk2B0[side]);
    }
    if (pitcherAI->IsExtremeTargetOut() && !mState.mPitches[mState.mLastPitch].mPitchout) {
        CountUp(&mState.mUnk2C0[side], 15);
    }
    if (pitcherAI->IsExtremeTargetIn()) {
        CountUp(&mState.mUnk2E0[side], 15);
    }
    SaveSwing();
    if (mState.mStrikes > *gStrikesForOut) {
        mState.mStrikes = *gStrikesForOut;
    }
    if (*gStrikesForOut > mState.mStrikes) {
        if (mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            Say(SITUATION_CHECKED_SWING, mScenes[0]->GetLastFrameTime());
        } else if (!mState.mUnk40C) {
            AddCue(CUE_STRIKE, 90, 0);
        } else {
            AddCue(CUE_STRIKE, 10, 0);
        }
    }
    SavePitchTarget();
}

// Tells of a strike that is not the last one.
void BaseballSounds::SayStrike()
{
    if (*gStrikesForOut > mState.mStrikes) {
        if (mCrowd) {
            if (!mState.mStealAttempts) {
                if (mState.mUnk40C) {
                    mCrowd->PlaySwingingStrike(mState.mBattingSide, mState.mBalls, mState.mStrikes, GetCrowdSituation());
                } else {
                    mCrowd->PlayLookingStrike(mState.mBattingSide, mState.mBalls, mState.mStrikes, GetCrowdSituation());
                }
            }
            StartFullCount();
        }
        mDetails.mFlag = mState.mUnk40C;
        Say(SITUATION_STRIKE, mScenes[0]->GetLastFrameTime());
        int checkedSwing = 0;
        cPitcherAI* pitcherAI = mScenes[0]->mUnk700->mPitcherAI;
        COORD2 target = pitcherAI->GetPitchTarget();
        if (!pitcherAI->IsWithin(&target, 1.0f) && mState.mUnk410) {
            checkedSwing = 1;
        }
        mAmbience->PlayStrike(mState.mStrikes, mState.mUnk40C, checkedSwing,
                              mScenes[0]->mBall->IsOnZoneEdge());
    }
}

// A ball.
void BaseballSounds::OnBall()
{
    int side = mState.mBattingSide == 0;
    ++mState.mThrownBalls[side];
    ++mState.mInningBalls[side][0];
    mState.mPitches[mState.mLastPitch].mUnk4 = 1;
    if (mState.mPitches[mState.mLastPitch].mPitchout) {
        ++mState.mUnk280;
    }
    SaveSwing();
    ++mState.mBalls;
    cPitcherAI* pitcherAI = mScenes[0]->mUnk700->mPitcherAI;
    mState.SavePitchLocation(mScenes[0]->mBall);
    if (pitcherAI->IsGoodAimOutTargetOut()) {
        CountUp(&mState.mUnk298[side], 20);
        CountDown(&mState.mUnk2D0[side]);
        CountDown(&mState.mUnk2C0[side]);
        CountDown(&mState.mUnk2E0[side]);
    }
    if (pitcherAI->IsAimInTargetOut() && !mState.mPitches[mState.mLastPitch].mPitchout) {
        CountUp(&mState.mUnk2A0[side], 20);
    }
    if (pitcherAI->IsAimOnEdgeTargetOut()) {
        CountUp(&mState.mUnk2B0[side], 20);
        CountDown(&mState.mUnk2D8[side]);
    }
    if (pitcherAI->IsExtremeTargetOut() && !mState.mPitches[mState.mLastPitch].mPitchout) {
        CountUp(&mState.mUnk2C0[side], 15);
    }
    cBallEvent* event = GAME_EVENT(cBallEvent, mPayload, BALLEVENT_BALL);
    mIntentional = event->mPitchout;
    if (mIntentional == 1 && !mUnk714) {
        Say(SITUATION_PITCHOUT, mScenes[0]->GetLastFrameTime());
        mUnk714 = 1;
    }
    if (mState.mBalls > 4) {
        mState.mBalls = 4;
    }
    if (mState.mBalls != 4) {
        if (mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            Say(SITUATION_CHECKED_SWING, mScenes[0]->GetLastFrameTime());
        } else {
            AddCue(CUE_BALL, 60, 0);
        }
    }
    SavePitchTarget();
    mPayload = 0;
}

// Tells of a ball.
void BaseballSounds::SayBall()
{
    if (!mHitByPitch) {
        int walks = mState.mPitcher->GetPitchingSplitStat(PITCHING_WALKS, ALL_STAT_SPLITS, STATS_THIS_GAME);
        if (mState.mBalls != 4) {
            if (mCrowd) {
                if (!mState.mStealAttempts) {
                    mCrowd->PlayBall(mState.mBattingSide, mState.mBalls, mState.mStrikes, GetCrowdSituation());
                }
                StartFullCount();
            }
            cPitcherAI* pitcherAI = mScenes[0]->mUnk700->mPitcherAI;
            if (!mIntentional && !pitcherAI->GetUnusedPitchFlag()) {
                Say(SITUATION_BALL, mScenes[0]->GetLastFrameTime());
            }
            if (pitcherAI->IsGoodAimOutTargetOut() && mState.mBalls == 3) {
                mAmbience->PlayIntentionalBall(mState.mUnk410, mScenes[0]->mBall->IsOnZoneEdge());
            } else {
                mAmbience->PlayBall(walks, mState.mBalls, mState.mUnk410,
                                    mScenes[0]->mBall->IsOnZoneEdge());
            }
        }
    }
}

// The batter is given first base.
void BaseballSounds::OnWalk()
{
    ++mState.mBalls;
    int side = mState.mBattingSide == 0;
    ++mState.mUnk300[side];
    ++mState.mInningWalks[side][0];
    ++mState.mWalks[side];
    mState.mUnk400 = 1;
    for (int i = 0; i < mState.mRunnerCount; ++i) {
        if (mState.mRunners[i].mPlayer->GetForceBase(1) != -1) {
            mState.mRunners[i].mUnk14 = -1;
        }
    }
    if (mState.mRunnersOn == 3) {
        ++mState.mUnk28[mState.mBattingSide];
    }
    SaveSwing();
    if (!mHitByPitch) {
        mState.mRunnersOn = CountRunnersOn(mScenes[0]);
        mState.mBases[0].mPlayer = GetRunnerOnFirst(mScenes[0]);
        mState.mBases[1].mPlayer = GetRunnerOnSecond(mScenes[0]);
        mState.mBases[2].mPlayer = GetRunnerOnThird(mScenes[0]);
    }
    cWalkEvent* event = GAME_EVENT(cWalkEvent, mPayload, UMPIREEVENT_WALK);
    mIntentional = event->mIntentional;
    mHitByPitch = event->mHitByPitch;
    if (mState.mBalls > 4) {
        mState.mBalls = 4;
    }
    if (mHitByPitch == 1) {
        PlayHitByPitch(mScenes[0], mState.mBallSpeed);
    }
    if (mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
        Say(SITUATION_CHECKED_SWING, mScenes[0]->GetLastFrameTime());
    } else {
        AddCue(CUE_WALK, 60, 0);
    }
    mPayload = 0;
    SavePitchTarget();
}

// Tells how the batter came to be given first base.
void BaseballSounds::SayWalk()
{
    int walks = mState.mPitcher->GetPitchingSplitStat(PITCHING_WALKS, ALL_STAT_SPLITS, STATS_THIS_GAME);
    if (!mHitByPitch) {
        if (mCrowd) {
            mCrowd->PlayWalk(mState.mBattingSide, CountRunnersOn(mScenes[0]), GetCrowdSituation());
        }
        if (mIntentional == 1) {
            Say(SITUATION_INTENTIONAL_WALK, mScenes[0]->GetLastFrameTime());
        } else {
            int side = mState.mBattingSide == 0;
            ++mState.mWalks[side];
            Say(SITUATION_WALK, mScenes[0]->GetLastFrameTime());
        }
    } else {
        if (mCrowd) {
            mCrowd->PlayHitByPitch(mState.mBattingSide, 1, GetCrowdSituation());
        }
        mDetails.mUnk00 = mScenes[0]->GetCurrentBatter()->mHitBodyPart;
        Say(SITUATION_HIT_BY_PITCH, mScenes[0]->GetLastFrameTime());
    }
    if (mHitByPitch == 1) {
        int hitBatters = mState.mPitcher->GetPitchingSplitStat(PITCHING_HIT_BATTERS, ALL_STAT_SPLITS, STATS_THIS_GAME);
        mAmbience->PlayHitByPitch(hitBatters);
    } else if (mIntentional == 1) {
        mAmbience->PlayIntentionalWalk();
    } else {
        mAmbience->PlayWalk(walks, mState.mUnk410, mScenes[0]->mBall->IsOnZoneEdge());
    }
    AddCue(CUE_FINISH_WALK, 10, 0);
}

// The play in which the batter was given first base is over. A batter hit by the pitch takes longer.
void BaseballSounds::FinishWalk()
{
    if (!mHitByPitch) {
        FinishPlay();
    }
}

// Has the commentators talk about something that happened at time.
void BaseballSounds::Say(int situation, float time)
{
    Commentary::Get()->Say(situation, time, &mDetails, &mState, mScenes[0]);
}

// Gets the crowd excited, at least as much as intensity.
void BaseballSounds::SetIntensity(int scene, float intensity)
{
    if (scene >= 0) {
        CrowdSounds::Get()->RaiseIntensity(intensity);
    }
}

// The full game does not use this.
void BaseballSounds::UnusedSoundHook(int scene, float value)
{
}

// Who is winning, as the crowd counts it.
int BaseballSounds::GetCrowdSituation()
{
    unsigned int home = mBackend->mGame.mState->mTeams[TEAM_HOME].GetRuns();
    unsigned int away = mBackend->mGame.mState->mTeams[TEAM_AWAY].GetRuns();
    int situation = CROWD_EARLY_CLOSE;
    if (home >= away + 4) {
        situation = CROWD_HOME_BIG_LEAD;
    } else if (away >= home + 4) {
        situation = CROWD_AWAY_BIG_LEAD;
    } else if ((float)(mBackend->mGame.mState->mState.mInning + 1) / (float)mBackend->mSettings->mInningLimit > 0.66f) {
        situation = CROWD_LATE_CLOSE;
    }
    return situation;
}

// How the half inning goes for the side at bat, as the crowd counts it.
int BaseballSounds::GetGameState()
{
    int state = 9;
    if (mState.mOuts > 2) {
        if (mScenes[0]->mBackend->IsGameOver() == 1) {
            state = 8;
        } else if (mState.mBattingSide == 0) {
            if (mState.mLead > 2) {
                state = 3;
            } else if (mState.mLead == 0) {
                state = CountRunnersOn(mScenes[0]) > 1 ? 1 : 0;
            } else if (mState.mLead <= 2) {
                state = 2;
            }
        } else {
            if (mState.mLead == 0) {
                state = 5;
                if (CountRunnersOn(mScenes[0]) <= 1) {
                    state = 4;
                }
            } else {
                state = 7;
                if (mState.mLead <= 2) {
                    state = 6;
                }
            }
        }
    }
    return state;
}

// How many bases have a runner.
unsigned int BaseballSounds::CountRunnersOn(cTPScene* scene)
{
    unsigned int count = 0;
    if (GetRunnerOnFirst(scene)) {
        ++count;
    }
    if (GetRunnerOnSecond(scene)) {
        ++count;
    }
    if (GetRunnerOnThird(scene)) {
        ++count;
    }
    return count;
}

// The runner who started the play on first base, or 0.
cPlayer* BaseballSounds::GetRunnerOnFirst(cTPScene* scene)
{
    return scene->mPlayers[kSlotRunnerFirst];
}

// The same for second base.
cPlayer* BaseballSounds::GetRunnerOnSecond(cTPScene* scene)
{
    return scene->mPlayers[kSlotRunnerSecond];
}

// The same for third base.
cPlayer* BaseballSounds::GetRunnerOnThird(cTPScene* scene)
{
    return scene->mPlayers[kSlotRunnerThird];
}

// Finds the fielder who can catch the hit. Tries the one who goes for it first, then the outfielders when it
// is high enough to reach them, and the infielders last. peak is how high the ball goes in feet, and
// flightTime how long it is in the air.
void BaseballSounds::FindCatcher(float peak, float flightTime)
{
    int position;
    cPlayer* fielder = 0;
    mState.mFielder = mScenes[0]->mUnk700->mFielderAI->GetSelectedFielder();
    mUnk718 = 0;
    mState.mCatchable = 0;
    if (mState.mFielder) {
        CheckCatcher(mState.mFielder, peak, flightTime);
    }
    if (!mState.mCatchable && (mState.mHitType == 2 || (mState.mHitType == 1 && peak > mTuning->GetMinLDPeak()))) {
        for (position = POSITION_LEFT_FIELD; position <= POSITION_RIGHT_FIELD; ++position) {
            fielder = mScenes[0]->GetLineupPlayer(4, position);
            CheckCatcher(fielder, peak, flightTime);
            if (mState.mCatchable == 1) {
                break;
            }
        }
    }
    if (!mState.mCatchable) {
        for (position = POSITION_PITCHER; position < POSITION_LEFT_FIELD; ++position) {
            fielder = mScenes[0]->GetLineupPlayer(4, position);
            CheckCatcher(fielder, peak, flightTime);
            if (mState.mCatchable == 1) {
                break;
            }
        }
    }
}

// Whether a fielder can catch the hit. An outfielder can when they can run to where it lands before it comes
// down. An infielder or the pitcher can when the run to the point where they are expected to catch it takes
// less time than is left until then, and the point is no more than 12 feet up. Anyone can when it goes
// straight up.
void BaseballSounds::CheckCatcher(cPlayer* fielder, float peak, float flightTime)
{
    int position = fielder->mInt460;
    COORD3 from = Scale(fielder->GetPosition(), 1.0f / 12.0f);
    float distance = Length(Subtract(from, mState.mLanding));
    COORD3 catchPoint = Scale(mScenes[0]->mUnk700->mFielderAI->GetPredictedFielderPosition(position), 1.0f / 12.0f);
    from.y = 3.0f;
    float catchDistance = Length(Subtract(from, catchPoint));
    float arrival = mScenes[0]->mUnk700->mFielderAI->GetPredictedFielderArrivalTime(position);
    float time = arrival - mHitTime - mScenes[0]->mBall->mFlightTime;
    if (position >= POSITION_LEFT_FIELD && position <= POSITION_RIGHT_FIELD) {
        if (distance < flightTime * mTuning->GetOutFielderSpeed()) {
            mUnk718 = fielder;
            mState.mCatchable = 1;
        }
    } else if ((mState.mHitType >= 0 && mState.mHitType <= 2) && position != POSITION_CATCHER) {
        if (time > catchDistance / mTuning->GetInFielderRunSpeed() && catchPoint.y <= 12.0f) {
            mUnk718 = fielder;
            mState.mCatchable = 1;
        }
    } else if (mState.mHitType == 3) {
        mUnk718 = fielder;
        mState.mCatchable = 1;
    }
}

// Counts the cues down, and does what is due.
void BaseballSounds::Update()
{
    if (mReady == true) {
        if (mNumCues) {
            for (int i = 0; i < NUM_SOUND_CUES; ++i) {
                if (mCues[i].mTicks) {
                    if (--mCues[i].mTicks == 0) {
                        for (int j = 0; j < NUM_CUE_HANDLERS; ++j) {
                            if (sCues[j].mID == mCues[i].mAction) {
                                (this->*sCues[j].mFunction)();
                                break;
                            }
                        }
                        --mNumCues;
                    }
                }
            }
        }
        CallCrowdedFlyBall();
        mAmbience->Update();
    }
}

// A runner breaks for the next base.
void BaseballSounds::OnStealAttempt()
{
    cStealAttemptEvent* event = GAME_EVENT(cStealAttemptEvent, mPayload, PLAYEREVENT_ATTEMPTS_STOLENBASE);
    cPlayer* runner = event->mRunner;
    int to = event->mFromBase;
    for (FieldBase base = BASE_FIRST; base <= BASE_SECOND; ++base) {
        if (mState.mBases[base].mPlayer == runner) {
            to = base + 1;
            break;
        }
    }
    int i;
    for (i = 0; i < mState.mRunnerCount; ++i) {
        if (mState.mRunners[i].mPlayer == runner) {
            mState.mRunners[i].mUnk14 = to;
            mState.mRunners[i].mUnk20 = 0;
        }
    }
    ++mState.mStealAttempts;
    mPayload = 0;
    for (i = 0; i < 3; ++i) {
        if (!mStealers[i]) {
            mStealers[i] = runner;
            mStealBases[i] = to;
            break;
        }
    }
    AddCue(CUE_STEAL_ATTEMPT, 30, 0);
    CrowdSounds::React(CROWD_ANTICIPATION, CROWD_MED, 290);
}

// Tells of the first runner who has tried to steal and is not told of yet.
void BaseballSounds::SayStealAttempt()
{
    mDetails.mRunner.mPlayer = 0;
    mDetails.mRunner.mBase = -1;
    for (int i = 0; i < 3; ++i) {
        if (mStealers[i]) {
            mDetails.mRunner.mPlayer = mStealers[i];
            mDetails.mRunner.mBase = mStealBases[i];
            mStealers[i] = 0;
            break;
        }
    }
    if (mDetails.mRunner.mPlayer) {
        Say(SITUATION_STEAL_ATTEMPT, mScenes[0]->GetLastFrameTime());
    }
    mAmbience->PlaySteal();
}

// A runner who tried to steal is back at the base.
void BaseballSounds::SayStealReturn(cPlayer* runner, int base)
{
    if (mCrowd) {
        mCrowd->PlaySteal(mState.mBattingSide, 1, GetCrowdSituation());
    }
    mDetails.mBase = base;
    Say(SITUATION_RUNNER_RETURN, mScenes[0]->GetLastFrameTime());
}

// A runner has stolen a base. It is told once every runner who tried is safe or out.
void BaseballSounds::OnStolenBase()
{
    cStolenBaseEvent* event = GAME_EVENT(cStolenBaseEvent, mPayload, PLAYEREVENT_STOLENBASE);
    mStealer = mScenes[0]->GetRosterPlayer(mState.mBattingSide, event->mRunnerIndex);
    mStolenBase = event->mBase;
    mPayload = 0;
    if (!mStealer->GetFlag04_2()) {
        ++mState.mSteals;
    } else {
        ++mUnk6F5;
    }
    if (mState.mSteals + mUnk6F4 + mUnk6F5 == mState.mStealAttempts) {
        if (mCrowd) {
            mCrowd->PlaySteal(mState.mBattingSide, 1, GetCrowdSituation());
        }
        AddCue(CUE_STOLEN_BASE, 1, 0);
    }
}

// Tells of the last base that was stolen.
void BaseballSounds::SayStolenBase()
{
    if (mState.mSteals + mUnk6F4 + mUnk6F5 == mState.mStealAttempts) {
        mDetails.mRunner.mPlayer = mStealer;
        mDetails.mRunner.mBase = mStolenBase;
        Say(SITUATION_STOLEN_BASE, mScenes[0]->GetLastFrameTime());
    }
}

// A runner has got to a base. Keeps how far each of them came and whether the play on them was close, and
// tells of it when there was one.
void BaseballSounds::OnRunnerReachedBase()
{
    cRunnerReachedBaseEvent* event = GAME_EVENT(cRunnerReachedBaseEvent, mPayload, PLAYEREVENT_RUNNER_REACHED_BASE);
    cPlayer* runner = event->mRunner;
    int base = event->mBase;
    cBallActor* ball = mScenes[0]->mBall;
    bool changed = false;
    int i;
    for (i = 0; i < mState.mRunnerCount; ++i) {
        if (mState.mRunners[i].mPlayer == runner) {
            if (mState.mRunners[i].mBase != base) {
                if (base > mState.mRunners[i].mBase) {
                    ++mState.mUnk38;
                }
                mState.mRunners[i].mBase = base;
                changed = true;
            }
            break;
        }
    }
    if (i == mState.mRunnerCount) {
        ++mState.mUnk38;
        mState.mRunners[i].mBase = base;
        mState.mRunners[i].mPlayer = runner;
        mState.mRunners[i].mUnk4 = -1;
        mState.mRunners[i].mUnk14 = -1;
        mState.mRunners[i].mUnk1C = 0;
        mState.mRunners[i].mUnk20 = 0;
        mState.mRunners[i].mUnkC = 0;
        changed = true;
        if (mState.mUnk400) {
            mState.mRunners[mState.mRunnerCount].mUnk1C = 1;
        }
        ++mState.mRunnerCount;
        if (!runner->GetFlag04_2()) {
            ++mState.mUnk108;
        }
    }
    if (changed) {
        mState.mRunners[i].mUnk10 = event->mHow;
        if (mUnk724 == runner) {
            mDetails.mFlag = 0;
            Say(SITUATION_COLLISION_END, 1.0f);
        }
        int poseState = ball->mPoseState;
        float distance = FlatLength(Subtract(ball->GetPosition(), kBasePositions[base])) * (1.0f / 12.0f);
        if (poseState == 1) {
            if (distance <= mTuning->GetHeldBallSafeDist() && !mState.mUnk400) {
                mState.mRunners[i].mUnkC = 1;
                mAmbience->PlayBadCall();
            }
        } else if (poseState >= 3 && poseState <= 5) {
            bool thrown = ball->mAction == 3;
            if (thrown == true && ball->mReceiver) {
                float receiverDistance =
                    FlatLength(Subtract(ball->mReceiver->GetPosition(), kBasePositions[base])) *
                    (1.0f / 12.0f);
                if (receiverDistance <= mTuning->GetHeldBallSafeDist() && distance <= mTuning->GetInAinBallSafeDist()) {
                    mState.mRunners[i].mUnkC = 1;
                }
            }
        }
        if (mState.mBatter == runner && mScenes[0]->mUnk700->GetBatterRunning()) {
            mState.mRunners[i].mUnkC = 1;
        }
        if (mScenes[0]->mUnk700->mUmpireAI->HasCallOrBallBeyondPlate(ball)) {
            if (mState.mRunners[i].mUnk10 == 4) {
                if (mState.mRunners[i].mBase == mState.mRunners[i].mUnk14) {
                    SayStealReturn(runner, base);
                } else if (!(ball->mAction == 1 && ball->mPoseState == 3)
                           && (!mState.mRunnersOn || mState.mUnk10C == i)) {
                    AddCue(CUE_RUNNER_RETURN, 40, 0);
                }
            } else if (runner->mInt30 == mState.mRunners[i].mBase && runner->mInt30 != -1
                       && mState.mRunners[i].mPlayer->mTagUpBase == -1
                       && IsBallAtBase(mState.mRunners[i].mPlayer, runner->mInt30) == 1 && !mState.mUnk400
                       && !(ball->mAction == 1 && ball->mPoseState == 3)) {
                if (FindCue(CUE_CLOSE_AT_FIRST, 0, 0) && mState.mRunners[i].mBase == 0) {
                    RemoveCue(CUE_CLOSE_AT_FIRST, 0);
                    Say(SITUATION_CATCH_NO_OUT, mScenes[0]->GetLastFrameTime());
                }
                mDetails.mRunner.mPlayer = mState.mRunners[i].mPlayer;
                mDetails.mRunner.mBase = mState.mRunners[i].mBase;
                Say(SITUATION_SAFE, mScenes[0]->GetLastFrameTime());
            }
        }
        if (mUnk710 == 1) {
            mAmbience->PlayThrowError();
        }
        mUnk710 = 0;
    }
    if (runner == mUnk71C) {
        mUnk71C = 0;
    }
    mPayload = 0;
}

// Tells of a runner who has turned back when they are less than halfway to the next base.
void BaseballSounds::SayRunnerReturn()
{
    if (!mState.mRunners[0].mPlayer->GetFlag04_2() && mState.mRunners[0].mBase < mState.mRunners[0].mPlayer->GetInt30()) {
        COORD3 basePosition = GetBasePosition(mState.mRunners[0].mBase);
        float distance = Length(Subtract(mState.mRunners[0].mPlayer->GetPosition(), basePosition));
        float share = distance * (1.0f / 1080.0f);
        if (share < 0.5f && !mUnk100 && !mUnk10C && !mUnk6E8
            && (mState.mOuts <= 1 || (mState.mOuts == 2 && !mState.mCatchable))) {
            mDetails.mBase = mState.mRunners[0].mBase;
            Say(SITUATION_RUNNER_RETURN, mScenes[0]->GetLastFrameTime());
        }
    }
}

// Tells how far the batter got with a hit, and has the crowd react when no one scored or was out.
void BaseballSounds::SayHitResult()
{
    cBallActor* ball = mScenes[0]->mBall;
    if (mState.mFair == 1 && mScenes[0]->mUnk700->mUmpireAI->HasCallOrBallBeyondPlate(ball) && mState.mOuts <= 2
        && !mState.mBatter->GetFlag04_2() && !mUnkE0) {
        int hit = -1;
        if (!mUnk104 && !(ball->mAction == 1 && ball->mPoseState == 3) && !mState.mInStands) {
            int base = -1;
            for (int i = 0; i < mState.mRunnerCount; ++i) {
                if (mState.mRunners[i].mPlayer == mState.mBatter) {
                    base = mState.mRunners[i].mBase;
                    if (mState.mRunners[i].mPlayer->GetInt30() > base) {
                        base = -1;
                    }
                    break;
                }
            }
            if (base == 0) {
                hit = 0;
                CountHit();
                Say(SITUATION_SINGLE, mScenes[0]->GetLastFrameTime());
            } else if (base == 1) {
                hit = 1;
                CountHit();
                Say(SITUATION_DOUBLE, mScenes[0]->GetLastFrameTime());
            } else if (base == 2) {
                hit = 2;
                CountHit();
                Say(SITUATION_TRIPLE, mScenes[0]->GetLastFrameTime());
            }
        }
        if (hit != -1) {
            mAmbience->ChooseChantForBatter();
        }
        if (!mState.mOutsOnPlay && !mState.mRunsScored) {
            if (mCrowd) {
                mCrowd->PlayHitResult(mState.mBattingSide, hit, mState.mUnk108, 0, GetRunsKind(), GetCrowdSituation());
            }
        }
    }
}

// How many runs scored on the play: 0, 1, or 2 for more.
int BaseballSounds::GetRunsKind()
{
    int kind = 0;
    if (mState.mRunsScored == 1) {
        kind = 1;
    } else if (mState.mRunsScored > 1) {
        kind = 2;
    }
    return kind;
}

// The ball rolls through the infield without anyone touching it.
void BaseballSounds::CheckBallThrough()
{
    cBallActor* ball = mScenes[0]->mBall;
    COORD3 position = ball->GetPosition();
    if (ball->mAction == 1 && !mUnkF0 && ball->mPoseState != 1 && !mUnkF8) {
        float distance = FlatLength(Subtract(kMoundSpot, position)) * (1.0f / 12.0f);
        if (position.x > 0.0f && position.z > 0.0f && distance > mTuning->GetInField()) {
            if (mCrowd) {
                mCrowd->PlayLandFair(mState.mBattingSide, GetCrowdDepth(1), GetCrowdSituation());
            }
            Say(SITUATION_BALL_THROUGH, mScenes[0]->GetLastFrameTime());
        }
    }
}

// Tells of the runners who are still on their way.
void BaseballSounds::SayRunnersGoing()
{
    mState.mUnk4C = 0;
    for (int i = 0; i < mState.mRunnerCount; ++i) {
        cPlayer* runner = mState.mRunners[i].mPlayer;
        if (!runner->GetFlag04_2() && runner->GetInt30() > mState.mRunners[i].mBase) {
            ++mState.mUnk4C;
        }
    }
    if (mState.mUnk4C > 0 && !mUnk6E8) {
        Say(SITUATION_RUNNERS_GOING, mScenes[0]->GetLastFrameTime());
    }
}

// Whether a runner who tried to steal gives up and goes back to base.
int BaseballSounds::IsStealGivenUp(cPlayer* runner, int base)
{
    int givenUp = 0;
    for (int i = 0; i < mState.mRunnerCount; ++i) {
        PlayRunner& entry = mState.mRunners[i];
        if (entry.mPlayer == runner) {
            if (entry.mUnk14 == entry.mBase + 1 && entry.mBase == base) {
                givenUp = 1;
            }
            entry.mUnk20 = 1;
            break;
        }
    }
    return givenUp;
}

// A runner turns back.
void BaseballSounds::OnRunnerRetreat()
{
    cRunnerRetreatEvent* event = GAME_EVENT(cRunnerRetreatEvent, mPayload, PLAYEREVENT_RUNNERRETREAT);
    cPlayer* runner = event->mRunner;
    if (mUnk71C == runner) {
        mDetails.mPlayer = runner;
        Say(SITUATION_RUNDOWN, mScenes[0]->GetLastFrameTime());
    }
    if (IsStealGivenUp(runner, event->mBase)) {
        mDetails.mRunner.mBase = event->mBase;
        mDetails.mRunner.mPlayer = runner;
        Say(SITUATION_RUNNER_RETREAT, mScenes[0]->GetLastFrameTime());
    }
    mPayload = 0;
}

// The user stops a runner.
void BaseballSounds::OnRunnerStop()
{
    cRunnerStopEvent* event = GAME_EVENT(cRunnerStopEvent, mPayload, PLAYEREVENT_RUNNERSTOP);
    cPlayer* runner = event->mRunner;
    if (IsStealGivenUp(runner, runner->mTargetBase)) {
        mDetails.mPlayer = runner;
        Say(SITUATION_RUNNER_STOP, mScenes[0]->GetLastFrameTime());
    }
    mPayload = 0;
}

// What a run comes from, as the crowd database lists it: 0 a hit, 1 a home run, 2 a walk, 3 an error, and 4 a
// batter who was hit by the pitch.
int BaseballSounds::GetScoringKind(cPlayer* runner)
{
    int kind = 0;
    if (mState.mPlayErrors > 0) {
        kind = 3;
    } else if (mUnkFC == 1) {
        if (!mUnkDC) {
            if (mState.mBalls > 3) {
                kind = 2;
            }
            if (mUnkF4 == 1) {
                kind = 4;
            }
        } else if (mUnk10C == 1) {
            kind = 1;
        }
    }
    if (runner == mState.mBatter) {
        kind = 1;
    }
    return kind;
}

// Another pitcher comes in. Nothing is heard of it here.
void BaseballSounds::OnNewPitcher()
{
}

// A runner takes a base more than the hit gave them. Nothing is heard of it.
void BaseballSounds::OnRunnerExtraBase()
{
}

// The defense can make two outs on this play.
void BaseballSounds::OnDoublePlayPossible()
{
    mUnk6E4 = 1;
}

// The player skips a script. The commentators stop talking about what it showed.
void BaseballSounds::OnSkipScript()
{
    Commentary::Get()->StopFor(mScenes[0]);
}

// The fielders have a runner between two bases.
void BaseballSounds::OnChaseRunner()
{
    cChaseRunnerEvent* event = GAME_EVENT(cChaseRunnerEvent, mPayload, PLAYEREVENT_CHASE_RUNNER);
    if (mUnk71C != event->mRunner) {
        mUnk71C = event->mRunner;
    }
    mPayload = 0;
}

// A fielder drops the ball.
void BaseballSounds::OnDroppedBall()
{
    cDroppedBallEvent* event = GAME_EVENT(cDroppedBallEvent, mPayload, PLAYEREVENT_DROPPED_BALL);
    if (event->mIsTip) {
        if (mScenes[0]->mBall->mAction == 1) {
            mDetails.mDrop.mPlayer = event->mPlayer;
            mDetails.mDrop.mIsDive = event->mIsDive;
            Say(SITUATION_TIPPED_BALL, mScenes[0]->GetLastFrameTime());
        }
    } else {
        mDetails.mPlayer = event->mPlayer;
        Say(SITUATION_DROPPED_CATCH, mScenes[0]->GetLastFrameTime());
    }
    mUnkF8 = 0;
}

// A runner runs into the catcher.
void BaseballSounds::OnHomePlateCollision()
{
    if (mState.mBattingSide == 0) {
        mAmbience->PlayCollision();
    }
    cHomePlateCollisionEvent* event = GAME_EVENT(cHomePlateCollisionEvent, mPayload, PLAYEREVENT_HOMEPLATECOLLISION);
    mDetails.mCollision.mRunner = event->mRunner;
    mDetails.mCollision.mCatcher = event->mCatcher;
    Say(SITUATION_COLLISION, mScenes[0]->GetLastFrameTime());
    mUnk724 = mDetails.mCollision.mRunner;
    AddCue(CUE_RUNNER_COLLISION, 30, 0);
    mPayload = 0;
}

// The ball hits a player. It is told once for each of them, and only when it was hard enough to hurt or hit
// someone who had no chance to catch it.
void BaseballSounds::OnHitByBall()
{
    cHitByBallEvent* event = GAME_EVENT(cHitByBallEvent, mPayload, PLAYEREVENT_HIT_BY_BALL);
    if (event->mPlayer != mLastHitPlayer) {
        mLastHitPlayer = event->mPlayer;
        mDetails.mBallHit.mPlayer = event->mPlayer;
        mDetails.mBallHit.mSpeed = event->mSpeed;
        mDetails.mBallHit.mUnk08 = event->mAction;
        mDetails.mBallHit.mUnk0C = event->mPart;
        if (mLastHitPlayer == mState.mBatter && !mState.mFair) {
            Say(SITUATION_HIT_BY_BALL, mScenes[0]->GetLastFrameTime());
        } else if (mLastHitPlayer->mInt708 == mState.mBatter->mInt708) {
            Say(SITUATION_HIT_BY_BALL, mScenes[0]->GetLastFrameTime());
        } else if (mScenes[0]->mBall->mPoseState == 3 && mDetails.mBallHit.mPlayer->mInt460 == POSITION_CATCHER && !mState.mFair) {
            Say(SITUATION_HIT_BY_BALL, mScenes[0]->GetLastFrameTime());
        } else if (mDetails.mBallHit.mSpeed * (1.0f / 17.6f) >= 70.0f) {
            Say(SITUATION_HIT_BY_BALL, mScenes[0]->GetLastFrameTime() + 0.4f);
            if (mState.mBattingSide == 0 && mSavedBall->mKind == 1 && event->mPlayer->mInt460 == POSITION_PITCHER) {
                mAmbience->SetBatterHit();
            }
        } else if (event->mPlayer->mSlot == 0) {
            Say(SITUATION_HIT_BY_BALL, mScenes[0]->GetLastFrameTime() + 0.4f);
        }
    }
    mUnkF8 = 0;
    mPayload = 0;
}

// A player is hurt.
void BaseballSounds::OnInjury()
{
    Say(SITUATION_INJURY, mScenes[0]->GetLastFrameTime());
}

// The moment to be heard of an injury. The full game does not use it.
void BaseballSounds::OnInjuryAudio()
{
}

// The hit leaves the field.
void BaseballSounds::OnOverWall()
{
    cOverWallEvent* event = GAME_EVENT(cOverWallEvent, mPayload, BALLEVENT_OVER_WALL);
    int ruling = event->mRuling;
    mUnk6E8 = 1;
    switch (ruling) {
    case cOverWallEvent::RULING_HOME_RUN:
        if (mCrowd) {
            mCrowd->PlayHomeRun(mState.mBattingSide, mState.mRunnersOn + 1, GetCrowdSituation());
        }
        mDetails.mCount = mState.mRunnersOn;
        Say(SITUATION_HOME_RUN, mScenes[0]->GetLastFrameTime());
        CountHit();
        ++mState.mUnk8;
        mAmbience->PlayHomeRun();
        if (mState.mBattingSide == 0) {
            AddCue(CUE_HOME_RUN_DITTY, 30, 0);
        }
        AddCue(CUE_HOME_RUN_FLIGHT, 80, 0);
        AddCue(CUE_HOME_RUN_END, 300, 0);
        mUnk10C = ruling;
        break;
    case cOverWallEvent::RULING_GROUND_RULE_DOUBLE:
        mDetails.mUnk00 = event->mUnk0C;
        Say(SITUATION_GROUND_RULE_DOUBLE, mScenes[0]->GetLastFrameTime());
        break;
    case cOverWallEvent::RULING_THROWN_AWAY:
        break;
    case cOverWallEvent::RULING_FOUL:
        Say(SITUATION_LANDED_FOUL, mScenes[0]->GetLastFrameTime());
        if (!mState.mObviousFoul) {
            if (mCrowd) {
                mCrowd->PlayLandFoul(mState.mBattingSide, mState.mHitType,
                                     GetCrowdArea(mState.mHitDepth, mState.mInStands), mState.mObviousFoul);
            }
        }
        break;
    }
    mPayload = 0;
}

// Plays the ditty that follows a home run of the home side.
void BaseballSounds::PlayHomeRunDitty()
{
    mAmbience->PlayDitty7();
}

// A fielder is charged with an error.
void BaseballSounds::OnError()
{
    cErrorEvent* event = GAME_EVENT(cErrorEvent, mPayload, PLAYEREVENT_STATISTIC_ERROR);
    int position = event->mFielder;
    ++mState.mPlayErrors;
    cPlayer* fielder = mScenes[0]->GetLineupPlayer(mScenes[0]->mBackend->mGame.mState->mState.GetFieldingSide(), position);
    mDetails.mPlayer = fielder;
    ++mState.mErrors[fielder->mInt708];
    Say(SITUATION_ERROR, mScenes[0]->GetLastFrameTime());
    mAmbience->PlayError(position);
    int errors = mScenes[0]->mBackend->mGame.mState->mTeams[fielder->mInt708].GetFieldingStat(FIELDING_ERRORS, fielder->mByte70C, STATS_THIS_GAME);
    mAmbience->PlayFieldingError(errors);
    mPayload = 0;
}

// The crowd greets the next batter.
void BaseballSounds::PlayNewBatter()
{
    if (mCrowd) {
        mCrowd->PlayNewBatter(mState.mBattingSide, CountRunnersOn(mScenes[0]), GetCrowdSituation());
    }
}

// The next batter comes up.
void BaseballSounds::OnNewBatter()
{
    if (mUnk6F8) {
        IntroduceBatter();
    }
}

// Has the next batter introduced as soon as nothing else is told.
void BaseballSounds::IntroduceBatter()
{
    mUnk6E0 = 0;
    if (!mUnk6F0) {
        Start();
    }
    AddCue(CUE_CHECK_NEXT_BATTER, 10, 0);
}

// Starts with the next batter, or waits while the last play is still told.
void BaseballSounds::CheckNextBatter()
{
    if (FindCue(CUE_START_PLAY, 0, 0) == true || FindCue(CUE_PLAY_SETTLED, 0, 0) == true || FindCue(CUE_NEXT_PLAY, 0, 0) == true
        || FindCue(CUE_CHECK_PLAY_END, 0, 0) == true || FindCue(CUE_START_INNING, 0, 0) == true || mScenes[0]->mFrameCount < mPlayFrame) {
        AddCue(CUE_CHECK_NEXT_BATTER, 1, 0);
    } else {
        StartBatter();
    }
}

// Starts the next at bat: who bats and who pitches, with nothing thrown yet.
void BaseballSounds::StartBatter()
{
    mState.mBatter = mScenes[0]->GetCurrentBatter();
    mState.mInning = mBackend->mGame.mState->mState.mInning + 1;
    mState.mPitcher = mScenes[0]->GetLineupPlayer(mState.mBattingSide == 0, POSITION_PITCHER);
    mState.mBattingSide = mScenes[0]->mBackend->GetBattingSide();
    ++mState.mUnk3C;
    mState.mLastPitch = -1;
    mState.mUnk278 = 0;
    mState.mFouls = 0;
    mState.mUnk280 = 0;
    mState.mUnk284 = 0;
    mState.mTwoStrikeFouls = 0;
    mUnk714 = 0;
    ++mState.mInningBatters[mState.mBattingSide == 0][0];
    mUnkEC = 0;
    float time = mScenes[0]->GetLastFrameTime();
    ++mState.mUnk18[mState.mBattingSide];
    if (mState.mBattingSide == 0) {
        time += 2.0f;
    } else {
        time += 1.0f;
    }
    if (mUnkE8) {
        Say(SITUATION_NEW_BATTER, time);
        Say(SITUATION_UPCOMING_BATTER, time);
    } else {
        mUnkE8 = 1;
    }
    mAmbience->SetBattingSide(mScenes[0]->mBackend->GetBattingSide());
    mAmbience->SetRunners(GetRunnerOnFirst(mScenes[0]) != 0, GetRunnerOnSecond(mScenes[0]) != 0,
                          GetRunnerOnThird(mScenes[0]) != 0);
    mAmbience->SetScore(mBackend->mGame.mState->mTeams[TEAM_HOME].GetRuns(), mBackend->mGame.mState->mTeams[TEAM_AWAY].GetRuns());
    mAmbience->StartBatter(mState.mBatter);
    AddCue(CUE_NEW_BATTER, 138, 0);
    mUnk6E0 = 1;
    if (StreamPlayer::Get()->GetStream(STREAM_CHANNEL_MUSIC) == STREAM_BROADCAST_MUSIC) {
        StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 1500);
    } else if (StreamPlayer::Get()->GetStream(STREAM_CHANNEL_MUSIC) == STREAM_RALLY) {
        StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 1500);
    }
    int side = mState.mBatter->mInt708;
    cBackend* backend = mState.mPitcher->mScene->mBackend;
    int runs = backend->mGame.mState->GetTeam(side)->GetRuns();
    int otherRuns = backend->mGame.mState->GetTeam(side == 0)->GetRuns();
    if (mState.mInning >= backend->mSettings->mInningLimit && otherRuns > runs && mState.mOuts == 2) {
        mState.mUnk418 = 0;
    } else {
        mState.mUnk418 = rand() % 100 > 70;
    }
    mState.mUnk3B8 = mState.mUnk3C == 1 && !mState.mOuts && !mState.mRunnersOn
        && !backend->mGame.mState->GetTeam(mState.mBatter->mInt708)->GetInningRuns(mState.mInning - 1);
}

// The home run is still in the air.
void BaseballSounds::SayHomeRunFlight()
{
    Say(SITUATION_HOME_RUN_FLIGHT, mScenes[0]->GetLastFrameTime());
}

// The home run has been seen.
void BaseballSounds::SayHomeRunEnd()
{
    Say(SITUATION_HOME_RUN_END, mScenes[0]->GetLastFrameTime());
}

// An umpire calls a pitch or a play.
void BaseballSounds::OnUmpireSignal()
{
    cUmpireSignalEvent* event = GAME_EVENT(cUmpireSignalEvent, mPayload, UMPIREEVENT_SIGNAL);
    int call = -1;
    cUmpire* umpire = event->mUmpire;
    switch (event->mSignal) {
    case UMPIRE_SIGNAL_STRIKE_LOOKING:
        if (!mScenes[0]->mUnk700->mUmpireAI->GetBlownCall() && (!mState.mUnk40C || mState.mUnk410)) {
            if (mState.mStrikes == 1) {
                call = UMPIRE_CALL_STRIKE_ONE;
            } else if (mState.mStrikes == 2) {
                call = UMPIRE_CALL_STRIKE_TWO;
            }
            if (call != -1) {
                PlayUmpireCall(mScenes[0], umpire, call);
            }
        }
        break;
    case UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING:
        if (!mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_STRIKE_THREE);
        }
        break;
    case UMPIRE_SIGNAL_BALL:
        if (!mHitByPitch && !mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mState.mBalls <= 3) {
                call = UMPIRE_CALL_BALL;
            } else if (mState.mBalls == 4) {
                call = UMPIRE_CALL_BALL_FOUR;
            }
            if (call != -1) {
                PlayUmpireCall(mScenes[0], umpire, call);
            }
        }
        break;
    case UMPIRE_SIGNAL_WALK:
        if (!mScenes[0]->mUnk700->mUmpireAI->GetBlownCall() && !mHitByPitch) {
            PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_BALL_FOUR);
        }
        break;
    case UMPIRE_SIGNAL_OUT:
        if (mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mState.mStrikes >= *gStrikesForOut) {
                if (!mUnkEC) {
                    PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_STRIKE_THREE);
                    SayStrikeout();
                    mUnkEC = 1;
                }
            } else if (umpire->GetUmpireIndex()) {
                PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_SWUNG);
                SayStrike();
            }
        } else {
            PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_OUT);
        }
        break;
    case UMPIRE_SIGNAL_OUT_CLOSE:
        if (mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (mState.mStrikes >= *gStrikesForOut) {
                if (!mUnkEC) {
                    PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_STRIKE_THREE);
                    SayStrikeout();
                    mUnkEC = 1;
                }
            } else if (umpire->GetUmpireIndex()) {
                PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_SWUNG);
                SayStrike();
            }
        } else if (mState.mStrikes >= *gStrikesForOut && mState.mOutsOnPlay == 1) {
            PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_STRIKE_THREE);
        } else {
            PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_OUT);
        }
        break;
    case UMPIRE_SIGNAL_SAFE:
        if (!mScenes[0]->mUnk700->mUmpireAI->GetBlownCall()) {
            if (!mUnkFC) {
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
                PlayUmpireCall(mScenes[0], umpire, call);
            }
        } else {
            PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_CHECKED);
            if (mState.mBalls > 3) {
                SayWalk();
            } else {
                SayBall();
            }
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
        PlayUmpireCall(mScenes[0], umpire, call);
        break;
    case UMPIRE_SIGNAL_FOUL_LEFT:
    case UMPIRE_SIGNAL_FOUL_RIGHT:
        if (!mState.mObviousFoul) {
            PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_FOUL);
        }
        break;
    case UMPIRE_SIGNAL_CHECK_SWING_SWUNG:
        PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_SWUNG);
        break;
    case UMPIRE_SIGNAL_CHECK_SWING_CHECKED:
        PlayUmpireCall(mScenes[0], umpire, UMPIRE_CALL_CHECKED);
        break;
    }
    mPayload = 0;
}

// An umpire makes the call that was put off.
void BaseballSounds::PlayLateCall()
{
    PlayUmpireCall(mScenes[0], mLateUmpire, mLateCall);
}

// The bat hits the ground.
void BaseballSounds::OnBatDrop()
{
    cBatDropEvent* event = GAME_EVENT(cBatDropEvent, mPayload, BATEVENT_COLLISIONWITHGROUND);
    COORD3 position = event->mPosition;
    PlayBatDrop(mScenes[0], position);
    mPayload = 0;
}

// The bat breaks.
void BaseballSounds::OnBrokenBat()
{
    COORD3 position = mScenes[0]->mBat->GetPosition();
    mState.mBrokeBat = 1;
    PlayBatBreak(mScenes[0], position);
}

// The player skips what is shown: cuts the commentary off when that is told between innings.
void BaseballSounds::OnSkip()
{
    if ((mUnk6F0 == 0 && mUnk700 != 3) || (mUnk6F0 == 1 && mUnk700 == 3)) {
        Commentary::Get()->Stop();
        StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_SPEECH, 300);
        if (StreamPlayer::Get()->GetStream(STREAM_CHANNEL_MUSIC) == STREAM_BROADCAST_MUSIC) {
            StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 300);
        }
    }
}

// Has the handler of an event deal with it.
void BaseballSounds::OnEvent(int event, cGameEvent* payload, int value)
{
    mDetails.Clear();
    if (!gFastForward && mReady == true) {
        if (event == ANIMEVENT_AUDIOTRIGGER) {
            OnAudioTrigger(payload);
        }
        mPayload = payload;
        for (int i = 0; i < NUM_EVENT_HANDLERS; ++i) {
            if (sEvents[i].mID == event) {
                (this->*sEvents[i].mFunction)();
                break;
            }
        }
    }
}

// A scripted scene starts, such as a replay, the next batter or the end of the game.
void BaseballSounds::OnScriptStart()
{
    if (mUnk6F8) {
        return;
    }
    cScriptStartEvent* event = GAME_EVENT(cScriptStartEvent, mPayload, SCRIPTEVENT_SCRIPTSTART);
    int reason = event->mReason;
    int script = event->mScriptId;
    if (reason >= REPLAY_FULL_HIT && reason <= REPLAY_SACRIFICE_FLY) {
        cPresentationView* view = event->mView;
        if (view == mScenes[0]->GetLayer(1) && !mScenes[0]->mBackend->IsGameOver()) {
            Commentary::Get()->GetSpeechDB()->RecordReplay((ReplayReason)reason, &mState);
        }
        return;
    }
    switch (reason) {
    case 1:
        if (FindCue(CUE_PLAY_SETTLED, 0, 0) == true) {
            FinishPlay();
        }
        mUnk6FC = 0;
        mUnk700 = 1;
        IntroduceBatter();
        break;
    case 2:
        mUnk700 = 2;
        mUnk6FC = 0;
        if (!mUnk6F0) {
            Start();
            mAmbience->StartHalfInning();
            Say(SITUATION_SCRIPT_START, mScenes[0]->GetLastFrameTime());
            Say(SITUATION_SCRIPT_BATTER, mScenes[0]->GetLastFrameTime() + 0.25f);
        }
        break;
    case 3: {
        if (mState.mHitlessHalfInnings != -1 && !mState.mUnk4) {
            ++mState.mHitlessHalfInnings;
        } else {
            mState.mHitlessHalfInnings = -1;
        }
        int side = mState.mBattingSide == 0;
        for (int i = 2; i > 0; --i) {
            mState.mInningHits[side][i] = mState.mInningHits[side][i - 1];
            mState.mInningRuns[side][i] = mState.mInningRuns[side][i - 1];
            mState.mInningBatters[side][i] = mState.mInningBatters[side][i - 1];
            mState.mInningBalls[side][i] = mState.mInningBalls[side][i - 1];
            mState.mInningWalks[side][i] = mState.mInningWalks[side][i - 1];
            mState.mInningStrikes[side][i] = mState.mInningStrikes[side][i - 1];
        }
        mState.mInningHits[side][0] = 0;
        mState.mInningRuns[side][0] = 0;
        mState.mInningBatters[side][0] = 0;
        mState.mInningBalls[side][0] = 0;
        mState.mInningWalks[side][0] = 0;
        mState.mInningStrikes[side][0] = 0;
        if (!mUnk6F0) {
            Start();
        } else {
            FinishPlay();
        }
        mUnk700 = 3;
        mUnk6FC = 0;
        Say(SITUATION_BETWEEN_INNINGS, mScenes[0]->GetLastFrameTime() + 0.2f);
        break;
    }
    case 0:
        if (!mUnk6F0 && mUnk700 == 2) {
            Say(SITUATION_SCRIPT_BATTER, mScenes[0]->GetLastFrameTime() + 0.25f);
        } else if (mUnk700 == 3 && !mUnk6FC) {
            Say(SITUATION_BETWEEN_INNINGS, mScenes[0]->GetLastFrameTime());
        } else if (mUnk700 == 4) {
            if (!FindCue(CUE_GAME_OVER, 0, 0)) {
                AddCue(CUE_GAME_OVER, 1, 0);
                mUnk6FC = 0;
            }
        }
        ++mUnk6FC;
        break;
    case 10:
        mUnk6FC = 0;
        mUnk700 = 10;
        mAmbience->PlayHomeRunShow();
        break;
    case 4:
        if (mUnk700 != 4) {
            cFESeries series = cFESettings::Get()->mSeries;
            if (mScenes[0] && mScenes[0]->mBackend) {
                cBackend* backend = mScenes[0]->mBackend;
                int home = backend->mGame.mState->mTeams[TEAM_HOME].GetRuns() + mScenes[0]->CountRunnersAtHome();
                int away = backend->mGame.mState->mTeams[TEAM_AWAY].GetRuns();
                int decided = 0;
                int winner = home <= away;
                if ((winner == 0 && series.mWins[1] + 1 == series.mLength / 2 + 1)
                    || (winner == 1 && series.mWins[0] + 1 == series.mLength / 2 + 1)) {
                    decided = 1;
                }
                if ((cFESettings::Get()->IsFranchise() && series.mRound != -1 && decided
                     && (script >= SCRIPT_HOMERUN_WALKOFF_LEVEL1 && script <= SCRIPT_HOMERUN_WALKOFF_LEVEL2))
                    || (script >= SCRIPT_EOG_PITCHER_HAPPY01 && script <= SCRIPT_EOG_PITCHER_UPSET03)
                    || script == SCRIPT_EOG_WS_PITCHER_UPSET || script == SCRIPT_EOG_WS_PITCHER_HAPPY) {
                    mUnk6FC = 0;
                    AddCue(CUE_GAME_OVER, 1, 0);
                    mUnk700 = 4;
                }
            }
        }
        break;
    case 5:
        mUnk6FC = 0;
        mUnk700 = 5;
        break;
    case REPLAY_HIT_BY_PITCH:
        mUnk6FC = 0;
        FinishPlay();
        mUnk700 = REPLAY_HIT_BY_PITCH;
        break;
    case 28:
    case 29:
    case 30:
        if (!mUnk6F0) {
            Start();
        }
        mAmbience->PlayMoundVisit(reason);
        break;
    case 6:
        StartEjection();
        break;
    case 8:
        Say(SITUATION_WARNING, mScenes[0]->GetLastFrameTime());
        mAmbience->PlayWarning();
        break;
    case 9:
        StartMoundCharge();
        break;
    case 7:
        Say(SITUATION_BATTER_HURT, mScenes[0]->GetLastFrameTime());
        break;
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        mDetails.mUnk00 = reason;
        Say(SITUATION_ON_DECK_SCENE, mScenes[0]->GetLastFrameTime());
        break;
    case 31:
        Say(SITUATION_MANAGER_APPROACH, mScenes[0]->GetLastFrameTime());
        break;
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37: {
        mDetails.mUnk00 = reason;
        const float delay = 2.5f;
        float time = mScenes[0]->GetLastFrameTime() + delay;
        Say(SITUATION_MANAGER_ARGUMENT, time);
        break;
    }
    case 22:
    case 23:
    case 24:
    case 25:
        mDetails.mUnk00 = reason;
        Say(SITUATION_DUGOUT_REACTION, mScenes[0]->GetLastFrameTime());
        break;
    case 11:
        mDetails.mUnk00 = 1;
        Say(SITUATION_BULLPEN, mScenes[0]->GetLastFrameTime());
        break;
    case 12:
        mDetails.mUnk00 = 0;
        Say(SITUATION_BULLPEN, mScenes[0]->GetLastFrameTime());
        break;
    case 20:
    case 21:
    case 26:
    case 27:
    case 38:
    case 39:
    case 40:
    case 41:
        break;
    }
    mPayload = 0;
}

// Somebody is thrown out of the game.
void BaseballSounds::StartEjection()
{
    mAmbience->PlayEjectionStart(mScenes[0]->mBackend->GetFieldingSide());
    AddCue(CUE_EJECTION_CALL, 40, 0);
}

// The umpire is heard to do it, and the crowd likes it when the visitors lose somebody.
void BaseballSounds::PlayEjectionCall()
{
    PlayUmpireCall(mScenes[0], UMPIRE_CALL_EJECTION);
    if (mState.mBattingSide == 0) {
        CrowdSounds::React(CROWD_CHEER, CROWD_HIGH, 0);
    } else {
        CrowdSounds::React(CROWD_BOO, CROWD_HIGH, 0);
    }
}

// Tells of a fielder who dived for the ball and missed it.
void BaseballSounds::SayMissedDive()
{
    if (mLastFielder) {
        mDetails.mMiss.mPlayer = mLastFielder;
        mDetails.mMiss.mIsKind6 = 1;
        Say(SITUATION_MISSED_BALL, mScenes[0]->GetLastFrameTime());
    }
}

// Tells of one who jumped for it.
void BaseballSounds::SayMissedJump()
{
    if (mLastFielder) {
        mDetails.mMiss.mPlayer = mLastFielder;
        mDetails.mMiss.mIsKind6 = 0;
        Say(SITUATION_MISSED_BALL, mScenes[0]->GetLastFrameTime());
    }
}

// Tells of one who missed a ball that is not in play.
void BaseballSounds::SayMissedFoul()
{
    if (!mState.mBatter->GetFlag04_2() && mLastFielder) {
        mDetails.mMiss.mPlayer = mLastFielder;
        mDetails.mMiss.mIsKind6 = 0;
        Say(SITUATION_MISSED_BALL, mScenes[0]->GetLastFrameTime());
    }
}

// The batter charges the mound.
void BaseballSounds::StartMoundCharge()
{
    AddCue(CUE_MOUND_CHARGE, 30, 0);
    Say(SITUATION_MOUND_CHARGE, mScenes[0]->GetLastFrameTime());
}

// The crowd sees it.
void BaseballSounds::ReactToMoundCharge()
{
    if (mState.mBattingSide == 0) {
        CrowdSounds::React(CROWD_OH_CHEER, CROWD_HIGH, 0);
    } else {
        CrowdSounds::React(CROWD_OH_BOO, CROWD_HIGH, 0);
    }
}

// The game is over: one line for each scene that has been shown since.
void BaseballSounds::SayGameOver()
{
    for (unsigned int i = 0; i <= mUnk6FC; ++i) {
        Say(SITUATION_GAME_OVER, mScenes[0]->GetLastFrameTime());
    }
}

// A runner takes a step off the base, or back. The second step of the only runner is told.
void BaseballSounds::OnRunnerLeadoff()
{
    cRunnerLeadoffEvent* event = GAME_EVENT(cRunnerLeadoffEvent, mPayload, PLAYEREVENT_RUNNER_LEADOFF);
    cPlayer* runner = event->mRunner;
    int retreat = event->mRetreat;
    for (int i = 0; i < 3; ++i) {
        if (runner == mState.mBases[i].mPlayer) {
            if (retreat == 0) {
                ++mState.mBases[i].mUnk4;
                if (mState.mBases[i].mUnk4 == 2 && mState.mRunnersOn == 1) {
                    mDetails.mBase = i;
                    Say(SITUATION_RUNNER_LEAD, mScenes[0]->GetLastFrameTime());
                }
            } else if (retreat == 1) {
                if (mState.mBases[i].mUnk4 > 0) {
                    --mState.mBases[i].mUnk4;
                }
            }
            break;
        }
    }
    mPayload = 0;
}

// The pitcher balks.
void BaseballSounds::OnBalk()
{
    cBalkEvent* event = GAME_EVENT(cBalkEvent, mPayload, PLAYEREVENT_BALK);
    mDetails.mUnk00 = event->mUnk8;
    Say(SITUATION_BALK, mScenes[0]->GetLastFrameTime());
    if (mCrowd) {
        mCrowd->PlayBalk(mState.mBattingSide, GetCrowdSituation());
    }
    mPayload = 0;
}

// How the at bat ended.
void BaseballSounds::OnHitResult()
{
    Say(SITUATION_HIT_RESULT, mScenes[0]->GetLastFrameTime());
    cHitResultEvent* event = GAME_EVENT(cHitResultEvent, mPayload, PLAYEREVENT_HITRESULT);
    int result = event->mResult;
    int hits = mState.mPitcher->GetPitchingSplitAverage(PITCHING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME);
    switch (result) {
    case HIT_SINGLE:
    case HIT_DOUBLE:
    case HIT_TRIPLE:
    case HIT_HOME_RUN:
    case HIT_GROUND_RULE_DOUBLE:
    case HIT_INSIDE_THE_PARK_HOME_RUN:
        mAmbience->PlayHitAllowed(hits);
        break;
    }
    mPayload = 0;
}

// The catcher drops the third strike.
void BaseballSounds::OnDroppedThirdStrike()
{
    ++mState.mStrikes;
    Say(SITUATION_DROPPED_THIRD_STRIKE, mScenes[0]->GetLastFrameTime());
}

// The batter pulls back from a bunt, which is told later when the ball has only just left the pitcher.
void BaseballSounds::OnBuntAbort()
{
    if (mScenes[0]->mBall->mFlightTime < 0.25f) {
        AddCue(CUE_BUNT_ABORT, 30, 0);
    } else {
        Say(SITUATION_BUNT_ABORT, mScenes[0]->GetLastFrameTime());
    }
}

// A runner has touched the base after a catch and may go.
void BaseballSounds::OnRunnerTaggedUp()
{
    cRunnerTaggedUpEvent* event = GAME_EVENT(cRunnerTaggedUpEvent, mPayload, PLAYEREVENT_RUNNER_TAGGED_UP);
    mUnk7C8 = event->mBase;
    mUnk7CC = event->mRunner;
    if (mState.mRunnersOn == 1) {
        AddCue(CUE_TAG_UP, 15, 0);
    } else if (mState.mRunnersOn > 1) {
        AddCue(CUE_TAG_UP, 45, 0);
    }
}

// A runner slides into the fielder to break up a double play.
void BaseballSounds::OnBreakUpSlide()
{
    if (!mUnkE4) {
        cSlideEvent* event = GAME_EVENT(cSlideEvent, mPayload, PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY);
        mDetails.mSlide.mUnk00 = event->mIsThrown;
        mDetails.mSlide.mThrower = event->mThrower;
        Say(SITUATION_BREAK_UP_SLIDE, mScenes[0]->GetLastFrameTime());
        mUnkE4 = 1;
    }
}

// The batter is close to a record.
void BaseballSounds::OnBattingMilestone()
{
    cBattingMilestoneEvent* event = GAME_EVENT(cBattingMilestoneEvent, mPayload, PLAYEREVENT_BATTING_MILESTONE);
    mDetails.mMilestone.mRecord = event->mRecord;
    mDetails.mMilestone.mRemaining = event->mRemaining;
    mDetails.mMilestone.mUnk08 = event->mUnk10;
    mDetails.mMilestone.mPlayerID = event->mPlayerID;
    Say(SITUATION_BATTING_MILESTONE, mScenes[0]->GetLastFrameTime());
}

// The pitcher is close to one.
void BaseballSounds::OnPitchingMilestone()
{
    cPitchingMilestoneEvent* event = GAME_EVENT(cPitchingMilestoneEvent, mPayload, PLAYEREVENT_PITCHING_MILESTONE);
    mDetails.mMilestone.mRecord = event->mRecord;
    mDetails.mMilestone.mRemaining = event->mRemaining;
    mDetails.mMilestone.mUnk08 = event->mUnk10;
    Say(SITUATION_PITCHING_MILESTONE, mScenes[0]->GetLastFrameTime());
}

// Tells of the runner who tagged up, if they are past the base by now. The cue may have been added
// again by a second runner.
void BaseballSounds::SayTagUp()
{
    if (!FindCue(CUE_TAG_UP, 0, 0)) {
        mDetails.mTagUp.mRunners = 1;
    } else {
        RemoveCue(CUE_TAG_UP, 0);
        mDetails.mTagUp.mRunners = 2;
    }
    if (mUnk7CC->GetInt30() > mUnk7C8 && !mUnk7CC->GetFlag04_2() && mState.mOuts <= 2) {
        mDetails.mTagUp.mBase = mUnk7C8;
        Say(SITUATION_TAG_UP, mScenes[0]->GetLastFrameTime());
    }
}

// Somebody has been thrown out of the game.
void BaseballSounds::OnEjection()
{
    cEjectionAudioEvent* event = GAME_EVENT(cEjectionAudioEvent, mPayload, PLAYEREVENT_EJECTION_AUDIO);
    cPlayer* player = event->mPlayer;
    mDetails.mEjection.mPlayer = player;
    mDetails.mEjection.mIsPitcher = player == mState.mPitcher;
    mDetails.mEjection.mIsBatter = player == mState.mBatter;
    Say(SITUATION_EJECTION, mScenes[0]->GetLastFrameTime());
    mPayload = 0;
}

// One player comes in for another. It is told when the game goes on, or at once when no controller has the
// side.
void BaseballSounds::OnSubstitution()
{
    cPlayerSubstitutionEvent* event = GAME_EVENT(cPlayerSubstitutionEvent, mPayload, TEAMEVENT_PLAYER_SUBSTITUTION);
    ReplacePlayer(TEAMEVENT_PLAYER_SUBSTITUTION, event->mIn, event->mOut);
    mPlayerOut = event->mOut;
    mPlayerPosition = event->mPosition;
    mPlayerIn = event->mIn;
    if (mPlayerPosition == POSITION_PITCHER) {
        int side = mPlayerOut->mInt708;
        mState.mOutgoingIsStarter = mState.mIsStarter[side];
        mState.mOutgoingRuns = mState.mPitcherRuns[side];
    } else {
        mState.mOutgoingRuns = -1;
        mState.mOutgoingIsStarter = 0;
    }
    if (mPlayerIn == mState.mBatter) {
        mUnkE8 = 0;
    }
    if (mPlayerIn->mInt460 == POSITION_PITCHER) {
        int side = mPlayerIn->mInt708;
        ResetPitcher(side);
        mState.mIsStarter[side] = 0;
    }
    if (FindCue(CUE_SUBSTITUTION, 0, 0)) {
        mUnk7AC = 1;
    }
    AddCue(CUE_SUBSTITUTION, 100, 0);
    mPayload = 0;
    if (mScenes[0]->mBackend->mSettings->GetController(mPlayerOut->mInt708) == -1) {
        SayLineupChanges();
    }
    if (!gFirstGameLoop->mPaused) {
        SayLineupChanges();
    }
}

// Keeps the cue until the substitution is told.
void BaseballSounds::KeepSubstitution()
{
    AddCue(CUE_SUBSTITUTION, 100, 0);
}

// Two players come in at once.
void BaseballSounds::OnDoubleSwitch()
{
    cDoubleSwitchEvent* event = GAME_EVENT(cDoubleSwitchEvent, mPayload, TEAMEVENT_PLAYER_DOUBLESWITCH);
    mSwitchPlace = event->mFirstPlace;
    mPlayerOut = event->mSecondOut;
    mPlayerIn = event->mSecondIn;
    if (mPlayerIn == mState.mBatter) {
        mUnkE8 = 0;
    }
    ReplacePlayer(TEAMEVENT_PLAYER_DOUBLESWITCH, event->mSecondIn, event->mSecondOut);
    ReplacePlayer(TEAMEVENT_PLAYER_DOUBLESWITCH, event->mFirstIn, event->mFirstOut);
    AddCue(CUE_DOUBLE_SWITCH, 100, 0);
    mPayload = 0;
    if (mScenes[0]->mBackend->mSettings->GetController(mPlayerOut->mInt708) == -1) {
        SayLineupChanges();
    }
}

// Keeps the cue until the double switch is told.
void BaseballSounds::KeepDoubleSwitch()
{
    AddCue(CUE_DOUBLE_SWITCH, 100, 0);
}

// Two fielders trade places.
void BaseballSounds::OnFielderSwitch()
{
    cFielderSwitchEvent* event = GAME_EVENT(cFielderSwitchEvent, mPayload, TEAMEVENT_FIELDER_SWITCH);
    ReplacePlayer(TEAMEVENT_FIELDER_SWITCH, event->mFirst, event->mSecond);
    mSwitchedFirst = event->mFirst;
    mSwitchedSecond = event->mSecond;
    AddCue(CUE_FIELDER_SWITCH, 100, 0);
    mPayload = 0;
}

// Someone comes out to talk to the pitcher.
void BaseballSounds::OnMoundVisit()
{
    cMoundVisitEvent* event = GAME_EVENT(cMoundVisitEvent, mPayload, TEAMEVENT_MOUND_VISIT);
    mDetails.mUnk00 = event->mResult;
    Say(SITUATION_MOUND_VISIT, mScenes[0]->GetLastFrameTime());
    mAmbience->PlayMoundVisitStart();
    mPayload = 0;
}

// A manager walks out to argue.
void BaseballSounds::OnManagerApproach()
{
    mHeardHeat = -1.0f;
}

// The argument gets louder: the crowd joins in each time it passes another third of the way.
void BaseballSounds::OnManagerHeat()
{
    cAIManager* manager = mState.mPitcher->mScene->mUnk700;
    float heat = manager->mArgumentHeat;
    int side = manager->mArguingSide;
    if (mHeardHeat < heat) {
        int strengths[3] = { CROWD_LOW, CROWD_MED, CROWD_HIGH };
        for (int i = 0; i < 3; ++i) {
            float limit = i / 3.0f;
            if (mHeardHeat < limit && limit <= heat) {
                if (side == 0) {
                    CrowdSounds::React(CROWD_APPLAUSE, strengths[i], 0);
                } else {
                    CrowdSounds::React(CROWD_BOO, strengths[i], 0);
                }
                break;
            }
        }
        mHeardHeat = heat;
    }
}

// The argument starts.
void BaseballSounds::OnManagerArgues()
{
    mHeardHeat = 0.0f;
}

// A pitcher starts to warm up.
void BaseballSounds::OnBullpenChange()
{
    cBullpenPlayerChangeEvent* event = GAME_EVENT(cBullpenPlayerChangeEvent, mPayload, TEAMEVENT_BULLPENPLAYERCHANGE);
    cPlayer* pitcher = event->mPitcher;
    if (pitcher) {
        mWarmupPitcher = pitcher;
    }
    AddCue(CUE_BULLPEN_CHANGE, 100, 0);
    mPayload = 0;
    if (mScenes[0]->mBackend->mSettings->GetController(pitcher->mInt708) == -1) {
        SayLineupChanges();
    }
}

// Keeps the cue until the pitcher who warms up is told of.
void BaseballSounds::KeepBullpenChange()
{
    AddCue(CUE_BULLPEN_CHANGE, 100, 0);
}

// The umpire has warned both teams. It has no sound of its own.
void BaseballSounds::OnTeamsWarned()
{
}

// A pitch gets past the catcher.
void BaseballSounds::OnWildPitch()
{
    mAmbience->PlayWildPitch();
}

// The defense moves in or back.
void BaseballSounds::OnDefenseChange()
{
    cDefenseChangeEvent* event = GAME_EVENT(cDefenseChangeEvent, mPayload, TEAMEVENT_NEW_DEFENSIVE_STRATEGY);
    if (event->mInfield != event->mOldInfield || event->mUnk18 != event->mOldUnk14
        || event->mOutfield != event->mOldOutfield || event->mUnk28 != event->mOldUnk24) {
        mAmbience->CallDefense(event);
        mDetails.mDefense.mInfield = event->mInfield;
        mDetails.mDefense.mOverride = event->mUnk18;
        mDetails.mDefense.mOutfield = event->mOutfield;
        mDetails.mDefense.mDepth = event->mUnk28;
        mDetails.mDefense.mOldInfield = event->mOldInfield;
        mDetails.mDefense.mOldOverride = event->mOldUnk14;
        mDetails.mDefense.mOldOutfield = event->mOldOutfield;
        mDetails.mDefense.mOldDepth = event->mOldUnk24;
        mDetails.mDefense.mUnk20 = event->mUnk8;
        Say(SITUATION_DEFENSE_CHANGE, mScenes[0]->GetLastFrameTime());
    }
    mPayload = 0;
}

// The batter gets out of the way of a pitch.
void BaseballSounds::OnDodgePitch()
{
    Say(SITUATION_DODGE_PITCH, mScenes[0]->GetLastFrameTime());
    if (mCrowd) {
        mCrowd->PlayHitByPitch(mState.mBattingSide, 0, GetCrowdSituation());
    }
    int hitBatters = mState.mPitcher->GetPitchingSplitStat(PITCHING_HIT_BATTERS, ALL_STAT_SPLITS, STATS_THIS_GAME);
    mAmbience->PlayNearlyHitByPitch(hitBatters);
}

// Has the crowd clap for the last strike, when the count is full or the batter has no ball yet.
void BaseballSounds::StartFullCount()
{
    int kind = -1;
    if (*gStrikesForOut - 1 == mState.mStrikes) {
        if (mState.mBalls == 3) {
            switch (GetCrowdSituation()) {
            case CROWD_EARLY_CLOSE:
                kind = mState.mBattingSide == 1;
                break;
            case CROWD_LATE_CLOSE:
                kind = mState.mBattingSide == 1 ? 2 : 1;
                break;
            case CROWD_HOME_BIG_LEAD:
                kind = 0;
                break;
            case CROWD_AWAY_BIG_LEAD:
                if (mState.mBattingSide == 1) {
                    kind = 0;
                }
                break;
            }
        } else if (mState.mBalls == 0) {
            if (mState.mBattingSide == 1) {
                switch (GetCrowdSituation()) {
                case CROWD_EARLY_CLOSE:
                    kind = 1;
                    break;
                case CROWD_LATE_CLOSE:
                    kind = 2;
                    break;
                case CROWD_HOME_BIG_LEAD:
                    kind = 0;
                    break;
                case CROWD_AWAY_BIG_LEAD:
                    kind = 0;
                    break;
                }
            }
        }
    }
    if (kind != -1) {
        CrowdSounds::Get()->StartFullCount(kind);
    }
}

// The clapping ends.
void BaseballSounds::StopFullCount()
{
    CrowdSounds::Get()->StopFullCount();
}

// The umpire calls the infield fly rule.
void BaseballSounds::OnInfieldFly()
{
    mUnk708 = 1;
    Say(SITUATION_INFIELD_FLY, mScenes[0]->GetLastFrameTime());
}

// Tells who has come in, who has traded places and who warms up, when a cue says that it is not told yet.
void BaseballSounds::SayLineupChanges()
{
    if (FindCue(CUE_SUBSTITUTION, 0, 0) == true) {
        RemoveCue(CUE_SUBSTITUTION, 0);
        mDetails.mSubstitution.mIn = mPlayerIn;
        mDetails.mSubstitution.mOut = mPlayerOut;
        mDetails.mSubstitution.mPosition = mPlayerPosition;
        if (mUnk7AC == 1) {
            mDetails.mSubstitution.mUnk0C = 1;
            mUnk7AC = 0;
        } else {
            mDetails.mSubstitution.mUnk0C = 0;
        }
        Say(SITUATION_SUBSTITUTION, mScenes[0]->GetLastFrameTime());
        mDetails.mSubstitution.mIn = mPlayerIn;
        mDetails.mSubstitution.mOut = mPlayerOut;
        Say(SITUATION_FIELDER_CHANGE, mScenes[0]->GetLastFrameTime());
        if (mPlayerIn->mInt460 == POSITION_PITCHER) {
            int starter = mScenes[0]->mBackend->mGame.mState->GetTeam(mPlayerOut->mInt708)->mPitchersUsed[0].mPlayerID;
            int runs = mPlayerOut->GetPitchingStat(PITCHING_RUNS, STATS_THIS_GAME);
            if (starter == mPlayerOut->mInt704) {
                mAmbience->PlayStarterRemoved(runs);
            } else {
                mAmbience->PlayRelieverRemoved(runs);
            }
        }
    }
    if (FindCue(CUE_DOUBLE_SWITCH, 0, 0) == true) {
        RemoveCue(CUE_DOUBLE_SWITCH, 0);
        mDetails.mSubstitution.mIn = mPlayerIn;
        mDetails.mSubstitution.mOut = mPlayerOut;
        mDetails.mSubstitution.mPosition = mSwitchPlace;
        Say(SITUATION_DOUBLE_SWITCH, mScenes[0]->GetLastFrameTime());
    }
    if (FindCue(CUE_FIELDER_SWITCH, 0, 0) == true) {
        RemoveCue(CUE_FIELDER_SWITCH, 0);
        mDetails.mSubstitution.mOut = mSwitchedFirst;
        mDetails.mSubstitution.mIn = mSwitchedSecond;
        Say(SITUATION_POSITION_SWAP, mScenes[0]->GetLastFrameTime());
    }
    if (FindCue(CUE_BULLPEN_CHANGE, 0, 0) == true) {
        RemoveCue(CUE_BULLPEN_CHANGE, 0);
        mDetails.mPlayer = mWarmupPitcher;
        Say(SITUATION_PITCHER_WARMUP, mScenes[0]->GetLastFrameTime());
    }
}

// A caption appears over the scene.
void BaseballSounds::OnScriptOverlay()
{
    cScriptOverlayEvent* event = GAME_EVENT(cScriptOverlayEvent, mPayload, SCRIPTEVENT_SCRIPTOVERLAY);
    switch (event->mOverlay) {
    case 8:
        Say(SITUATION_GAME_INTRO, mScenes[0]->GetLastFrameTime());
        break;
    case 10:
        Say(SITUATION_AWAY_LINEUP, mScenes[0]->GetLastFrameTime());
        break;
    case 11:
        Say(SITUATION_HOME_LINEUP, mScenes[0]->GetLastFrameTime());
        break;
    case 12:
        Say(SITUATION_DEFENSIVE_ALIGNMENT, mScenes[0]->GetLastFrameTime());
        break;
    case 2:
        Say(SITUATION_STARTING_PITCHER, mScenes[0]->GetLastFrameTime());
        break;
    }
}

// The player leaves the pause menu, where the lineup may have been changed.
void BaseballSounds::OnReturnFromPause()
{
    Say(SITUATION_RETURN_FROM_PAUSE, mScenes[0]->GetLastFrameTime());
    SayLineupChanges();
}

// Tells of a ground ball that has got past the pitcher, while nobody has it.
void BaseballSounds::SayPastMound()
{
    cBallActor* ball = mScenes[0]->mBall;
    COORD3 position = ball->GetPosition();
    if (ball->mAction == 1 && !mUnkF0 && ball->mPoseState != 1) {
        float distance = Length(position) * (1.0f / 12.0f);
        if (position.x > 0.0f && position.z > 0.0f && distance > kPastMoundDistance) {
            Say(SITUATION_HIT, mScenes[0]->GetLastFrameTime());
        }
    }
}

// A fielder calls for the ball at the base where the next out may be, if it takes a throw.
void BaseballSounds::CallForBall()
{
    LivePlaySituation* situation = mScenes[0]->mUnk700->mFielderAI->GetPrivate()->GetSituation();
    if (situation) {
        cOutCandidates* candidates = &situation->mOutCandidates;
        if (candidates->GetKind() == OUT_BY_THROW && candidates->GetBase() != -1) {
            mAmbience->CallThrow(candidates->GetBase());
        }
    }
}

// Keeps the cue until the fielders who traded places are told of.
void BaseballSounds::KeepFielderSwitch()
{
    AddCue(CUE_FIELDER_SWITCH, 100, 0);
}

// Counts a hit of the side at bat.
void BaseballSounds::CountHit()
{
    int side = mState.mBattingSide == 0;
    ++mState.mUnk4;
    ++mState.mUnk10[side];
    ++mState.mInningHits[side][0];
}

// An animation has come to where it is heard: an umpire's signal is passed on as an event.
void BaseballSounds::OnAudioTrigger(cGameEvent* payload)
{
    cAudioTrigger* trigger = (cAudioTrigger*)payload;
    int type = trigger->mTriggerType;
    cUmpire* umpire = (cUmpire*)trigger->mPlayer;
    if (type == AUDIO_TRIGGER_RELAY_CALL_BALL) {
        mAmbience->CallRelay();
    } else if (type >= AUDIO_TRIGGER_UMPIRE_SAFE && type <= AUDIO_TRIGGER_UMPIRE_WALK) {
        cUmpireSignalEvent event;
        int signal = UMPIRE_SIGNAL_NONE;
        if (type == AUDIO_TRIGGER_UMPIRE_SAFE) {
            signal = UMPIRE_SIGNAL_SAFE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_SAFE_CLOSE) {
            signal = UMPIRE_SIGNAL_SAFE_CLOSE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_STRIKE) {
            signal = UMPIRE_SIGNAL_STRIKE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_3RD_STRIKE_LOOKING) {
            signal = UMPIRE_SIGNAL_THIRD_STRIKE_LOOKING;
        } else if (type == AUDIO_TRIGGER_UMPIRE_BALL) {
            signal = UMPIRE_SIGNAL_BALL;
        } else if (type == AUDIO_TRIGGER_UMPIRE_WALK) {
            signal = UMPIRE_SIGNAL_WALK;
        } else if (type == AUDIO_TRIGGER_UMPIRE_OUT && mState.mStrikes <= 2) {
            signal = UMPIRE_SIGNAL_OUT;
        } else if (type == AUDIO_TRIGGER_UMPIRE_OUT_CLOSE) {
            signal = UMPIRE_SIGNAL_OUT_CLOSE;
        } else if (type == AUDIO_TRIGGER_UMPIRE_FOUL) {
            signal = UMPIRE_SIGNAL_FOUL_LEFT;
        }
        if (signal) {
            event.Set(umpire, signal);
            RaiseEvent(&umpire->mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
        }
    }
}

// A game starts, or starts over.
void BaseballSounds::StartGame()
{
    MEM_validateclasses();
    mUnk6FC = 0;
    mUnk700 = 0;
    mUnk6F0 = 0;
    mAmbience->Reset();
    int away = mBackend->mGame.mState->mTeams[TEAM_AWAY].mRecord.mKey;
    int home = mBackend->mGame.mState->mTeams[TEAM_HOME].mRecord.mKey;
    mAmbience->SetBatter(mScenes[0]->GetCurrentBatter());
    mAmbience->SetPitcher(mScenes[0]->GetLineupPlayer(mScenes[0]->mBackend->GetFieldingSide(), POSITION_PITCHER));
    mAmbience->SetTeam(0, home);
    mAmbience->SetTeam(1, away);
    StopFullCount();
    SceneSounds::ClearCues();
    if (mUnk704 == 1) {
        int mode = AUDIOMODE_BASEBALL;
        Commentary::Get()->Stop();
        Commentary::Get()->StartGame();
        if (mBackend->mConditions->mPark == PARK_OWNER) {
            mode = AUDIOMODE_CREATE_BALLPARK;
        }
        CrowdSounds::Get()->Reload(mode);
        CrowdSounds::Get()->RaiseIntensity(mEmotions->CalculateBaseIntensity());
    }
    if (mCrowd) {
        mCrowd->StopWaiting();
    }
    MEM_validateclasses();
}

// Brings the list of runners in line with the players on the bases.
void BaseballSounds::UpdateRunners()
{
    cPlayer** players = mScenes[0]->mPlayers;
    cPlayer* first = players[kSlotRunnerFirst];
    cPlayer* second = players[kSlotRunnerSecond];
    cPlayer* third = players[kSlotRunnerThird];
    int i;
    for (i = 0; i < 4; ++i) {
        mState.mBases[i].mPlayer = 0;
        mState.mBases[i].mUnk4 = 0;
    }
    i = 0;
    while (i < mState.mRunnerCount) {
        int base = -1;
        cPlayer* runner = mState.mRunners[i].mPlayer;
        if (runner == first) {
            base = 0;
        } else if (runner == second) {
            base = 1;
        } else if (runner == third) {
            base = 2;
        }
        if (base != -1) {
            mState.mRunners[i].mUnk4 = base;
            mState.mRunners[i].mBase = base;
            mState.mRunners[i].mUnk14 = -1;
            mState.mRunners[i].mUnk20 = 0;
            mState.mBases[base].mPlayer = runner;
            ++i;
        } else {
            int j;
            for (j = i; j < mState.mRunnerCount - 1; ++j) {
                mState.mRunners[j] = mState.mRunners[j + 1];
            }
            mState.mRunners[j].mPlayer = 0;
            --mState.mRunnerCount;
        }
    }
    if (gCanOpenDebugMenu) {
        int count = 0;
        if (first) {
            ++count;
        }
        if (second) {
            ++count;
        }
        if (third) {
            ++count;
        }
        if (count != mState.mRunnerCount) {
            mState.mRunnerCount = 0;
            if (third) {
                mState.mRunners[mState.mRunnerCount].mPlayer = third;
                mState.mRunners[mState.mRunnerCount].mUnk4 = 2;
                mState.mRunners[mState.mRunnerCount].mBase = 2;
                mState.mRunners[mState.mRunnerCount].mUnk14 = -1;
                mState.mRunners[mState.mRunnerCount].mUnk20 = 0;
                mState.mBases[2].mPlayer = third;
                ++mState.mRunnerCount;
            }
            if (second) {
                mState.mRunners[mState.mRunnerCount].mPlayer = second;
                mState.mRunners[mState.mRunnerCount].mUnk4 = 1;
                mState.mRunners[mState.mRunnerCount].mBase = 1;
                mState.mRunners[mState.mRunnerCount].mUnk14 = -1;
                mState.mRunners[mState.mRunnerCount].mUnk20 = 0;
                mState.mBases[1].mPlayer = second;
                ++mState.mRunnerCount;
            }
            if (first) {
                mState.mRunners[mState.mRunnerCount].mPlayer = first;
                mState.mRunners[mState.mRunnerCount].mUnk4 = 0;
                mState.mRunners[mState.mRunnerCount].mBase = 0;
                mState.mRunners[mState.mRunnerCount].mUnk14 = -1;
                mState.mRunners[mState.mRunnerCount].mUnk20 = 0;
                mState.mBases[0].mPlayer = first;
                ++mState.mRunnerCount;
            }
        }
    }
    mState.mUnk10C = -1;
    mState.mUnk108 = mState.mRunnerCount;
    mState.mRunnersOn = mState.mRunnerCount;
    if (mState.mRunnerCount > 0) {
        mState.mUnk10C = 0;
    }
}

// Forgets the last play and reads where the game stands.
void BaseballSounds::ResetPlay()
{
    mUnkF8 = 1;
    mState.mSwingTiming = 3;
    mHitTime = 0.0f;
    mUnkFC = 0;
    mUnkD8 = 0;
    mUnkDC = 0;
    mUnkE0 = 0;
    mUnkE4 = 0;
    mUnkF0 = 0;
    mUnk100 = 0;
    mUnk104 = 0;
    mUnk108 = 0;
    mUnk10C = 0;
    mUnk110 = 0;
    mUnk114 = 0;
    mUnk6D0 = 0;
    mIntentional = 0;
    mHitByPitch = 0;
    mUnk6E4 = 0;
    mUnk6E8 = 0;
    mUnk6EC = 0;
    mUnk710 = 0;
    mUnk6F4 = 0;
    mUnk6F5 = 0;
    mUnk708 = 0;
    mUnk718 = 0;
    mState.mFielder = 0;
    mState.mUnk464 = 0;
    mUnk71C = 0;
    mLastHitPlayer = 0;
    mUnk724 = 0;
    mState.mOfferKind = OFFER_NONE;
    mState.mHitDistance = 0.0f;
    mState.mLanding = kBasePositions[BASE_HOME];
    mState.mCatchPoint = kBasePositions[BASE_HOME];
    mState.mFlightTicks = 0;
    mState.mHitKind = -1;
    mState.mHitType = -1;
    mState.mHitDepth = -1;
    mState.mCatchable = 0;
    mState.mFair = 0;
    mState.mRunsScored = 0;
    mState.mStealAttempts = 0;
    mState.mSteals = 0;
    mState.mPlayErrors = 0;
    mState.mThrows = 0;
    mState.mUnk38 = 0;
    mState.mBalls = mBackend->mGame.mState->mState.mBalls;
    mState.mStrikes = mBackend->mGame.mState->mState.mStrikes;
    mState.mBatter = mScenes[0]->GetCurrentBatter();
    mState.mInning = mBackend->mGame.mState->mState.mInning + 1;
    mState.mHalf = mBackend->mGame.mState->mState.GetFieldingSide();
    mState.mBattingSide = mScenes[0]->mBackend->GetBattingSide();
    mState.mPitcher = mScenes[0]->GetLineupPlayer(cBackend::GetOtherTeam(mState.mBattingSide), POSITION_PITCHER);
    mState.mAtWall = 0;
    mState.mCloseToWall = 0;
    mState.mInStands = 0;
    mState.mUnk4C = 0;
    mState.mUnk400 = 0;
    mSavedBall->mKind = 0;
    mSavedBall->mPoseState = 0;
    UpdateRunners();
    mState.mOutsOnPlay = 0;
    if (mBackend->mGame.mState->mState.mOuts == 0) {
        for (int i = 0; i < 3; ++i) {
            mState.mPlayOuts[i].mRunner = 0;
            mState.mPlayOuts[i].mFielder = 0;
            mState.mPlayOuts[i].mKind = 0;
        }
    }
    mState.mOuts = mBackend->mGame.mState->mState.mOuts;
    mAmbience->SetBatter(mState.mBatter);
    mAmbience->SetPitcher(mState.mPitcher);
    mAmbience->SetBattingSide(mState.mBattingSide);
    mAmbience->SetRunners(mState.mBases[0].mPlayer != 0, mState.mBases[1].mPlayer != 0, mState.mBases[2].mPlayer != 0);
}

// Forgets the last half inning.
void BaseballSounds::ResetHalfInning()
{
    mState.mRunnerCount = 0;
    mState.mRunnersOn = 0;
    mState.mUnk108 = 0;
    int i;
    for (i = 0; i < 4; ++i) {
        mState.mRunners[i].mPlayer = 0;
    }
    mState.mUnk4 = 0;
    mState.mUnk8 = 0;
    mState.mUnk3C = 0;
    mState.mLead = 0;
    mState.mPitcher = mScenes[0]->GetLineupPlayer(0, POSITION_PITCHER);
    mState.mBatter = mScenes[0]->GetCurrentBatter();
    mState.mBattingSide = mScenes[0]->mBackend->GetBattingSide();
    mUnk714 = 0;
    mUnk7AC = 0;
    mUnkE8 = 1;
    ResetPlay();
    for (i = 0; i < 4; ++i) {
        mState.mUnk60[i] = 0;
    }
    if (mState.mInning <= 2) {
        mState.mUnk41C = 0;
    } else if (mState.mInning == 3) {
        mState.mUnk41C = rand() % 100 < 50;
    } else {
        mState.mUnk41C = 1;
    }
}

// Forgets the game.
void BaseballSounds::Reset()
{
    mUnk7F4 = 0;
    mUnk120 = 0;
    mUnk11C = 0;
    mInningFrame = 0;
    mPlayFrame = 0;
    mState.mHitlessHalfInnings = 0;
    ResetSide(0);
    ResetSide(1);
    ResetPitcher(0);
    ResetPitcher(1);
    mUnk6C0 = FlatLength(*mScenes[0]->mCollider->GetLeftFoulPole()) * (1.0f / 12.0f);
    mUnk6C4 = FlatLength(*mScenes[0]->mCollider->GetRightFoulPole()) * (1.0f / 12.0f);
    ResetHalfInning();
    StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_SPEECH, 300);
    StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 300);
    StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_AMBIENT, 300);
    mUnk704 = 0;
}

// Forgets what a side has done at bat and in the field.
void BaseballSounds::ResetSide(int side)
{
    mState.mWalks[side] = 0;
    mState.mErrors[side] = 0;
    mState.mUnk18[side] = 0;
}

// Forgets what a side's pitcher has done.
void BaseballSounds::ResetPitcher(int side)
{
    mState.mIsStarter[side] = 1;
    mState.mUnk10[side] = 0;
    mState.mThrownBalls[side] = 0;
    mState.mThrownStrikes[side] = 0;
    mState.mUnk300[side] = 0;
    mState.mUnk2F8[side] = 0;
    mState.mUnk28[side] = 0;
    mState.mPitcherRuns[side] = 0;
    mState.mAimedInside[side] = 0;
    mState.mUnk298[side] = 0;
    mState.mUnk2A0[side] = 0;
    mState.mUnk2A8[side] = 0;
    mState.mUnk2B0[side] = 0;
    mState.mUnk2B8[side] = 0;
    mState.mUnk2C0[side] = 0;
    mState.mUnk2C8[side] = 0;
    mState.mUnk2D0[side] = 0;
    mState.mUnk2D8[side] = 0;
    mState.mUnk2E0[side] = 0;
    for (int i = 0; i < 3; ++i) {
        mState.mInningHits[side][i] = 0;
        mState.mInningRuns[side][i] = 0;
        mState.mInningBatters[side][i] = 0;
        mState.mInningBalls[side][i] = 0;
        mState.mInningWalks[side][i] = 0;
        mState.mInningStrikes[side][i] = 0;
    }
}

// Puts a player in the place of another, wherever that one is remembered.
void BaseballSounds::ReplacePlayer(int event, cPlayer* in, cPlayer* out)
{
    if (out == mState.mPitcher) {
        mState.mPitcher = mScenes[0]->GetLineupPlayer(mState.mBattingSide == 0, POSITION_PITCHER);
    }
    if (out == mState.mBatter) {
        mState.mBatter = mScenes[0]->GetCurrentBatter();
    }
    mAmbience->SetBatter(mState.mBatter);
    mAmbience->SetPitcher(mState.mPitcher);
    for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
        if (mState.mBases[base].mPlayer == out) {
            mState.mBases[base].mPlayer = in;
        }
    }
    for (int i = 0; i < mState.mRunnerCount; ++i) {
        if (mState.mRunners[i].mPlayer == out) {
            mState.mRunners[i].mPlayer = in;
        }
    }
}

// Whether the ball gets to the base before the runner: it is held there, or on its way to a fielder who is
// close to it. A batter who is still running counts as well.
int BaseballSounds::IsBallAtBase(cPlayer* runner, int base)
{
    const float limit = 10.0f;
    cBallActor* ball = mScenes[0]->mBall;
    int result = 0;
    if (ball->mPoseState >= 3 && ball->mPoseState <= 5) {
        if (ball->mAction == 3 && ball->mReceiver) {
            float distance =
                FlatLength(Subtract(ball->mReceiver->GetPosition(), kBasePositions[base])) *
                (1.0f / 12.0f);
            result = distance <= limit;
        }
    } else if (ball->mPoseState == 1) {
        float distance = FlatLength(Subtract(ball->GetPosition(), kBasePositions[base])) * (1.0f / 12.0f);
        if (distance <= limit && !mState.mUnk400) {
            result = 1;
        }
    }
    if (mState.mBatter == runner && mScenes[0]->mUnk700->GetBatterRunning()) {
        result = 1;
    }
    return result;
}

// Counts up, no further than the limit.
void BaseballSounds::CountUp(int* count, int limit)
{
    ++*count;
    if (*count >= limit) {
        *count = limit;
    }
}

// Counts down to nothing.
void BaseballSounds::CountDown(int* count)
{
    --*count;
    if (*count <= 0) {
        *count = 0;
    }
}

// A fielder calls for a fly ball that more than one of them can get to, once for each.
void BaseballSounds::CallCrowdedFlyBall()
{
    if (mUnkFC && mState.mHitType == 2 && !mUnk7E0) {
        cTPScene* scene = mScenes[0];
        int count = 0;
        if (scene->mBall->mFlightTime > 1.0f) {
            for (cPositionIterator it(scene, POSITIONS_OUTFIELD); it.GetPosition() != cPositionIterator::END; ++it) {
                if (scene->mUnk700->mFielderAI->HasTimelyFielderPrediction(it.GetPosition())) {
                    ++count;
                }
            }
            if (count > 1) {
                mAmbience->CallCrowdedFlyBall();
                mUnk7E0 = 1;
            }
        }
    }
}
