// batterai.h: cBatterAI, the batter's AI: how and when the batter swings. The class name is ours,
// read from EA's file name batterai.cpp (its asserts' __FILE__); this header's own path is not in
// the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef BATTERAI_H
#define BATTERAI_H

#include "common/ai/batter/batteraicpu.h"
#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cScene;
class cPlayer;
class cAIManager;

// One angle and speed sample used in the swing speed curve.
struct cBatterAngleSpeed {
    float mAngle;
    float mSpeed;
};

// A member of cBatterAI at 0x8 (0xD8 bytes, up to mUnkE0), set up by Reset: nine entries,
// each with two ints and a box given by two corners, looked up by a key from 2 to 10. In progress:
// the name is ours; what the entries stand for is not yet read.
class cBatterAIUnk8 {
public:
    // Nine entries each, looked up by a key from 2 to 10 (entry key - 2).
    int mUnk0[9];       // 0x00 Reset sets each to -1
    int mUnk24[9];      // 0x24 Reset sets the values 0 to 8 in a fixed order
    COORD2 mUnk48[9];   // 0x48 one corner of each entry's box
    COORD2 mUnk90[9];   // 0x90 the opposite corner

    void Reset();
    int Unk801D7998(COORD2 point);
    int Unk801D7A3C(int key);
    void Unk801D7A5C(int key, COORD2 a, COORD2 b);
    void Unk801D7A88(int key, COORD2* a, COORD2* b);
    void Unk801D7AB4(int key, int value);
    void Unk801D7AC4(cScene* scene);

    void SetUnk24(int i, int value) {
        mUnk24[i] = value;
    }
};

// Two points cBatterAI holds three of at 0x29C, each built by fn_8035B3C4; Unk801CEA44 and
// Unk801CEA90 return one of an entry's points. In progress: the name is ours; what they hold is
// not yet read.
struct cBatterAIUnkPoints {
    COORD3 mA;  // 0x00
    COORD3 mB;  // 0x0C
};

// Two ints cBatterAI holds at 0x28C. mB takes the values 0 to 7, which Unk801D0294, Unk801D02E0,
// Unk801D0314 and Unk801D0368 sort into groups for code across the game. In progress: the name is
// ours; what they hold is not yet read.
struct cBatterAIUnkPair {
    int mA;     // 0x0
    int mB;     // 0x4

    void Set(int a, int b) {
        mA = a;
        mB = b;
    }
    void SetB(int b) {
        mB = b;
    }
    int GetA() const;
    int Unk801D0294();
    int Unk801D02E0();
    int Unk801D0314();
    int Unk801D0368();
};

// A member of cBatterAI at 0xE0 (0x40 bytes): its constructor stores the scene, and Unk801D7FD8
// sets its words to 6, 0 and -1. In progress: the name is ours; what its words mean is not yet
// read.
class cBatterAIUnkE0 {
public:
    cScene* mScene;     // 0x00
    int mUnk4;          // 0x04 Unk801D7FD8 sets 6; Unk801D801C sets its argument
    int mUnk8;          // 0x08
    int mUnkC;          // 0x0C
    int mUnk10;         // 0x10
    int mUnk14;         // 0x14
    int mUnk18;         // 0x18
    int mUnk1C;         // 0x1C
    int mUnk20;         // 0x20
    int mUnk24;         // 0x24
    int mUnk28;         // 0x28
    int mUnk2C;         // 0x2C
    int mUnk30;         // 0x30
    int mUnk34;         // 0x34 Unk801D7FCC clears it
    int mUnk38;         // 0x38
    char mPad3C[4];     // 0x3C not yet read

    cBatterAIUnkE0(cScene* scene);
    void Unk801D7FC8();
    void Unk801D7FCC();
    void Unk801D7FD8();
    void Unk801D801C(int value);

    // Keeps the active batter's destination base for the runner watch.
    void Unk801D865C();

    // Records the runner watch's destination and refreshes active runner movement when it advances.
    void RecordRunnerDestination(cPlayer* runner, int base);
    void RefreshRunnerMovement(cPlayer* runner, int force);
    void UpdateBatterRunningFlag(cPlayer* runner);
    bool IsRunnerAdvancingBase(cPlayer* runner);
    int HasNoTargetBase();
};

// The batter's AI, made by the AI manager (0x2E4 bytes, vtable 0x806606E0). It runs the CPU
// batter through mCPU and reads the game's situation from mScene.
class cBatterAI : public cAIBase {
public:
    cAIManager* mAIManager; // 0x004 the AI manager
    cBatterAIUnk8 mUnk8;    // 0x008
    cBatterAIUnkE0 mUnkE0;  // 0x0E0
    char mPad120[4];        // 0x120 a member built by fn_8035B200, layout not yet read
    int mUnk124;            // 0x124 compared with 2
    int mUnk128;            // 0x128 compared with 5 (fn_801C8790, the signature chooser)
    char mPad12C[4];       // 0x12C layout not yet read
    int mUnk130;            // 0x130 selects the batting draw
    char mPad134[8];        // 0x134 layout not yet read
    float mUnk13C;          // 0x13C first component before choosing its sign
    float mUnk140;          // 0x140 second component
    float mUnk144;          // 0x144 a value Unk801C3E28 sorts as at least 1, at most -1 or between
    char mPad148[8];        // 0x148 layout not yet read
    COORD2 mUnk150;         // 0x150 Unk801CB344 clears it
    COORD3 mUnk158;         // 0x158 normal rotated for the swing launch
    char mPad164[4];        // 0x164 layout not yet read
    COORD3 mUnk168;         // 0x168 first point on the normal's axis
    COORD3 mUnk174;         // 0x174 second point on the normal's axis
    float mUnk180;          // 0x180 scene time used for the velocity sample
    char mPad184[0x24];     // 0x184 layout not yet read
    int mUnk1A8;            // 0x1A8 fn_801CD2CC acts on it: 0 to 3, or 4
    char mPad1AC[4];        // 0x1AC layout not yet read
    COORD3 mUnk1B0;         // 0x1B0 reflected and scaled launch vector
    char mPad1BC[0x10];     // 0x1BC layout not yet read
    int mUnk1CC;            // 0x1CC Unk801CE9CC sets 1
    float mUnk1D0;          // 0x1D0 compared with mUnk140
    float mUnk1D4;          // 0x1D4 compared with mUnk140
    float mUnk1D8;          // 0x1D8 adjustment consumed by the launch angle draw
    float mUnk1DC;          // 0x1DC Unk801C8154 tests whether it is above 0
    char mPad1E0[0x14];     // 0x1E0 layout not yet read
    int mUnk1F4;            // 0x1F4 Unk801D0288 sets 1
    char mPad1F8[0xC];      // 0x1F8 layout not yet read
    cScene* mScene;         // 0x204
    int mState;             // 0x208 Init sets 10
    cBatterAICPU mCPU;      // 0x20C
    int mUnk288;            // 0x288 a code the state machine (fn_801C4530) acts on in state 4
    cBatterAIUnkPair mUnk28C; // 0x28C
    float mWaitUntil;       // 0x294 the scene time, in seconds, state 7 waits for; 0 for none
    char mPad298[4];        // 0x298 layout not yet read
    cBatterAIUnkPoints mUnk29C[3]; // 0x29C

    virtual void Update();
    virtual ~cBatterAI();

    void Reset();
    void Init();
    // The AI manager's events, named for the manager function that sends them until the moment
    // each marks is known.
    void OnEvent8017AFA0();
    void OnPitchCountdownStarted();
    void DisableBatterModelPoseInMode3();
    // Returns whether it requested the current batter's transition before the next pitch.
    bool Unk801C3E68();
    void OnEvent8017B4A0(int unused);
    void OnEvent8017B4F8();
    void OnEvent8017B5F4(int flag);
    void OnEvent8017B658(int value);
    void OnBatterRunDecision(int running, int value);
    void OnEvent8017B83C(int unused);
    void SetState(int state);
    bool StartWait(float seconds);
    bool IsBatterKind();
    void Unk801CF1BC();
    void Unk801C2284();
    void Unk801C3330();
    float GetStoredSwingTime();
    void Unk801C33B0(COORD3* a, COORD3* b);
    COORD3 Unk801C342C();
    COORD3 Unk801C34D0();
    float Unk801C34F4();
    float Unk801C36AC();
    int Unk801C3E28();
    void Unk801C4F98();
    void UpdateState6();
    void UpdateState5();
    bool Unk801C8154();
    void Unk801C97AC();
    void Unk801C97F4();
    void Unk801CB324();
    void Unk801CB344();
    // Unread; named for their callers Unk801CB324, Unk801C97AC, Unk801C97F4 and Unk801CEADC.
    void Unk801CB360();
    void Unk801C7F38(float value);
    void Unk801C8014(float value);
    float Unk801C8170();
    float Unk801C8240();
    void Unk801CB8B0(float value);
    float Unk801CEB34();
    float GetSwingTimingOffset(float value);
    // Unread; named for its caller Unk801C5D20.
    COORD3 Unk801C5C70(const COORD3& a, const COORD3& b);
    COORD3 GetBallVelocityAtSwingTime();
    bool IsBatterNearPoint();
    float GetClampedPitchEffectiveness();
    float GetPitchAccuracyAdjustment();
    float GetUpDownVsPitchLocationScore();
    float GetUpDownVsPitchTypeScore();
    bool PickRandomSwingBranch();
    float DrawChoice3SwingAngle();
    float DrawAlternateChoice3SwingAngle();
    float DrawChoice0SwingAngle();
    float DrawAlternateChoice0SwingAngle();
    float DrawChoice2SwingAngle();
    float DrawChoice1SwingAngle();
    float Unk801C8DB0();
    float DrawSwingAngle();
    void DrawStandardSwingLaunch();
    float GetSwingSpeedForAngle(float angle);
    float DrawLaunchAngleAdjustment();
    float GetPitchSpeedSwingFactor();
    void DrawSwingLaunchNarrow();
    void DrawSwingLaunchWide();
    void SetSwingLaunchVelocity(float angle, float variation, float startSpeed, float endSpeed);
    void ChooseAdjustedSwing();
    void GetSwingChooserCoordinates(float* x, float* y);
    float GetOrientedSwingTilt();
    float GetHorizontalPitchTargetAdjustment();
    bool IsAdjustedPitchInRange();
    COORD2 GetAdjustedPitchTarget();
    float Unk801C6FD8();
    float Unk801CF740();
    bool Unk801CF96C(float value, float* result);
    void ApplyBallCrossingOffsets(float first, float second, float third);
    float Unk801C5D20(const COORD3& a, const COORD3& b);
    float Unk801CDA6C();
    float Unk801CDA78();
    void Unk801CE9CC();
    void Unk801CE9D8();
    COORD3 Unk801CEA44(int i);
    COORD3 Unk801CEA90(int i);
    int Unk801CEADC();
    void Unk801D0288();
    int HasNoBatterPad();
    int IsSwingInputActive();
    int ReadSwingModeInput(int* mode, int* latePitch);
    void RotatePoint(COORD3& point, const COORD3& axis, float degrees);
    void UpdateUnk150();
    float ReadBatterUnk8024F20C();
    float ReadBatterUnk8024F048();
    float GetClampedBatterAdjustment();
    float DrawBatterAdjustment();
    bool IsCurrentBatterInAnimationKind();
    bool IsState6AnimationFinished();
    float GetBatterMinX();
    float GetBatterMaxX();
    bool HasNoAction17();
    bool IsOtherBatterKind();
    float SelectUnk6D2C(float value);
    float Unk801C66E8(float);
    float Unk801C6A34(float);
    float Unk801C6BB0(float);

private:
    bool CanSetUpBatter(cPlayer* batter);
    void SetUpBatter(cPlayer* batter);
};

#endif
