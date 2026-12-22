// feshowdownscore.h: one player's score in the home run showdown. The handler of the showdown's
// events keeps it. The names are ours (evidence.tsv).
#ifndef FESHOWDOWNSCORE_H
#define FESHOWDOWNSCORE_H

#include "common/clamp.h"

inline int Min(int a, int b)
{
    if (b < a)
        return b;
    return a;
}

inline int Max(int a, int b)
{
    if (b > a)
        return b;
    return a;
}

class cBallActor;

class cShowdownScore {
public:
    cShowdownScore() : mGoal(0) {
        mDistance = 0;
        mShownDistance = 0;
        mPitches = 0;
        mHomeRuns = 0;
        mLongest = 0;
        mBall = 0;
    }
    virtual ~cShowdownScore() {}

    // Starts over; only the goal stays.
    virtual void Clear()
    {
        mDistance = 0;
        mShownDistance = 0;
        mPitches = 0;
        mHomeRuns = 0;
        mLongest = 0;
        mBall = 0;
    }

    int GetGoal() const { return mGoal; }
    void SetGoal(int goal) { mGoal = goal; }
    int GetDistance() const { return mDistance; }
    void SetDistance(int distance) { mDistance = distance; }
    void AddDistance(int distance) { mDistance += distance; }
    // The distance never falls below 0.
    void ChangeDistance(int distance)
    {
        int total = mDistance + distance;
        if (total < 0)
            total = 0;
        mDistance = total;
    }
    int GetShownDistance() const { return mShownDistance; }
    // The number stays between 0 and the goal.
    void SetShownDistance(int distance)
    {
        distance = CLAMP(distance, 0, mGoal);
        mShownDistance = distance;
    }
    // Moves the number on the screen three feet closer to the real one.
    void CountShownDistance()
    {
        if (mDistance > mShownDistance)
            SetShownDistance(Min(mShownDistance + 3, mDistance));
        else if (mDistance < mShownDistance)
            SetShownDistance(Max(mShownDistance - 3, mDistance));
    }
    int GetPitches() const { return mPitches; }
    void AddPitch() { ++mPitches; }
    void AddHomeRun() { ++mHomeRuns; }
    int GetLongest() const { return mLongest; }
    void SetLongest(int distance) { mLongest = distance; }
    cBallActor* GetBall() const { return mBall; }
    void SetBall(cBallActor* ball) { mBall = ball; }

    int mGoal;          // 0x00 the feet that win
    int mDistance;      // 0x04 how far the balls have gone, in feet
    int mShownDistance; // 0x08 what the screen shows, which counts up to mDistance
    int mPitches;       // 0x0C the pitches the player has had, this one included
    int mHomeRuns;      // 0x10
    int mLongest;       // 0x14 the feet of the longest hit
    cBallActor* mBall;  // 0x18 the ball in the air whose distance shows
};

#endif
