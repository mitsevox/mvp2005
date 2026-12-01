// ball.h: the baseball's tuning records and its flight model. The folder is ball.cpp's (EA's path
// string); this header's own path is not in the binary. The tuning records' class and data member
// names are EA's: the type ids and the names each record registers. The flight model's names are
// ours (evidence.tsv).
#ifndef BALL_H
#define BALL_H

#include "gamelib/tunables.h"
#include "common/animation/sceneobject.h"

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

class cBallFlight;

// Where the ball is and how it is turned. In progress: what mUnk1C counts is not known.
class cBallPose {
public:
    cBallPose() : mOrientation(gIdentityQuat), mPosition(gZeroCoord3), mUnk1C(0) {}

    cQuat mOrientation;  // 0x00
    COORD3 mPosition;    // 0x10
    int mUnk1C;          // 0x1C 0 when built, 3 after Reset
};

// One entry of the flight model's table of 100. In progress: only the first two words are written
// by matched code.
class cBallFlightEntry {
public:
    int mUnk00;          // 0x00
    float mUnk04;        // 0x04
    char mPad08[0x10];   // 0x08 unknown: not read by matched code
};

// A snapshot of the ball for the flight model: its pose, four vectors and the model's entry table.
// The flight model holds two (0x58 and 0xA34). In progress: the vectors' and counters' meanings
// are not known yet.
class cBallState {
public:
    cBallState();
    cBallState(cBallFlight* flight);
    // Back to the starting values, owned by flight.
    void Reset(cBallFlight* flight);

    cBallFlight* mFlight;       // 0x00
    cBallPose mPose;            // 0x04
    int mUnk24;                 // 0x24
    COORD3 mUnk28;              // 0x28
    COORD3 mUnk34;              // 0x34
    COORD3 mUnk40;              // 0x40
    COORD3 mUnk4C;              // 0x4C
    float mUnk58;               // 0x58
    float mUnk5C;               // 0x5C 1 after Reset
    float mUnk60;               // 0x60
    int mUnk64;                 // 0x64
    int mUnk68;                 // 0x68
    int mUnk6C;                 // 0x6C
    int mUnk70;                 // 0x70
    int mUnk74;                 // 0x74
    cBallFlightEntry* mEntries; // 0x78 the owner's table
};

// The ball's flight model, 0xB04 bytes, which the ball actor points to. In progress: only the
// members matched code uses are declared.
class cBallFlight {
public:
    char mPad00[0x58];                  // 0x00 unknown here
    cBallState mUnk58;                  // 0x58
    cBallFlightEntry mEntries[100];     // 0xD4
    cBallState mUnkA34;                 // 0xA34
};

// level's distance (400, 800, 1200 or 1600; level is held to 0..3) scaled by t / 10, held to 0..1.
float LevelDistance(int level, float t);

#endif
