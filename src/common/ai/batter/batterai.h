// batterai.h: cBatterAI, the batter's AI: how and when the batter swings. The class name is ours,
// read from EA's file name batterai.cpp (its asserts' __FILE__); this header's own path is not in
// the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef BATTERAI_H
#define BATTERAI_H

#include "common/ai/batter/batteraicpu.h"
#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cPickoffThrowEvent;
class cScene;
class cPlayer;
class cPlayerAction;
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

// A member of cBatterAI at 0xE0 (0x3C bytes): its constructor stores the scene, and Unk801D7FD8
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

// A plane kept in cSwingRecord: the points p with mNormal . p + mDistance == 0. The name is ours.
struct cSwingPlane {
    COORD3 mNormal;     // 0x0
    float mDistance;    // 0xC
};

// One of the three samples of the swing path kept in cSwingRecord. In progress: the name is ours.
struct cSwingSample {
    cSwingPlane mPlane; // 0x00
    COORD3 mUnk10;      // 0x10
    COORD3 mUnk1C;      // 0x1C
    COORD3 mUnk28;      // 0x28
};

// The values the last swing was worked out from. The batter AI fills it in as it judges the swing,
// and DrawSwingRecordText shows three of them on screen. In progress: the name is ours, and the
// pads say what is not yet read.
class cSwingRecord {
public:
    float mContactFactors[6];   // 0x000 cBatterAI's mContactFactors
    float mWeightedFactors[6];  // 0x018 each factor times its weight
    float mFactorMods[6];       // 0x030 the scale each factor's range gives
    float mPitchAttribs[3];     // 0x048 in the order of cBatterTunable's PitchAttribs
    char mPad54[0xC];           // 0x054
    float mContactQuality;      // 0x060
    float mUnk64;               // 0x064 the contact quality before its last changes
    float mUnk68;               // 0x068
    float mUnk6C;               // 0x06C
    float mUnk70;               // 0x070
    float mUnk74;               // 0x074
    float mUnk78;               // 0x078 the left/right input
    float mUnk7C;               // 0x07C the up/down input
    int mPitchType;             // 0x080
    COORD2 mPitchTarget;        // 0x084
    float mTimingError;         // 0x08C seconds
    float mTimingShare;         // 0x090 the error as a share of the timing window
    float mTimingWindowLow;     // 0x094
    float mTimingWindowHigh;    // 0x098
    float mTimingWindow;        // 0x09C
    float mUnkA0;               // 0x0A0
    float mSwingTime;           // 0x0A4
    COORD3 mUnkA8;              // 0x0A8
    COORD3 mUnkB4;              // 0x0B4
    COORD3 mUnkC0;              // 0x0C0
    COORD3 mUnkCC;              // 0x0CC
    cSwingPlane mUnkD8;         // 0x0D8
    COORD3 mUnkE8;              // 0x0E8
    COORD3 mUnkF4;              // 0x0F4
    COORD3 mUnk100;             // 0x100
    cSwingPlane mUnk10C;        // 0x10C
    COORD3 mUnk11C;             // 0x11C
    COORD3 mUnk128;             // 0x128
    char mPad134[0xF0];         // 0x134
    struct {
        float mTime;            // 0x00 scene time the swing replay view goes to
        char mPad4[0x28];       // 0x04
    } mReplays[3];              // 0x224
    int mSwingChoice;           // 0x2A8 cBatterAI's mUnk130
    float mUnk2AC[4];           // 0x2AC
    float mUnk2BC[4];           // 0x2BC
    float mUnk2CC;              // 0x2CC
    float mUnk2D0;              // 0x2D0
    float mUnk2D4;              // 0x2D4
    float mUnk2D8;              // 0x2D8
    float mUnk2DC;              // 0x2DC
    cSwingSample mSamples[3];   // 0x2E0
    int mBestSample;            // 0x37C
    float mLaunchDirection;     // 0x380 degrees
    float mLaunchElevation;     // 0x384 degrees
    float mUnk388;              // 0x388
    float mLaunchSpeed;         // 0x38C
    float mPitchTypeUpDown;     // 0x390
    float mPitchLocationUpDown; // 0x394
    float mDesiredUpDown;       // 0x398
    float mUnk39C;              // 0x39C
    float mUnk3A0;              // 0x3A0
    float mPitchTypeAngle;      // 0x3A4 degrees; mPitchTypeUpDown before its limits
    COORD3 mContactNormal;      // 0x3A8
    COORD3 mUnk3B4;             // 0x3B4
    char mPad3C0[4];            // 0x3C0

    // Clears the record before a new pitch.
    void Reset() {
        for (int i = 0; i < 6; i++) {
            mContactFactors[i] = 0.0f;
            mWeightedFactors[i] = 0.0f;
            mFactorMods[i] = 0.0f;
        }
        for (int i = 0; i < 3; i++)
            mPitchAttribs[i] = 0.0f;
        mPitchType = 0;
        mPitchTarget = gZeroCoord2;
        mSwingTime = 0.0f;
        mUnk68 = 0.0f;
        mUnk6C = 0.0f;
        mUnk70 = 0.0f;
        mUnk74 = 0.0f;
        mContactQuality = 0.0f;
        mUnk64 = 0.0f;
        mUnk78 = 0.0f;
        mUnk7C = 0.0f;
        mTimingError = 0.0f;
        mTimingShare = 0.0f;
        mTimingWindowLow = 0.0f;
        mTimingWindowHigh = 0.0f;
        mTimingWindow = 0.0f;
        mUnkE8 = gZeroCoord3;
        mUnkF4 = gZeroCoord3;
        mUnk100 = gZeroCoord3;
        mUnkA0 = 0.0f;
        mUnk2CC = 0.0f;
        mUnk2D0 = 0.0f;
        mUnk2D4 = 0.0f;
        mUnk2D8 = 0.0f;
        mUnk2DC = 0.0f;
        mPitchTypeUpDown = 0.0f;
        mPitchLocationUpDown = 0.0f;
        mDesiredUpDown = 0.0f;
        mUnk39C = 0.0f;
        mUnk3A0 = 0.0f;
        mPitchTypeAngle = 0.0f;
        mUnkA8 = gZeroCoord3;
        mUnkB4 = gZeroCoord3;
        mUnkC0 = gZeroCoord3;
        mUnkCC = gZeroCoord3;
        mUnkD8.mNormal = gZeroCoord3;
        mUnkD8.mDistance = 0.0f;
        mContactNormal = gZeroCoord3;
        for (int i = 0; i < 4; i++) {
            mUnk2AC[i] = 0.0f;
            mUnk2BC[i] = 0.0f;
        }
        for (int i = 0; i < 3; i++) {
            mSamples[i].mPlane.mDistance = 0.0f;
            mSamples[i].mPlane.mNormal = gZeroCoord3;
            mSamples[i].mUnk10 = gZeroCoord3;
            mSamples[i].mUnk1C = gZeroCoord3;
            mSamples[i].mUnk28 = gZeroCoord3;
        }
        mBestSample = 0;
        mLaunchDirection = 0.0f;
        mLaunchElevation = 0.0f;
        mUnk388 = 0.0f;
        mLaunchSpeed = 0.0f;
        mUnk3B4 = gZeroCoord3;
    }
};

extern cSwingRecord gSwingRecord;

// The batter's AI, made by the AI manager (0x2E4 bytes, vtable 0x806606E0). It runs the CPU
// batter through mCPU and reads the game's situation from mScene.
class cBatterAI : public cAIBase {
public:
    cAIManager* mAIManager; // 0x004 the AI manager
    cBatterAIUnk8 mUnk8;    // 0x008
    cBatterAIUnkE0 mUnkE0;  // 0x0E0
    cBatterTunable* mTunable; // 0x11C the batter's tuning record
    char mPad120[4];        // 0x120 a member built by fn_8035B200, layout not yet read
    int mUnk124;            // 0x124 compared with 2
    int mUnk128;            // 0x128 5 for a bunt; the signature chooser reads it too
    char mPad12C[4];       // 0x12C layout not yet read
    int mUnk130;            // 0x130 selects the batting draw
    char mPad134[8];        // 0x134 layout not yet read
    float mUnk13C;          // 0x13C first component before choosing its sign
    float mUnk140;          // 0x140 second component
    float mTimingShare;     // 0x144 mTimingError as a share of the timing window, -1 to 1
    float mTimingError;     // 0x148 how early (above 0) or late the swing is, in seconds
    char mPad14C[4];        // 0x14C layout not yet read
    COORD2 mUnk150;         // 0x150 Unk801CB344 clears it
    COORD3 mUnk158;         // 0x158 normal rotated for the swing launch
    char mPad164[4];        // 0x164 layout not yet read
    COORD3 mUnk168;         // 0x168 first point on the normal's axis
    COORD3 mUnk174;         // 0x174 second point on the normal's axis
    float mUnk180;          // 0x180 scene time used for the velocity sample
    char mPad184[0x24];     // 0x184 layout not yet read
    int mUnk1A8;            // 0x1A8 fn_801CD2CC acts on it: 0 to 3, or 4
    int mHitBall;           // 0x1AC fn_801C8790 sets 1 when the swing hits the ball
    COORD3 mUnk1B0;         // 0x1B0 reflected and scaled launch vector
    char mPad1BC[0xC];      // 0x1BC layout not yet read
    int mUnk1C8;            // 0x1C8 OnSwingMissed sets 1
    int mUnk1CC;            // 0x1CC Unk801CE9CC sets 1
    float mPitchTypeUpDown; // 0x1D0 the up/down input the pitch type asks for
    float mPitchLocationUpDown; // 0x1D4 the up/down input the pitch location asks for
    float mDesiredUpDown;   // 0x1D8 the two weighed together, consumed by the launch angle draw
    float mContactFactors[6]; // 0x1DC in the order of cBatterTunable's ContactQualityFactors
    int mUnk1F4;            // 0x1F4 Unk801D0288 sets 1
    char mPad1F8[4];        // 0x1F8 layout not yet read
    float mPitchContact;    // 0x1FC the batter's ability against this pitch, the ContactAttr4Pitch
                            //       factor
    char mPad200[4];        // 0x200 layout not yet read
    cScene* mScene;         // 0x204
    int mState;             // 0x208 Init sets 10
    cBatterAICPU mCPU;      // 0x20C
    int mUnk288;            // 0x288 a code the state machine (fn_801C4530) acts on in state 4
    cBatterAIUnkPair mUnk28C; // 0x28C
    float mWaitUntil;       // 0x294 the scene time, in seconds, state 7 waits for; 0 for none
    char mPad298[4];        // 0x298 layout not yet read
    cBatterAIUnkPoints mUnk29C[3]; // 0x29C

    virtual void EnterGame();
    cBatterAI(cAIManager* manager, cScene* scene);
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
    void OnPickoffThrow(const cPickoffThrowEvent* event);
    void OnEvent8017B4F8();
    void OnEvent8017B5F4(int flag);
    void OnEvent8017B658(int value);
    void OnBatterRunDecision(int running, int value);
    void SetUpCurrentBatter();
    void OnPitchReleased(const COORD3& position);
    void OnPitchBounce();
    bool IsPitchOver();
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
    float GetSwingReplayTime(int i);
    void DrawSwingRecordText();
    void Unk801C4F98();
    void UpdateState6();
    void UpdateState5();
    bool IsTimingInWindow();
    float DrawBuntDirection();
    float DrawBuntElevation(float quality);
    float DrawBuntSpeed(float quality);
    COORD3 GetLaunchVelocity(float elevation, float direction, float speed);
    void HitBunt();
    void HitSwing();
    void Unk801CB324();
    void Unk801CB344();
    // Unread; named for their callers Unk801CB324, HitBunt, HitSwing and Unk801CEADC.
    void Unk801CB360();
    void LaunchBunt(float value);
    void LaunchSwing(float value);
    float GetBuntQuality();
    float GetSwingQuality();
    void Unk801CB8B0(float value);
    float Unk801CEB34();
    float GetSwingTimingOffset(float value);
    // Unread; named for its caller Unk801C5D20.
    COORD3 Unk801C5C70(const COORD3& a, const COORD3& b);
    COORD3 GetBallVelocityAtSwingTime();
    bool IsBatterNearPoint();
    float GetClampedPitchEffectiveness();
    float GetClampedPitchScore();
    void UpdatePitchContact();
    void UpdateContactFactors();
    void UpdateDesiredUpDown();
    float GetTimingScore();
    float GetHotColdZoneScore();
    float GetLeftRightIntentScore();
    float GetPitchTypeUpDown();
    float GetPitchLocationUpDown();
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
    void UpdateSwingDirection();
    void ReadSwingDirection(float* x, float* y);
    void GetTimingWindows(float* low, float* high, float* inaccurate);
    float GetTimingWindow();
    bool Unk801CF96C(float value, float* result);
    void ApplyBallCrossingOffsets(float first, float second, float third);
    void GetSwingEventTimes(cPlayer* batter, float* first, float* second, float* third,
                            float* fourth, float* fifth);
    float Unk801C5D20(const COORD3& a, const COORD3& b);
    float Unk801CDA6C();
    float Unk801CDA78();
    void OnSwingMissed();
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
    float GetBuntAbility();
    float DrawBatterAdjustment();
    bool IsCurrentBatterInAnimationKind();
    bool IsState6AnimationFinished();
    float GetBatterMinX();
    float GetBatterMaxX();
    bool HasNoAction17();
    bool IsOtherBatterKind();
    float SelectUnk6D2C(float value);
    float Unk801C5D74();
    float Unk801C72FC(float quality, float elevation, float direction);
    float Unk801C66E8(float);
    float Unk801C6A34(float);
    float Unk801C6BB0(float);

private:
    bool CanSetUpBatter(cPlayer* batter);

public:
    void SetUpBatter(cPlayer* batter);
};

#endif
