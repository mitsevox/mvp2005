// ball.h: the baseball's tuning records and its flight model. The folder is ball.cpp's (EA's path
// string); this header's own path is not in the binary. The tuning records' class and data member
// names are EA's: the type ids and the names each record registers. The flight model's names are
// ours (evidence.tsv).
#ifndef BALL_H
#define BALL_H

#include "gamelib/tunables.h"
#include "common/animation/sceneobject.h"
#include "common/animation/animactor.h"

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
    cBallPose() : mOrientation(gZeroQuat), mPosition(gZeroCoord3), mUnk1C(0) {}
    // Moves the pose to position; mUnk1C becomes 3, as Reset leaves it.
    void SetPosition(const COORD3& position) { mPosition = position; mUnk1C = 3; }

    cQuat mOrientation;  // 0x00
    COORD3 mPosition;    // 0x10
    int mUnk1C;          // 0x1C 0 when built, 3 after Reset
};

// One entry of the flight model's table of 100. In progress: only the first two words are written
// by matched code.
class cBallFlightEntry {
public:
    cBallFlightEntry() : mUnk00(0), mUnk04(-1.0f) {}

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
    // Called right after mUnk40 and mUnk4C are set. Both are empty in this build.
    void OnSetUnk40();
    void OnSetUnk4C();
    // 0 once mUnk70 is set; otherwise sets it when the pose's mUnk1C is 6 or 2, and returns 1.
    int IsRunning();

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
    int mUnk70;                 // 0x70 set by IsRunning, 0 after Reset
    int mUnk74;                 // 0x74
    cBallFlightEntry* mEntries; // 0x78 the owner's table
};

// The data of a cBallFlightUnkRecord. In progress: what the values are is not known; three are set
// to -1 and two vectors to zero when the record's kind is 3.
class cBallFlightUnkData {
public:
    float mUnk00;        // 0x00
    COORD3 mUnk04;       // 0x04
    float mUnk10;        // 0x10
    COORD3 mUnk14;       // 0x14
    float mUnk20;        // 0x20
    int mUnk24;          // 0x24
};

// A kind (0..3) and its data; building it with a kind sets the data that kind uses. In progress:
// what the kinds are is not known.
class cBallFlightUnkRecord {
public:
    cBallFlightUnkRecord() : mKind(0) {}
    cBallFlightUnkRecord(int kind);

    int mKind;                  // 0x00
    cBallFlightUnkData mData;   // 0x04
};

// The flight model's member at 0xAB4: a vector, a float and a record whose kind Reset takes from
// the state at 0xA34. In progress: the meanings are not known.
class cBallFlightUnkAB4 {
public:
    cBallFlightUnkAB4() : mUnk00(gZeroCoord3), mUnk0C(0.0f) {}
    cBallFlightUnkAB4(int kind) : mUnk00(gZeroCoord3), mUnk0C(0.0f), mRecord(kind) {}

    COORD3 mUnk00;                  // 0x00
    float mUnk0C;                   // 0x0C
    cBallFlightUnkRecord mRecord;   // 0x10
};

class cAnimActor;

// The ball's flight model, 0xB04 bytes, which the ball actor points to. mode (nonzero or not)
// picks one of two sets of six floats. In progress: only the members matched code uses are
// declared.
class cBallFlight {
public:
    cBallFlight(cAnimActor* actor, int mode);
    ~cBallFlight();
    // Copies the state at 0xA34 to 0x58, zeroes 0x44..0x54 and rebuilds 0xAB4 with that state's
    // mUnk24 as its kind.
    void Reset();
    // Fills the state at 0xA34: Reset, then the pose, the vectors, mUnk24 and mUnk5C from the
    // arguments (position also goes to mUnk28).
    void SetStart(const COORD3& position, const COORD3& unk34, const COORD3& unk40,
                  const COORD3& unk4C, const cQuat& orientation, int unk24, float unk5C);
    // Clears the three flags at 0xAF8 and sets the one at index, held to 0..2.
    void SelectUnkAF8(int index);
    // 1 while mUnk48 - t is at most mUnk2C and the current state's mUnk70 is clear.
    int IsWithinLimit(float t);

    cAnimActor* mActor;                 // 0x00
    char mPad04[0x24];                  // 0x04 unknown: not read by matched code
    float mUnk28;                       // 0x28 0.5, or 2 with mode
    float mUnk2C;                       // 0x2C 2.5, or 12.25
    float mUnk30;                       // 0x30 3.5, or 13
    float mUnk34;                       // 0x34 0.5, or 2
    float mUnk38;                       // 0x38 2.75, or 6
    float mUnk3C;                       // 0x3C 2.75, or 4
    char mPad40[0x4];                   // 0x40 unknown: not read by matched code
    float mUnk44;                       // 0x44
    float mUnk48;                       // 0x48
    int mUnk4C;                         // 0x4C
    int mUnk50;                         // 0x50
    int mUnk54;                         // 0x54
    cBallState mUnk58;                  // 0x58 Reset copies 0xA34 here
    cBallFlightEntry mEntries[100];     // 0xD4
    cBallState mUnkA34;                 // 0xA34
    int* mUnkAB0;                       // 0xAB0 0 when built; freed by the destructor
    cBallFlightUnkAB4 mUnkAB4;          // 0xAB4
    int mUnkAF0;                        // 0xAF0 1 when built
    char mPadAF4[0x4];                  // 0xAF4 unknown: not read by matched code
    int mUnkAF8[3];                     // 0xAF8 one of the three is 1 (SelectUnkAF8)
};

// level's distance (400, 800, 1200 or 1600; level is held to 0..3) scaled by t / 10, held to 0..1.
float LevelDistance(int level, float t);

// The ball in play: the actor at the scene's +0x6CC (constructor 0x80187190, which builds the
// cAnimActor base first). The name is ours. In progress: only what the linear chooser reads is
// declared.
class cBallActor : public cAnimActor {
public:
    // kind goes to the cAnimActor base and is kept at +0x44C; a nonzero mode also allocates 120
    // 0x20-byte objects at +0xBFC and is passed on as the flight model's mode.
    cBallActor(int kind, int mode);

    // True when +0x4E8 is above the scene's frame count scaled by a constant (0x80188EF4).
    bool Unk80188EF4();
    // Unknown (0x8018959C); returns a point from a float. The linear chooser reads its y.
    COORD3 Unk8018959C(float);
    // Unknown (0x80189618); returns a vector from a float. The linear chooser takes its length.
    COORD3 Unk80189618(float);
    // Unknown (0x8018A214).
    float Unk8018A214();
    // Unknown (0x8018AD2C); reads +0x38C, +0x390, +0x4C4 and the scene's mode.
    bool Unk8018AD2C();
    // Bit 22 of +0x4A4 (0x8018B648).
    bool Unk8018B648();

    char mPad360[0x2C];     // 0x360 unknown: not read by matched code
    int mUnk38C;            // 0x38C unknown use: the linear chooser compares it with 1
};

#endif
