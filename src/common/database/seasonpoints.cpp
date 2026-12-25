// seasonpoints.cpp: the MVP Points that the users' profiles have earned with the last game, kept
// until the points summary has shown them. It follows the profile statistics in the object; the
// file's name is a guess.
#include "common/database/season.h"

// Starts without any points.
cSeasonPoints::cSeasonPoints() : mWasShown(0) {}

// A game on this difficulty gives a profile points.
void cSeasonPoints::SetDifficulty(int profile, int difficulty) {
    mProfiles[profile].mDifficulty = difficulty;
}

// Adds the points of one goal. A goal that was reached before counts once more.
void cSeasonPoints::Add(int profile, int goal, int points) {
    mWasShown = 0;
    mProfiles[profile].mIsUsed = 1;
    for (unsigned int i = 0; i < mProfiles[profile].mGoalCount; i++) {
        if (goal == mProfiles[profile].mGoals[i].mGoal) {
            mProfiles[profile].mGoals[i].mCount++;
            mProfiles[profile].mGoals[i].mPoints += points;
            mProfiles[profile].mTotal += points;
            return;
        }
    }
    mProfiles[profile].mGoals[mProfiles[profile].mGoalCount].mGoal = goal;
    mProfiles[profile].mGoals[mProfiles[profile].mGoalCount].mCount = 1;
    mProfiles[profile].mGoals[mProfiles[profile].mGoalCount].mPoints = points;
    mProfiles[profile].mGoalCount++;
    mProfiles[profile].mTotal += points;
}

// Forgets the points: when a season starts, and once the user has seen them.
void cSeasonPoints::Clear() {
    for (int i = 0; i < NUM_PROFILES; i++) {
        mProfiles[i].mIsUsed = 0;
        mProfiles[i].mGoalCount = 0;
        mProfiles[i].mTotal = 0;
    }
    mWasShown = 0;
}

// Drops the profiles that have no points.
void cSeasonPoints::DropEmpty() {
    for (int i = 0; i < NUM_PROFILES; i++) {
        if (mProfiles[i].mTotal * (mProfiles[i].mDifficulty + 1) == 0)
            mProfiles[i].mIsUsed = 0;
    }
}

// How many profiles have points.
int cSeasonPoints::CountUsed() {
    int count = 0;
    for (int i = 0; i < NUM_PROFILES; i++) {
        if (mProfiles[i].mIsUsed)
            count++;
    }
    return count;
}

// The first profile that has points, or -1.
int cSeasonPoints::FindUsed() {
    for (int i = 0; i < NUM_PROFILES; i++) {
        if (mProfiles[i].mIsUsed)
            return i;
    }
    return -1;
}
