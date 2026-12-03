// batterai.cpp: cBatterAI, the batter's AI. Name: EA's path string
// "/mvp2004/source/common/ai/batter/batterai.cpp" (the asserts' __FILE__). Built inside
// batter_all.cpp (the batter object is one unit). In progress: the functions not yet written in
// C stay in the linked assembly. EA's random-call line numbers are set with #line.
#include <cmath>
#include "common/ai/batter/batterai.h"
#include "common/ai/batter/batterhelpers.h"
#include "common/ai/player/player.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/sceneobject.h"
#include "eagl/transform.h"

// Timing overrides and batter data kept in the original object.
extern float lbl_8068C4C4[];
extern int lbl_8062036C;
extern float lbl_80620370;
extern "C" void fn_80249B40(cPlayer* player, cSceneObject* referenceObject, float duration, int flag1, int flag2);
extern COORD3 lbl_8068C7C8;

// Hit diagnostics backed by retail storage. The override keeps its editable launch values.
extern float lbl_806203AC;    // last left/right angle, degrees
extern float lbl_806203B0;    // last up/down angle, degrees
extern float lbl_806203B4;    // last speed, mph
extern int lbl_80691CA8;      // hit override enabled
extern float lbl_806203BC;    // editable left/right angle, degrees
extern float lbl_806203C0;    // editable up/down angle, degrees
extern float lbl_806203C4;    // editable speed, mph
extern COORD3 lbl_80691AF4;   // spin
extern COORD3 lbl_806203CC;   // contact point

// Records the launch, spin and contact point for hit diagnostics and the debug controls.
void RecordBattedBallDiagnostics(const COORD3& velocity, const COORD3& spin, const COORD3& contact)
{
    float azimuth = atan2f(velocity.x, velocity.z);
    float elevation = atan2f(velocity.y, Sqrt(velocity.x * velocity.x + velocity.z * velocity.z));
    lbl_806203AC = azimuth * 57.295773f;
    lbl_806203B0 = elevation * 57.295773f;
    lbl_806203B4 = Sqrt(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z) *
                   0.05681818f;
    if (!lbl_80691CA8) {
        lbl_806203BC = lbl_806203AC;
        lbl_806203C0 = lbl_806203B0;
        lbl_806203C4 = lbl_806203B4;
    }
    lbl_80691AF4 = spin;
    lbl_806203CC = contact;
}

// Frees the batter AI.
cBatterAI::~cBatterAI() {
}

// Puts the batter AI back in its starting state (the AI manager calls it).
void cBatterAI::Reset() {
    Init();
}

// Runs the CPU batter for this frame.
void cBatterAI::Update() {
    mCPU.Update();
}

// The manager's event 0x8017AFA0: clears a word of mUnkE0.
void cBatterAI::OnEvent8017AFA0() {
    mUnkE0.Unk801D7FCC();
}

// Clears the old batting decision as the pitcher enters the countdown.
void cBatterAI::OnPitchCountdownStarted() {
    mCPU.Unk801D5C1C();
    mUnk288 = 0;
    cAIManagerUnk8& event = mAIManager->mUnk8;
    event.mUnkC = 0;
    if (mState == 9 || mState == 7)
        SetState(0);
    mUnkE0.Unk801D7FD8();
    cPlayer* batter = mScene->GetCurrentBatter();
    if (CanSetUpBatter(batter))
        SetUpBatter(batter);
}

// Selects the post-play batter state and updates the current batter's running flags.
void cBatterAI::OnBatterRunDecision(int running, int value) {
    if (HasNoBatterPad())
        mCPU.MaybeDelayNextSwing(running, value);
    if (running)
        SetState(8);
    else
        SetState(9);
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter)
        mUnkE0.RefreshRunnerMovement(batter, 0);
}

// Disables the current batter's model pose in scene mode 3.
void cBatterAI::DisableBatterModelPoseInMode3() {
    if (mScene->mMode == 3) {
        cPlayer* batter = mScene->GetCurrentBatter();
        if (batter)
            batter->SetModelNoPose(1);
    }
}

// The manager's event 0x8017B4A0: waits 2 seconds in state 7.
void cBatterAI::OnEvent8017B4A0(int unused) {
    StartWait(2.0f);
}

// The manager's event 0x8017B4F8: sets mUnk28C to (1, 0), then its second word to 4 when mUnk124
// is 2 and the first is still set, and runs the CPU batter's part.
void cBatterAI::OnEvent8017B4F8() {
    mUnk28C.Set(1, 0);
    if (mUnk124 == 2 && mUnk28C.mA)
        mUnk28C.SetB(4);
    mCPU.Unk801D5CBC();
}

// The manager's event 0x8017B83C: goes to state 7 with no wait.
void cBatterAI::OnEvent8017B83C(int unused) {
    StartWait(0.0f);
}

// The manager's event 0x8017B5F4: clears mUnk28C's first word. With flag set it goes to state 7
// with no wait. Otherwise state 4 becomes 9, and when mUnk288 is 3, 4 or 7 the AI goes to state 4,
// first calling Unk801CF1BC and setting mUnk288 to 4 for the kinds IsBatterKind looks for.
void cBatterAI::OnEvent8017B5F4(int flag) {
    mUnk28C.mA = 0;
    if (flag) {
        StartWait(0.0f);
        return;
    }
    if (mState == 4)
        SetState(9);
    if (mUnk288 == 3 || mUnk288 == 4 || mUnk288 == 7) {
        if (IsBatterKind()) {
            Unk801CF1BC();
            mUnk288 = 4;
            SetState(4);
        } else {
            SetState(4);
        }
    }
}

// The manager's event 0x8017B658: goes to state 7 with no wait for the kinds of batter
// IsBatterKind looks for, then passes value to mUnkE0.
void cBatterAI::OnEvent8017B658(int value) {
    if (IsBatterKind())
        StartWait(0.0f);
    mUnkE0.Unk801D801C(value);
}

// Called by the AI manager's 0x8017E374: runs Unk801C2284, then mUnk8 with the scene, then the
// CPU batter's part.
void cBatterAI::Unk801C3330() {
    Unk801C2284();
    mUnk8.Unk801D7AC4(mScene);
    mCPU.Unk801D6108();
}

// Gives the scene the saved swing time so it can start the lead-in.
float cBatterAI::GetStoredSwingTime() {
    return lbl_8068C4C4[0];
}

// Returns Unk801C34D0's point in a and Unk801C342C's in b (the AI manager and the runner code
// call it).
void cBatterAI::Unk801C33B0(COORD3* a, COORD3* b) {
    *a = Unk801C34D0();
    *b = Unk801C342C();
}

// Moves the batter AI to state; in a scene of kind 2, state 9 becomes 0.
void cBatterAI::SetState(int state) {
    if (mScene->mMode == 2 && state == 9)
        state = 0;
    mState = state;
}

// Returns the first point of mUnk29C[1].
COORD3 cBatterAI::Unk801C34D0() {
    return mUnk29C[1].mA;
}

// Unk801C34F4's value plus 2.
float cBatterAI::Unk801C36AC() {
    const float offset = 2.0f;
    float value = Unk801C34F4();
    return value + offset;
}

// Gives the swing chooser its two scaled inputs, with the horizontal adjustment oriented to the batter.
void cBatterAI::GetSwingChooserCoordinates(float* x, float* y) {
    COORD2 point = mUnk150;
    float adjustment = Unk801C34F4();
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && batter->SceneSlot4())
        adjustment = -adjustment;
    const float verticalScale = 0.28f;
    const float verticalOffset = 0.4f;
    adjustment /= mScene->mBall->mUnk438;
    *x = (point.x + adjustment) * 0.3f + 0.5f;
    *y = point.y * verticalScale + verticalOffset;
}

// Sorts mUnk144: 0 when it is at least 1, 2 when it is at most -1, otherwise 1.
int cBatterAI::Unk801C3E28() {
    if (mUnk144 >= 1.0f)
        return 0;
    if (mUnk144 <= -1.0f)
        return 2;
    return 1;
}

// Selects the two batter kinds that restart the swing state in the manager callbacks.
bool cBatterAI::IsBatterKind() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        unsigned int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
        if (kind == 0x294A8535 || kind == 0xCF78E0F8)
            return true;
    }
    return false;
}

// Requests a short transition out of the selected batter animation kinds.
bool cBatterAI::Unk801C3E68() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        unsigned int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
        if (IsBatterKind() || kind == 0x94C34DBD || kind == 0x18A18DEB) {
            fn_80249B40(batter, 0, 0.2f, 0, 0);
            return true;
        }
    }
    return false;
}

// Selects the three batter kinds checked by the ball-in-play code.
bool cBatterAI::IsOtherBatterKind() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        unsigned int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
        if (kind == 0x18A18DEB || kind == 0x0AB6992B || kind == 0x128EDBC5)
            return true;
    }
    return false;
}

// Lets the state 5 update check the current batter's animation kind.
bool cBatterAI::IsCurrentBatterInAnimationKind() {
    return IsBatterAnimationKind(mScene->GetCurrentBatter()) != 0;
}

// Holds state 6 while the current or previous animation slot carries its batter kind.
bool cBatterAI::IsState6AnimationFinished() {
    cPlayerNode618* node = (cPlayerNode618*)mScene->GetCurrentBatter()->mNodes618[0];
    unsigned int current = node->mKindId;
    unsigned int previous = node->GetPreviousAnimationKind();
    if (current != 0x294A8535 && previous != 0x294A8535)
        return true;
    return false;
}

// The batting side has no controller assignment.
int cBatterAI::HasNoBatterPad() {
    return mScene->GetControllerSlot(3) == -1;
}

// Uses the CPU timing window when no controller is assigned to the batting side.
int cBatterAI::IsSwingInputActive() {
    if (!HasNoBatterPad())
        return IsControllerControlActive(mScene->GetControllerSlot(3), 0xBA) ? 1 : 0;
    return mCPU.Unk801D5974();
}

// Gives the primary control priority and flags the alternate during a late pitch.
int cBatterAI::ReadSwingModeInput(int* mode, int* latePitch) {
    int pad = mScene->GetControllerSlot(3);
    int found = 0;
    if (IsControllerControlActive(pad, 0xB8)) {
        *mode = 1;
        found = 1;
    } else if (IsControllerControlActive(pad, 0xB9)) {
        cBallActor* ball = mScene->mBall;
        if (ball->mUnk38C == 2 && !(ball->mFlightTime <= 0.08f)) {
            *mode = 1;
            *latePitch = 1;
        } else {
            *mode = 2;
        }
        found = 1;
    }
    return found;
}

// The state machine's step in state 6 (fn_801C4530): nothing.
void cBatterAI::UpdateState6() {
}

// The state machine's step in state 5 (fn_801C4530): Unk801C4F98.
void cBatterAI::UpdateState5() {
    Unk801C4F98();
}

// Tests the ground distance from the current batter to the middle stored point.
bool cBatterAI::IsBatterNearPoint() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return false;
    const float radius = 180.0f;
    const COORD3& position = batter->mPosition;
    COORD3 point = Unk801C34D0();
    COORD3 offset;
    offset.x = position.x - point.x;
    offset.y = position.y - point.y;
    offset.z = position.z - point.z;
    if (BatterHorizontalLength(offset) < radius)
        return true;
    return false;
}

// Samples the ball's velocity at the stored time, measured from the current frame.
COORD3 cBatterAI::GetBallVelocityAtSwingTime() {
    cBallActor* ball = mScene->mBall;
    float time = mUnk180 - mScene->mFrameCount * (1.0f / 60.0f);
    if (!(time >= 0.0f))
        time = 0.0f;
    return ball->Unk80189618(time);
}

// Reflects the incoming vector across the plane whose normal is b.
COORD3 cBatterAI::Unk801C5C70(const COORD3* a, const COORD3* b) {
    float twiceDot = 2.0f * (b->x * a->x + b->y * a->y + b->z * a->z);
    COORD3 projection;
    projection.x = b->x * twiceDot;
    projection.y = b->y * twiceDot;
    projection.z = b->z * twiceDot;
    COORD3 result;
    result.x = a->x - projection.x;
    result.y = a->y - projection.y;
    result.z = a->z - projection.z;
    return result;
}

// The heading, in degrees, of Unk801C5C70's vector for a and b: its x against its z.
// fn_801C9D28 calls it with GetBallVelocityAtSwingTime's vector and mUnk158.
float cBatterAI::Unk801C5D20(const COORD3* a, const COORD3* b) {
    COORD3 v = Unk801C5C70(a, b);
    float angle = atan2f(v.x, v.z);
    return angle * (180.0f / 3.141593f);
}

// Selects one of the three batting curves according to the input band.
float cBatterAI::SelectUnk6D2C(float value) {
    if (!(value <= 0.67f))
        return Unk801C66E8(value);
    if (value > 0.33f)
        return Unk801C6A34(value);
    return Unk801C6BB0(value);
}

// Scales the second component according to its sign outside the central range.
float cBatterAI::Unk801C6FD8() {
    float value = mUnk140;
    if (!(fabsf(value) >= 0.28f))
        return 11.0f;
    if (!(value >= 0.0f))
        return fabsf(value) * -3.0f;
    return value * 31.0f;
}

// Whether mUnk1DC is above 0; fn_801C8790 tests it.
bool cBatterAI::Unk801C8154() {
    return mUnk1DC > 0.0f;
}

// Rotates a point in place about the supplied axis.
void cBatterAI::RotatePoint(COORD3& point, const COORD3& axis, float degrees) {
    EAGL::Transform rotation;
    rotation.BuildRotate(degrees, axis.x, axis.y, axis.z);
    rotation.TransformPoint(point, point);
}

// Splits the swing-choice path using a unit draw above 0.5.
bool cBatterAI::PickRandomSwingBranch() {
#line 4148 "/mvp2004/source/common/ai/batter/batterai.cpp"
    return SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__) > 0.5f;
}

// Draws a value between 44 and 52 for selection 3.
float cBatterAI::DrawChoice3SwingAngle() {
    const float high = 52.0f;
    const float low = 44.0f;
#line 4192
    return BatterInterpolate(low, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 50 and 65 for the alternate selection 3.
float cBatterAI::DrawAlternateChoice3SwingAngle() {
    const float high = 65.0f;
    const float low = 50.0f;
#line 4199
    return BatterInterpolate(low, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 45 and 85 for selection 0.
float cBatterAI::DrawChoice0SwingAngle() {
    const float high = 85.0f;
    const float low = 45.0f;
#line 4206
    return BatterInterpolate(low, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 65 and 77.5 for the alternate selection 0.
float cBatterAI::DrawAlternateChoice0SwingAngle() {
    const float high = 77.5f;
    const float low = 65.0f;
#line 4213
    return BatterInterpolate(low, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), high);
}

// Draws a negative value between -45 and -35 for selection 2.
float cBatterAI::DrawChoice2SwingAngle() {
    const float high = 45.0f;
    const float low = 35.0f;
#line 4220
    return -BatterInterpolate(low, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), high);
}

// Draws a negative value between -75.5 and -45 for selection 1.
float cBatterAI::DrawChoice1SwingAngle() {
    const float high = 75.5f;
    const float low = 45.0f;
#line 4242
    return -BatterInterpolate(low, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 85 and 88 and independently chooses its sign for selection 4.
float cBatterAI::Unk801C8DB0() {
    const float end = 85.0f;
    const float start = 88.0f;
#line 4227
    float value = BatterInterpolate(start, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), end);
#line 4229
    if (!(SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__) >= 0.5f))
        value = -value;
    return value;
}

// Chooses the rotation angle for the current batting choice.
float cBatterAI::DrawSwingAngle() {
    float result = 0.0f;
    switch (mUnk130) {
    case 0:
        if (mUnk124 == 2 || mUnk128 == 5)
            result = DrawAlternateChoice0SwingAngle();
        else
            result = DrawChoice0SwingAngle();
        break;
    case 1:
        result = DrawChoice1SwingAngle();
        break;
    case 2:
        result = DrawChoice2SwingAngle();
        break;
    case 3:
        if (mUnk124 == 2 || mUnk128 == 5)
            result = DrawAlternateChoice3SwingAngle();
        else
            result = DrawChoice3SwingAngle();
        break;
    case 4:
        result = Unk801C8DB0();
        break;
    case 5:
        result = 100.0f;
        break;
    default:
        result = 100.0f;
        break;
    }
    return result;
}

// Draws the standard swing angle and launch variation.
void cBatterAI::DrawStandardSwingLaunch() {
    float angle = DrawSwingAngle();
    const float start = 43.0f;
    const float end = 25.0f;
#line 4300
    SetSwingLaunchVelocity(angle, SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__), start, end);
}

// Uses the pitch-derived angle outside the middle band and draws a direction within it.
float cBatterAI::DrawLaunchAngleAdjustment() {
    const float positiveStart = 55.0f;
    const float positiveEnd = 100.0f;
    const float negativeStart = 5.0f;
    const float negativeEnd = 50.0f;
    float adjustment = mUnk1D8;
    if (!(fabsf(adjustment) <= 0.35f)) {
        if (adjustment < 0.0f)
            return -BatterInterpolate(negativeStart, fabsf(adjustment), negativeEnd);
        return BatterInterpolate(positiveStart, adjustment, positiveEnd);
    }

    const float drawLimit = 1.0f;
#line 3241
    if (SampleBatterRandom(mScene->mRandom, drawLimit, __FILE__, __LINE__) < 0.4f) {
#line 3244
        return BatterInterpolate(positiveStart, SampleBatterRandom(mScene->mRandom, drawLimit, __FILE__, __LINE__),
                                 positiveEnd);
    }
#line 3249
    return -BatterInterpolate(negativeStart, SampleBatterRandom(mScene->mRandom, drawLimit, __FILE__, __LINE__),
                              negativeEnd);
}

// Interpolates the swing speed table at the supplied angle.
float cBatterAI::GetSwingSpeedForAngle(float angle) {
    const cBatterAngleSpeed curve[] = {
        {-135.0f, 90.0f}, {-105.0f, 90.0f}, {-90.0f, 90.0f}, {-40.0f, 90.0f}, {-35.0f, 100.0f},
        {-30.0f, 105.0f}, {-25.0f, 110.0f}, {-20.0f, 110.0f}, {-15.0f, 115.0f}, {-10.0f, 115.0f},
        {0.0f, 115.0f}, {10.0f, 110.0f}, {15.0f, 110.0f}, {20.0f, 115.0f}, {30.0f, 118.0f},
        {35.0f, 115.0f}, {40.0f, 110.0f}, {45.0f, 105.0f}, {50.0f, 100.0f}, {55.0f, 95.0f},
        {60.0f, 95.0f}, {65.0f, 90.0f}, {70.0f, 90.0f}, {75.0f, 85.0f}, {85.0f, 80.0f},
    };
    const int last = sizeof(curve) / sizeof(curve[0]) - 1;
    if (!(angle < curve[last].mAngle))
        return curve[last].mSpeed;

    int upper = 0;
    for (int i = 0; i <= last; ++i) {
        if (curve[i].mAngle > angle) {
            upper = i;
            break;
        }
    }
    if (!upper)
        return curve[0].mSpeed;

    const int lower = upper - 1;
    float span = curve[upper].mAngle - curve[lower].mAngle;
    if (span <= 0.1f)
        return curve[upper].mSpeed;
    float fraction = (angle - curve[lower].mAngle) / span;
    fraction = fraction > 1.0f ? 1.0f : (fraction >= 0.0f ? fraction : 0.0f);
    return fraction * curve[upper].mSpeed + (1.0f - fraction) * curve[lower].mSpeed;
}

// Converts the incoming pitch speed to the fraction used for swing launch speed.
float cBatterAI::GetPitchSpeedSwingFactor() {
    const float low = 65.0f;
    const float high = 105.0f;
    COORD3 pitch = GetBallVelocityAtSwingTime();
    float speed = Sqrt(pitch.x * pitch.x + pitch.y * pitch.y + pitch.z * pitch.z) * 0.05681818f;
    speed /= mScene->mBall->mUnk3E8;

    float fraction = speed > high ? 1.0f : ((speed >= low ? speed : low) - low) * 0.025f;
    fraction = fraction > 1.0f ? 1.0f : (fraction >= 0.0f ? fraction : 0.0f);
    return fraction;
}

// Raises the launch variation for a pitch near the middle before using the smaller speed range.
void cBatterAI::DrawSwingLaunchNarrow() {
#line 4313
    float variation = SampleBatterRandom(mScene->mRandom, 0.499f, __FILE__, __LINE__);
    COORD2 pitch = GetAdjustedPitchTarget();
    if (!(pitch.x >= 0.6) && !(pitch.x <= -0.6))
        variation += 0.5f;
    Unk801CB8B0(variation);
    float angle = DrawSwingAngle();
    const float high = 50.0f;
    SetSwingLaunchVelocity(angle, variation, 40.0f, high);
}

// Raises the launch variation for a pitch near the middle before using the wider speed range.
void cBatterAI::DrawSwingLaunchWide() {
#line 4340
    float variation = SampleBatterRandom(mScene->mRandom, 0.499f, __FILE__, __LINE__);
    COORD2 pitch = GetAdjustedPitchTarget();
    if (!(pitch.x >= 0.6) && !(pitch.x <= -0.6))
        variation += 0.5f;
    Unk801CB8B0(variation);
    float angle = DrawSwingAngle();
    const float high = 85.0f;
    SetSwingLaunchVelocity(angle, variation, 40.0f, high);
}

// Rotates the contact normal, reflects the pitch and scales the resulting launch velocity.
void cBatterAI::SetSwingLaunchVelocity(float angle, float variation, float startSpeed, float endSpeed) {
    COORD3 axis;
    axis.x = mUnk174.x - mUnk168.x;
    axis.y = mUnk174.y - mUnk168.y;
    axis.z = mUnk174.z - mUnk168.z;
    float axisLength = Sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (axisLength != 0.0f) {
        float inverseLength = 1.0f / axisLength;
        axis.x *= inverseLength;
        axis.y *= inverseLength;
        axis.z *= inverseLength;
    } else {
        axis = gZeroCoord3;
    }

    COORD3 normal = mUnk158;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter->SceneSlot4()) {
        normal.x *= -1.0f;
        normal.y *= -1.0f;
        normal.z *= -1.0f;
    }
    if (batter->SceneSlot4())
        angle = -angle;
    RotatePoint(normal, axis, angle);
    lbl_8068C7C8 = normal;

    COORD3 pitch = GetBallVelocityAtSwingTime();
    COORD3 direction = Unk801C5C70(&pitch, &normal);
    float length = Sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (length != 0.0f) {
        float inverseLength = 1.0f / length;
        direction.x *= inverseLength;
        direction.y *= inverseLength;
        direction.z *= inverseLength;
    } else {
        direction = gZeroCoord3;
    }

    float pace = GetPitchSpeedSwingFactor();
    pace = pace > 1.0f ? 1.0f : (pace >= 0.0f ? pace : 0.0f);
    float fraction = pace * 0.25f + variation * 0.75f;
    float speed = BatterInterpolate(startSpeed, fraction, endSpeed) * 17.6f;
    direction.x *= speed;
    direction.y *= speed;
    direction.z *= speed;
    mUnk1B0 = direction;
}

// Chooses a swing from batter adjustment, scene mode and the two random swing branches.
void cBatterAI::ChooseAdjustedSwing() {
    int choice;
    if (mScene->mMode == 2) {
        choice = 5;
    } else {
        float adjustment = GetClampedBatterAdjustment();
        adjustment = adjustment > 1.0f ? 1.0f : (adjustment >= 0.2f ? adjustment : 0.2f);
#line 5907
        if (!(adjustment <= SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__))) {
            choice = 5;
        } else if (PickRandomSwingBranch()) {
#line 5920
            choice = SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__) < 0.5f ? 3 : 0;
        } else {
#line 5931
            choice = SampleBatterRandom(mScene->mRandom, 1.0f, __FILE__, __LINE__) >= 0.5f ? 2 : 1;
        }
    }
    mUnk130 = choice;
}

// Takes Unk801C8170's value and hands it to Unk801C7F38 and Unk801CB8B0; fn_801C8790 calls it
// when its words at 0x128 and 0x130 are both 5.
void cBatterAI::Unk801C97AC() {
    float value = Unk801C8170();
    Unk801C7F38(value);
    Unk801CB8B0(value);
}

// Takes Unk801C8240's value and hands it to Unk801C8014 and Unk801CB8B0; fn_801C8790 calls it
// when its word at 0x130 is 5 and the one at 0x128 is not.
void cBatterAI::Unk801C97F4() {
    float value = Unk801C8240();
    Unk801C8014(value);
    Unk801CB8B0(value);
}

// Runs Unk801CB360; fn_801CD2CC calls it while mUnk1A8 is 0 to 3.
void cBatterAI::Unk801CB324() {
    Unk801CB360();
}

// Clears mUnk150; fn_801CD2CC calls it when mUnk1A8 is 4.
void cBatterAI::Unk801CB344() {
    mUnk150 = gZeroCoord2;
}

// Copies the batter's point, with the first component's sign set by the player.
void cBatterAI::UpdateUnk150() {
    mUnk150.x = mUnk13C;
    if (!mScene->GetCurrentBatter()->SceneSlot4())
        mUnk150.x = -mUnk150.x;
    mUnk150.y = mUnk140;
}

// Reads the first of the two player-record adjustments used for batting.
float cBatterAI::ReadBatterUnk8024F20C() {
    cPlayer* batter = mScene->GetCurrentBatter();
    float adjustment = batter->mPartA0C.Unk8024F20C(batter->mIntA04, batter->mScene, batter->mInt708, 0);
    return adjustment;
}

// Reads the second of the two player-record adjustments used for batting.
float cBatterAI::ReadBatterUnk8024F048() {
    cPlayer* batter = mScene->GetCurrentBatter();
    float adjustment = batter->mPartA0C.Unk8024F048(batter->mIntA04, batter->mScene, batter->mInt708, 0);
    return adjustment;
}

// Reads absolute pitch accuracy and adjusts its range if the meter missed the good band.
float cBatterAI::GetPitchAccuracyAdjustment() {
    float adjustment = abs(mAIManager->mPitcherAI->GetAccuracy());
    adjustment = adjustment > 1.0f ? 1.0f : (adjustment >= 0.0f ? adjustment : 0.0f);
    if (mAIManager->mPitcherAI->IsNotGoodAccuracy())
        adjustment = BatterInterpolate(0.8f, adjustment, 1.0f);
    return adjustment;
}

// Reads the pitcher's effectiveness and holds it to the 0 to 1 range.
float cBatterAI::GetClampedPitchEffectiveness() {
    float effectiveness = mAIManager->mPitcherAI->GetEffectiveness();
    effectiveness = effectiveness > 1.0f ? 1.0f : (effectiveness >= 0.0f ? effectiveness : 0.0f);
    return effectiveness;
}

// Scores the batter's up/down input against the location of the pitch.
float cBatterAI::GetUpDownVsPitchLocationScore() {
    float first = mUnk1D4;
    first = first > 1.0f ? 1.0f : (first >= -1.0f ? first : -1.0f);
    float second = mUnk140;
    second = second > 1.0f ? 1.0f : (second >= -1.0f ? second : -1.0f);
    float score = abs(second - first);
    score = 2.0f - score;
    score *= 0.5f;
    return score;
}

// Scores the batter's up/down input against the type of pitch.
float cBatterAI::GetUpDownVsPitchTypeScore() {
    float first = mUnk1D0;
    first = first > 1.0f ? 1.0f : (first >= -1.0f ? first : -1.0f);
    float second = mUnk140;
    second = second > 1.0f ? 1.0f : (second >= -1.0f ? second : -1.0f);
    float score = abs(second - first);
    score = 2.0f - score;
    score *= 0.5f;
    return score;
}

// Limits the player-record adjustment to the batting range, or returns zero without a batter.
float cBatterAI::GetClampedBatterAdjustment() {
    float result = 0.0f;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        float adjustment = batter->mPartA0C.Unk8024EF40(batter->mScene, batter->mInt708);
        result = adjustment > 1.0f ? 1.0f : (adjustment >= 0.0f ? adjustment : 0.0f);
    }
    return result;
}

// Varies the player's adjustment for the swing calculation.
float cBatterAI::DrawBatterAdjustment() {
    cScene* scene = mScene;
    return scene->RandomizeClampedValue(GetClampedBatterAdjustment(), 0.23f);
}

// The lower horizontal limit for the current batter's orientation.
float cBatterAI::GetBatterMinX() {
    return !mScene->GetCurrentBatter()->SceneSlot4() ? -1.25f : -1.5f;
}

// The upper horizontal limit for the current batter's orientation.
float cBatterAI::GetBatterMaxX() {
    return !mScene->GetCurrentBatter()->SceneSlot4() ? 1.5f : 1.25f;
}

// Maps the batter's oriented input to a swing tilt from 6 to 84 degrees.
float cBatterAI::GetOrientedSwingTilt() {
    const float low = 6.0f;
    const float high = 84.0f;
    float value = mUnk13C;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && batter->SceneSlot4())
        value = -value;
    value = (value + 1.0f) * 0.5f;
    value = value > 1.0f ? 1.0f : (value >= 0.0f ? value : 0.0f);
    return low + value * (high - low);
}

// Applies the player's orientation and the ball's scale to the horizontal adjustment.
float cBatterAI::GetHorizontalPitchTargetAdjustment() {
    cBallActor* ball = mScene->mBall;
    float adjustment = Unk801CEB34();
    if (mScene->GetCurrentBatter()->SceneSlot4())
        adjustment = -adjustment;
    return adjustment / ball->mUnk438;
}

// Subtracts the batter's horizontal adjustment from the pitcher's target.
COORD2 cBatterAI::GetAdjustedPitchTarget() {
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    float adjustment = GetHorizontalPitchTargetAdjustment();
    target.x -= adjustment;
    return target;
}

// IsAdjustedPitchInRange checks the y limits at -1.3 and 1.3.
// The pitcher code (0x80233C4C) reads them too.
float cBatterAI::Unk801CDA6C() {
    return -1.3f;
}

float cBatterAI::Unk801CDA78() {
    return 1.3f;
}

// Checks the adjusted target against both limits on each axis when the ball is in state 2.
bool cBatterAI::IsAdjustedPitchInRange() {
    if (mScene->mBall->mUnk38C != 2)
        return false;
    COORD2 target = GetAdjustedPitchTarget();
    bool outside = target.x >= GetBatterMaxX();
    if (!(target.x > GetBatterMinX()))
        outside = true;
    if (!(target.y >= Unk801CDA6C()))
        outside = true;
    if (!(target.y <= Unk801CDA78()))
        outside = true;
    return !outside;
}

// Sets mUnk1CC; the player code (0x80245618) calls it on the AI manager's batter AI.
void cBatterAI::Unk801CE9CC() {
    mUnk1CC = 1;
}

// Runs mUnk8's Unk801D7AC4 with the scene; the animation code (0x802A36D8) calls it.
void cBatterAI::Unk801CE9D8() {
    mUnk8.Unk801D7AC4(mScene);
}

// Allows the state change when action 17 is not first in the batting player's list.
bool cBatterAI::HasNoAction17() {
    cPlayerAction* action = mScene->GetCurrentBatter()->mActions;
    if (action && action->mKind == 17)
        return false;
    return true;
}

// Returns entry i's first point, i held to 0..2.
COORD3 cBatterAI::Unk801CEA44(int i) {
    i = i > 2 ? 2 : (i < 0 ? 0 : i);
    return mUnk29C[i].mA;
}

// Returns entry i's second point, i held to 0..2.
COORD3 cBatterAI::Unk801CEA90(int i) {
    i = i > 2 ? 2 : (i < 0 ? 0 : i);
    return mUnk29C[i].mB;
}

// Sorts Unk801CEB34's value: 0 below -1, 2 above 1, otherwise 1.
int cBatterAI::Unk801CEADC() {
    float value = Unk801CEB34();
    if (value < -1.0f)
        return 0;
    if (value > 1.0f)
        return 2;
    return 1;
}

// Compares the horizontal lengths of the stored point and the player's actor vector.
float cBatterAI::Unk801CEB34() {
    float difference = 0.0f;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        float batterDistance = BatterHorizontalLength(batter->mVec320);
        float storedDistance = BatterHorizontalLength(Unk801C34D0());
        difference = storedDistance - batterDistance;
    }
    return difference;
}

// Calculates the swing timing offset for the signed input, using the cached base when enabled.
float cBatterAI::GetSwingTimingOffset(float value) {
    const float positiveSlope = 1.0f / 30.0f;
    const float negativeSlope = 1.0f / 120.0f;
    float offset = 0.19f;
    if (lbl_8062036C)
        offset = lbl_80620370;
    else
        lbl_80620370 = offset;
    offset = !(value >= 0.0f) ? offset + value * negativeSlope : offset + value * positiveSlope;
    return offset;
}

// Applies the ball's crossing offsets once all three queries find a crossing.
void cBatterAI::ApplyBallCrossingOffsets(float first, float second, float third) {
    float firstResult;
    float secondResult;
    float thirdResult;
    bool firstFound = Unk801CF96C(first, &firstResult);
    bool secondFound = Unk801CF96C(second, &secondResult);
    bool thirdFound = Unk801CF96C(third, &thirdResult);
    if (firstFound && secondFound && thirdFound)
        mScene->mBall->SetUnk4B8(1, firstResult, secondResult, thirdResult);
}

// Sets mUnk1F4; the player code (0x80245568) calls it on the AI manager's batter AI.
void cBatterAI::Unk801D0288() {
    mUnk1F4 = 1;
}

// 1 when mB is 1, 2, 4, 6 or 7; 0 otherwise.
int cBatterAIUnkPair::Unk801D0294() {
    switch (mB) {
    case 1:
    case 2:
    case 4:
    case 6:
    case 7:
        return 1;
    case 0:
    case 3:
    case 5:
        return 0;
    }
    return 0;
}

// 1 when mB is 4 to 7; 0 otherwise.
int cBatterAIUnkPair::Unk801D02E0() {
    switch (mB) {
    case 4:
    case 5:
    case 6:
    case 7:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
        return 0;
    }
    return 0;
}

// 0 when mB is 0, 1 when it is 1 to 3 or 7, 2 when it is 4 to 6, 0 for any other value.
int cBatterAIUnkPair::Unk801D0314() {
    switch (mB) {
    case 0:
        return 0;
    case 1:
    case 2:
    case 3:
    case 7:
        return 1;
    case 4:
    case 5:
    case 6:
        return 2;
    }
    return 0;
}

// 1 when mB is 2 or 3; 0 otherwise.
int cBatterAIUnkPair::Unk801D0368() {
    switch (mB) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
        return 0;
    case 2:
    case 3:
        return 1;
    }
    return 0;
}
