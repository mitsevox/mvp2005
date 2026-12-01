// ball.h: the baseball's tuning records. The folder is ball.cpp's (EA's path string); this
// header's own path is not in the binary. The class and data member names are EA's: the type ids
// and the names each record registers.
#ifndef BALL_H
#define BALL_H

#include "gamelib/tunables.h"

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
    float X;                        // 0x24 orientation
    float Y;                        // 0x28
    float Z;                        // 0x2C
    float R;                        // 0x30

    cBallTunables();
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
