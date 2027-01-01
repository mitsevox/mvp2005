// feeventhandlerbmg2.h: the events and the points of the batting minigame. A round is ten pitches.
// Before each one the batter is told where the ball should go. A hit brings in a point for every
// foot, more when it goes where it should, and the points of what it hits on the field. EA's name
// for the .cpp file is known; the class and member names are ours (evidence.tsv).
#ifndef FEEVENTHANDLERBMG2_H
#define FEEVENTHANDLERBMG2_H

#include "common/frontend/ingame/feeventhandler.h"

class cFEIngameBMG;
class cInGameTeam;
struct COORD3;

// Where a hit should go. A left-handed batter pulls the ball to right field.
enum eHitGoal {
    HIT_GOAL_NONE,
    HIT_GOAL_PULL,
    HIT_GOAL_MIDDLE,
    HIT_GOAL_OPPOSITE,
    HIT_GOAL_PULL_GROUNDER,
    HIT_GOAL_PULL_FLY,
    HIT_GOAL_MIDDLE_GROUNDER,
    HIT_GOAL_MIDDLE_FLY,
    HIT_GOAL_OPPOSITE_GROUNDER,
    HIT_GOAL_OPPOSITE_FLY,
    HIT_GOAL_PULL_LINE, // close to the foul line
    HIT_GOAL_OPPOSITE_LINE
};

// What the batter has scored, for the pause menu and the summaries.
class cBattingScores {
public:
    // What is counted for the summary of the whole game.
    enum eCount {
        COUNT_PITCHES,
        COUNT_HITS,
        COUNT_STRIKES,
        COUNT_FOULS,
        COUNT_LONGEST, // in feet
        COUNT_HOME_RUNS,
        COUNT_ROUNDS,
        COUNT_BIG_TARGETS,
        COUNT_TARGETS,
        COUNT_UNK9,
        COUNT_TRAMPOLINES,
        COUNT_DOUBLES,
        NUM_COUNTS
    };

    cBattingScores() { Reset(); }
    virtual ~cBattingScores() {}
    // Clears all of it.
    virtual void Reset() {
        mPitchesLeft = 0;
        mPitchBonus = 0;
        mPitchPoints = 0;
        mRoundPoints = 0;
        mRound = 0;
        mOldTotal = 0;
        mTotal = 0;
        for (int i = 0; i < NUM_COUNTS; ++i)
            mCounts[i] = 0;
    }

    // The text id of one of the counts.
    int GetCountText(int count);

    void SetPitchesLeft(int pitches) { mPitchesLeft = pitches; }
    void SetPitchBonus(int points) { mPitchBonus = points; }
    void SetPitchPoints(int points) { mPitchPoints = points; }
    void SetRoundPoints(int points) { mRoundPoints = points; }
    void SetRound(int round) { mRound = round; }
    void SetOldTotal(int points) { mOldTotal = points; }
    void SetTotal(int points) { mTotal = points; }
    void SetCount(int count, int number) { mCounts[count] = number; }

    int mPitchesLeft;        // 0x00 of the round
    int mPitchBonus;         // 0x04 for each of them
    int mPitchPoints;        // 0x08 for all of them
    int mRoundPoints;        // 0x0C
    int mRound;              // 0x10 from 1
    int mOldTotal;           // 0x14 before the round
    int mTotal;              // 0x18
    int mCounts[NUM_COUNTS]; // 0x1C
};

// One pitch and what became of it.
class cMiniGameHit {
public:
    cMiniGameHit();
    void Clear();
    // The bat has met the ball.
    void Set(float timing, float leftRight, float direction, float elevation);
    int GetThird();
    void SetThird(int third) { mThird = third; }

    // A foul is worth nothing, and neither is a strike.
    int GetDistance();
    int GetPoints(cTPScene* scene);
    // What the hit brings in for going where it should, less than 0 when it goes elsewhere.
    int GetDirectionPoints(cTPScene* scene);

    int IsHit() const { return mHit; }
    int GetDistanceInFeet() const { return mDistance; }
    int IsFoul() const { return mFoul; }
    int IsTrampoline() const { return mTrampoline; }
    int GetGoal() const { return mGoal; }
    void SetOver() { mOver = true; }
    void SetDistance(int distance) { mDistance = distance; }
    void SetHomeRun() { mHomeRun = true; }
    void SetFoul() { mFoul = true; }
    void SetStrike() { mStrike = true; }
    void SetTrampoline() { mTrampoline = true; }
    void SetGoal(int goal) { mGoal = goal; }
    void AddTargetPoints(int points) { mTargetPoints += points; }
    void AddBall() { ++mBalls; }

    int mOver;         // 0x00 the batter has hit it or missed it
    int mHit;          // 0x04
    int mTiming;       // 0x08 how early or late the swing was, in fiftieths
    int mLeftRight;    // 0x0C how far off it was to the side
    int mDirection;    // 0x10 degrees from the right foul line, 90 for the left one
    int mElevation;    // 0x14 degrees above the ground
    int mBalls;        // 0x18
    int mDistance;     // 0x1C feet
    int mHomeRun;      // 0x20
    int mFoul;         // 0x24
    int mStrike;       // 0x28
    int mTrampoline;   // 0x2C
    int mGoal;         // 0x30 an eHitGoal
    int mThird;        // 0x34 the third of the plate the pitch goes to
    int mTargetPoints; // 0x38 for what the ball has hit
};

// A pitch the pitcher of the minigame can have, and how good it is.
struct cMiniGamePitch {
    int mType;
    int mControl;
    int mMovement;
    int mVelocity;
};

class cFEEventHandlerBMG2 : public cFEEventHandler, public cBattingScores {
public:
    enum { NUM_ROUND_PITCHES = 10, UNUSED_PITCH_POINTS = 1500 };

    cFEEventHandlerBMG2(int index, cTPScene* scene) : cFEEventHandler(index, scene) {
        Reset();
        OnScreenClosed();
    }
    virtual ~cFEEventHandlerBMG2() {}

    virtual void* GetInterface(int id);
    virtual int IsBMG2() { return 1; }
    virtual void Reset();
    virtual void Update();
    virtual void OnScreenOpened();
    virtual void OnScreenClosed();
    virtual int OnEvent(int event, cGameEvent* payload, int value);
    virtual int Show(int view);
    virtual int ShowPart(int part, bool shown, void* data);

    // Reset calls it. Does nothing.
    virtual void OnReset() {}

    void StartNextRound();

private:
    // The numbers are not those of eFEGameMessage.
    enum { MESSAGE_HOME_RUN = 2, MESSAGE_GROUND_RULE_DOUBLE = 3, MESSAGE_HIT_BY_PITCH = 11 };

    void StartRound();
    void SetUpPitcher();
    bool HasPitch(int type, cInGameTeam* team, int pitcher);
    void ShowMessage(int message, int team);
    int GetRoundGoal();
    float GetPitcherEffectiveness();
    void ShowGoalField();
    void StopSounds();
    int ChooseDistanceSound(int points, const COORD3& velocity);
    void UpdateScores();
    void AddRound();
    void SaveScore(int points);

public:
    cFEIngameBMG* mScreen;     // 0x05C the screen over the game while it is up
    cMiniGameHit mHit;         // 0x060 the last pitch
    int mGameTotal;            // 0x09C of the rounds that are over
    int mPoints;               // 0x0A0 of the round
    int mPitchCount;           // 0x0A4
    int mRoundIndex;           // 0x0A8 from 0
    int mPointsToShow;         // 0x0AC the screen still has to count these
    int mOldPoints;            // 0x0B0 before the last hit
    int mRefresh;              // 0x0B4 the screen comes back from the pause menu
    int mDistanceSound;        // 0x0B8 what is heard while the ball is in the air, -1 for none
    int mDistanceSoundID;      // 0x0BC
    int mMeterUpSound;         // 0x0C0 -1 for none
    int mMeterDownSound;       // 0x0C4
    int mLongest;              // 0x0C8 feet
    int mHits;                 // 0x0CC
    int mStrikes;              // 0x0D0
    int mPitches;              // 0x0D4
    int mFouls;                // 0x0D8
    int mHomeRuns;             // 0x0DC
    int mTotalDistance;        // 0x0E0 feet
    int mBigTargets;           // 0x0E4
    int mTargets;              // 0x0E8
    int mUnkEC;                // 0x0EC hits on the surface with the number 3
    int mTrampolines;          // 0x0F0
    int mDoubles;              // 0x0F4 ground rule doubles
    int mRoundOver;            // 0x0F8
    int mShowPitcher;          // 0x0FC the round starts with a look at how good the pitcher is
    float mShownEffectiveness; // 0x100 the meter fills up to it
    int mShowPitcherEnd;       // 0x104 the frame at which it goes away, 0 while the meter fills

    // What the pitcher can have, by difficulty.
    static const cMiniGamePitch sRookiePitches[];
    static const cMiniGamePitch sProPitches[];
    static const cMiniGamePitch sAllStarPitches[];
    static const cMiniGamePitch sMVPPitches[];
    static int sNumRookiePitches;
    static int sNumProPitches;
    static int sNumAllStarPitches;
    static int sNumMVPPitches;
};

#endif
