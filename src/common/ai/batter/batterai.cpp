// batterai.cpp: cBatterAI, the batter's AI. Name: EA's path string
// "/mvp2004/source/common/ai/batter/batterai.cpp" (the asserts' __FILE__). Built inside
// batter_all.cpp (the batter object is one unit). In progress: the functions not yet written in
// C stay in the linked assembly. EA's random-call line numbers are set with #line.
#include <cmath>
#include "common/ai/batter/batterai.h"
#include "common/animation/animationevent.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/ai/player/player.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/sceneobject.h"
#include "eagl/transform.h"
#include "unk/debugtext.h"

// Timing overrides and batter data kept in the original object.
extern int lbl_8062036C;
extern float lbl_80620370;

// The strikes that put a batter out.
extern const int* lbl_8061B9C4;
// Shows the swing record's text.
extern int lbl_8061CBC8;
// Replaces the contact quality with the value beside it.
extern int lbl_80620358;
extern float lbl_8062035C;
// Replaces the timing window with the value beside it.
extern int lbl_80620364;
extern float lbl_80620368;
// The direction an unturned object faces.
extern const COORD4 lbl_80605618;

extern "C" {
void fn_8017B1A4(cAIManager* manager);
}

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

// Passes the manager's refresh of every role's AI on to the CPU batter.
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

// Puts the current batter in the batter's slot and sets the batter up.
void cBatterAI::SetUpCurrentBatter() {
    cPlayer* batter = 0;
    while (batter != mScene->GetCurrentBatter()) {
        batter = mScene->GetCurrentBatter();
        if (batter->mSlot != 9) {
            mScene->AssignPlayerSlot(batter, 9);
            fn_8017B1A4(mAIManager);
        }
    }
    if (batter)
        batter->mInt92C = 15;
    if (CanSetUpBatter(batter))
        SetUpBatter(batter);
    mCPU.Unk801D5C5C();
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

// Clears the last swing's record as the pitch leaves the pitcher's hand, and works out how well
// the batter can hit this pitch.
void cBatterAI::OnPitchReleased(const COORD3& position) {
    gSwingRecord.Reset();
    UpdatePitchContact();
    gSwingRecord.mUnk70 = mPitchContact;
    mCPU.OnPitchReleased(position);
}

// A pitch that bounces with two strikes lets the batter run when first base is open or there are
// two outs.
void cBatterAI::OnPitchBounce() {
    mCPU.Unk801D5F2C();
    if (mUnk28C.Unk801D0294() == 1 && mAIManager->mUnk8.mStrikesBeforePitch == *lbl_8061B9C4 - 1) {
        if (!mScene->mPlayers[10] || mScene->mUnk6F8->mRoster->mState.mOuts == 2)
            SetState(9);
    }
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
    mCPU.ResetExpectedPitchSpeed();
}

// Gives the scene the saved swing time so it can start the lead-in.
float cBatterAI::GetStoredSwingTime() {
    return gSwingRecord.mSwingTime;
}

// The scene time the swing replay view goes to for replay i.
float cBatterAI::GetSwingReplayTime(int i) {
    i = i > 3 ? 3 : (i >= 0 ? i : 0);
    return gSwingRecord.mReplays[i].mTime;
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

// Sorts mTimingShare: 0 when it is at least 1, 2 when it is at most -1, otherwise 1.
int cBatterAI::Unk801C3E28() {
    if (mTimingShare >= 1.0f)
        return 0;
    if (mTimingShare <= -1.0f)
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

// Shows the last swing's timing, left/right and contact quality on screen when the debug setting
// asks for it.
void cBatterAI::DrawSwingRecordText() {
    if (lbl_8061CBC8) {
        PrintDebugText(0.85f, 0.22f, "T  %.2f", gSwingRecord.mContactFactors[0]);
        PrintDebugText(0.85f, 0.25f, "LR  %.2f", gSwingRecord.mContactFactors[3]);
        PrintDebugText(0.85f, 0.28f, "Q  %.2f", gSwingRecord.mContactQuality);
    }
}

// Whether the pitch is past the batter's reach: it has bounced, the batter is running, or the
// catcher is catching it (one of four animations).
bool cBatterAI::IsPitchOver() {
    cAIManager* manager = mScene->mUnk700;
    bool over = false;
    if (manager && (manager->mUmpireAI->HasPitchBounced() || manager->GetBatterRunning()))
        over = true;
    if (over)
        return over;
    cPlayer* catcher = mScene->GetPlayer(1);
    if (catcher) {
        cCatchGoal* goal = (cCatchGoal*)catcher->GetAction6Data();
        if (goal) {
            int animation = goal->GetAnimation();
            if (animation == 3 || animation == 7 || animation == 4 || animation == 5)
                return true;
        }
    }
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
        if (ball->mUnk38C == 2 && ball->mFlightTime > 0.08f) {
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
    if (batter) {
        const float radius = 180.0f;
        const COORD3& position = batter->mPosition;
        if (FlatLength(Subtract(position, Unk801C34D0())) < radius)
            return true;
    }
    return false;
}

// Samples the ball's velocity at the stored time, measured from the current frame.
COORD3 cBatterAI::GetBallVelocityAtSwingTime() {
    cBallActor* ball = mScene->mBall;
    float time = mUnk180 - mScene->mFrameCount * (1.0f / 60.0f);
    if (time < 0.0f)
        time = 0.0f;
    return ball->Unk80189618(time);
}

// Reflects the incoming vector across the plane whose normal is b.
COORD3 cBatterAI::Unk801C5C70(const COORD3& a, const COORD3& b) {
    return Subtract(a, Scale(b, 2.0f * DotProduct(b, a)));
}

// The heading, in degrees, of Unk801C5C70's vector for a and b: its x against its z.
// fn_801C9D28 calls it with GetBallVelocityAtSwingTime's vector and mUnk158.
float cBatterAI::Unk801C5D20(const COORD3& a, const COORD3& b) {
    COORD3 v = Unk801C5C70(a, b);
    float angle = atan2f(v.x, v.z);
    return angle * (180.0f / 3.141593f);
}

// Selects one of the three batting curves according to the input band.
float cBatterAI::SelectUnk6D2C(float value) {
    if (value > 0.67f)
        return Unk801C66E8(value);
    if (value > 0.33f)
        return Unk801C6A34(value);
    return Unk801C6BB0(value);
}

// 11 while mUnk140 is within 0.28 of zero, 31 times it above that and -3 times its size below.
float cBatterAI::Unk801C6FD8() {
    float result = 0.0f;
    const float downScale = -3.0f;
    const float upScale = 31.0f;
    const float unusedScale = 31.0f;
    float scale = upScale;
    if (abs(mUnk140) < 0.28f)
        result = 11.0f;
    else if (mUnk140 < 0.0f)
        result = abs(mUnk140) * downScale;
    else
        result = mUnk140 * scale;
    return result;
}

// The left/right angle, in degrees, a bunt leaves the bat at: the batter's left/right input picks
// how near the foul line it goes (0 and 90 are the lines, 45 the middle of the field), and an early
// or late bat turns it. The angle is mirrored for a batter on the other side of the plate.
float cBatterAI::DrawBuntDirection() {
    const float rightStart = 60.0f;
    const float rightEnd = 75.0f;
    const float leftStart = 30.0f;
    const float leftEnd = 15.0f;
    const float low = -8.0f;
    const float high = 98.0f;
    float base = 0.0f;
    float early = 0.0f;
    float late = 0.0f;
    float angle = 0.0f;
    if (mUnk13C < 0.0f) {
        base = Interpolate(leftStart, mUnk13C + 1.0f, leftEnd);
        early = 45.0f;
        late = 35.0f;
    } else {
        base = Interpolate(rightStart, mUnk13C, rightEnd);
        early = 35.0f;
        late = 45.0f;
    }
    angle = base;
    if (mTimingShare >= 0.0f) {
        float share = mTimingShare;
        angle += share * early;
    } else {
        float share = -mTimingShare;
        angle -= share * late;
    }
#line 3615 "/mvp2004/source/common/ai/batter/batterai.cpp"
    angle += Interpolate(-6.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 6.0f);
    angle = angle > high ? high : (angle >= low ? angle : low);
    if (mScene->GetCurrentBatter()->SceneSlot4()) {
        angle = 45.0f - (angle - 45.0f);
    }
    return angle;
}

// The up/down angle, in degrees, a bunt leaves the bat at: the worse the quality, the further it is
// from level, up or down by even chance.
float cBatterAI::DrawBuntElevation(float quality) {
    float base = 0.0f;
    float angle = 0.0f;
#line 3636
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f) {
        const float spread = 30.0f;
        angle = base - (1.0f - quality) * spread;
    } else {
        const float spread = 18.0f;
        angle = base + (1.0f - quality) * spread;
    }
#line 3654
    angle *= Interpolate(0.8f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.2f);
    return angle;
}

// The speed, in miles per hour, a bunt leaves the bat at: about 30, up to 15 faster or slower
// the worse the quality.
float cBatterAI::DrawBuntSpeed(float quality) {
    float base = 30.0f;
    float speed = 0.0f;
#line 3670
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f) {
        const float spread = 15.0f;
        speed = base - (1.0f - quality) * spread;
    } else {
        const float spread = 15.0f;
        speed = base + (1.0f - quality) * spread;
    }
#line 3686
    speed += Interpolate(-6.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 6.0f);
    return speed;
}

// Sends the ball off as a bunt of this quality.
void cBatterAI::LaunchBunt(float quality) {
    quality = quality > 1.0f ? 1.0f : (quality >= 0.0f ? quality : 0.0f);
    float direction = DrawBuntDirection();
    float elevation = DrawBuntElevation(quality);
    float speed = DrawBuntSpeed(quality);
    gSwingRecord.mLaunchDirection = direction;
    gSwingRecord.mLaunchElevation = elevation;
    gSwingRecord.mLaunchSpeed = speed;
    mUnk1B0 = GetLaunchVelocity(elevation, direction, speed);
}

// Sends the ball off as a full swing of this quality. In scene mode 0 the break-bat cheat makes
// every hit a slow ball to the middle of the field.
void cBatterAI::LaunchSwing(float quality) {
    quality = quality > 1.0f ? 1.0f : (quality >= 0.0f ? quality : 0.0f);
    float direction = Unk801C5D74();
    float elevation = SelectUnk6D2C(quality);
    float speed = Unk801C72FC(quality, elevation, direction);
    cPlayer* batter = mScene->GetCurrentBatter();
    if (mScene->mMode == 0 && batter->HasBreakBatCheat()) {
        direction = 45.0f;
        elevation = -5.0f;
        speed = 15.0f;
    }
    gSwingRecord.mLaunchDirection = direction;
    gSwingRecord.mLaunchElevation = elevation;
    gSwingRecord.mLaunchSpeed = speed;
    mUnk1B0 = GetLaunchVelocity(elevation, direction, speed);
}

// Whether the swing falls inside the timing window; a hit needs it.
bool cBatterAI::IsTimingInWindow() {
    return mContactFactors[0] > 0.0f;
}

// How well a bunt meets the ball, 0 to 1: the batter's bunting rating, the timing and, for less,
// the left/right input.
float cBatterAI::GetBuntQuality() {
    float adjustment = GetBuntAbility();
    float timing = mContactFactors[0];
    float leftRight = mContactFactors[3];
    float quality = adjustment * 0.4f + timing * 0.4f + leftRight * 0.2f;
    quality = quality > 1.0f ? 1.0f : (quality >= 0.0f ? quality : 0.0f);
    gSwingRecord.mUnk64 = quality;
    if (lbl_80620358)
        quality = lbl_8062035C;
    gSwingRecord.mContactQuality = quality;
    return quality;
}

// How well a full swing meets the ball, 0 to 1: the six factors weighed together, held near the
// timing's own score, then scaled by the range each factor has in the tuning record.
float cBatterAI::GetSwingQuality() {
    float quality = 0.0f;
    for (int i = 0; i <= 5; i++) {
        float weighted = 0.0f;
        float factor = 0.0f;
        if (i == 0)
            factor = mContactFactors[i];
        else if (i == 3)
            factor = mContactFactors[i];
        else
            factor = mContactFactors[i];
        weighted = factor * mTunable->ContactQualityWeight(i);
        gSwingRecord.mWeightedFactors[i] = weighted;
        quality += weighted;
    }
    quality /= mTunable->ContactQualityTotal();
    quality = quality > mContactFactors[0] + 0.2f ? mContactFactors[0] + 0.2f
                                                  : (quality >= 0.0f ? quality : 0.0f);
    quality *= 0.9f;
    gSwingRecord.mUnk64 = quality;
    for (int i = 0; i <= 5; i++) {
        float minMod = mTunable->ContactQualityMinMod(i);
        float maxMod = mTunable->ContactQualityMaxMod(i);
        float mod = 0.0f;
        if (minMod != 0.0f && maxMod != 0.0f && minMod < maxMod) {
            mod = Interpolate(minMod, mContactFactors[i], maxMod);
            quality *= mod;
            quality = quality > 1.0f ? 1.0f : (quality >= 0.0f ? quality : 0.0f);
            gSwingRecord.mFactorMods[i] = mod;
        }
    }
    quality = quality > 1.0f ? 1.0f : (quality >= 0.0f ? quality : 0.0f);
    if (mScene->mMode == 2)
        quality = quality > 1.0f ? 1.0f : (quality >= 0.55f ? quality : 0.55f);
    if (lbl_80620358)
        quality = lbl_8062035C;
    gSwingRecord.mContactQuality = quality;
    return quality;
}

// Rotates a point in place about the supplied axis.
void cBatterAI::RotatePoint(COORD3& point, const COORD3& axis, float degrees) {
    EAGL::Transform rotation;
    rotation.BuildRotate(degrees, axis.x, axis.y, axis.z);
    rotation.TransformPoint(point, point);
}

// Splits the swing-choice path using a unit draw above 0.5.
bool cBatterAI::PickRandomSwingBranch() {
#line 4148
    return mScene->RandomFloat(1.0f, __FILE__, __LINE__) > 0.5f;
}

// Draws a value between 44 and 52 for selection 3.
float cBatterAI::DrawChoice3SwingAngle() {
    const float high = 52.0f;
    const float low = 44.0f;
#line 4192
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 50 and 65 for the alternate selection 3.
float cBatterAI::DrawAlternateChoice3SwingAngle() {
    const float high = 65.0f;
    const float low = 50.0f;
#line 4199
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 45 and 85 for selection 0.
float cBatterAI::DrawChoice0SwingAngle() {
    const float high = 85.0f;
    const float low = 45.0f;
#line 4206
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 65 and 77.5 for the alternate selection 0.
float cBatterAI::DrawAlternateChoice0SwingAngle() {
    const float high = 77.5f;
    const float low = 65.0f;
#line 4213
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a negative value between -45 and -35 for selection 2.
float cBatterAI::DrawChoice2SwingAngle() {
    const float high = 45.0f;
    const float low = 35.0f;
#line 4220
    return -Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a negative value between -75.5 and -45 for selection 1.
float cBatterAI::DrawChoice1SwingAngle() {
    const float high = 75.5f;
    const float low = 45.0f;
#line 4242
    return -Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 85 and 88 and independently chooses its sign for selection 4.
float cBatterAI::Unk801C8DB0() {
    const float end = 85.0f;
    const float start = 88.0f;
#line 4227
    float value = Interpolate(start, mScene->RandomFloat(1.0f, __FILE__, __LINE__), end);
#line 4229
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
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
    SetSwingLaunchVelocity(angle, mScene->RandomFloat(1.0f, __FILE__, __LINE__), start, end);
}

// Uses the pitch-derived angle outside the middle band and draws a direction within it.
float cBatterAI::DrawLaunchAngleAdjustment() {
    const float positiveStart = 55.0f;
    const float positiveEnd = 100.0f;
    const float negativeStart = 5.0f;
    const float negativeEnd = 50.0f;
    if (abs(mDesiredUpDown) > 0.35f) {
        if (mDesiredUpDown >= 0.0f)
            return Interpolate(positiveStart, mDesiredUpDown, positiveEnd);
        else
            return -Interpolate(negativeStart, abs(mDesiredUpDown), negativeEnd);
    }
#line 3241
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.4f)
#line 3244
        return Interpolate(positiveStart, mScene->RandomFloat(1.0f, __FILE__, __LINE__), positiveEnd);
    else
#line 3249
        return -Interpolate(negativeStart, mScene->RandomFloat(1.0f, __FILE__, __LINE__), negativeEnd);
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
    if (angle >= curve[last].mAngle)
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
    float variation = mScene->RandomFloat(0.499f, __FILE__, __LINE__);
    COORD2 pitch = GetAdjustedPitchTarget();
    if (pitch.x < 0.6 && pitch.x > -0.6)
        variation += 0.5f;
    Unk801CB8B0(variation);
    float angle = DrawSwingAngle();
    const float high = 50.0f;
    SetSwingLaunchVelocity(angle, variation, 40.0f, high);
}

// Raises the launch variation for a pitch near the middle before using the wider speed range.
void cBatterAI::DrawSwingLaunchWide() {
#line 4340
    float variation = mScene->RandomFloat(0.499f, __FILE__, __LINE__);
    COORD2 pitch = GetAdjustedPitchTarget();
    if (pitch.x < 0.6 && pitch.x > -0.6)
        variation += 0.5f;
    Unk801CB8B0(variation);
    float angle = DrawSwingAngle();
    const float high = 85.0f;
    SetSwingLaunchVelocity(angle, variation, 40.0f, high);
}

// Rotates the contact normal, reflects the pitch and scales the resulting launch velocity.
void cBatterAI::SetSwingLaunchVelocity(float angle, float variation, float startSpeed, float endSpeed) {
    COORD3 axis = Normalize(Subtract(mUnk174, mUnk168));
    COORD3 normal = mUnk158;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter->SceneSlot4())
        ScaleBy(normal, -1.0f);
    if (batter->SceneSlot4())
        angle = -angle;
    RotatePoint(normal, axis, angle);
    gSwingRecord.mContactNormal = normal;

    COORD3 direction = Unk801C5C70(GetBallVelocityAtSwingTime(), normal);
    direction = Normalize(direction);

    float pace = GetPitchSpeedSwingFactor();
    pace = pace > 1.0f ? 1.0f : (pace >= 0.0f ? pace : 0.0f);
    float fraction = pace * 0.25f + variation * 0.75f;
    float speed = Interpolate(startSpeed, fraction, endSpeed);
    ScaleBy(direction, speed * 17.6f);
    mUnk1B0 = direction;
}

// Chooses a swing from batter adjustment, scene mode and the two random swing branches.
void cBatterAI::ChooseAdjustedSwing() {
    if (mScene->mMode == 2) {
        mUnk130 = 5;
        return;
    }
    float adjustment = GetBuntAbility();
    adjustment = adjustment > 1.0f ? 1.0f : (adjustment >= 0.2f ? adjustment : 0.2f);
#line 5907
    if (adjustment > mScene->RandomFloat(1.0f, __FILE__, __LINE__)) {
        mUnk130 = 5;
    } else if (PickRandomSwingBranch()) {
#line 5920
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
            mUnk130 = 3;
        else
            mUnk130 = 0;
    } else {
#line 5931
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
            mUnk130 = 1;
        else
            mUnk130 = 2;
    }
}

// Hits the ball with a bunt, then runs Unk801CB8B0 on the bunt's quality.
void cBatterAI::HitBunt() {
    float value = GetBuntQuality();
    LaunchBunt(value);
    Unk801CB8B0(value);
}

// Hits the ball with a full swing, then runs Unk801CB8B0 on the swing's quality.
void cBatterAI::HitSwing() {
    float value = GetSwingQuality();
    LaunchSwing(value);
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
        adjustment = Interpolate(0.8f, adjustment, 1.0f);
    return adjustment;
}

// Reads the pitcher's effectiveness and holds it to the 0 to 1 range.
float cBatterAI::GetClampedPitchEffectiveness() {
    float effectiveness = mAIManager->mPitcherAI->GetEffectiveness();
    effectiveness = effectiveness > 1.0f ? 1.0f : (effectiveness >= 0.0f ? effectiveness : 0.0f);
    return effectiveness;
}

// How well the pitcher throws this kind of pitch, held to 0 to 1; 0 without a pitcher.
float cBatterAI::GetClampedPitchScore() {
    int pitch = mAIManager->mPitcherAI->GetUnkC();
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (!pitcher)
        return 0.0f;
    float score = mAIManager->mPitcherAI->GetBasePitchScore(pitcher->mInt708, pitch);
    score = score > 1.0f ? 1.0f : (score >= 0.0f ? score : 0.0f);
    return score;
}

// Scores the swing's timing against the ball's arrival: 1 at the right moment, down to 0 at the
// edge of the timing window. Outside the window the swing misses (mUnk1A8 is 3).
float cBatterAI::GetTimingScore() {
    cBallActor* ball = mScene->mBall;
    float window = GetTimingWindow();
    float score = 0.0f;
    mUnk1A8 = 6;
    mTimingError = 0.0f;
    mTimingShare = 0.0f;
    if (ball->mUnk38C == 2) {
        float early = ball->GetUnk41C() - ball->mFlightTime;
        float offset = GetSwingTimingOffset(mUnk13C);
        mTimingError = early - offset;
        mTimingShare = mTimingError / window;
        if (mTimingShare >= 1.0f || mTimingShare <= -1.0f)
            mUnk1A8 = 3;
        mTimingShare = mTimingShare > 1.0f ? 1.0f : (mTimingShare >= -1.0f ? mTimingShare : -1.0f);
        if (mUnk1A8 == 6)
            score = 1.0f - abs(mTimingShare);
        gSwingRecord.mTimingError = mTimingError;
        gSwingRecord.mTimingShare = mTimingShare;
    }
    return score;
}

// Scores the pitch's target by the batter's hot and cold zones: 0, a third, two thirds or 1.
float cBatterAI::GetHotColdZoneScore() {
    float score = 0.0f;
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    int zone = mUnk8.Unk801D7A3C(mUnk8.Unk801D7998(target));
    if (fn_801A6DB8(mScene)->mUnk30)
        zone = 2;
    switch (zone) {
    case -1:
        score = 0.0f;
        break;
    case 0:
        score = 0.333333f;
        break;
    case 1:
        score = 0.666667f;
        break;
    case 2:
        score = 1.0f;
        break;
    }
    return score;
}

// Scores the batter's left/right input against the side of the plate the pitch goes to. A pitch
// near the middle forgives any input, and the two easier difficulty levels add a little.
float cBatterAI::GetLeftRightIntentScore() {
    if (mScene->mMode == 2)
        return 0.85f;
    COORD2 target = GetAdjustedPitchTarget();
    float input = mUnk13C;
    if (!mScene->GetCurrentBatter()->SceneSlot4())
        input = -input;
    float least = abs(target.x) > 0.5f ? 0.5f : (abs(target.x) >= 0.0f ? abs(target.x) : 0.0f);
    least = (0.5f - least) * 2.0f;
    least = least > 0.7f ? 0.7f : (least >= 0.0f ? least : 0.0f);
    input *= 0.75f;
    float difference = input - target.x;
    float score = 1.0f - abs(difference);
    score = score > 1.0f ? 1.0f : (score >= 0.0f ? score : 0.0f);
    score = score > 1.0f ? 1.0f : (score >= least ? score : least);
    int difficulty = mScene->GetCurrentBatter()->GetDifficulty();
    if (difficulty == 0) {
        score += 0.25f;
        score = score > 1.0f ? 1.0f : (score >= 0.0f ? score : 0.0f);
    } else if (difficulty == 1) {
        score += 0.1f;
        score = score > 1.0f ? 1.0f : (score >= 0.0f ? score : 0.0f);
    }
    return score;
}

// Works out how well the batter can hit this pitch from the batter's rating and how good the pitch
// is, 0.5 when they are equal.
void cBatterAI::UpdatePitchContact() {
    if (mScene->mBall->mUnk38C != 2) {
        mPitchContact = 0.0f;
        return;
    }
    float rating = ReadBatterUnk8024F20C();
    float accuracy = GetPitchAccuracyAdjustment();
    float effectiveness = GetClampedPitchEffectiveness();
    float attribute = GetClampedPitchScore();
    gSwingRecord.mUnk68 = rating;
    gSwingRecord.mUnk6C = ReadBatterUnk8024F048();
    gSwingRecord.mPitchAttribs[1] = accuracy;
    gSwingRecord.mPitchAttribs[0] = effectiveness;
    gSwingRecord.mPitchAttribs[2] = attribute;
    float pitch = attribute;
    pitch *= effectiveness;
    pitch *= 1.0f - accuracy;
    if (fn_801A6DB8(mScene)->mUnk74)
        pitch = 0.0f;
    pitch = pitch > 1.0f ? 1.0f : (pitch >= 0.0f ? pitch : 0.0f);
    rating = rating > 1.0f ? 1.0f : (rating >= 0.0f ? rating : 0.0f);
    mPitchContact = (rating - pitch) * 0.5f + 0.5f;
}

// Works out the six factors of the swing's contact quality.
void cBatterAI::UpdateContactFactors() {
    for (int i = 0; i < 6; i++)
        mContactFactors[i] = 0.0f;
    if (mScene->mBall->mUnk38C == 2) {
        UpdateDesiredUpDown();
        mContactFactors[1] = GetHotColdZoneScore();
        mContactFactors[2] = mPitchContact;
        mContactFactors[3] = GetLeftRightIntentScore();
        mContactFactors[4] = GetUpDownVsPitchTypeScore();
        mContactFactors[5] = GetUpDownVsPitchLocationScore();
        mContactFactors[0] = GetTimingScore();
    }
    for (int i = 0; i < 6; i++)
        gSwingRecord.mContactFactors[i] = mContactFactors[i];
}

// Weighs the up/down input the pitch's type asks for with the one its location asks for.
void cBatterAI::UpdateDesiredUpDown() {
    mPitchTypeUpDown = GetPitchTypeUpDown();
    mPitchLocationUpDown = GetPitchLocationUpDown();
    mDesiredUpDown = mPitchTypeUpDown * mTunable->UpDownAngleWeight(1)
                     + mPitchLocationUpDown * mTunable->UpDownAngleWeight(0);
    mDesiredUpDown /= mTunable->UpDownAngleTotal();
    gSwingRecord.mPitchTypeUpDown = mPitchTypeUpDown;
    gSwingRecord.mPitchLocationUpDown = mPitchLocationUpDown;
    gSwingRecord.mDesiredUpDown = mDesiredUpDown;
    gSwingRecord.mPitchType = mAIManager->mPitcherAI->GetUnkC();
    gSwingRecord.mPitchTarget = mAIManager->mPitcherAI->GetTarget();
}

// The up/down input the pitch's type asks for: a pitch that rises asks for more, one that drops for
// less. Each type has an angle when the pitch works and one when it does not.
float cBatterAI::GetPitchTypeUpDown() {
    const float highest = 18.0f;
    const float lowest = -18.0f;
    if (mScene->mBall->mUnk38C != 2)
        return 0.0f;
    float effectiveness = abs(mAIManager->mPitcherAI->GetEffectiveness());
    const float angles[16][2] = {
        {0.0f, 0.0f}, {3.0f, 3.0f}, {-10.0f, -3.0f}, {-7.0f, 7.0f}, {-1.0f, 1.0f}, {-18.0f, -8.0f},
        {-10.0f, -3.0f}, {-18.0f, -8.0f}, {8.0f, 2.0f}, {2.0f, -2.0f}, {3.0f, 3.0f},
        {-18.0f, -8.0f}, {-10.0f, -3.0f}, {3.0f, 3.0f}, {-10.0f, -3.0f}, {10.0f, 2.0f},
    };
    int pitch = mAIManager->mPitcherAI->GetUnkC();
    float effective = angles[pitch][0];
    float ineffective = angles[pitch][1];
    float share = effectiveness;
    if (pitch == 3)
#line 5762
        share = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float angle = share * effective + (1.0f - share) * ineffective;
    float result = 0.0f;
    gSwingRecord.mPitchTypeAngle = angle;
    if (angle < 0.0f)
        result = angle / -lowest > 0.0f ? 0.0f
                                        : (angle / -lowest >= -1.0f ? angle / -lowest : -1.0f);
    else
        result = angle / highest > 1.0f ? 1.0f
                                        : (angle / highest >= 0.0f ? angle / highest : 0.0f);
    return result;
}

// The up/down input the pitch's height asks for: 0 near the middle, up to 1 for a high pitch and
// down to -1 for a low one.
float cBatterAI::GetPitchLocationUpDown() {
    COORD2 target = GetAdjustedPitchTarget();
    float result = 0.0f;
    if (target.y < 0.0f) {
        const float low = 0.5f;
        float distance = abs(target.y);
        distance = distance > 1.3f ? 1.3f : (distance >= low ? distance : low);
        distance -= low;
        distance /= 1.3f - low;
        distance = distance > 1.0f ? 1.0f : (distance >= 0.0f ? distance : 0.0f);
        result = -distance;
    } else {
        const float low = 0.5f;
        float distance = target.y > 1.3f ? 1.3f : (target.y >= low ? target.y : low);
        distance -= low;
        distance /= 1.3f - low;
        distance = distance > 1.0f ? 1.0f : (distance >= 0.0f ? distance : 0.0f);
        result = distance;
    }
    return result;
}

// Scores the batter's up/down input against the location of the pitch.
float cBatterAI::GetUpDownVsPitchLocationScore() {
    float first = mPitchLocationUpDown;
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
    float first = mPitchTypeUpDown;
    first = first > 1.0f ? 1.0f : (first >= -1.0f ? first : -1.0f);
    float second = mUnk140;
    second = second > 1.0f ? 1.0f : (second >= -1.0f ? second : -1.0f);
    float score = abs(second - first);
    score = 2.0f - score;
    score *= 0.5f;
    return score;
}

// The batter's bunting rating, 0 to 1, for the pitch being thrown; 0 without a batter.
float cBatterAI::GetBuntAbility() {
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
    return scene->RandomizeClampedValue(GetBuntAbility(), 0.23f);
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
    if (target.x <= GetBatterMinX())
        outside = true;
    if (target.y < Unk801CDA6C())
        outside = true;
    if (target.y > Unk801CDA78())
        outside = true;
    return !outside;
}

// Reports a swing that did not hit the ball (EA's event PLAYEREVENT_BATTER_SWING_MISS). Nothing
// happens while mUnk124 is 2.
void cBatterAI::OnSwingMissed() {
    if (mUnk124 != 2) {
        mUnk1C8 = 1;
        if (!mHitBall)
            fn_8037893C(&mScene->mSceneEventNode, 0x65, 0, 0, 0);
    }
}

// The velocity, in inches per second, of a ball that leaves at these angles and this speed in miles
// per hour.
COORD3 cBatterAI::GetLaunchVelocity(float elevation, float direction, float speed) {
    float turn = direction * 0.017453294f;
    float lift = elevation * 0.017453294f;
    float pace = speed * 17.6f;
    COORD4 heading;
    COORD4 forward = lbl_80605618;
    COORD3 velocity = gZeroCoord3;
    cSceneObject object;
    object.SetAngles(-lift, turn, 0.0f);
    object.TransformLocalPoint(&forward, &heading);
    COORD3 unit = {heading.x, heading.y, heading.z};
    velocity = Scale(Normalize(unit), pace);
    return velocity;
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
        float batterDistance = FlatLength(batter->GetVec320());
        float storedDistance = FlatLength(Unk801C34D0());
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
    offset = value < 0.0f ? offset + value * negativeSlope : offset + value * positiveSlope;
    return offset;
}

// Reads the batter's left/right and up/down input for this frame, from the CPU batter when no
// controller is assigned to the batting side.
void cBatterAI::UpdateSwingDirection() {
    if (HasNoBatterPad())
        mCPU.Unk801D5A50(&mUnk13C, &mUnk140);
    else
        ReadSwingDirection(&mUnk13C, &mUnk140);
    mUnk13C = mUnk13C > 1.0f ? 1.0f : (mUnk13C >= -1.0f ? mUnk13C : -1.0f);
    mUnk140 = mUnk140 > 1.0f ? 1.0f : (mUnk140 >= -1.0f ? mUnk140 : -1.0f);
    gSwingRecord.mUnk78 = mUnk13C;
    gSwingRecord.mUnk7C = mUnk140;
}

// The three timing windows, in seconds, for the batter's difficulty level.
void cBatterAI::GetTimingWindows(float* low, float* high, float* inaccurate) {
    int difficulty = mScene->GetCurrentBatter()->GetDifficulty();
    const float windows[4][3] = {
        {0.06f, 0.11f, 0.11f}, {0.04f, 0.09f, 0.1f}, {0.03f, 0.07f, 0.09f}, {0.03f, 0.05f, 0.08f},
    };
    *low = windows[difficulty][0];
    *high = windows[difficulty][1];
    *inaccurate = windows[difficulty][2];
}

// The timing window, in seconds: a swing further than this from the right moment misses. The
// better the batter does against the pitch (or bunts, for a bunt), the wider it is; a pitch thrown
// off the meter's good band has its own width.
float cBatterAI::GetTimingWindow() {
    float window = 0.0f;
    if (mScene->mMode == 2) {
        int difficulty = mScene->GetCurrentBatter()->GetDifficulty();
        const float windows[4] = {0.1f, 0.08f, 0.06f, 0.04f};
        window = windows[difficulty];
    } else {
        float low = 0.0f;
        float high = 0.0f;
        float inaccurate = 0.0f;
        GetTimingWindows(&low, &high, &inaccurate);
        float match = 0.0f;
        if (mUnk128 == 5)
            match = GetBuntAbility();
        else
            match = mPitchContact;
        match = match > 1.0f ? 1.0f : (match >= 0.0f ? match : 0.0f);
        window = low + (high - low) * match;
        if (mAIManager->mPitcherAI->IsNotGoodAccuracy())
            window = inaccurate;
        gSwingRecord.mTimingWindowLow = low;
        gSwingRecord.mTimingWindowHigh = high;
    }
    if (lbl_80620364)
        window = lbl_80620368;
    else
        lbl_80620368 = window;
    gSwingRecord.mTimingWindow = window;
    return window;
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
