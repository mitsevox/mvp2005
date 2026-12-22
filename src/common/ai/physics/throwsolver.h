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

    // Finds the velocity that throws the ball from one point to another at speed. The first
    // one is aimed above the target by GetThrowLob's share of the distance, and each one after it
    // is corrected by how far the last one missed, until one misses by less than maxError. lob is
    // the steepest that a throw may rise. The best of them comes back. prediction, if there is
    // one, is how the last of them goes, which can be another one.
    COORD3 FindVelocity(cBallActor* ball, const COORD3& from, const COORD3& to,
                        const COORD3& spin, int action, int maxTries, cBallPrediction* prediction,
                        float speed, float lob, float timeScale, float unk4, float maxError);
    // Fills in the table. It is the same for every player: player is not used.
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
