// bat.cpp: the bat in the hand, the bat that is dropped or breaks, and how both come to rest (EA's
// C:/mvp2004/source/common/ai/physics/bat.cpp).
#include "common/ai/physics/bat.h"
#include "common/ai/general/stadium.h"
#include "common/ai/scenes/presentationview.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "eagl/tevstage.h"
#include "eagl/transform.h"
#include "gamelib/corelib/geometry.h"
#include "gc/exception/floatcolor.h"
#include "unk/native_render_model.h"

extern const COORD3 gUnitX;
extern const COORD3 gUnitY;
extern "C" signed char lbl_806EF9C4;
extern bool gDrawPlayers;
extern "C" int lbl_8061C9F8;

float AngleBetweenVectors(const COORD3& first, const COORD3& second);
extern "C" void v3unit(const COORD3* source, COORD3* result);
// Whether a line goes through the ground: where, which way the ground faces there and how much of
// the line comes before it, 0 to 1.
extern "C" int fn_801852A4(cStadium* stadium, COORD3 from, COORD3 to, COORD3* point,
                           COORD3* normal, float* share);

// What gravity adds to the speed in a frame, in inches a second.
static const COORD3 sGravityPerFrame = {0.0f, -6.4304466f, 0.0f};

COORD3 GetSpinBetween(const COORD3& from, const COORD3& to, float rate);
cQuat QuatBetween(const COORD3& from, const COORD3& to);

// The length of a vector with all its four numbers.
static inline float Length(const COORD4& v)
{
    return Sqrt(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
}

static const float sBatRadiansToDegrees = 57.295776f;
static const float sBatSpinDegreesPerFrame = 0.95492959f;

// Releases the local sample points, the two transformed sets and the contact buffer.
cBatMotion::~cBatMotion()
{
    if (mPoints) {
        delete[] mPoints;
        mPoints = 0;
    }
    if (mPreviousPoints) {
        delete[] mPreviousPoints;
        mPreviousPoints = 0;
    }
    if (mNextPoints) {
        delete[] mNextPoints;
        mNextPoints = 0;
    }
    if (mContacts) {
        delete[] mContacts;
        mContacts = 0;
    }
}

// Moves the bat one frame on. Each time a point of it goes through the ground, the bat goes back to
// that moment, bounces and flies on for what is left of the frame.
void cBatMotion::Update()
{
    if (mPointCount == 0 || mState == 0)
        return;
    float time = 0.0f;
    float end = 1.0f;
    float now = time;
    cBatMotionPose from = mPose;
    cBatMotionPose to = mPose;
    while (now < end) {
        float step = end - now;
        switch (mState) {
        case 3: {
            to = from;
            AdvancePose(&to, step);
            TransformPosePoints(&from, (COORD3*)mPreviousPoints);
            TransformPosePoints(&to, (COORD3*)mNextPoints);
            int count = 0;
            if (FindContacts((const COORD3*)mPreviousPoints, (const COORD3*)mNextPoints, &count,
                             mContacts)) {
                float share = 0.0f;
                mState = Bounce(&from, to, count, mContacts, &share);
                now += (end - now) * share;
                to = from;
                AdvancePose(&to, share * step);
            } else {
                now = end;
            }
            mPose = to;
            break;
        }
        case 0:
            now = end;
            break;
        case 1:
            now = end;
            break;
        case 2:
            now = end;
            break;
        case 4:
            now = end;
            break;
        default:
            now = end;
            break;
        }
    }
    if (mState == BAT_MOTION_FLYING)
        AddGravity(&mPose);
}

// Advances the swept-contact pose and keeps its angle in the signed half-turn range.
void cBatMotion::AdvancePose(cBatMotionPose* pose, float time)
{
    AddTo(pose->mPosition, Scale(pose->mVelocity, time));
    pose->mAngle += pose->mAngularVelocity * time;
    pose->mAngle = AngleBetween(pose->mAngle, 0.0f);
}

// Moves each local sample point into the bat's current position and orientation.
void cBatMotion::TransformPosePoints(const cBatMotionPose* pose, COORD3* results)
{
    EAGL::Transform transform;
    transform.BuildRotate(pose->mAngle * sBatRadiansToDegrees,
                          pose->mAxis.x, pose->mAxis.y, pose->mAxis.z);
    transform.AppendTranslate(pose->mPosition.x, pose->mPosition.y, pose->mPosition.z);
    transform.TransformPoints(mPointCount, (const COORD3*)mPoints, sizeof(COORD3), results,
                              sizeof(COORD3));
}

// Finds the points that go through the ground between two poses. Returns whether any does.
int cBatMotion::FindContacts(const COORD3* from, const COORD3* to, int* count, BatContact* contacts)
{
    *count = 0;
    cStadium* stadium = mScene->mStadium;
    for (int i = 0; i < mPointCount; i++, from++, to++) {
        COORD3 start = *from;
        COORD3 end = *to;
        COORD3 point = gZeroCoord3;
        COORD3 normal = gZeroCoord3;
        float share = 0.0f;
        if (fn_801852A4(stadium, start, end, &point, &normal, &share)) {
            contacts->mTime = share;
            contacts->mPosition = point;
            contacts++;
            (*count)++;
        }
    }
    return *count > 0;
}

// Orders sampled contacts so the earliest contact time is first.
int CompareBatContactTimes(const void* left, const void* right)
{
    const BatContact* first = (const BatContact*)left;
    const BatContact* second = (const BatContact*)right;
    if (first->mTime < second->mTime)
        return -1;
    return first->mTime > second->mTime;
}

// Bounces the bat off the ground at the first of its contacts. The more of them lie straight below
// or above its middle, the higher it goes.
int cBatMotion::Bounce(cBatMotionPose* from, cBatMotionPose to, int count, BatContact* contacts,
                       float* time)
{
    qsort(contacts, count, sizeof(BatContact), CompareBatContactTimes);
    *time = contacts[0].mTime;
    COORD3 middle = from->mPosition;
    COORD3 up = gUnitY;
    ScaleBy(from->mVelocity, 1.0f - from->mBounceLoss);
    float lift = 0.0f;
    float total = 0.0f;
    for (int i = 0; i < count; i++) {
        COORD3 arm = Subtract(contacts[i].mPosition, middle);
        arm = Normalize(arm);
        float height = Abs(DotProduct(arm, up));
        height = CLAMP(height, 0.0f, 1.0f);
        lift += height;
        total += 1.0f;
    }
    lift /= total;
    lift += 1.0f;
    AddTo(from->mVelocity, Scale(up, lift));
    return BAT_MOTION_FLYING;
}

// Pulls the bat down for one frame.
void cBatMotion::AddGravity(cBatMotionPose* pose)
{
    AddTo(pose->mVelocity, Scale(sGravityPerFrame, 1.0f / 60.0f));
}

// The oldest sample there is, or -1 without any. Until the circle is full that is the first.
int cBatPoseHistory::GetOldestIndex()
{
    if (mCurrent == -1)
        return -1;
    int next = (mCurrent + 1) % mCount;
    if (mSamples[next].mValid)
        return next;
    return 0;
}

// Works out how a bat moved between two places. balance, handle and tip are points of the bat
// itself.
void cBatPoseHistory::MeasureMove(const COORD4* balance, const COORD4* handle, const COORD4* tip,
                                  const cSample& from, const cSample& to, cMove& move)
{
    float time = to.mTime - from.mTime;
    if (time - 0.0000001f < 0.0f) {
        move.mValid = 0;
        return;
    }
    float rate = 1.0f / time;
    COORD4 fromBalance, fromHandle, fromTip, toBalance, toHandle, toTip;
    MATRIX4_vect4mult(balance, &from.mTransform.m, &fromBalance);
    MATRIX4_vect4mult(handle, &from.mTransform.m, &fromHandle);
    MATRIX4_vect4mult(tip, &from.mTransform.m, &fromTip);
    MATRIX4_vect4mult(balance, &to.mTransform.m, &toBalance);
    MATRIX4_vect4mult(handle, &to.mTransform.m, &toHandle);
    MATRIX4_vect4mult(tip, &to.mTransform.m, &toTip);
    COORD3 velocity = Subtract(DropW(toBalance), DropW(fromBalance));
    ScaleBy(velocity, rate);
    move.mVelocity = velocity;
    move.mSpin = GetSpinBetween(DropW(fromHandle - fromBalance), DropW(toHandle - toBalance), rate);
    move.mValid = 1;
}

// The spin that turns one direction into another: the axis, as long as the turn is fast in radians
// a second. rate is how many times a second the turn is made.
COORD3 GetSpinBetween(const COORD3& from, const COORD3& to, float rate)
{
    COORD3 axis;
    float angle = AngleBetweenVectors(from, to);
    if (angle < 0.000001 && angle > -0.000001) {
        axis = gZeroCoord3;
    } else {
        axis = CrossProduct(from, to);
        v3unit(&axis, &axis);
        ScaleBy(axis, angle);
        ScaleBy(axis, rate);
    }
    return axis;
}

// Works out how the bat moves now from all its samples, the newest ones counting for the most.
void cBatPoseHistory::GetMotion(const COORD4* balance, const COORD4* handle, const COORD4* tip,
                                COORD3* velocity, COORD3* spin)
{
    ClearMoves();
    int sample = mCurrent;
    int oldest = GetOldestIndex();
    if (sample == -1 || oldest == -1) {
        *velocity = gZeroCoord3;
        *spin = gZeroCoord3;
        return;
    }
    int next = sample;
    int count = 0;
    while (next != oldest && mSamples[sample = GetPreviousIndex(next)].mValid) {
        MeasureMove(balance, handle, tip, mSamples[sample], mSamples[next], mMoves[count]);
        count++;
        next = sample;
        if (count > mCount - 1)
            break;
    }
    COORD3 totalVelocity = gZeroCoord3;
    COORD3 totalSpin = gZeroCoord3;
    int total = 0;
    for (int i = 0; i < mCount - 1; i++) {
        int age = i - 1;
        int weight = (mCount - age) * 10;
        if (mMoves[i].mValid) {
            total += weight;
            AddTo(totalVelocity, Scale(mMoves[i].mVelocity, weight));
            AddTo(totalSpin, Scale(mMoves[i].mSpin, weight));
        }
    }
    if (total) {
        float share = 1.0f / total;
        ScaleBy(totalVelocity, share);
        ScaleBy(totalSpin, share);
    }
    *velocity = totalVelocity;
    *spin = totalSpin;
}

// Makes the bat with what draws it and its shadow.
cBatActor::cBatActor(cTPScene* scene)
    : cAnimActor(5, scene), mScene(scene)
{
    Init();
    new (0) cBatRenderClient(23, this, scene);
    cBatShadowRenderClient* shadow = new (0) cBatShadowRenderClient(27, this, scene);
    shadow->SetModel(lbl_8061E978->CopyBatShadowModel());
}

cBatActor::~cBatActor()
{
}

// Puts the bat back to one that lies still, whole and with nobody.
void cBatActor::Init()
{
    cAnimActor::Init();
    SetQuat(gIdentityQuat);
    mDrawnTransform.BuildIdentity();
    mHasHitGround = 0;
    mDrawnPlayer = 0;
    mDrawnBatKind = BAT_WHOLE;
    mDrawnBatColour = 0;
    mPlayer = 0;
    mBatColour = 0;
    mBatKind = BAT_WHOLE;
    mPoseState = BAT_IDLE;
    AttachToPlayer(0);
    mHistory.Reset();
}

// Restarts this bat when the scene is reset.
void cBatActor::Reset()
{
    Init();
}

// A holder supplies the bat's pose until it is detached.
void cBatActor::AttachToPlayer(cPlayer* player)
{
    if (player != 0)
        SetModelNoPose(0);
    mPlayer = player;
    if (player != 0)
        mPoseState = BAT_IN_HAND;
    else if (mPoseState == BAT_IN_HAND)
        mPoseState = BAT_IDLE;
}

// Shows or hides the bat. One that appears lies still at first.
void cBatActor::SetModelNoPose(int noPose)
{
    if (!noPose)
        mPoseState = BAT_IDLE;
    mModelNoPose = noPose;
}

// Makes this a whole bat or a part of a broken one.
void cBatActor::SetBatKind(int kind)
{
    mBatKind = kind;
}

static const COORD4 sBatHandle = {-3.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatTip = {26.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatBalance = {20.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatBarrelNearEnd = {10.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatBarrelTip = {26.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatBarrelBalance = {18.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatHandleNearEnd = {-3.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatHandleBreak = {9.0f, 0.0f, 0.0f, 1.0f};
static const COORD4 sBatHandleBalance = {3.0f, 0.0f, 0.0f, 1.0f};

// The point that a loose bat turns around, in the bat's own space.
const COORD4* cBatActor::GetBalancePoint()
{
    if (mBatKind == BAT_WHOLE)
        return &sBatBalance;
    if (mBatKind == BAT_BROKEN_BARREL)
        return &sBatBarrelBalance;
    return &sBatHandleBalance;
}

// The end of the bat, or of its broken part, that is nearer to the hands.
const COORD4* cBatActor::GetHandlePoint()
{
    if (mBatKind == BAT_WHOLE)
        return &sBatHandle;
    if (mBatKind == BAT_BROKEN_BARREL)
        return &sBatBarrelNearEnd;
    return &sBatHandleNearEnd;
}

// The other end.
const COORD4* cBatActor::GetTipPoint()
{
    if (mBatKind == BAT_WHOLE)
        return &sBatTip;
    if (mBatKind == BAT_BROKEN_BARREL)
        return &sBatBarrelTip;
    return &sBatHandleBreak;
}

// How thick the bat is at the first end.
float cBatActor::GetHandleRadius()
{
    if (mBatKind == BAT_BROKEN_BARREL)
        return 1.25f;
    return 1.0f;
}

// How thick it is at the other end.
float cBatActor::GetTipRadius()
{
    if (mBatKind == BAT_BROKEN_HANDLE)
        return 1.25f;
    return 1.35f;
}

// Puts the bat in the holder's hand, and keeps the place for when it leaves the hand.
void cBatActor::UpdateAttachedPose()
{
    if (mPlayer) {
        EAGL::Transform hand;
        COORD3 position;
        mPlayer->mNodeAB8->GetNodeTransform(lbl_806EF9C4, &hand, 3);
        cQuat rotation;
        ExtractBatPose(&hand.m, &rotation, &position);
        SetPosition(position);
        SetQuat(rotation);
        float time = GetScene()->GetFrameTime();
        mHistory.Record(hand, time);
    }
}

// Moves the bat for this frame with the holder's hand, or on its own when it is loose.
void cBatActor::ClientSlot5()
{
    switch (mPoseState) {
    case BAT_IDLE:
        break;
    case BAT_IN_HAND:
        UpdateAttachedPose();
        break;
    case BAT_LOOSE:
        UpdateLoosePose();
        break;
    case BAT_AT_REST:
        UpdateStationaryPose();
        break;
    }
}

// Moves three points of a loose bat one frame on, and lets gravity pull at the bat.
void cBatActor::MoveContactPoints(COORD4* balance, COORD4* handle, COORD4* tip)
{
    COORD4 step = MakePoint(Scale(mVelocity, 1.0f / 60.0f), 1.0f);
    *balance = *balance + step;
    balance->w = 1.0f;
    *handle = *handle + step;
    handle->w = 1.0f;
    *tip = *tip + step;
    tip->w = 1.0f;
    AddTo(mVelocity, sGravityPerFrame);
}

// A bat at rest stays where it is.
void cBatActor::UpdateStationaryPose()
{
}

// Whether an end of the bat is down on the ground. The first time that one is, the scene's
// listeners hear of it.
int cBatActor::TouchesGround(const COORD4* point, float radius)
{
    cStadium* stadium = mScene->mStadium;
    float height = stadium->GetHeight(DropW(*point));
    if (point->y - height <= GetHandleRadius()) {
        if (!mHasHitGround) {
            cBatGroundEvent event(DropW(*point));
            RaiseEvent(this, BATEVENT_COLLISIONWITHGROUND, &event, 0, 0);
            mHasHitGround = 1;
        }
        return 1;
    }
    return 0;
}

// Moves a loose bat one frame on: its balance point flies, both ends turn around it, and the ground
// throws them back.
void cBatActor::UpdateLoosePose()
{
    const EAGL::Transform* transform = GetCachedTransform();
    COORD4 handle = *GetHandlePoint();
    COORD4 tip = *GetTipPoint();
    COORD4 balance = *GetBalancePoint();
    MATRIX4_vect4mult(&handle, &transform->m, &handle);
    MATRIX4_vect4mult(&tip, &transform->m, &tip);
    MATRIX4_vect4mult(&balance, &transform->m, &balance);
    COORD4 fromBalance = balance;
    COORD4 fromHandle = handle;
    COORD4 fromTip = tip;
    RotateContactPoints(&balance, &handle, &tip);
    MoveContactPoints(&balance, &handle, &tip);
    HitGround(&fromBalance, &fromHandle, &fromTip, &balance, &handle, &tip);
    cQuat turn = QuatBetween(gUnitX, DropW(tip - balance));
    EAGL::Transform rotation;
    rotation.BuildQuatTrans((const COORD4*)&turn, &gZeroCoord4);
    COORD4 offset = *GetBalancePoint() * -1.0f;
    MATRIX4_vect4mult(&offset, &rotation.m, &offset);
    SetPosition(DropW(offset + balance));
    SetQuat(turn);
}

// Lets the ground throw back the ends of a loose bat that are on it. With both ends down the bat
// loses most of its speed and comes to rest once it hardly bounces.
void cBatActor::HitGround(const COORD4* fromBalance, const COORD4* fromHandle,
                          const COORD4* fromTip, COORD4* balance, COORD4* handle,
                          COORD4* tip)
{
    int isHandleDown = TouchesGround(handle, GetHandleRadius());
    int isTipDown = TouchesGround(tip, GetTipRadius());
    if (isHandleDown && isTipDown) {
        if (mVelocity.y < 0.0f)
            mVelocity.y *= -0.25f;
        else
            mVelocity.y *= 0.25f;
        ScaleBy(mSpin, 0.1f);
        if (mVelocity.y < 10.0f) {
            mVelocity = gZeroCoord3;
            mSpin = gZeroCoord3;
            mPoseState = BAT_IDLE;
        }
    } else {
        if (isHandleDown)
            BounceEnd(fromHandle, fromTip, fromBalance, handle, tip, balance, GetHandleRadius(),
                      GetTipRadius());
        if (isTipDown)
            BounceEnd(fromTip, fromHandle, fromBalance, tip, handle, balance, GetTipRadius(),
                      GetHandleRadius());
    }
}

// Throws one end of a loose bat back from the ground. The other end and the balance point follow so
// that the bat keeps its length, and what they moved in the frame gives the new speed and spin.
void cBatActor::BounceEnd(const COORD4* from, const COORD4* fromOther, const COORD4* fromBalance,
                          COORD4* end, COORD4* other, COORD4* balance, float radius,
                          float otherRadius)
{
    const float barrelBounce = 0.75f;
    const float bounce = 0.5f;
    const float speedKept = 0.5f;
    const float spinKept = 0.83f;
    float used = bounce;
    if (mBatKind == BAT_BROKEN_BARREL)
        used = barrelBounce;
    cStadium* stadium = mScene->mStadium;
    float ground = stadium->GetHeight(DropW(*end));
    if (end->y <= radius + ground) {
        COORD3 along = DropW(*other - *end);
        v3unit(&along, &along);
        end->y = ground + radius + used * (ground + radius - end->y);
        float length = Length(*from - *fromOther);
        float arm = Length(*from - *fromBalance);
        COORD3 line = DropW(*other - *end);
        COORD3 direction;
        v3unit(&line, &direction);
        *other = *end + MakePoint(Scale(direction, length), 1.0f);
        *balance = *end + MakePoint(Scale(direction, arm), 1.0f);
        mVelocity = Scale(Scale(DropW(*balance - *fromBalance), speedKept), 60.0f);
        mSpin = Scale(GetSpinBetween(DropW(*from - *fromBalance), DropW(*end - *balance), 60.0f),
                      spinKept);
    }
}

// Turns the two contact points around the bat's pivot by one frame of its spin.
void cBatActor::RotateContactPoints(const COORD4* pivot, COORD4* first, COORD4* second)
{
    const COORD3& spin = mSpin;
    float speed = Sqrt(spin.x * spin.x + spin.y * spin.y + spin.z * spin.z);
    if (speed >= 0.0001f) {
        EAGL::Transform transform;
        transform.BuildIdentity();
        transform.AppendTranslate(-pivot->x, -pivot->y, -pivot->z);
        transform.AppendRotate(speed * sBatSpinDegreesPerFrame, mSpin.x, mSpin.y, mSpin.z);
        transform.AppendTranslate(pivot->x, pivot->y, pivot->z);
        MATRIX4_vect4mult(first, &transform.m, first);
        MATRIX4_vect4mult(second, &transform.m, second);
    }
}

void ExtractBatRotation(const MATRIX4* matrix, cQuat* rotation);

// Takes the rotation of the bat's local axis and its location from the pose transform.
void ExtractBatPose(const MATRIX4* matrix, cQuat* rotation, COORD3* position)
{
    ExtractBatRotation(matrix, rotation);
    position->x = matrix->m44[3][0];
    position->y = matrix->m44[3][1];
    position->z = matrix->m44[3][2];
}

// The turn that points the bat's length the way it points in the transform.
void ExtractBatRotation(const MATRIX4* matrix, cQuat* rotation)
{
    COORD4 along;
    MATRIX4_vect4mult(&kUnitX4, matrix, &along);
    COORD3 direction = DropW(along);
    *rotation = QuatBetween(gUnitX, direction);
}

// The shortest turn from one direction to another.
cQuat QuatBetween(const COORD3& from, const COORD3& to)
{
    float angle = AngleBetweenVectors(from, to);
    if (angle < 0.000001 && angle > -0.000001)
        return gIdentityQuat;
    return QuatFromAxisAngle(CrossProduct(from, to), angle);
}

// Lets the barrel of a broken bat fly off, to the side that the batter faces. handle is where it
// broke and along the way to its end.
void cBatActor::BreakOff(const COORD3& handle, COORD3 along, int leftHanded)
{
    mHasHitGround = 0;
    mPoseState = BAT_LOOSE;
    cQuat turn = QuatBetween(gUnitX, along);
    SetPosition(handle);
    SetQuat(turn);
    COORD3 direction;
    direction = CrossProduct(gUnitY, along);
    v3unit(&direction, &direction);
    if (leftHanded)
        ScaleBy(direction, -1.0f);
    direction.y += 0.1f;
#line 817 "C:/mvp2004/source/common/ai/physics/bat.cpp"
    mVelocity = Scale(direction, 600.0f + mScene->RandomFloat(300.0f, __FILE__, __LINE__));
    const EAGL::Transform* transform = GetCachedTransform();
    COORD4 spin = kUnitY4;
    if (leftHanded)
        spin *= -1.0f;
    MATRIX4_vect4mult(&spin, &transform->m, &spin);
    mSpin = DropW(spin);
#line 827 "C:/mvp2004/source/common/ai/physics/bat.cpp"
    ScaleBy(mSpin, 20.0f + mScene->RandomFloat(10.0f, __FILE__, __LINE__));
}

// Lets go of the bat, which flies on the way the hand moved it.
void cBatActor::Drop()
{
    UpdateAttachedPose();
    mHasHitGround = 0;
    mPoseState = BAT_LOOSE;
    AttachToPlayer(0);
    cQuat rotation;
    COORD3 position;
    mHistory.GetNewestPose(&rotation, &position);
    SetQuat(rotation);
    SetPosition(position);
    mHistory.GetMotion(GetBalancePoint(), GetHandlePoint(), GetTipPoint(), &mVelocity, &mSpin);
}

// Shows the part of the model that this bat is. A broken bat's model has two: the handle's end and
// the barrel.
void cBatActor::ShowPart(RenderModelGroupSlots* groups)
{
    if (mDrawnBatKind == BAT_WHOLE) {
        groups->EnableAll();
    } else if (mDrawnBatKind == BAT_BROKEN_HANDLE) {
        groups->Enable(0);
        groups->Disable(1);
    } else if (mDrawnBatKind == BAT_BROKEN_BARREL) {
        groups->Disable(0);
        groups->Enable(1);
    }
}

// Gives what draws the bat the model to show in this layer, whole or broken.
void cBatActor::SetUpModels()
{
    cActorRenderClient* bat = (cActorRenderClient*)mModel.FindPart(23);
    bat->SetModel(lbl_8061E978->CopyFirstResourceModel(mDrawnBatColour));
    cActorRenderClient* shadow = (cActorRenderClient*)mModel.FindPart(27);
    if (mDrawnBatKind == BAT_WHOLE)
        bat->SetModel(lbl_8061E978->CopyFirstResourceModel(mDrawnBatColour));
    else
        bat->SetModel(lbl_8061E978->CopySecondResourceModel(mDrawnBatColour));
    COORD4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    bat->SetDiffuse(bat->GetModel(), white);
    ShowPart(bat->mShown.GetGroupSlots());
    ShowPart(shadow->mShown.GetGroupSlots());
}

// Lights the bat as the players are.
void cBatActor::Light()
{
    cActorRenderClient* bat = (cActorRenderClient*)mModel.FindPart(23);
    cBeastLight::Get()->LightPlayer(bat, 0, 0, 1, mScene->mDrawnLayer, mScene->mDrawnTrack, 0,
                                    0.0f);
}

// Draws the bat when nobody holds it in the layer being drawn.
void cBatActor::Update()
{
    if (!gDrawPlayers || mDrawnPlayer || mNoPose ||
        GetScene()->mDrawnLayer->mViewport->mLowDetail)
        return;
    SetUpModels();
    Light();
    if (!lbl_8061C9F8) {
        EAGL::TevStage::SetPS2StyleOverBright(true, false);
        cAnimActor::Update();
        EAGL::TevStage::SetPS2StyleOverBright(false, false);
    }
}

// Draws the bat in the holder's hand.
void cBatActor::Draw()
{
    if (!gDrawPlayers || !mDrawnPlayer)
        return;
    EAGL::Transform hand;
    mDrawnPlayer->mNodeAB8->GetNodeTransform(lbl_806EF9C4, &hand, 1);
    mDrawnTransform = hand;
    SetUpModels();
    Light();
    cAnimActor::Update();
}

// Records the track streams and blend weight in the animation base.
void cBatActor::SetTrack(int track, const unsigned int* from, const unsigned int* to,
                         float weight)
{
    cAnimActor::SetTrack(track, from, to, weight);
}

// Takes the pose of one layer: which bat it is there, and who holds it.
void cBatActor::ApplyTrack(int track)
{
    const unsigned int* from = 0;
    const unsigned int* to = 0;
    cAnimActor::ApplyTrack(track, &from, &to);
    if (mNoPose) {
        mDrawnPlayer = 0;
        return;
    }
    const unsigned int* fromWord = from;
    const unsigned int* toWord = to;
    const unsigned int** fromStream = &fromWord;
    const unsigned int** toStream = &toWord;
    float weight = GetTrack(track)->mWeight;
    mDrawnBatColour = *(*fromStream)++;
    (*toStream)++;
    mDrawnBatKind = *(*fromStream)++;
    (*toStream)++;
    unsigned char fromPlayer = *(*fromStream)++;
    int fromSide = *(*fromStream)++;
    unsigned char player = *(*toStream)++;
    int side = *(*toStream)++;
    cTPScene* scene = GetScene();
    if (weight < 0.5f) {
        player = fromPlayer;
        side = fromSide;
    }
    if (scene->mMode == 1)
        mDrawnPlayer = scene->GetSinglePlayer();
    else if (player == 0xFF)
        mDrawnPlayer = 0;
    else
        mDrawnPlayer = scene->GetRosterPlayer(side, player);
}

// Clearing a track also marks the bat as having no pose.
void cBatActor::ClearTrack(int track)
{
    ResetTrack(track);
    SetNoPose(1);
}

// Saves the bat kind and the holder's roster identity with the animation pose.
int cBatActor::SavePose(unsigned int** stream)
{
    if (!mModelNoPose) {
        cAnimActor::SavePose(stream);
        unsigned int* out = *stream;
        unsigned int player = 0xFF;
        int team = 0;
        if (mPlayer != 0) {
            player = (unsigned char)mPlayer->mByte70C;
            team = mPlayer->mInt708;
        }
        SaveWord(&out, mBatColour);
        SaveWord(&out, mBatKind);
        SaveWord(&out, player);
        SaveWord(&out, team);
        *stream = out;
        return 1;
    }
    return 0;
}

cBatPhysicsActor::~cBatPhysicsActor()
{
}

// Stores the word the scene clears at reset.
void cBatPhysicsActor::SetResetWord(int value)
{
    mUnk404 = value;
}

// Stores model-pose availability for the motion actor.
void cBatPhysicsActor::SetModelNoPose(int noPose)
{
    mModelNoPose = noPose;
}

// Advances the bat's motion before rendering the resulting pose.
void cBatPhysicsActor::ClientSlot5()
{
    cBatMotion::Update();
}

// Clears the motion actor's reset word when the scene resets.
void cBatPhysicsActor::Reset()
{
    SetResetWord(0);
}

// The physics actor's update slot has no additional animation work.
void cBatPhysicsActor::Update()
{
}

// Records the track streams and blend weight in the animation base.
void cBatPhysicsActor::SetTrack(int track, const unsigned int* from, const unsigned int* to,
                                float weight)
{
    cAnimActor::SetTrack(track, from, to, weight);
}

// The motion actor does not take its pose from an animation track.
void cBatPhysicsActor::ApplyTrack(int)
{
}

// Clearing a track also marks the motion actor as having no pose.
void cBatPhysicsActor::ClearTrack(int track)
{
    ResetTrack(track);
    SetNoPose(1);
}

// The motion actor writes no pose to the animation stream.
int cBatPhysicsActor::SavePose(unsigned int**)
{
    return 0;
}
