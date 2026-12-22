// throwsolver.h: how fast and how high a ball has to be thrown to get somewhere. The file name and
// every name here are ours.
#ifndef THROWSOLVER_H
#define THROWSOLVER_H

#include "realcore/realmath.h"

class cBallActor;
class cBallPrediction;
class cPlayer;

// Works out throws by trying them on the flight model, and keeps a table of how long a throw takes
// at each speed and distance, so that the fielders can weigh up throws without trying them.
class cThrowSolver {
public:
    enum { kSpeeds = 23, kDistances = 8 };

    // How long the ball takes to go a distance.
    struct Sample {
        float mDistance;    // 0x0 inches
        float mTime;        // 0x4 seconds
    };

    // Throws at one speed, from the longest to the shortest.
    struct Row {
        float mSpeed;                   // 0x0 inches a second
        Sample mSamples[kDistances];    // 0x4
    };

    cThrowSolver();
    ~cThrowSolver();

    // Finds the velocity that throws the ball from one point to another at speed. The ball aims
    // lob above the straight line at first, then closer until the throw misses by less than
    // maxError. The velocity that comes back is in the way it was thrown, and prediction, if there
    // is one, is how that throw goes.
    COORD3 FindVelocity(cBallActor* ball, const COORD3& from, const COORD3& to,
                        const COORD3& spin, int action, int maxTries, cBallPrediction* prediction,
                        float speed, float lob, float timeScale, float unk4, float maxError);
    // Fills in the table with a player's throws.
    void BuildTable(cBallActor* ball, cPlayer* player);
    // How long a throw of a distance takes at the speed of a row, or 15 when it falls short.
    float GetTime(int row, float distance);
    // The time and the speed of a row at a distance. False when it falls short.
    bool GetTimeAndSpeed(const Row* row, float distance, float* time, float* speed);
    // The fastest throw that is not too fast for the table, from one point to another.
    float GetMaxThrowSpeed(cBallActor* ball, const COORD3& from, const COORD3& to);
    // How fast a throw has to be to take a time, or -1 when the table has no such throw.
    float GetThrowSpeed(cBallActor* ball, const COORD3& from, const COORD3& to, float time);
    // How long a throw takes. The fastest ones are tried on the flight model.
    float GetThrowTime(cBallActor* ball, cPlayer* player, const COORD3& from, const COORD3& to,
                       float speed);

private:
    Row mRows[kSpeeds];     // 0x0 from the fastest to the slowest
};

#endif
