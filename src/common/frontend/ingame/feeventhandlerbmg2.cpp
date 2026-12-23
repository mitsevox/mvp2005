#include "common/frontend/ingame/feeventhandlerbmg2.h"

#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/pitches.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/frontend/screens/feingamebmg.h"
#include "gc/exception/gameloop.h"
#include "common/render/scenerender.h"
#include "common/audio/soundbank.h"
#include "common/render/stadiumanims.h"

#include "realcore/realstd/ustr.h"

#include <stdlib.h>

extern "C" void fn_802F6294(cPitchMeter* meter);

extern ResourcePoller* lbl_8061EAE4;

// A pitch the pitcher of the minigame can have, and how good it is.
struct cMiniGamePitch {
    int mType;
    int mControl;
    int mMovement;
    int mVelocity;
};

// The columns of the four pitches a pitcher has besides the fastball.
static const cMiniGamePitch sExtraPitchColumns[] = {
    { PITCHATTRIB_PITCH2_TYPE, PITCHATTRIB_PITCH2_CONTROL, PITCHATTRIB_PITCH2_MOVEMENT,
      PITCHATTRIB_PITCH2_VELOCITY },
    { PITCHATTRIB_PITCH3_TYPE, PITCHATTRIB_PITCH3_CONTROL, PITCHATTRIB_PITCH3_MOVEMENT,
      PITCHATTRIB_PITCH3_VELOCITY },
    { PITCHATTRIB_PITCH4_TYPE, PITCHATTRIB_PITCH4_CONTROL, PITCHATTRIB_PITCH4_MOVEMENT,
      PITCHATTRIB_PITCH4_VELOCITY },
    { PITCHATTRIB_PITCH5_TYPE, PITCHATTRIB_PITCH5_CONTROL, PITCHATTRIB_PITCH5_MOVEMENT,
      PITCHATTRIB_PITCH5_VELOCITY }
};
enum { NUM_PITCH_COLUMNS = sizeof(sExtraPitchColumns) / sizeof(sExtraPitchColumns[0]) };

// The summary lists the counts under these texts.
static const int sCountTexts[cBattingScores::NUM_COUNTS] = { 23460, 9297,  1357,  23461,
                                                             14685, 23462, 23463, 23464,
                                                             23465, 23467, 23468, 23469 };

static const float kRadiansToDegrees = 57.295773f;

// No pitch yet.
inline cMiniGameHit::cMiniGameHit() {
    Clear();
}

// Forgets the last pitch.
inline void cMiniGameHit::Clear() {
    mOver = false;
    mTiming = 0;
    mLeftRight = 0;
    mDirection = 0;
    mElevation = 0;
    mBalls = 0;
    mDistance = 0;
    mHomeRun = false;
    mFoul = false;
    mStrike = false;
    mTrampoline = false;
    mGoal = HIT_GOAL_NONE;
    mHit = false;
    mTargetPoints = 0;
    mThird = 1;
}

// A new game: the first round, with nothing scored.
void cFEEventHandlerBMG2::Reset() {
    Unk80();
    mRoundIndex = 0;
    mGameTotal = 0;
    mPoints = 0;
    mPointsToShow = 0;
    mOldPoints = 0;
    mRefresh = false;
    mLongest = 0;
    mHits = 0;
    mStrikes = 0;
    mPitches = 0;
    mFouls = 0;
    mHomeRuns = 0;
    mTotalDistance = 0;
    mBigTargets = 0;
    mTargets = 0;
    mUnkEC = 0;
    mTrampolines = 0;
    mDoubles = 0;
    SetRound(1);
    StopSounds();
    StartRound();
}

// No pitch has been thrown in this round, and the pitcher has new pitches.
void cFEEventHandlerBMG2::StartRound() {
    mPitchCount = 0;
    mShownEffectiveness = 0.0f;
    mRoundOver = false;
    mPoints = 0;
    mShowPitcher = false;
    mShowPitcherEnd = 0;
    mHit.Clear();
    SetUpPitcher();
}

// What the pitcher can have, by difficulty.
static const cMiniGamePitch sRookiePitches[] = {
    { PITCH_TWOSEAM, 100, 6, 90 },
    { PITCH_CURVE, 100, 6, 80 },
    { PITCH_SLIDER, 100, 6, 88 },
    { PITCH_SPLITFINGER, 100, 6, 90 },
    { PITCH_CHANGEUP, 100, 6, 83 }
};
static const cMiniGamePitch sProPitches[] = {
    { PITCH_TWOSEAM, 100, 9, 90 },
    { PITCH_CURVE, 100, 9, 80 },
    { PITCH_SLIDER, 100, 9, 88 },
    { PITCH_SPLITFINGER, 100, 9, 88 },
    { PITCH_CHANGEUP, 100, 9, 83 }
};
static const cMiniGamePitch sAllStarPitches[] = {
    { PITCH_CUTTER, 100, 12, 94 },
    { PITCH_CURVE, 100, 12, 80 },
    { PITCH_SLIDER, 100, 12, 88 },
    { PITCH_SPLITFINGER, 100, 12, 90 },
    { PITCH_CHANGEUP, 100, 12, 83 }
};
static const cMiniGamePitch sMVPPitches[] = {
    { PITCH_KNUCKLE, 100, 15, 60 },
    { PITCH_CURVE, 100, 15, 80 },
    { PITCH_SLIDER, 100, 15, 88 },
    { PITCH_SPLITFINGER, 100, 15, 90 },
    { PITCH_CHANGEUP, 100, 15, 83 }
};
static int sNumRookiePitches = sizeof(sRookiePitches) / sizeof(sRookiePitches[0]);
static int sNumProPitches = sizeof(sProPitches) / sizeof(sProPitches[0]);
static int sNumAllStarPitches = sizeof(sAllStarPitches) / sizeof(sAllStarPitches[0]);
static int sNumMVPPitches = sizeof(sMVPPitches) / sizeof(sMVPPitches[0]);

// Gives the pitcher a fastball and four other pitches at random, as good as the difficulty asks
// for.
void cFEEventHandlerBMG2::SetUpPitcher() {
    const cMiniGamePitch* pitches = 0;
    int count = 0;
    mScene->mUnk700->mPitcherAI->SetSelectionEffectiveness(GetPitcherEffectiveness());
    cInGameTeam* team = mScene->mBackend->mGame.GetState()->GetTeam(TEAM_HOME);
    int pitcher = team->mLineup.mPositions[POSITION_PITCHER];
    switch (mScene->mBackend->mSettings->mDifficulty[TEAM_HOME]) {
    case 0:
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_MOVEMENT, pitcher, 6);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_CONTROL, pitcher, 100);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_VELOCITY, pitcher, 95);
        pitches = sRookiePitches;
        count = sNumRookiePitches;
        break;
    case 1:
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_MOVEMENT, pitcher, 9);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_CONTROL, pitcher, 100);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_VELOCITY, pitcher, 95);
        pitches = sProPitches;
        count = sNumProPitches;
        break;
    case 2:
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_MOVEMENT, pitcher, 12);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_CONTROL, pitcher, 100);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_VELOCITY, pitcher, 98);
        pitches = sAllStarPitches;
        count = sNumAllStarPitches;
        break;
    case 3:
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_MOVEMENT, pitcher, 15);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_CONTROL, pitcher, 100);
        team->SetPitcherRating(PITCHATTRIB_FASTBALL_VELOCITY, pitcher, 98);
        pitches = sMVPPitches;
        count = sNumMVPPitches;
        break;
    }
    team->SetPitcherRating(PITCHATTRIB_PITCH2_TYPE, pitcher, 0);
    team->SetPitcherRating(PITCHATTRIB_PITCH3_TYPE, pitcher, 0);
    team->SetPitcherRating(PITCHATTRIB_PITCH4_TYPE, pitcher, 0);
    team->SetPitcherRating(PITCHATTRIB_PITCH5_TYPE, pitcher, 0);
    int last = MIN(sNumRookiePitches, NUM_PITCH_COLUMNS - 1);
    for (int i = 0; i < last + 1; ++i) {
        int pick = count > 0 ? rand() % count : 0;
        if (HasPitch(pitches[pick].mType, team, pitcher)) {
            for (int j = 0; j < sNumRookiePitches; ++j) {
                if (!HasPitch(pitches[j].mType, team, pitcher)) {
                    pick = j;
                    break;
                }
            }
        }
        team->SetPitcherRating(sExtraPitchColumns[i].mType, pitcher, pitches[pick].mType);
        team->SetPitcherRating(sExtraPitchColumns[i].mControl, pitcher, pitches[pick].mControl);
        team->SetPitcherRating(sExtraPitchColumns[i].mMovement, pitcher, pitches[pick].mMovement);
        team->SetPitcherRating(sExtraPitchColumns[i].mVelocity, pitcher, pitches[pick].mVelocity);
    }
    mScene->mUnk700->mPitcherAI->RefreshPitcher(TEAM_HOME);
}

// Whether the pitcher throws this pitch already.
bool cFEEventHandlerBMG2::HasPitch(int type, cInGameTeam* team, int pitcher) {
    for (int i = 0; i < NUM_PITCH_COLUMNS; ++i) {
        if (team->mPlayers.mPitcherRatings.ReadInt(sExtraPitchColumns[i].mType, pitcher) == type)
            return true;
    }
    return false;
}

// The handler keeps the scores as well.
void* cFEEventHandlerBMG2::GetInterface(int id) {
    if (id == FEHANDLER_BATTING_SCORE)
        return (cBattingScores*)this;
    return cFEEventHandler::GetInterface(id);
}

// Shows what the round asks for.
void cFEEventHandlerBMG2::OnScreenOpened() {
    mScreen = (cFEIngameBMG*)cFEManager::Get()->GetScreen("INGAMEBMG");
    if (mScreen)
        mScreen->ShowPoints(0, GetRoundGoal());
}

// Nothing is shown any more.
void cFEEventHandlerBMG2::OnScreenClosed() {
    mScreen = 0;
}

// The minigame has no messages.
void cFEEventHandlerBMG2::ShowMessage(int message, int team) {}

// The first four rounds ask for 2000 points, each later one for 500 more.
int cFEEventHandlerBMG2::GetRoundGoal() {
    int more = mRoundIndex > 3 ? (mRoundIndex - 3) * 500 : 0;
    return more + 2000;
}

// The pitcher gets better until the fourth round.
float cFEEventHandlerBMG2::GetPitcherEffectiveness() {
    float effectiveness = mRoundIndex * 0.1f + 0.7f;
    return MIN(effectiveness, 1.0f);
}

// Counts the points up, and when the round is over goes on to the next or ends the game.
void cFEEventHandlerBMG2::Update() {
    if (mRoundOver)
        return;
    if (mShowPitcher && mScreen) {
        if (mShowPitcherEnd) {
            if (cFEManager::sFrameCount > mShowPitcherEnd) {
                mShowPitcher = false;
                mScreen->SetPitcherMeterShown(false);
                gFirstGameLoop->mPaused = false;
                EnableControllerRumble();
            }
        } else if (mShownEffectiveness >= GetPitcherEffectiveness()) {
            mShowPitcherEnd = cFEManager::sFrameCount + 60;
            mScreen->ShowPitcherEffectiveness(GetPitcherEffectiveness());
        } else {
            mShownEffectiveness += 0.01f;
            mScreen->ShowPitcherEffectiveness(mShownEffectiveness);
        }
    }
    cTPScene* scene = GetSceneAt(0);
    UpdateScores();
    int shown = CountDown(&mPointsToShow, mPoints, 20);
    if (mScreen)
        mScreen->ShowPoints(shown, GetRoundGoal());
    int distance = mScene->mBall->mHitDistance;
    if (!mHit.IsTrampoline())
        distance = abs(distance);
    if (mRefresh && mScreen) {
        mScreen->SetRoundShown(true);
        mScreen->ShowDirectionPoints(mHit.GetDirectionPoints(mScene));
        mScreen->ShowPitchesLeft(NUM_ROUND_PITCHES - mPitchCount);
        mScreen->ShowRound(mRoundIndex + 1);
        if (scene->GetCurrentId() == kStatePracticeSetUpPlay
            || scene->GetCurrentId() == kStatePracticeStartOfPlay) {
            if (mHit.GetGoal())
                mScreen->ShowHitGoal(mHit.GetGoal());
        }
        mRefresh = false;
    }
    StopMeterSound(mPointsToShow, &mMeterUpSound, &mMeterDownSound);
    if ((scene->GetCurrentId() == kStatePracticeLivePlay
         || scene->GetCurrentId() == kStatePracticeEndOfPlay)
        && !mHit.IsFoul() && mHit.IsHit()) {
        mHit.SetDistance(distance);
        mScreen->SetScoreCardShown(true);
        int points = mHit.GetPoints(mScene);
        mScreen->ShowHit(mHit.GetDistance(), points);
        COORD3 velocity = mScene->mBall->GetVelocityAfter(0.0f);
        if (mDistanceSoundID == -1) {
            mDistanceSound = ChooseDistanceSound(points, velocity);
            mDistanceSoundID = SoundBankManager::Get()->Play(mDistanceSound, 200, 0, 0, 0);
        } else {
            int sound = ChooseDistanceSound(points, velocity);
            if (sound != mDistanceSound) {
                StopSounds();
                mDistanceSound = sound;
                mDistanceSoundID = SoundBankManager::Get()->Play(mDistanceSound, 200, 0, 0, 0);
            } else {
                SoundBankManager::Get()->UpdateEvent(mDistanceSound, mDistanceSoundID, 200, 0, 0,
                                                     0);
            }
        }
    } else {
        if (mScreen)
            mScreen->SetScoreCardShown(false);
        if (mDistanceSoundID != -1) {
            SoundBankManager::Get()->StopEvent(mDistanceSound, mDistanceSoundID, 0, 0, 0, 0);
            mDistanceSoundID = -1;
            mDistanceSound = -1;
        }
    }
    if ((scene->GetCurrentId() == kStatePracticeEndOfPlay && mPoints >= GetRoundGoal()
         && !gFirstGameLoop->mPaused)
        || (scene->GetCurrentId() == kStatePracticeEndOfPlay
            && mPitchCount >= NUM_ROUND_PITCHES && !cOverlayManager::sManager->IsFinished()
            && !gFirstGameLoop->mPaused)) {
        gFirstGameLoop->mPaused = true;
        DisableControllerRumble();
    }
    if ((scene->GetCurrentId() == kStatePracticeEndOfPlay
         || scene->GetCurrentId() == kStatePracticeStartOfPlay)
        && shown >= GetRoundGoal() && !mPointsToShow && !mRoundOver) {
        mRoundOver = true;
        AddRound();
        StopSounds();
        if (mScreen)
            mScreen->OnRoundPassed();
    } else if (scene->GetCurrentId() == kStatePracticeEndOfPlay
               && mPitchCount >= NUM_ROUND_PITCHES && !cOverlayManager::sManager->IsFinished()
               && !mPointsToShow) {
        AddRound();
        if (!cFEManager::Get()->IsDemo() && !cFESettings::Get()->IsFranchise()
            && !lbl_806192E0->mGames[0]->mConditions->mShortGame)
            SaveScore(mGameTotal);
        SetCount(COUNT_PITCHES, mPitches);
        SetCount(COUNT_HITS, mHits);
        SetCount(COUNT_STRIKES, mStrikes);
        SetCount(COUNT_FOULS, mFouls);
        SetCount(COUNT_LONGEST, mLongest);
        SetCount(COUNT_HOME_RUNS, mHomeRuns);
        SetCount(COUNT_ROUNDS, mRoundIndex + 1);
        SetCount(COUNT_BIG_TARGETS, mBigTargets);
        SetCount(COUNT_TARGETS, mTargets);
        SetCount(COUNT_UNK9, mUnkEC);
        SetCount(COUNT_TRAMPOLINES, mTrampolines);
        SetCount(COUNT_DOUBLES, mDoubles);
        cOverlayManager::sManager->Finish(0);
        if (mScreen)
            mScreen->OnGameOver();
        return;
    }
    cFEManager::sDrawOnce = 1;
}

// Lights up the part of the outfield where the ball should go.
void cFEEventHandlerBMG2::ShowGoalField() {
    int goal = mHit.GetGoal();
    int leftHanded = mScene->GetCurrentBatter()->SceneSlot4();
    int field = 3;
    if (lbl_8061EAE4) {
        lbl_8061EAE4->mTracks[0].mFlags &= ~(ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT);
        lbl_8061EAE4->mTracks[2].mFlags &= ~(ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT);
        lbl_8061EAE4->mTracks[1].mFlags &= ~(ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT);
        if (goal == HIT_GOAL_PULL || goal == HIT_GOAL_PULL_GROUNDER || goal == HIT_GOAL_PULL_FLY
            || goal == HIT_GOAL_PULL_LINE) {
            if (leftHanded) {
                field = 2;
                lbl_8061EAE4->mTracks[1].mFlags |= ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT;
            } else {
                field = 0;
                lbl_8061EAE4->mTracks[0].mFlags |= ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT;
            }
        } else if (goal == HIT_GOAL_MIDDLE || goal == HIT_GOAL_MIDDLE_GROUNDER
                   || goal == HIT_GOAL_MIDDLE_FLY) {
            field = 1;
            lbl_8061EAE4->mTracks[2].mFlags |= ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT;
        } else if (goal == HIT_GOAL_OPPOSITE || goal == HIT_GOAL_OPPOSITE_GROUNDER
                   || goal == HIT_GOAL_OPPOSITE_FLY || goal == HIT_GOAL_OPPOSITE_LINE) {
            if (!leftHanded) {
                field = 2;
                lbl_8061EAE4->mTracks[1].mFlags |= ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT;
            } else {
                field = 0;
                lbl_8061EAE4->mTracks[0].mFlags |= ResourcePoller::RAMP_MOVES | ResourcePoller::RAMP_LIT;
            }
        }
    }
    if (field == 3)
        field = 0;
    mScene->mBall->mFlight->SelectHardWall(field);
}

// A hit is worth nothing until the play is over.
int cFEEventHandlerBMG2::OnEvent(int event, cGameEvent* payload, int value) {
    int result = FEHANDLER_DONE;
    switch (event) {
    case BATTINGMINIMODEEVENT_PITCH_TIP_OFF: {
        cPitchTipOffEvent* tipOff = GAME_EVENT(cPitchTipOffEvent, payload, event);
        mHit.SetThird(tipOff->mThird);
#line 684 "/mvp2004/source/common/frontend/ingame/feeventhandlerbmg2.cpp"
        int height = mScene->Random(3, __FILE__, __LINE__);
        int side = 0;
#line 690
        float chance = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        switch (tipOff->mThird) {
        case 0:
            side = chance >= 0.1f;
            break;
        case 1:
            if (chance < 0.25f)
                side = 1;
            else
                side = chance < 0.75f ? 2 : 3;
            break;
        case 2:
            side = chance < 0.1f ? 4 : 3;
            break;
        }
        switch (side) {
        case 0:
            mHit.SetGoal(HIT_GOAL_PULL_LINE);
            break;
        case 1:
            switch (height) {
            case 0:
                mHit.SetGoal(HIT_GOAL_PULL);
                break;
            case 2:
                mHit.SetGoal(HIT_GOAL_PULL_GROUNDER);
                break;
            case 1:
                mHit.SetGoal(HIT_GOAL_PULL_FLY);
                break;
            }
            break;
        case 2:
            switch (height) {
            case 0:
                mHit.SetGoal(HIT_GOAL_MIDDLE);
                break;
            case 2:
                mHit.SetGoal(HIT_GOAL_MIDDLE_GROUNDER);
                break;
            case 1:
                mHit.SetGoal(HIT_GOAL_MIDDLE_FLY);
                break;
            }
            break;
        case 3:
            switch (height) {
            case 0:
                mHit.SetGoal(HIT_GOAL_OPPOSITE);
                break;
            case 2:
                mHit.SetGoal(HIT_GOAL_OPPOSITE_GROUNDER);
                break;
            case 1:
                mHit.SetGoal(HIT_GOAL_OPPOSITE_FLY);
                break;
            }
            break;
        case 4:
            mHit.SetGoal(HIT_GOAL_OPPOSITE_LINE);
            break;
        }
        ShowGoalField();
        if (mScreen) {
            mScreen->ShowHitGoal(mHit.GetGoal());
            mScreen->SetRoundShown(true);
        }
        break;
    }
    case BATTINGMINIMODEEVENT_TARGET_COLLISION: {
        cTargetCollisionEvent* collision = GAME_EVENT(cTargetCollisionEvent, payload, event);
        switch (collision->mSurface) {
        case TARGET_1000:
            if (!mHit.IsFoul()) {
                mHit.AddTargetPoints(1000);
                ++mBigTargets;
                SoundBankManager::Get()->Play(SOUND_reward_sfx, 4, 0, 0, 0);
                if (mScreen)
                    mScreen->ShowTargetPoints(1000);
            }
            break;
        case TARGET_HARD_WALL:
        case TARGET_PLAIN_WALL:
            break;
        case TARGET_50:
            if (!mHit.IsFoul())
                mHit.AddTargetPoints(50);
            ++mTargets;
            SoundBankManager::Get()->Play(SOUND_reward_sfx, 0, 0, 0, 0);
            if (mScreen)
                mScreen->ShowTargetPoints(50);
            break;
        case TARGET_100:
            if (!mHit.IsFoul())
                mHit.AddTargetPoints(100);
            ++mTargets;
            SoundBankManager::Get()->Play(SOUND_reward_sfx, 1, 0, 0, 0);
            if (mScreen)
                mScreen->ShowTargetPoints(100);
            break;
        case TARGET_100_B:
            if (!mHit.IsFoul())
                mHit.AddTargetPoints(100);
            ++mTargets;
            SoundBankManager::Get()->Play(SOUND_reward_sfx, 1, 0, 0, 0);
            if (mScreen)
                mScreen->ShowTargetPoints(100);
            break;
        case TARGET_200:
            if (!mHit.IsFoul())
                mHit.AddTargetPoints(200);
            ++mTargets;
            SoundBankManager::Get()->Play(SOUND_reward_sfx, 2, 0, 0, 0);
            if (mScreen)
                mScreen->ShowTargetPoints(200);
            break;
        case TARGET_400:
            if (!mHit.IsFoul())
                mHit.AddTargetPoints(400);
            ++mTargets;
            SoundBankManager::Get()->Play(SOUND_reward_sfx, 3, 0, 0, 0);
            if (mScreen)
                mScreen->ShowTargetPoints(400);
            break;
        case TARGET_UNK_3:
            ++mUnkEC;
            break;
        case TARGET_TRAMPOLINE:
            mHit.SetTrampoline();
            ++mTrampolines;
            break;
        case TARGET_GROUND:
            break;
        }
        break;
    }
    case BALLEVENT_OVER_WALL: {
        cOverWallEvent* over = GAME_EVENT(cOverWallEvent, payload, event);
        if (over) {
            if (mScreen) {
                if (over->mRuling == cOverWallEvent::RULING_HOME_RUN) {
                    ShowMessage(MESSAGE_HOME_RUN, TEAM_AT_BAT);
                    mHit.SetHomeRun();
                    ++mHomeRuns;
                } else if (over->mRuling == cOverWallEvent::RULING_GROUND_RULE_DOUBLE) {
                    ShowMessage(MESSAGE_GROUND_RULE_DOUBLE, TEAM_AT_BAT);
                    ++mDoubles;
                }
            } else {
                return FEHANDLER_NOT_READY;
            }
        }
        break;
    }
    case BALLEVENT_BALL:
        mHit.AddBall();
        break;
    case BALLEVENT_FOUL:
        mHit.SetFoul();
        ++mFouls;
        if (mScreen)
            mScreen->ShowFoul(true);
        break;
    case BALLEVENT_STRIKE:
        if (mScreen)
            mScreen->SetHitGoalShown(false);
        mHit.SetStrike();
        mHit.SetOver();
        ++mStrikes;
        break;
    case BALLEVENT_COLLIDE:
        if (mScene->GetRules()->mUnk58) {
            cBallActor* ball = mScene->mBall;
            if (ball->mAction != BALL_PITCHED && ball->IsMeasured() && ball->IsHit())
                ball->SetMeasured(0);
        }
        break;
    case BALLEVENT_HIT: {
        cBallHitEvent* hit = GAME_EVENT(cBallHitEvent, payload, event);
        float direction;
        float elevation;
        float speed;
        hit->mBall->GetLaunchParameters(direction, elevation, speed);
        mHit.Set(hit->mTiming, hit->mLeftRight, direction * kRadiansToDegrees,
                 elevation * kRadiansToDegrees);
        ++mHits;
        if (mScreen) {
            mScreen->SetHitGoalShown(false);
            mScreen->ShowDirectionPoints(mHit.GetDirectionPoints(mScene));
        }
        break;
    }
    case PLAYEREVENT_HIT_BY_PITCH:
        ShowMessage(MESSAGE_HIT_BY_PITCH, TEAM_AT_BAT);
        break;
    case BASEBALLEVENT_SETUP_PLAY: {
        cGeometryAnims* things = mScene->mGeometryAnims;
        cGeometryAnimRecord* props[3];
        props[0] = things->Find("bernie");
        props[1] = things->Find("lawn");
        props[2] = things->Find("bli1");
        for (int i = 0; i < 3; ++i) {
            if (props[i])
                props[i]->mActor->SetModelNoPose(false);
        }
        SetUpPitcher();
        break;
    }
    case BASEBALLEVENT_START_OF_PLAY:
        if (mScreen) {
            mScreen->ShowPitchesLeft(NUM_ROUND_PITCHES - mPitchCount);
            mScreen->SetRoundShown(true);
            mScreen->ShowRound(mRoundIndex + 1);
            mOldPoints = mPoints;
            if (mPitchCount == 0) {
                mShowPitcher = true;
                mScreen->SetPitcherMeterShown(true);
                gFirstGameLoop->mPaused = true;
                DisableControllerRumble();
            }
        }
        break;
    case BASEBALLEVENT_END_OF_PLAY:
        if (mScreen)
            mScreen->HideBonusText();
        mLongest = MAX(mHit.GetDistanceInFeet(), mLongest);
        mTotalDistance += mHit.GetDistanceInFeet();
        mPointsToShow = mHit.GetPoints(mScene);
        if (mPoints + mHit.GetPoints(mScene) < 0)
            mPoints = 0;
        else
            mPoints += mHit.GetPoints(mScene);
        PlayMeterSound(mOldPoints, mOldPoints + mPointsToShow, GetRoundGoal(), 20, &mMeterUpSound,
                       &mMeterDownSound);
        mHit.Clear();
        ++mPitchCount;
        if (mPitchCount > NUM_ROUND_PITCHES)
            mPitchCount = NUM_ROUND_PITCHES;
        if (mScreen) {
            mScreen->ShowPitchesLeft(NUM_ROUND_PITCHES - mPitchCount);
            mScreen->ShowRound(mRoundIndex + 1);
        }
        break;
    case FE_EVENT_RETURN_FROM_PAUSE_MENU:
        mRefresh = true;
        break;
    case BASEBALLEVENT_PRE_SETUP_INNING:
    case BASEBALLEVENT_CLEANUP_PLAY:
        if (event == FE_EVENT_RETURN_FROM_PAUSE_MENU)
            fn_802F6294(mScene->mPitchMeter);
        break;
    case PLAYEREVENT_BATTER_READY:
        if (mScene->mBackend->mSettings->mIsDemo == 1) {
            cFEManager* manager = cFEManager::Get();
            if (manager)
                manager->GetDemo()->SetUpGame(mScene);
        }
        break;
    case FE_EVENT_GAME_PAUSED:
        StopSounds();
        break;
    case UMPIREEVENT_RUNNEROUT:
    case UMPIREEVENT_WALK:
    case BALLEVENT_PITCH_RELEASED:
    case BALLEVENT_STRIKEOUT:
    case BALLEVENT_INFIELDFLY:
    case PLAYEREVENT_BATTER_SWING_MISS:
        break;
    default:
        result = cFEEventHandler::OnEvent(event, payload, value);
        break;
    }
    return result;
}

// Ends a demonstration, or goes on when a script is about to play and no screen is up.
int cFEEventHandlerBMG2::Show(int view) {
    int result = FEHANDLER_DONE;
    switch (view) {
    case FEHANDLER_VIEW_GAME_OVER:
        if (cFEManager::Get()->IsDemo())
            cFEManager::Get()->ForceQuit();
        break;
    case FEHANDLER_VIEW_SCRIPT:
        if (cFEManager::Get()->GetLayout() && !mScreen) {
            cFEScreenName name;
            name = "ADVANCE";
            cFEManager::Get()->GoToScreen(name, 0);
        }
        break;
    default:
        result = FEHANDLER_NOT_MINE;
        break;
    }
    return result;
}

// The minigame has none of the parts.
int cFEEventHandlerBMG2::ShowPart(int part, bool shown, void* data) {
    return FEHANDLER_NOT_MINE;
}

// Keeps the numbers of the swing and of the ball's flight.
void cMiniGameHit::Set(float timing, float leftRight, float direction, float elevation) {
    mTiming = (int)(timing * 50.0f);
    mLeftRight = (int)(leftRight * 50.0f);
    mDirection = (int)direction;
    mElevation = (int)elevation;
    mHit = true;
    mOver = true;
}

// The third of the plate that the tip was about.
inline int cMiniGameHit::GetThird() {
    return mThird;
}

// The feet that count.
int cMiniGameHit::GetDistance() {
    return mFoul ? 0 : mDistance;
}

// A point for every foot, what the direction brings in, and the targets.
int cMiniGameHit::GetPoints(cTPScene* scene) {
    int distance = GetDistance();
    int direction = GetDirectionPoints(scene);
    int targets = mFoul ? 0 : mTargetPoints;
    int points = distance + direction + targets;
    if (mFoul)
        points = 0;
    if (mStrike)
        points = 0;
    return points;
}

// Compares the hit with the goal: 250 points when it goes to the field that was asked for and 750
// along the line, as much less on the wrong side, and 250 more or less for the height.
int cMiniGameHit::GetDirectionPoints(cTPScene* scene) {
    int direction = CLAMP(mDirection, 0, 90);
    int elevation = mElevation;
    int points = 0;
    cPlayer* batter = scene->GetCurrentBatter();
    bool rightLine = false;
    bool leftLine = false;
    bool middle = false;
    bool right = false;
    bool fly = false;
    bool height = false;
    bool hasGoal = true;
    int leftHanded = batter->SceneSlot4();
    if (mHit && !mFoul) {
        switch (mGoal) {
        case HIT_GOAL_NONE:
            hasGoal = false;
            break;
        case HIT_GOAL_PULL:
            if (leftHanded)
                right = true;
            break;
        case HIT_GOAL_PULL_FLY:
            if (leftHanded)
                right = true;
            fly = true;
            height = true;
            break;
        case HIT_GOAL_PULL_GROUNDER:
            if (leftHanded)
                right = true;
            height = true;
            break;
        case HIT_GOAL_OPPOSITE:
            if (!leftHanded)
                right = true;
            break;
        case HIT_GOAL_OPPOSITE_FLY:
            if (!leftHanded)
                right = true;
            fly = true;
            height = true;
            break;
        case HIT_GOAL_OPPOSITE_GROUNDER:
            if (!leftHanded)
                right = true;
            height = true;
            break;
        case HIT_GOAL_MIDDLE:
            middle = true;
            break;
        case HIT_GOAL_MIDDLE_FLY:
            middle = true;
            fly = true;
            height = true;
            break;
        case HIT_GOAL_MIDDLE_GROUNDER:
            middle = true;
            height = true;
            break;
        case HIT_GOAL_PULL_LINE:
            if (leftHanded)
                rightLine = true;
            else
                leftLine = true;
            break;
        case HIT_GOAL_OPPOSITE_LINE:
            if (leftHanded)
                leftLine = true;
            else
                rightLine = true;
            break;
        }
        if (hasGoal) {
            if (rightLine) {
                if (direction < 15.0f)
                    points = 750;
                else if (direction > 60.0f)
                    points = -750;
            } else if (leftLine) {
                if (direction > 75.0f)
                    points = 750;
                else if (direction < 30.0f)
                    points = -750;
            } else if (right) {
                if (direction < 40.0f)
                    points = 250;
                else if (direction >= 60.0f)
                    points = -250;
            } else if (middle) {
                if (direction < 10.0f) {
                    points = -250;
                } else if (direction >= 20.0f) {
                    if (direction < 70.0f)
                        points = 250;
                    else if (direction >= 80.0f)
                        points = -250;
                }
            } else {
                if (direction > 50.0f)
                    points = 250;
                else if (direction <= 30.0f)
                    points = -250;
            }
            if (height) {
                if (fly) {
                    if (elevation > 15)
                        points += 250;
                    else if (elevation <= 3)
                        points -= 250;
                } else {
                    if (elevation > 15)
                        points -= 250;
                    else if (elevation <= 3)
                        points += 250;
                }
            }
        }
    }
    return points;
}

// Nothing is heard any more, neither of the ball nor of the meter.
void cFEEventHandlerBMG2::StopSounds() {
    if (mDistanceSoundID != -1) {
        SoundBankManager::Get()->StopEvent(mDistanceSound, mDistanceSoundID, 0, 0, 0, 0);
        mDistanceSoundID = -1;
    }
    if (mMeterUpSound != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_scorebarup, mMeterUpSound, 0, 0, 0, 0);
        mMeterUpSound = -1;
    }
    if (mMeterDownSound != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_scorebardown, mMeterDownSound, 0, 0, 0, 0);
        mMeterDownSound = -1;
    }
}

// The number on the card goes up, comes down again, or is below zero.
int cFEEventHandlerBMG2::ChooseDistanceSound(int points, const COORD3& velocity) {
    int sound = SOUND_numbersred;
    if (points > 0)
        sound = velocity.z >= 0.0f || velocity.x >= 0.0f ? SOUND_numbersup : SOUND_numbersdown;
    return sound;
}

// What the pause menu shows of the round.
void cFEEventHandlerBMG2::UpdateScores() {
    SetPitchesLeft(NUM_ROUND_PITCHES - mPitchCount);
    SetRoundPoints(mPoints);
    SetTotal(mGameTotal);
}

// The round is over. Every pitch that is left brings in 1500 points.
void cFEEventHandlerBMG2::AddRound() {
    int left = NUM_ROUND_PITCHES - mPitchCount;
    int bonus = left * UNUSED_PITCH_POINTS;
    SetPitchesLeft(left);
    SetPitchBonus(UNUSED_PITCH_POINTS);
    SetPitchPoints(bonus);
    SetRoundPoints(mPoints);
    SetOldTotal(mGameTotal);
    SetRound(mRoundIndex + 1);
    mGameTotal += mPoints + bonus;
    SetTotal(mGameTotal);
    mPitches += mPitchCount;
}

// Puts the player on the list of high scores.
void cFEEventHandlerBMG2::SaveScore(int points) {
    cBackend* backend = lbl_806192E0->mGames[0];
    unsigned short* name = backend->mConditions->mScoreName;
    if (USTR_strlen(name) > 0)
        backend->mConditions->mHighScores.AddScore(
            name, backend->mSettings->mDifficulty[TEAM_AWAY], points, 0);
}

// The next round has a better pitcher.
void cFEEventHandlerBMG2::StartNextRound() {
    StartRound();
    ++mRoundIndex;
    SetRound(mRoundIndex + 1);
}

// The name of a count in the summary.
int cBattingScores::GetCountText(int count) {
    return sCountTexts[count];
}
