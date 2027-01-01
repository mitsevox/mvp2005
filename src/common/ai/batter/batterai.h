// batterai.h: cBatterAI, the batter's AI: how and when the batter swings. The class name is ours,
// read from EA's file name batterai.cpp (its asserts' __FILE__); this header's own path is not in
// the binary.
// In progress: only the members matched code reads are declared; the pads say what is unknown.
#ifndef BATTERAI_H
#define BATTERAI_H

#include "common/ai/batter/batteraicpu.h"
#include "common/ai/general/aibase.h"
#include "common/ai/general/fieldpoints.h"
#include "gamelib/corelib/geometry.h"
#include "realcore/realmath.h"

class cPickoffThrowEvent;
class cTPScene;
class cPlayer;
class cPlayerAction;
class cAIManager;

// One angle and speed sample used in the swing speed curve.
struct cBatterAngleSpeed {
    float mAngle;
    float mSpeed;
};

// The batter's nine hot and cold zones, a member of cBatterAI at 0x8. They are a three by three
// grid over the strike zone, and every function takes a zone's key, 2 to 10 (entry key - 2). The
// names are ours.
class cHotColdZones {
public:
    int mRatings[9];         // 0x00 how well the batter hits in each zone, or -1 after Reset
    int mUnk24[9];           // 0x24 Reset sets the values 0 to 8 in a fixed order
    COORD2 mTopLefts[9];     // 0x48 each zone's corner with the lowest x and the highest y
    COORD2 mBottomRights[9]; // 0x90 the opposite corner

    cHotColdZones() { Reset(); }
    void Reset();
    int FindZone(COORD2 point);
    int GetRating(int key);
    void SetZoneBox(int key, COORD2 bottomRight, COORD2 topLeft);
    void GetZoneBox(int key, COORD2* bottomRight, COORD2* topLeft);
    void SetRating(int key, int value);
    void SetUpZones(cTPScene* scene);

    void SetZoneKey(int i, int value) {
        mUnk24[i] = value;
    }
};

// One of the three places in the box the batter can stand: farther from the plate than usual, the
// usual one, and nearer. cBatterAI keeps three at 0x29C. The names are ours.
struct cBatterBoxPlace {
    COORD3 mUsual;    // 0x00 where SetUpBoxPoints works it out to be
    COORD3 mAdjusted; // 0x0C the same, moved by SetBoxPositions to suit the batter's animation

    cBatterBoxPlace() {
        Clear();
    }
    void Clear() {
        mUsual = gZeroCoord3;
        mAdjusted = gZeroCoord3;
    }
};

// What a batter can offer at a pitch.
enum {
    OFFER_NONE,
    OFFER_SWING,
    OFFER_CHECKED_TOO_LATE,
    OFFER_CHECKED,
    OFFER_BUNT,
    OFFER_BUNT_PULLED_BACK,
    OFFER_BUNT_PULLED_BACK_TOO_LATE,
    OFFER_BUNT_OFF_SWING
};

// What the batter has offered at this pitch, for the rest of the game to ask about: the umpire's
// call, the runners, the catcher and the commentary. The names are ours.
struct cBatterOffer {
    int mOpen;  // 0x0 1 from the windup until the pitch is over
    int mKind;  // 0x4

    cBatterOffer() {
        Clear();
    }
    void Clear() {
        mOpen = 0;
        mKind = OFFER_NONE;
    }
    void Set(int open, int kind) {
        mOpen = open;
        mKind = kind;
    }
    void SetKind(int kind) {
        mKind = kind;
    }
    // Only while the offer is open.
    void ChangeKind(int kind) {
        if (mOpen)
            mKind = kind;
    }
    int IsOpen() const;
    int GetKind() const;
    int CountsAsSwing();
    int IsBunt();
    int GetStyle();
    int IsCheckedSwing();
};

// What the at bat came to, a member of cBatterAI at 0xE0. It watches the runners once the ball is
// in play, and sends the scorekeeper the result. The names are ours.
class cAtBatOutcome {
public:
    cTPScene* mScene;     // 0x00
    int mPlayEndCode;     // 0x04 how the play ended: 0 for a home run, 1 for a ground rule double,
                          //      6 until it has
    int mSacrificeBunt;   // 0x08 1 for a bunt with a runner on and fewer than two out
    int mSacrificeFly;    // 0x0C 1 for a deep fly ball caught with a runner on third
    int mCaught;          // 0x10 1 for any other ball caught in the air
    int mRunnerRemoved;   // 0x14 1 once a runner has been put out
    int mRunnerPutOut;    // 0x18 1 once a runner other than the batter has been put out
    int mMisplayed;       // 0x1C 1 once a fielder has misplayed the ball
    int mMisplayBase;     // 0x20 the base the batter was given by the misplay
    int mLastTryBase;     // 0x24 the last base the batter could try for on the hit itself
    int mLastSafeBase;    // 0x28 the last base the batter was sure of on the hit itself
    int mBatterTarget;    // 0x2C the base the batter was going to when the watch began
    int mBaseReached;     // 0x30 the base the batter has reached
    int mMissedOuts;      // 0x34 outs the misplays of this half inning have cost
    int mReachedOnMisplay; // 0x38 1 when the batter is on base only because of a misplay

    cAtBatOutcome(cTPScene* scene);
    void Init();
    void SetUpHalfInning();
    void Reset();
    void EndPlay(int code);

    // Keeps the active batter's destination base for the runner watch.
    void RecordBatterTarget();

    // Records the runner watch's destination and refreshes active runner movement when it advances.
    void RecordRunnerDestination(cPlayer* runner, int base);
    void RefreshRunnerMovement(cPlayer* runner, int force);
    void UpdateBatterRunningFlag(cPlayer* runner);
    bool IsRunnerAdvancingBase(cPlayer* runner);
    int IsAnyRunnerAdvancing();
    int HasNoTargetBase();
    void SendAtBatResult();
    int GetAtBatResult();

    // Whether a fielder's mistake, on this ball or before it, is why the batter is on base.
    int IsMisplay() { return mMisplayed || HasReachedOnMisplay(); }
    int HasReachedOnMisplay() { return mReachedOnMisplay; }
};

// One of the three samples of the swing path kept in cSwingRecord. In progress: the name is ours.
struct cSwingSample {
    cPlane mPlane;      // 0x00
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
    cPlane mUnkD8;              // 0x0D8
    COORD3 mUnkE8;              // 0x0E8
    COORD3 mUnkF4;              // 0x0F4
    COORD3 mUnk100;             // 0x100
    cPlane mUnk10C;             // 0x10C
    COORD3 mUnk11C;             // 0x11C
    COORD3 mUnk128;             // 0x128
    char mPad134[0xF0];         // 0x134
    struct {
        float mTime;            // 0x00 scene time the swing replay view goes to
        char mPad4[0x28];       // 0x04
    } mReplays[3];              // 0x224
    int mSwingChoice;           // 0x2A8 cBatterAI's mSwing.mChoice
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
    COORD3 mLaunchSpin;         // 0x3B4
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
        mLaunchSpin = gZeroCoord3;
    }
};

extern cSwingRecord gSwingRecord;

// What the batter is doing with this pitch: the kind of swing, how it was aimed and timed, and what
// it did to the ball. State 0 of the batter AI clears it. The names are ours.
class cBatterSwing {
public:
    int mResolved;          // 0x00 1 once the swing's result has been worked out
    int mKind;              // 0x04 0 for no swing, 1 for a swing, 2 for squaring to bunt
    int mSwingClass;        // 0x08 1 or 2 for pushing a low or high inside pitch, 3 or 4 for
                            //      pulling a low or high outside one, 5 for a bunt off a swing,
                            //      0 for none of them; the signature chooser reads it too
    int mMistimed;          // 0x0C 1 when the CPU batter's swing is meant to be off time, which
                            //      makes the result a miss
    int mChoice;            // 0x10 5 until a choice of launch is made; selects the batting draw
    unsigned int mStartFrame; // 0x14 the scene's frame count as the swing began
    float mSwingTime;       // 0x18 seconds from the start of the animation to meeting the ball
    float mLeftRight;       // 0x1C the left/right input
    float mUpDown;          // 0x20 the up/down input
    float mTimingShare;     // 0x24 mTimingError as a share of the timing window, -1 to 1
    float mTimingError;     // 0x28 how early (above 0) or late the swing is, in seconds
    float mRate;            // 0x2C how fast the swing animation plays to meet the ball in time
    COORD2 mSwingTarget;    // 0x30 where the bat crosses the plate, in the units of a pitch's target
    cPlane mPlane;          // 0x38 the upright plane the bat lies in as it meets the ball
    COORD3 mHandle;         // 0x48 the end of the bat the batter holds, as it meets the ball
    COORD3 mTip;            // 0x54 the other end
    float mContactTime;     // 0x60 the scene time, in seconds, the bat meets the ball
    COORD3 mBatContact;     // 0x64 the point of the bat nearest the ball
    COORD3 mBallContact;    // 0x70 where the ball is hit
    COORD3 mPlaneCrossing;  // 0x7C where the ball crosses mPlane
    int mResult;            // 0x88 what the swing does: 6 for a hit, 4 when there is no pitch to
                            //      hit, the others for a miss
    int mHitBall;           // 0x8C 1 when the swing hits the ball
    COORD3 mLaunchVelocity; // 0x90 the ball's velocity off the bat, inches per second
    COORD3 mLaunchSpin;     // 0x9C the ball's spin off the bat
    int mMissed;            // 0xA8 OnSwingMissed sets 1
    int mBrokeStrikePlane;  // 0xAC 1 once the bat has crossed the front of the plate
    float mPitchTypeUpDown; // 0xB0 the up/down input the pitch type asks for
    float mPitchLocationUpDown; // 0xB4 the up/down input the pitch location asks for
    float mDesiredUpDown;   // 0xB8 the two weighed together, consumed by the launch angle draw
    float mContactFactors[6]; // 0xBC in the order of cBatterTunable's ContactQualityFactors
    int mCheckSwingEnded;   // 0xD4 1 once the checked swing's animation is past its stop
    float mBatShare;        // 0xD8 how far along the bat the ball meets it, 0 at the hands and 1 at
                            //      the tip; 0.8 is the best spot

    cBatterSwing() {
        Reset();
    }

    // Clears the swing before a new pitch.
    void Reset() {
        mResolved = 0;
        mKind = 0;
        mMistimed = 0;
        mChoice = 5;
        mStartFrame = 0;
        mLeftRight = 0.0f;
        mUpDown = 0.0f;
        mTimingShare = 0.0f;
        mTimingError = 0.0f;
        mRate = 1.0f;
        mSwingTarget = gZeroCoord2;
        mSwingTime = 0.0f;
        mContactTime = 0.0f;
        mBatContact = gZeroCoord3;
        mBallContact = gZeroCoord3;
        mPlane.mDistance = 0.0f;
        mPlane.mNormal = gZeroCoord3;
        mHandle = gZeroCoord3;
        mTip = gZeroCoord3;
        mPlaneCrossing = gZeroCoord3;
        mResult = 6;
        mHitBall = 0;
        mLaunchVelocity = gZeroCoord3;
        mLaunchSpin = gZeroCoord3;
        mMissed = 0;
        mBrokeStrikePlane = 0;
        mPitchTypeUpDown = 0.0f;
        mPitchLocationUpDown = 0.0f;
        mDesiredUpDown = 0.0f;
        mCheckSwingEnded = 0;
        mBatShare = 0.0f;
        for (int i = 0; i < 6; i++)
            mContactFactors[i] = 0.0f;
    }
};

// The batter's AI, made by the AI manager (0x2E4 bytes, vtable 0x806606E0). It runs the CPU
// batter through mCPU and reads the game's situation from mScene.
class cBatterAI : public cAIBase {
public:
    cAIManager* mAIManager; // 0x004 the AI manager
    cHotColdZones mZones;   // 0x008
    cAtBatOutcome mOutcome; // 0x0E0
    cBatterTunable* mTunable; // 0x11C the batter's tuning record
    cBatterSwing mSwing;    // 0x120 the swing at this pitch
    float mPitchContact;    // 0x1FC the batter's ability against this pitch, the ContactAttr4Pitch
                            //       factor
    int mLastResult;        // 0x200 mSwing's result, kept after the swing is cleared
    cTPScene* mScene;       // 0x204
    int mState;             // 0x208 Init sets 10
    cBatterAICPU mCPU;      // 0x20C
    int mFinishReason;      // 0x288 why the swing finished, which UpdateState acts on in
                            //       state 4
    cBatterOffer mOffer;    // 0x28C
    float mWaitUntil;       // 0x294 the scene time, in seconds, state 7 waits for; 0 for none
    int mBoxPlacesAdjusted; // 0x298 1 once SetBoxPositions has adjusted mBoxPlaces for this batter
    cBatterBoxPlace mBoxPlaces[3]; // 0x29C

    virtual void EnterGame();
    cBatterAI(cAIManager* manager, cTPScene* scene);
    virtual ~cBatterAI();

    // What the batter offered at this pitch, and whether the pitch is still to be offered at.
    int GetOfferKind() const { return mOffer.GetKind(); }
    int HasOpenOffer() const { return mOffer.IsOpen(); }

    void Reset();
    void Init();
    // The AI manager's events, named for the manager function that sends them.
    void SetUpHalfInning();
    void OnPitchCountdownStarted();
    void DisableBatterModelPoseInMode3();
    // Whether the batter is in the stance, so the pitcher may throw.
    bool IsReadyForPitch();
    void OnPickoffThrow(const cPickoffThrowEvent* event);
    void StartWindup();
    void OnEvent8017B5F4(int flag);
    void EndPlay(int code);
    void OnWalk(int hitByPitch, int intentional);
    void SetUpCurrentBatter();
    void OnPitchReleased(const COORD3& position);
    void OnPitchBounce();
    bool IsPitchOver();
    void StartBallInPlay(int unused);
    void SetState(int state);
    bool StartWait(float seconds);
    void ShakeController(int controller);
    void ResolveSwing();
    void ResolveSquaredBunt();
    int CheckForSwing();
    void ReadSwingStick(float* x, float* y);
    void CheckSwingChoice();
    void JudgeTiming();
    void ChooseSwing();
    void FindContactPoint();
    void DrawLaunchSpin();
    void JudgeBuntTiming();
    void PlaceSquaredContact();
    void LaunchSquaredBunt();
    bool IsBatterKind();
    void OnBallPutInPlay();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void UpdateState();
    int UpdateSwing();
    void SetBoxPositions(cPlayer* batter);
    bool IsWaitOver();
    int CheckForStep();
    void FinishSwing(int reason);
    void StartSwing();
    void CheckSwing();
    void HitBall(float timing, float leftRight);
    void MaybeBreakBat(const COORD3& velocity);
    void LaunchCheckedSwing();
    float DrawBatShare(float quality);
    float GetBatRadius(float share);
    void AbortBunt();
    void SetUpBoxPoints();
    void OnNewBatter();
    void CheckForSacrificeFly(int force);
    void OnEndOfPlay();
    COORD3 GetBoxPosition();
    void OnPitcherChange();
    float GetStoredSwingTime();
    void GetBoxPlaceAndFacing(COORD3* place, COORD3* facing);
    COORD3 GetBatterFacing();
    COORD3 GetUsualBoxPlace();
    float GetStanceOffset();
    float GetDistanceFromPlate();
    int GetTimingBand();
    float GetSwingReplayTime(int i);
    void DrawSwingRecordText();
    void CheckBallHitsBat();
    void UpdateState6();
    void UpdateState5();
    void PlaceBat(cPlayer* batter, const COORD3& position, const MATRIX3& rotation,
                  COORD3* handle, COORD3* tip, COORD3* along, COORD3* side, COORD3* up);
    bool GetBatAtTime(cPlayer* batter, float time, COORD3* handle, COORD3* tip,
                      COORD3* along, COORD3* side, COORD3* up);
    cPlane GetBatPlane(cPlayer* batter, COORD3* handle, COORD3* tip);
    bool GetUprightBatPlane(cPlane* plane, float time, COORD3* handle, COORD3* tip);
    bool IsTimingInWindow();
    float DrawBuntDirection();
    float DrawBuntElevation(float quality);
    float DrawBuntSpeed(float quality);
    COORD3 GetLaunchVelocity(float elevation, float direction, float speed);
    void HitBunt();
    void HitSwing();
    void MissBunt();
    void ClearSwingTarget();
    void MissBall();
    void LaunchBunt(float value);
    void LaunchSwing(float value);
    float GetBuntQuality();
    float GetSwingQuality();
    void PlaceContact(float quality);
    float GetBoxPlaceOffset();
    float GetSwingTimingOffset(float value);
    COORD3 ReflectOffPlane(const COORD3& velocity, const COORD3& normal);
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
    float DrawChoice4SwingAngle();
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
    float GetAimedHitAngle();
    void UpdateSwingDirection();
    void ReadSwingDirection(float* x, float* y);
    void GetTimingWindows(float* low, float* high, float* inaccurate);
    float GetTimingWindow();
    int GetCrossingOffset(float time, float* offset);
    void ApplyBallCrossingOffsets(float first, float second, float third);
    void GetSwingEventTimes(cPlayer* batter, float* first, float* second, float* third,
                            float* fourth, float* fifth);
    float GetReflectedHeading(const COORD3& velocity, const COORD3& normal);
    float GetBatterMinY();
    float GetBatterMaxY();
    void OnSwingMissed();
    void OnSwingBreaksStrikePlane();
    void SetUpZones();
    COORD3 GetBoxPlace(int i);
    COORD3 GetAdjustedBoxPlace(int i);
    int GetBoxPlaceIndex();
    void OnEndCheckSwing();
    int HasNoBatterPad();
    int WantsToChargeMound();
    int ReadSwingModeInput(int* mode, int* latePitch);
    void RotatePoint(COORD3& point, const COORD3& axis, float degrees);
    void SetSwingTargetFromAim();
    float ReadBatterContact();
    float ReadBatterPower();
    float GetBuntAbility();
    float DrawBatterAdjustment();
    bool IsCurrentBatterInAnimationKind();
    bool IsState6AnimationFinished();
    float GetBatterMinX();
    float GetBatterMaxX();
    bool HasNoAction17();
    bool IsOtherBatterKind();
    float DrawHitAngle(float quality);
    float DrawHitDirection();
    float DrawHitSpeed(float quality, float elevation, float direction);
    float DrawWellHitAngle(float);
    float DrawFairlyHitAngle(float);
    float DrawBadlyHitAngle(float);

private:
    bool CanSetUpBatter(cPlayer* batter);

public:
    void SetUpBatter(cPlayer* batter);
};

inline int cBatterOffer::IsOpen() const
{
    return mOpen;
}

inline int cBatterOffer::GetKind() const
{
    return mKind;
}

#endif
