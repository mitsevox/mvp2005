// feeventhandlerpmg.h: the events and the points of the pitching minigame. A round is ten pitches
// that must bring in enough points, or a time in which the last of six goals must be reached. The
// names are ours (evidence.tsv), after EA's feeventhandlerbmg2.cpp.
#ifndef FEEVENTHANDLERPMG_H
#define FEEVENTHANDLERPMG_H

#include "common/frontend/ingame/feeventhandler.h"
#include "common/frontend/ingame/fepitchdisplay.h"
#include "common/stateregistry.h"

class cFEIngamePMG;
struct cPitchingGridScore;

class cFEEventHandlerPMG : public cFEEventHandler, public cFEPitchDisplay, public cStateRegistry {
public:
    enum { NUM_GOALS = 6, NUM_ROUNDS = 12, NUM_ROUND_PITCHES = 10 };

    // What is counted for the summaries.
    enum eCount {
        COUNT_MOST_CELLS, // with one pitch
        COUNT_CELLS,
        COUNT_PERFECT,
        COUNT_MISSES,
        COUNT_WRONG_COLOR, // always 0: such a pitch counts as a miss
        NUM_COUNTS
    };

    cFEEventHandlerPMG(int index, cTPScene* scene) : cFEEventHandler(index, scene) {
        mScreen = 0;
        Reset();
        OnScreenClosed();
    }
    virtual ~cFEEventHandlerPMG() {}

    virtual void* GetInterface(int id);
    virtual int IsPMG() { return 1; }
    virtual void Reset();
    virtual void Update();
    virtual void OnScreenOpened();
    virtual void OnScreenClosed();
    virtual int OnEvent(int event, cGameEvent* payload, int value);
    virtual int Show(int view);
    virtual int ShowPart(int part, bool shown, void* data);

    virtual void OnReset() {}
    virtual void SetPitchTypesShown(bool shown);
    virtual void SetPitcherMeterShown(int shown);
    virtual void ShowPitchTiming(int early, int late);
    virtual void SetPitchColors(int unused, int unused2, const cFloatColor* outer,
                                const cFloatColor* inner);

    // All points of the game.
    int GetTotal();
    // The seconds that the next goal against the clock adds, and the points it asks for.
    int GetGoalSeconds();
    int GetGoalPoints();
    // The round is over and the player has not reached its goal.
    bool IsLost();
    // The time or the pitches have run out.
    bool IsTimeUp();
    bool IsOutOfPitches();
    // The same, and the grid and the points are done with the last pitch.
    bool IsRoundOver();
    int GetBestRound();
    // The points that the round asks for.
    int GetRoundGoal();
    // How the pitcher takes the end of the game, from 0 for upset to 4.
    int GetMood();
    void StartNextRound();
    // The text id of one of the counts.
    int GetCountText(int count);

private:
    // What Announce tells the player.
    enum eNews {
        NEWS_NONE,
        NEWS_GOAL_REACHED,
        NEWS_POINTS,
        NEWS_ROUND_PASSED,
        NEWS_GAME_OVER,
        NEWS_NEW_COLORS,
        NEWS_NEW_PITCH
    };

    struct cGoal {
        int mPoints;  // 0x0
        int mSeconds; // 0x4
        int mReached; // 0x8
    };

    void ClearRound();
    void SetUpGoals(int round);
    void SetUpRoundGoals();
    void SetStamina();
    void ClearCounts();
    void CountPitch(const cPitchingGridScore* score);
    void AddCounts();
    void UpdateRoundOfPitches();
    void UpdateNewColors();
    void UpdateRoundOnClock();
    void UpdateGoals();
    void UpdateClock();
    void UpdateTicking();
    void Announce(int news);
    void ShowPoints();
    void ShowGoal();
    void SaveScore(int points);
    void StopMeterSounds();

public:
    cGoal mGoals[NUM_GOALS];             // 0x020 of a round against the clock
    float mTimeLeft;                     // 0x068 seconds
    float mNextTick;                     // 0x06C the clock can be heard ticking at this time
    int mGoal;                           // 0x070 the goal that comes next
    int mClockRuns;                      // 0x074
    int mPitchThrown;                    // 0x078 the ball is on its way
    int mRoundGoals[NUM_ROUNDS];         // 0x07C the points that a round of ten pitches asks for
    int mPitchPoints[NUM_ROUND_PITCHES]; // 0x0AC what each pitch of the round brought in
    int mPitchCount;                     // 0x0D4
    int mTimed;                          // 0x0D8 1 when the round is played against the clock
    cFEIngamePMG* mScreen;               // 0x0DC the screen over the game while it is up
    int mRoundScores[NUM_ROUNDS];        // 0x0E0 of the rounds that are over
    int mRoundPoints;                    // 0x110
    int mRound;                          // 0x114 from 0
    int mRoundCounts[NUM_COUNTS];        // 0x118
    int mGameCounts[NUM_COUNTS];         // 0x12C
    int mPointsToShow;                   // 0x140 the screen still has to count these
    int mGoalSeconds;                    // 0x144 what the goal on the screen adds
    int mMeterUpSound;                   // 0x148 -1 for none
    int mMeterDownSound;                 // 0x14C
};

#endif
