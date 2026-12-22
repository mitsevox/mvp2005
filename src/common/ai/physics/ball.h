// ball.h: the baseball's tuning records and its flight model. The folder is ball.cpp's (EA's path
// string); this header's own path is not in the binary. The tuning records' class and data member
// names are EA's: the type ids and the names each record registers. The flight model's names are
// ours (evidence.tsv).
#ifndef BALL_H
#define BALL_H

#include "gamelib/corelib/libnode.h"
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

class cBallFlight;
class cPlayer;
class cTPScene;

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

// One event in the flight model's table of 100. The event retains its pose state and position.
class cBallFlightEntry {
public:
    // Flight events preserve the pose position and state for later queries.
    cBallFlightEntry(const cBallPose& pose, int kind, float time)
        : mKind(kind), mTime(time), mPosition(pose.mPosition), mPoseKind(pose.mUnk1C) {}
    cBallFlightEntry() : mKind(0), mTime(-1.0f) {}

    int GetPoseKind() const { return mPoseKind; }

    int mKind;           // 0x00
    float mTime;         // 0x04
    COORD3 mPosition;    // 0x08 position at the event
    int mPoseKind;       // 0x14 pose state at the event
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
    const cBallFlightEntry* FindNextEvent(float time);
    float FindNextEventTime(float time, int kind);
    const cBallFlightEntry* FindPreviousEvent(float time);
    float FindPreviousEventTime(float time, int kind);
    int Unk80193AB0();
    void Unk8019427C();
    void InsertEvent(const cBallFlightEntry& event);
    void RecordPoseEvent(const cBallPose& pose, int kind, float time);
    int AdvancePredictionStep();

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
    int mEventCount;            // 0x74 number of entries in use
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
    // Selects the state of the nearer sampled pose.
    int GetPoseState(float time);
    // Sets up flight state and sample storage for the scene.
    void InitSceneFlight();
    // Fills the state at 0xA34: Reset, then the pose, the vectors, mUnk24 and mUnk5C from the
    // arguments (position also goes to mUnk28).
    void SetStart(const COORD3& position, const COORD3& unk34, const COORD3& unk40,
                  const COORD3& unk4C, const cQuat& orientation, int unk24, float unk5C);
    // Event lookups use the current prediction's state.
    const cBallFlightEntry* FindNextEvent(float time) { return mUnk58.FindNextEvent(time); }
    float FindNextEventTime(float time, int kind) { return mUnk58.FindNextEventTime(time, kind); }
    const cBallFlightEntry* FindPreviousEvent(float time) { return mUnk58.FindPreviousEvent(time); }
    // Clears the three flags at 0xAF8 and sets the one at index, held to 0..2.
    void SelectUnkAF8(int index);
    // 1 while mUnk48 - t is at most mUnk2C and the current state's mUnk70 is clear.
    int IsWithinLimit(float t);
    int FindPlaneCrossing(const cPlane& plane, COORD3& position, float& time);
    bool Unk80195E60(const cBallFlightUnkAB4& record);
    float GetUnk80195EE0();
    void Unk80195F50(float time);
    cBallFlightUnkAB4 Unk8019601C(float time);
    void Unk801965CC(const COORD3& point, int mode, float start, float end, float limit);
    int FindSampleIndex(float time, float* blend);
    float GetSamplePair(cBallPose& from, cBallPose& to, float time);
    COORD3 SamplePosition(float time);
    COORD3 SampleVelocity(float time);

    cAnimActor* mActor;                 // 0x00
    char mPad04[0x24];                  // 0x04 unknown: not read by matched code
    float mUnk28;                       // 0x28 0.5, or 2 with mode
    float mUnk2C;                       // 0x2C 2.5, or 12.25
    float mUnk30;                       // 0x30 3.5, or 13
    float mUnk34;                       // 0x34 0.5, or 2
    float mUnk38;                       // 0x38 2.75, or 6
    float mUnk3C;                       // 0x3C 2.75, or 4
    int mSampleCapacity;                 // 0x40 number of positions in the sample buffer
    float mUnk44;                       // 0x44
    float mUnk48;                       // 0x48
    int mUnk4C;                         // 0x4C
    int mUnk50;                         // 0x50
    int mUnk54;                         // 0x54
    cBallState mUnk58;                  // 0x58 Reset copies 0xA34 here
    cBallFlightEntry mEntries[100];     // 0xD4
    cBallState mUnkA34;                 // 0xA34
    cBallPose* mUnkAB0;                 // 0xAB0 sampled poses, freed by the destructor
    cBallFlightUnkAB4 mUnkAB4;          // 0xAB4
    int mUnkAF0;                        // 0xAF0 1 when built
    char mPadAF4[0x4];                  // 0xAF4 unknown: not read by matched code
    int mUnkAF8[3];                     // 0xAF8 one of the three is 1 (SelectUnkAF8)
};

// level's distance (400, 800, 1200 or 1600; level is held to 0..3) scaled by t / 10, held to 0..1.
float LevelDistance(int level, float t);
bool Unk8018AA44(int pitch);
bool Unk8018AA98(int pitch);

// One sample in the ball's playback track. In progress: the second vector's role is unknown.
struct cBallPlaybackSample {
    float mTime;          // 0x00
    COORD3 mPosition;     // 0x04
    COORD3 mUnk10;        // 0x10
    int mFlag;            // 0x1C
    int mMode;            // 0x20
};

// One stored step of the ball's prediction. In progress: only its first scalar is used here.
struct cBallTrackEntry {
    float mUnk00;         // 0x00 used with the actor's +0x418 scalar
    char mPad04[0x1C];   // 0x04 unmodeled fields, including the quaternion at +0x10
};

// What the ball is on. The ball has other states that are not named yet.
enum eBallPlay {
    kPlayHit = 1,
    kPlayPitch = 2,
    kPlayThrow = 3
};

// The ball in play: the actor at the scene's +0x6CC (constructor 0x80187190, which builds the
// cAnimActor base first). The name is ours. In progress: only the fields accessed by the current
// declarations and implementations are identified.
class cBallActor : public cAnimActor, public cLibNodeUser {
public:
    // The scene is retained at +0x44C. A nonzero mode also allocates 120 0x20-byte objects
    // at +0xBFC and is passed on as the flight model's mode.
    cBallActor(cTPScene* scene, int mode);
    virtual ~cBallActor();
    virtual void ClientSlot5();
    virtual int SavePose(unsigned int** stream);
    virtual void ClearTrack(int track);
    virtual void SetModelNoPose(int noPose);
    // Called by the player who has it in their hand while they are drawn.
    virtual void Draw(cPlayer* player);

    // Puts the ball back to how it starts a game, in nobody's hands.
    void Init();
    // True when +0x4E8 is above the scene's frame count scaled by a constant (0x80188EF4).
    bool Unk80188EF4();
    // Position after a time offset, or the held ball's current position.
    COORD3 Unk8018959C(float);
    // Velocity after a time offset, or zero while the ball is held.
    COORD3 Unk80189618(float);
    // Remaining time in the flight model, held at zero.
    float Unk8018A214();
    void ResetPrediction();
    void Unk8018A8C4(const COORD3& point, int mode, float start, float end, float limit);
    // Checks the ball state and the scene mode.
    bool Unk8018AD2C();
    // Bit 22 of +0x4A4 (0x8018B648).
    bool Unk8018B648();
    void SetUnk4B0(float value);
    int GetUnk4B4();
    void SetUnk4B4(int value);
    void SetUnk4B8(int enabled, float x, float y, float z);
    bool HasPitcherRatingKind();
    COORD3 GetUnkC04();
    void SetUnk4E8(float seconds);
    void SetFlag4A4_1000000(int value) { mFlagBits.mFlag4A4_1000000 = value; }
    bool Unk8018AD20();
    void GetLaunchParameters(float& azimuth, float& elevation, float& speed);
    // How fast the pitch is, in miles an hour.
    float GetPitchSpeed() const { return mUnk3F8 * (1.0f / 17.6f); }
    // The saved state of the ball's pose: rolling, thrown and so on.
    int GetPoseState() const { return mPoseState; }
    int GetUnk38C() const { return mUnk38C; }

    // The home run showdown's marks on a ball.
    int IsMoneyBall() const { return mFlagBits.mMoneyBall; }
    void SetMoneyBall(int moneyBall) { mFlagBits.mMoneyBall = moneyBall; }
    int IsMeasured() const { return mFlagBits.mMeasured; }
    void SetMeasured(int measured) { mFlagBits.mMeasured = measured; }
    // The time along the current prediction, in seconds.
    float GetFlightTime() { return mFlightTime; }

    float GetFirstEvent3Time();
    float GetFirstEvent6Time();
    float GetFirstEvent11Time();
    float GetFirstEvent10Time();
    float Unk8018CB68();
    float Unk8018CBA4();
    float GetRemainingEvent6Time();
    float GetRemainingEvent7Time();
    float GetRemainingEvent8Time();
    float GetRemainingEvent9Time();
    const cBallFlightEntry* FindNextEvent(float time);
    float FindNextEventTime(float time, int kind);
    const cBallFlightEntry* FindPreviousEvent(float time);
    int GetZoneIndex(int flip, const COORD2* point);
    bool HasUnkZoneKind();
    int IsLineupPlayerInRange(int index, const COORD3* position, float radius);
    float GetFirstSelectedEventTime(int* kind);
    int GetPoseStateAtOffset(float time);
    bool ShouldUpdateBall();
    void UpdatePrimaryBallEvents();
    // Event handlers called by UpdatePrimaryBallEvents.
    void Unk8018ED00();
    void Unk8018EB14();
    void CheckFlightDeflection();
    int TryDeflection(const COORD3& from, const COORD3& to);
    void LoadSceneTuning();
    void RecordPlaybackSample(const COORD3* position, float time, const COORD3* detail,
                              int mode, int flag);
    int FindPlaybackSamples(float time, int* fromMarked, int* from, int* to,
                            float* markedBlend, float* blend);
    void AttachToPlayer(cPlayer* player);
    float GetUnkTrackTotal();
    virtual void SetPosition(float x, float y, float z);
    virtual void SetPosition(const COORD3& position);
    void SetUnk394(int value);
    float GetUnk41C();
    void ClearUnkBF8();
    void Unk8018D254();
    void Unk8018D894(float seconds, int mode);
    void Unk8018E4CC();
    int Unk8018B654();
    void Unk8018E8C4();
    bool IsHit() const { return mUnk38C == kPlayHit; }
    int GetSurfaceGroup(int kind);
    int FindPlaneCrossing(const cPlane& plane, COORD3& position, float& time);

    cPlayer* mAttachedPlayer; // 0x36C holder, or 0 during free motion
    int mUnk370;            // 0x370 reset when clearing a track
    cPlayer* mUnk374;       // 0x374 who the throw is for, cleared on prediction reset
    cPlayer* mUnk378;       // 0x378 player supplied to the throw, cleared on prediction reset
    float mUnk37C;          // 0x37C cleared on prediction reset
    int mUnk380;            // 0x380 cleared on prediction reset
    float mUnk384;          // 0x384 cleared with the pending player
    int mPoseState;         // 0x388 saved pose state of the actor
    int mUnk38C;            // 0x38C what the ball is on (eBallPlay)
    int mUnk390;            // 0x390 previous value of mUnk38C
    int mUnk394;            // 0x394 supplied by the pitcher AI
    char mPad398[0x20];     // 0x398 layout unknown
    COORD2 mZonePoint;      // 0x3B8 default point for zone queries
    char mPad3C0[0x10];     // 0x3C0 layout unknown
    COORD3 mUnk3D0;         // 0x3D0 where the fielders look during a throw
    COORD3 mUnk3DC;         // 0x3DC the commentary takes the distance from here to mUnk3D0
    float mUnk3E8;          // 0x3E8 divisor for the batter's pitch-speed calculation
    char mPad3EC[4];        // 0x3EC layout unknown
    float mUnk3F0;          // 0x3F0 a later time along the prediction
    float mFlightTime;      // 0x3F4 time along the current prediction
    float mUnk3F8;          // 0x3F8 cleared with the flight time
    float mLaunchAzimuth;   // 0x3FC launch direction in the horizontal plane
    float mLaunchElevation; // 0x400 launch angle above the horizontal plane
    float mLaunchSpeed;     // 0x404 launch speed
    char mPad408[0xC];      // 0x408 layout unknown
    float mUnk414;          // 0x414 above 0 before a fielder is sent out to relay the ball
    float mUnk418;          // 0x418 added to the final entry's scalar
    float mUnk41C;          // 0x41C read by ball, batter, and animation code
    char mPad420[0x18];     // 0x420 layout unknown
    float mUnk438;          // 0x438 scale used for the horizontal batting adjustment
    float mUnk43C;          // 0x43C the same for the height of the pitch
    char mPad440[8];        // 0x440 layout unknown
    cBallFlight* mFlight;   // 0x448 the actor's flight model
    cTPScene* mScene;       // 0x44C the containing scene
    char mPad450[0x54];     // 0x450 layout unknown
    union {
        unsigned int mFlags; // 0x4A4 packed state flags
        struct {
            unsigned int : 4;
            unsigned int mMoneyBall : 1; // the pitch counts twice in the home run showdown
            unsigned int mMeasured : 1;  // a hit ball whose distance is not counted yet
            unsigned int mHomeRunCounted : 1;
            unsigned int mFlag4A4_1000000 : 1;
            unsigned int mFlag4A4_800000 : 1;
            unsigned int : 23;
        } mFlagBits;
    };
    char mPad4A8[0x8];     // 0x4A8 layout unknown
    float mUnk4B0;          // 0x4B0 supplied by the pitcher AI
    int mUnk4B4;            // 0x4B4 separately stored integer setting
    COORD3 mUnk4B8;        // 0x4B8 components supplied with state flag 23
    int mUnk4C4;            // 0x4C4 checked against 1 in scene mode 0
    char mPad4C8[0xC];      // 0x4C8 layout unknown
    cPlayer* mUnk4D4;      // 0x4D4 player retained while a change is pending
    char mPad4D8[4];        // 0x4D8 layout unknown
    int mHitDistance;       // 0x4DC feet from home plate once the ball is hit, 0 before that
    int mUnk4E0;            // 0x4E0 cleared on prediction reset
    char mPad4E4[4];        // 0x4E4 layout unknown
    float mUnk4E8;          // 0x4E8 threshold in scene seconds
    char mPad4EC[0x4];      // 0x4EC layout unknown
    cBallPlaybackSample mPlaybackSamples[50]; // 0x4F0 samples indexed by mUnkBF8
    int mUnkBF8;            // 0xBF8 cleared by the reset path
    cBallTrackEntry* mBallTrack; // 0xBFC array of 120 prediction entries, or 0
    char mPadC00[4];        // 0xC00 layout unknown
    COORD3 mUnkC04;         // 0xC04 stored vector
    char mPadC10[0x10];     // 0xC10 unknown through the end of the retail allocation
};

#endif
