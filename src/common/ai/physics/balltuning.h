// balltuning.h: the baseball's tuning records. The names of the records and of their members are
// EA's: the type ids and the names each record registers. The split from ball.h is ours: most game
// objects know the ball in play but not these two classes (evidence.tsv).
#ifndef BALLTUNING_H
#define BALLTUNING_H

#include "gamelib/tunables.h"
#include "realcore/realmath.h"

// Ball flight and throw tuning, filed under "blt": the flight solver's limits, the throw speeds
// fielders use, and an optional fixed orientation for the ball.
class cBallTunables : public cTunables {
public:
    float MaxRPM;                   // 0x4
    float MaxDistance;              // 0x8
    float MinError;                 // 0xC
    int MaxIterations;              // 0x10
    float mHighRangeThrowSpeed;     // 0x14
    float mLowRangeThrowSpeed;      // 0x18
    float MinThrowSpeed;            // 0x1C
    bool Override;                  // 0x20 use the orientation below
    COORD3 mAxis;                   // 0x24 X, Y and Z in the menu: what it is turned around
    float R;                        // 0x30

    cBallTunables();
    float GetMinThrowSpeed() { return MinThrowSpeed; }
    virtual ~cBallTunables() {}
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xDA319B21; }
    virtual cTunables* Create();

    static const char* ClassName() { return "cBallTunables"; }
    // The record registered under the name with this hash (HashString).
    static cBallTunables* Find(unsigned int nameHash);
};

// Spin tuning for the ball, filed under "bll": the range of spin a pitch can put on it.
class cBall : public cTunables {
public:
    float Fatigue;      // 0x4 default 1.0
    float MaxSpinRPM;   // 0x8 default 600
    float MinSpinRPM;   // 0xC default 400

    cBall();
    virtual ~cBall() {}
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x0F245603; }
    virtual cTunables* Create();

    static const char* ClassName() { return "cBall"; }
    // The record registered under name.
    static cBall* Find(const char* name);
};

#endif
