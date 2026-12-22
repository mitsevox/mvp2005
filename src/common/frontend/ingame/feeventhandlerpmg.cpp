#include "common/frontend/ingame/feeventhandlerpmg.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "common/frontend/screens/feingamepmg.h"
#include "gc/exception/gameloop.h"
#include "unk/soundbank.h"

#include "realcore/realstd/ustr.h"

extern int lbl_80620414;
// The debug menu's "Force PMG Score".
extern int gForcePMGScore;

// The larger of two numbers.
inline float Max(float a, float b)
{
    return a > b ? a : b;
}

// The larger of two whole numbers.
inline int Max(int a, int b)
{
    return a < b ? b : a;
}

// A new game: the first round, with nothing scored.
void cFEEventHandlerPMG::Reset() {
    cGameSettings* settings = mScene->mBackend->mSettings;
    if (settings->mUnk18C)
        mTimed = true;
    else
        mTimed = false;
    Unk10();
    if (!settings->mIsDemo)
        mTimeLeft = 30.0f;
    else
        mTimeLeft = 65.0f;
    mClockRuns = false;
    mPitchThrown = false;
    mRound = 0;
    mPointsToShow = 0;
    mGoalSeconds = 0;
    StopMeterSounds();
    for (int i = 0; i < NUM_ROUNDS; ++i)
        mRoundScores[i] = 0;
    SetUpGoals(0);
    SetUpRoundGoals();
    ClearRound();
    for (int i = 0; i < NUM_COUNTS; ++i) {
        mGameCounts[i] = 0;
        mRoundCounts[i] = 0;
    }
    SetStamina();
}

// No pitch has been thrown in this round.
void cFEEventHandlerPMG::ClearRound() {
    for (int i = 0; i < NUM_ROUND_PITCHES; ++i)
        mPitchPoints[i] = 0;
    mRoundPoints = 0;
    mPitchCount = 0;
}

// The goals take the same points in every round, but each adds five seconds less than in the round
// before, though never less than 15. The last one adds nothing: it ends the round. StartNextRound
// passes the round that is over, so the second round has the seconds of the first.
void cFEEventHandlerPMG::SetUpGoals(int round) {
    int points[NUM_GOALS] = { 1000, 2500, 4000, 6000, 8000, 10000 };
    for (int i = 0; i < NUM_GOALS; ++i) {
        int seconds = 30 - round * 5;
        mGoals[i].mSeconds = Max(15, seconds - i * 2);
        mGoals[i].mPoints = points[i];
        mGoals[i].mReached = false;
    }
    mGoals[NUM_GOALS - 1].mSeconds = 0;
    mRoundPoints = 0;
    mGoal = 0;
}

// What ten pitches have to bring in, round by round.
void cFEEventHandlerPMG::SetUpRoundGoals() {
    int goals[NUM_ROUNDS] = { 3000, 5000, 7500, 10000, 12500, 15000,
                              20000, 30000, 40000, 50000, 75000, 100000 };
    for (int i = 0; i < NUM_ROUNDS; ++i)
        mRoundGoals[i] = goals[i];
}

// The pitcher gets tired. StartNextRound calls it before it counts the round, so the first three
// rounds have a fresh pitcher.
void cFEEventHandlerPMG::SetStamina() {
    int percent[NUM_ROUNDS] = { 100, 100, 95, 90, 85, 80, 75, 70, 65, 60, 55, 50 };
    cPlayer* pitcher = mScene->mPlayers[0];
    if (pitcher)
        pitcher->SetStaminaFraction(percent[mRound] * 0.01f);
}

// The rounds that are over, and this one as long as it lasts.
int cFEEventHandlerPMG::GetTotal() {
    int total = 0;
    for (int i = 0; i < NUM_ROUNDS; ++i)
        total += mRoundScores[i];
    if (!IsRoundOver())
        total += mRoundPoints;
    return total;
}

// What reaching the next goal is worth.
int cFEEventHandlerPMG::GetGoalSeconds() {
    return mGoals[mGoal].mSeconds;
}

// How many points it takes.
int cFEEventHandlerPMG::GetGoalPoints() {
    return mGoals[mGoal].mPoints;
}

// Against the clock only the last goal counts.
bool cFEEventHandlerPMG::IsLost() {
    bool lost = false;
    if (mTimed == true) {
        if (IsTimeUp())
            lost = !mGoals[NUM_GOALS - 1].mReached;
    } else {
        lost = mRoundGoals[MIN(mRound, NUM_ROUNDS - 1)] > mRoundPoints;
    }
    return lost;
}

// A pitch that is on its way still counts.
bool cFEEventHandlerPMG::IsTimeUp() {
    return mTimeLeft <= 0.0f && !mPitchThrown;
}

// No more pitches can be thrown.
bool cFEEventHandlerPMG::IsOutOfPitches() {
    bool out;
    if (mTimed == true)
        out = IsTimeUp();
    else
        out = mPitchCount == NUM_ROUND_PITCHES;
    return out;
}

// Waits for the grid to come to rest and for the points to be counted.
bool cFEEventHandlerPMG::IsRoundOver() {
    bool over = false;
    cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
    if (grid && grid->GetCurrentId() == cPitchingGrid::STATE_WAIT && mPointsToShow <= 0)
        over = IsOutOfPitches();
    return over;
}

// The most points of any round.
int cFEEventHandlerPMG::GetBestRound() {
    int best = 0;
    for (int i = 0; i < NUM_ROUNDS; ++i) {
        if (mRoundScores[i] > best)
            best = mRoundScores[i];
    }
    if (mRoundPoints > best)
        best = mRoundPoints;
    return best;
}

// The last goal against the clock, or what ten pitches have to bring in.
int cFEEventHandlerPMG::GetRoundGoal() {
    if (mTimed == true)
        return mGoals[NUM_GOALS - 1].mPoints;
    return mRoundGoals[MIN(mRound, NUM_ROUNDS - 1)];
}

// One step happier for each round that is over, up to four.
int cFEEventHandlerPMG::GetMood() {
    int mood = 0;
    switch (mRound) {
    case 0:
        break;
    case 1:
        mood = 1;
        break;
    case 2:
        mood = 2;
        break;
    case 3:
        mood = 3;
        break;
    case 4:
    default:
        mood = 4;
        break;
    }
    return mood;
}

// Starts the counts of a round.
void cFEEventHandlerPMG::ClearCounts() {
    for (int i = 0; i < NUM_COUNTS; ++i)
        mRoundCounts[i] = 0;
}

// Counts one pitch.
void cFEEventHandlerPMG::CountPitch(const cPitchingGridScore* score) {
    if (score) {
        if (score->mPerfect)
            ++mRoundCounts[COUNT_PERFECT];
        if (score->mResult == PITCHING_GRID_WRONG_COLOR)
            ++mRoundCounts[COUNT_WRONG_COLOR];
        if (score->mResult == PITCHING_GRID_MISS)
            ++mRoundCounts[COUNT_MISSES];
        mRoundCounts[COUNT_MOST_CELLS] = Max(mRoundCounts[COUNT_MOST_CELLS], score->mCells);
        mRoundCounts[COUNT_CELLS] += score->mCells;
    }
}

// Adds the counts of a round to those of the game.
void cFEEventHandlerPMG::AddCounts() {
    for (int i = 0; i < NUM_COUNTS; ++i) {
        if (i == COUNT_MOST_CELLS)
            mGameCounts[i] = MAX(mGameCounts[i], mRoundCounts[i]);
        else
            mGameCounts[i] += mRoundCounts[i];
    }
}

// The next round has a bigger grid. The high scores keep how far the player has come.
void cFEEventHandlerPMG::StartNextRound() {
    ClearCounts();
    SetStamina();
    SetUpGoals(mRound);
    SetUpRoundGoals();
    mClockRuns = false;
    mTimeLeft = 30.0f;
    cOverlayManager::sManager->AsPMG()->StartNextRound();
    cOverlayManager::sManager->AsPMG()->ChangeColors();
    ++mRound;
    ClearRound();
    lbl_806192E0->mGames[0]->mConditions->mHighScores.SetBestRound(mRound + 1);
}

// In a round of ten pitches the player can only ask for new colors between them.
void cFEEventHandlerPMG::UpdateRoundOfPitches() {
    UpdateNewColors();
}

// New colors cost five seconds, or a pitch.
void cFEEventHandlerPMG::UpdateNewColors() {
    if (IsControllerControlActive(mScene->GetControllerSlot(4), 0x106)) {
        bool paid = false;
        if (mTimed == true) {
            if (mTimeLeft >= 5.0f) {
                mTimeLeft = Max(mTimeLeft - 5.0f, 0.0f);
                paid = true;
            }
        } else if (mPitchCount < NUM_ROUND_PITCHES) {
            mPitchPoints[mPitchCount++] = 0;
            paid = true;
        }
        if (paid) {
            cOverlayManager::sManager->AsPMG()->ChangeColors();
            Announce(NEWS_NEW_COLORS);
        }
    }
}

// Runs once a frame in a round against the clock.
void cFEEventHandlerPMG::UpdateRoundOnClock() {
    UpdateGoals();
    UpdateClock();
    UpdateNewColors();
    UpdateTicking();
}

// Each goal adds its seconds, once.
void cFEEventHandlerPMG::UpdateGoals() {
    if (mGoal <= NUM_GOALS) {
        if (!mGoals[mGoal].mReached && mRoundPoints >= mGoals[mGoal].mPoints) {
            mTimeLeft += mGoals[mGoal].mSeconds;
            mGoals[mGoal].mReached = true;
            if (mGoal < NUM_GOALS - 1)
                ++mGoal;
            if (!IsRoundOver())
                Announce(NEWS_GOAL_REACHED);
        }
        if (mScreen)
            mScreen->ShowTimeLeft(mTimeLeft);
    }
}

// The clock starts with the first pitch.
void cFEEventHandlerPMG::UpdateClock() {
    if (!lbl_80620414 && mClockRuns)
        mTimeLeft = Max(mTimeLeft - 1.0f / 60.0f, 0.0f);
}

// In the last fifteen seconds the clock ticks every second, and in the last five every half second.
void cFEEventHandlerPMG::UpdateTicking() {
    if (mTimeLeft >= 15.0f)
        mNextTick = 15.0f;
    if (mTimeLeft < mNextTick) {
        if (mNextTick > 5.0f) {
            mNextTick -= 1.0f;
            SoundBankManager::Get()->Play(SOUND_timer, 0, 0, 0, 0);
        } else {
            mNextTick -= 0.5f;
            SoundBankManager::Get()->Play(SOUND_timerfive, 0, 0, 0, 0);
        }
    }
}

// Plays the round on, and when it is over goes on to the next or ends the game.
void cFEEventHandlerPMG::Update() {
    if (cOverlayManager::sManager->IsFinished())
        return;
    if (gFirstGameLoop->mPaused)
        return;
    if (gForcePMGScore) {
        mRoundPoints = gForcePMGScore;
        gForcePMGScore = 0;
    }
    cFEManager::sDrawOnce = 1;
    StopMeterSound(mPointsToShow, &mMeterUpSound, &mMeterDownSound);
    if (IsRoundOver()) {
        if (mScreen)
            mScreen->ShowTimeLeft(mTimeLeft);
        AddCounts();
        mRoundScores[MIN(mRound, NUM_ROUNDS - 1)] = mRoundPoints;
        if (IsLost()) {
            cOverlayManager::sManager->Finish(0);
            Announce(NEWS_GAME_OVER);
            if (!cFEManager::Get()->IsDemo() && !cFESettings::Get()->IsFranchise()
                && !lbl_806192E0->mGames[0]->mConditions->mShortGame)
                SaveScore(GetTotal());
        } else {
            Announce(NEWS_ROUND_PASSED);
        }
    } else {
        if (mTimed == true)
            UpdateRoundOnClock();
        else
            UpdateRoundOfPitches();
        ShowPoints();
    }
}

// A pitch is worth nothing until it reaches the plate.
int cFEEventHandlerPMG::OnEvent(int event, cGameEvent* payload, int value) {
    int result = FEHANDLER_DONE;
    switch (event) {
    case BASEBALLEVENT_ENTER_GAME:
        Reset();
        ShowGoal();
        break;
    case BASEBALLEVENT_START_OF_PLAY:
        if (!mTimed && mScreen)
            mScreen->ShowPitchesLeft(NUM_ROUND_PITCHES - mPitchCount);
        break;
    case BASEBALLEVENT_END_OF_PLAY:
        break;
    case BALLEVENT_PITCH_RADAR:
    case BALLEVENT_COLLIDE: {
        cOverlayManagerPMG* overlays = cOverlayManager::sManager->AsPMG();
        overlays->OnPitch();
        int points = overlays->GetPoints(mTimed);
        if (mTimed == true) {
            mRoundPoints += points;
        } else {
            mPitchPoints[mPitchCount++] = points;
            mRoundPoints += points;
        }
        CountPitch(&overlays->GetGridScore());
        mPitchThrown = false;
        Announce(NEWS_POINTS);
        break;
    }
    case PLAYEREVENT_PITCH_SELECTED:
        mPitchThrown = true;
        mClockRuns = mTimed == true;
        break;
    default:
        result = cFEEventHandler::OnEvent(event, payload, value);
        break;
    }
    return result;
}

// Only a demonstration ends here. Otherwise the screen is told, which does nothing about it.
int cFEEventHandlerPMG::Show(int view) {
    int result = FEHANDLER_DONE;
    switch (view) {
    case FEHANDLER_VIEW_GAME_OVER:
        if (cFEManager::Get()->IsDemo())
            cFEManager::Get()->ForceQuit();
        else if (mScreen)
            mScreen->OnEvent(BASEBALLEVENT_END_OF_GAME, 0);
        else
            return FEHANDLER_NOT_READY;
        break;
    case FEHANDLER_VIEW_GAME_STATUS:
    case FEHANDLER_VIEW_NO_FIELDERS:
    case FEHANDLER_VIEW_SCRIPT:
        break;
    default:
        result = FEHANDLER_NOT_MINE;
        break;
    }
    return result;
}

// The minigame has none of the parts.
int cFEEventHandlerPMG::ShowPart(int part, bool shown, void* data) {
    return FEHANDLER_DONE;
}

// The handler shows the pitches as well.
void* cFEEventHandlerPMG::GetInterface(int id) {
    if (id == FEHANDLER_PITCH_DISPLAY)
        return (cFEPitchDisplay*)this;
    return cFEEventHandler::GetInterface(id);
}

// Fills in what the round has come to.
void cFEEventHandlerPMG::OnScreenOpened() {
    if (cFEManager::Get()->GetLayout())
        mScreen = (cFEIngamePMG*)cFEManager::Get()->GetScreen("INGAMEPMG");
    if (!mTimed) {
        if (mScreen)
            mScreen->ShowPitchesLeft(NUM_ROUND_PITCHES - mPitchCount);
    } else {
        ShowGoal();
    }
}

// Nothing is shown any more, and nothing is heard.
void cFEEventHandlerPMG::OnScreenClosed() {
    mScreen = 0;
    StopMeterSounds();
}

// Colors the picture of the pitch.
void cFEEventHandlerPMG::SetPitchColors(int unused, int unused2, const cFloatColor* outer,
                                        const cFloatColor* inner) {
    lbl_8061E978->SetShapePalette("BPP3", 1, 255, outer);
    lbl_8061E978->SetShapePalette("BPP2", 1, 255, inner);
}

// Shows or hides the pitches to pick from.
void cFEEventHandlerPMG::SetPitchTypesShown(bool shown) {
    if (mScreen)
        mScreen->SetPitchTypesShown(mScene, shown);
}

// Shows or hides the meter of the throw.
void cFEEventHandlerPMG::SetPitcherMeterShown(bool shown) {
    if (mScreen)
        mScreen->SetPitcherMeterShown(mScene, shown);
}

// Says how well the pitcher let go of the ball.
void cFEEventHandlerPMG::ShowPitchTiming(int early, int late) {
    if (mScreen)
        mScreen->ShowPitchTiming(mScene, early, late);
}

// Tells the player what has happened, with a sound.
void cFEEventHandlerPMG::Announce(int news) {
    switch (news) {
    case NEWS_NONE:
        break;
    case NEWS_ROUND_PASSED:
        if (mScreen)
            mScreen->OnRoundPassed();
        break;
    case NEWS_GAME_OVER:
        if (mScreen)
            mScreen->OnGameOver();
        break;
    case NEWS_GOAL_REACHED:
        if (mScreen) {
            SoundBankManager::Get()->Play(SOUND_checkpoint, 0, 0, 0, 0);
            if (mGoalSeconds)
                mScreen->ShowBonusSeconds(mGoalSeconds);
            ShowGoal();
        }
        break;
    case NEWS_NEW_COLORS:
        if (mScreen) {
            mScreen->ShowPenalty();
            SoundBankManager::Get()->Play(SOUND_randompen, 0, 0, 0, 0);
            if (!mTimed)
                mScreen->ShowPitchesLeft(NUM_ROUND_PITCHES - mPitchCount);
        }
        break;
    case NEWS_POINTS:
        if (mScreen) {
            int points = cOverlayManager::sManager->AsPMG()->GetPoints(mTimed);
            bool large = mTimed == true ? points >= 300 : points >= 450;
            if (points > 0) {
                if (large)
                    SoundBankManager::Get()->Play(SOUND_hiscore, points, 0, 0, 0);
                else
                    SoundBankManager::Get()->Play(SOUND_lowscoreIN, points, 0, 0, 0);
                mScreen->ShowPitchPoints(points, large);
                mPointsToShow = points;
                if (mTimed == true)
                    PlayMeterSound(mRoundPoints - points, mRoundPoints, GetRoundGoal(), 20,
                                   &mMeterUpSound, &mMeterDownSound);
            }
        }
        break;
    case NEWS_NEW_PITCH:
        break;
    }
}

// The points on the screen count up to those of the round.
void cFEEventHandlerPMG::ShowPoints() {
    int points = CountDown(&mPointsToShow, mRoundPoints, 20);
    if (mScreen)
        mScreen->ShowPoints(points, GetRoundGoal());
}

// Puts the mark of the next goal beside the meter.
void cFEEventHandlerPMG::ShowGoal() {
    if (mScreen && mTimed == true && !IsRoundOver() && !IsLost()) {
        float place = 0.0f;
        if (GetRoundGoal() > 0 && GetGoalPoints() != GetRoundGoal())
            place = (float)GetGoalPoints() / (float)GetRoundGoal();
        mScreen->ShowGoal(place, GetGoalPoints());
        mGoalSeconds = GetGoalSeconds();
    }
}

// The summaries list the counts under these texts.
int cFEEventHandlerPMG::GetCountText(int count) {
    int texts[NUM_COUNTS] = { 23077, 23078, 23071, 23072, 23073 };
    return texts[count];
}

// The two kinds of round have a list of high scores each.
void cFEEventHandlerPMG::SaveScore(int points) {
    cBackend* backend = lbl_806192E0->mGames[0];
    unsigned short* name = backend->mConditions->mScoreName;
    if (USTR_strlen(name) > 0) {
        int difficulty = backend->mSettings->mDifficulty[TEAM_AWAY];
        int game = 1;
        if (!mTimed)
            game = 2;
        backend->mConditions->mHighScores.AddScore(name, difficulty, points, game);
    }
}

// Ends both sounds of the meter.
void cFEEventHandlerPMG::StopMeterSounds() {
    if (mMeterUpSound != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_scorebarup, mMeterUpSound, 0, 0, 0, 0);
        mMeterUpSound = -1;
    }
    if (mMeterDownSound != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_scorebardown, mMeterDownSound, 0, 0, 0, 0);
        mMeterDownSound = -1;
    }
}
