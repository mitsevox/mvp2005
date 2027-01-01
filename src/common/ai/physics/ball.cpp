// ball.cpp: the baseball: its flight, its bounces and spin, and how it is drawn (EA's
// C:/mvp2004/source/common/ai/physics/ball.cpp).
#include "common/ai/physics/ball.h"
#include "common/ai/physics/balltuning.h"
#include "gamelib/animlib/animinfo.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/collider.h"
#include "common/ai/physics/throwsolver.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/cameraview.h"
#include "common/clamp.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/geomlib/constraintgroup.h"
#include "eagl/tevstage.h"
#include "gc/exception/floatcolor.h"
#include "common/render/actorrenderclient.h"
#include "common/animation/animclientregistry.h"
#include "common/render/debugtext.h"
#include "common/render/native_render_api.h"
#include "common/render/beastlight.h"
#include "common/render/particles.h"
#include "common/interface/animationpreview.h"
#include "common/interface/pitchmeter.h"
#include "common/render/scenerender.h"
#include "gc/exception/gameglobals.h"
#include "gc/exception/gameloop.h"
#include <math.h>

int gUnusedBallWord2; // nothing reads this
// The tuning of throws and of the way the ball is turned in the hand.
cBallTunables* gBallTuning;
int gUnusedBallWords[8]; // nothing reads these
// Debug menu: the way that the ball will go is drawn.
bool gDrawBallPath = false;
int gUnusedBallWord1 = 0; // nothing reads this
// Whether the last hit has come down, and where.
int gHitHasLanded = 0;
COORD3 gHitLandingPoint = gZeroCoord3;
// The name the tuning record is filed under.
static const unsigned int gBallTuningName = HashString("ball", 0);
// A throw on its way in the table of throws goes on until the ball stops.
extern int gThrowRollsToStop;
extern float gStoppedSpeedSquared;

// What a ballpark does to the ball, by day and by night.
struct cBallparkConditions {
    int mStadium;                   // 0x00
    int mNightStadium;              // 0x04
    const cBallSurface* mSurface;   // 0x08
    const cBallWall* mWall;         // 0x0C
    const cBallAir* mAir;           // 0x10
};
// The ground, walls and air of a ballpark that is like most.
static const cBallSurface kDefaultBallSurface = { 0.55f, 0.65f, 0.009f, 1.0f, 0.3f };
static const cBallWall kDefaultBallWall = { 0.925f };
static const cBallAir kDefaultBallAir = { 0.00014f, 0.00014f, 0.38f };
// The faster ground of two domes, a wall that takes less speed from the ball and the thin air of a
// high ballpark.
static const cBallSurface kTurfBallSurface = { 0.5f, 0.5f, 0.007f, 0.05f, 0.4f };
static const cBallWall kLivelyBallWall = { 0.85f };
static const cBallAir kThinBallAir = { 0.00012f, 0.00012f, 0.35f };
static const cBallparkConditions kBallparkConditions[58] = {
    { STADIUM_ANAHDAY, STADIUM_ANAHNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_ARLIDAY, STADIUM_ARLINITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_BANKDAY, STADIUM_BANKNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_BUSHDAY, STADIUM_BUSHNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_ORIODAY, STADIUM_ORIONITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_GABADAY, STADIUM_GABANITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_COMEDAY, STADIUM_COMENITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_USCEDAY, STADIUM_USCENITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_RFKSDAY, STADIUM_RFKSNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_FENCDAY, STADIUM_FENCDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_CINEDAY, STADIUM_CINEDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_COORDAY, STADIUM_COORNITE, &kDefaultBallSurface, &kDefaultBallWall, &kThinBallAir },
    { STADIUM_DODGDAY, STADIUM_DODGNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_FENWDAY, STADIUM_FENWNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_JACODAY, STADIUM_JACONITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_KAUFDAY, STADIUM_KAUFNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_MILLDAY, STADIUM_MILLNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_NETWDAY, STADIUM_NETWNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_SBCPDAY, STADIUM_SBCPNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_PNCPDAY, STADIUM_PNCPNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_PROPDAY, STADIUM_PROPNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_PETODAY, STADIUM_PETONITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_SAFEDAY, STADIUM_SAFENITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_SHEADAY, STADIUM_SHEANITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_SKYDDAY, STADIUM_SKYDNITE, &kTurfBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_TURNDAY, STADIUM_TURNNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_MINUDAY, STADIUM_MINUNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_CITIDAY, STADIUM_CITINITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_WRIGDAY, STADIUM_WRIGNITE, &kDefaultBallSurface, &kLivelyBallWall, &kDefaultBallAir },
    { STADIUM_YANKDAY, STADIUM_YANKNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_METRDOME, STADIUM_METRDOME, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_OLYMDOME, STADIUM_OLYMDOME, &kTurfBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_TROPDOME, STADIUM_TROPDOME, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_HIRANITE, STADIUM_HIRANITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_ASTRDOME, STADIUM_ASTRDOME, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_CROSDAY, STADIUM_CROSDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_FORBDAY, STADIUM_FORBDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_GRIFDAY, STADIUM_GRIFDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_CITIDAY, STADIUM_CITINITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_POLODAY, STADIUM_POLODAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_SHIBDAY, STADIUM_SHIBDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_SPOTDAY, STADIUM_SPOTDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_TIGRNITE, STADIUM_TIGRNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_A001DAY, STADIUM_A001DAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_A002DAY, STADIUM_A002DAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_A003DAY, STADIUM_A003DAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_AAA1NITE, STADIUM_AAA1NITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_AAA2NITE, STADIUM_AAA2NITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_AAA3NITE, STADIUM_AAA3NITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_AA01NITE, STADIUM_AA01NITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_AA02NITE, STADIUM_AA02NITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_AA03NITE, STADIUM_AA03NITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_MIN1DAY, STADIUM_MIN1DAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_MIN2DAY, STADIUM_MIN2DAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_VETEDAY, STADIUM_VETEDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_QUALNITE, STADIUM_QUALNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_CLEVDAY, STADIUM_CLEVDAY, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
    { STADIUM_METPNITE, STADIUM_METPNITE, &kDefaultBallSurface, &kDefaultBallWall, &kDefaultBallAir },
};

// 1 for a number above 0, -1 for one below it.
static inline float SignOrZero(float value)
{
    if (value > 0.0f)
        return 1.0f;
    else if (value < 0.0f)
        return -1.0f;
    return 0.0f;
}

static inline float QuatDot(const cQuat& a, const cQuat& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

static inline float Length(const cQuat& q)
{
    float lengthSquared = QuatDot(q, q);
    return sqrtf(lengthSquared);
}

// The rotation a part of the way from one to another, the short way round.
static inline void BlendQuats(cQuat& result, const cQuat& from, const cQuat& to, float t)
{
    if (QuatDot(from, to) > 0.0f) {
        result.x = from.x + t * (to.x - from.x);
        result.y = from.y + t * (to.y - from.y);
        result.z = from.z + t * (to.z - from.z);
        result.w = from.w + t * (to.w - from.w);
    } else {
        result.x = from.x - t * (to.x + from.x);
        result.y = from.y - t * (to.y + from.y);
        result.z = from.z - t * (to.z + from.z);
        result.w = from.w - t * (to.w + from.w);
    }
    float scale = 1.0f / Length(result);
    result.x *= scale;
    result.y *= scale;
    result.z *= scale;
    result.w *= scale;
}

// How fast a rotation changes while the object spins: the axis it turns around, as long as it turns
// fast in radians a second.
static inline cQuat SpinRate(const COORD3& spin, const cQuat& q)
{
    cQuat rate;
    rate.w = 0.5f * (-spin.x * q.x - spin.y * q.y - spin.z * q.z);
    rate.x = 0.5f * (spin.x * q.w + spin.y * q.z - spin.z * q.y);
    rate.y = 0.5f * (spin.y * q.w + spin.z * q.x - spin.x * q.z);
    rate.z = 0.5f * (spin.z * q.w + spin.x * q.y - spin.y * q.x);
    return rate;
}

static inline cQuat Scale(const cQuat& q, float s)
{
    return q * s;
}

static inline cQuat Add(const cQuat& a, const cQuat& b)
{
    return a + b;
}

// The same rotation at length 1.
static inline COORD4 Normalize(const cQuat& v)
{
    float length = Sqrt(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    if (length != 0.0f)
        return v / length;
    return gZeroCoord4;
}

// The turn part of the way from one pose to another.
static inline void InterpolateTurn(cQuat& result, const cBallPose& from, const cBallPose& to,
                                   float t)
{
    BlendQuats(result, from.GetOrientation(), to.GetOrientation(), t);
}

// A throw at a target below the ground bounces after this share of the way, and at most so many
// inches short of it.
float gShortThrowShare = 0.75f;
float gShortThrowLimit = 96.0f;
extern const COORD3 gUnitX;
extern const COORD3 gUnitZ;
extern float gBatPlane;
// How much of the way to its new place the ball in a hand is drawn, when it is smoothed.
float gHeldBallSmoothing = 0.5f;

extern "C" {
void MATRIX4_vect3mult(const COORD3* point, const MATRIX4* matrix, COORD4* result);
}

// The distance along the ground between two points.
static inline float FlatDistance(const COORD3& a, const COORD3& b)
{
    return Sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

// A copy of a vector, made one number at a time.
static inline COORD3 MakeCoords(const COORD3& v)
{
    COORD3 r;
    r.x = v.x;
    r.y = v.y;
    r.z = v.z;
    return r;
}

// The same without the fourth number.
static inline COORD3 MakeCoords(const COORD4& v)
{
    COORD3 r;
    r.x = v.x;
    r.y = v.y;
    r.z = v.z;
    return r;
}

// The part of the ball's speed into the surface comes back as the two materials' bounce.
static inline GeomVec4 BounceBack(const COORD4& velocity, GeomIntersectionRecord* hit)
{
    float into;
    float bounce;
    bounce = hit->mMaterialA->mBounce * hit->mMaterialB->mBounce;
    into = v3dot(v4xyz(hit->mPlane), v4xyz(velocity));
    return GeomVec4(
        v3sub(v4xyz(velocity), v3scale(v3scale(v4xyz(hit->mPlane), bounce + 1.0f), into)), 0.0f);
}

// How fast the ball leaves what it hit. The materials' friction works against the way the surface
// itself is sliding, and the softer of the two takes its share of what is left.
static inline COORD4 BounceOffBody(GeomIntersectionRecord* hit, const COORD4& velocity)
{
    GeomVec4 result = BounceBack(velocity, hit);
    float friction;
    float kept;
    float slideSquared;
    float slideSpeed;
    friction = hit->mMaterialA->mFriction * hit->mMaterialB->mFriction;
    float across = v3dot(v4xyz(hit->mUnk58), v4xyz(hit->mPlane));
    GeomVec3 slide = v3sub(v4xyz(hit->mUnk58), v3scale(v4xyz(hit->mPlane), across));
    slideSquared = v3dot(slide, slide);
    slideSpeed = fsqrt(slideSquared);
    v4subfrom(&result, GeomVec4(v3scale(slide, friction), 0.0f));
    if (hit->mMaterialA->mSpeedLoss >= hit->mMaterialB->mSpeedLoss)
        kept = 1.0f - hit->mMaterialA->mSpeedLoss;
    else
        kept = 1.0f - hit->mMaterialB->mSpeedLoss;
    v4scaleby(&result, kept);
    return result;
}

// How long a throw takes, as the ball's throw solver has it.
inline float cBallFlight::GetThrowTime(cPlayer* player, const COORD3& from, const COORD3& to,
                                       float speed)
{
    return mActor->mScene->mThrowSolver->GetThrowTime(mActor, player, from, to, speed);
}

// The ball starts out in nobody's hands. Only a ball that keeps its path needs room for it.
cBallActor::cBallActor(cTPScene* scene, int mode)
    : cAnimActor(scene), mScene(scene)
{
    int slot = FindAnimOwnerSlot(scene) - 1;
    mOwnerSlot = slot == 0 ? 0 : 5;
    mPitchPath = 0;
    mFlagBits.mHitSomebody = 0;
    mFlagBits.mHitBatter = 0;
    if (mode)
        mPitchPath = new (0) cPitchPathPoint[kPathPoints];
    mFlight = new (0) cBallFlight(this, mode);
    mAttachedPlayer = 0;
    mLastBodyHitFrame = 0;
    Init();
}

cBallActor::~cBallActor()
{
    delete[] mPitchPath;
    if (mFlight) {
        delete mFlight;
        mFlight = 0;
    }
}

// Reloads ball tuning and prepares the flight model for the scene.
void cBallActor::LoadSceneTuning()
{
    gBallTuning = cBallTunables::Find(gBallTuningName);
    mFlight->InitSceneFlight();
    mTrailStrength = 0.0f;
}

// Moves the ball by one frame.
void cBallActor::UpdateFrame()
{
    Advance(0, 1.0f / 60.0f);
}

// Draws the ball in one layer, unless a player who has it in the hand draws it. In the game's own
// layer a round picture that faces the camera is drawn over the model, always as large on the
// screen, so that a ball far away can still be seen.
void cBallActor::Update()
{
    if (!ShouldUpdateBall())
        return;
    if (mNoPose || gHideBall || mDrawingPlayer)
        return;
    cTPScene* scene = mScene;
    mShownTransform.m.m44[3][0] = 0.0f;
    cPresentationView* view = scene->mDrawnLayer;
    int track = scene->mDrawnTrack;
    COORD3 position = GetPose()->GetPosition();
    if (gIsShowdown && !view->mViewPort->IsSphereInView(position, 1.0f))
        return;
    if (track == 1 && scene->mMode != 1) {
        COORD3 up, side;
        view->mCameraView->BuildHeadingPlane(&up, &side, &position);
        float size = 1.0f;
        COORD3 center = view->ProjectToScreen(position);
        COORD3 top;
        top.x = position.x + size * up.x;
        top.y = position.y + size * up.y;
        top.z = position.z + size * up.z;
        top = view->ProjectToScreen(top);
        float left, bottom, width, height, nearZ, farZ;
        view->mViewPort->GetShape(left, bottom, width, height, nearZ, farZ);
        float length = Sqrt((top.x - center.x) * (top.x - center.x) * width * width +
                            (top.y - center.y) * (top.y - center.y) * height * height);
        size = size / length;
        if (gIsShowdown)
            size *= 1.5f;
        else
            size *= 4.0f;
        COORD3 a, b, c, d;
        a.x = position.x + size * (-side.x - up.x);
        a.y = position.y + size * (-side.y - up.y);
        a.z = position.z + size * (-side.z - up.z);
        b.x = position.x + size * (side.x - up.x);
        b.y = position.y + size * (side.y - up.y);
        b.z = position.z + size * (side.z - up.z);
        c.x = position.x + size * (-side.x + up.x);
        c.y = position.y + size * (-side.y + up.y);
        c.z = position.z + size * (-side.z + up.z);
        d.x = position.x + size * (side.x + up.x);
        d.y = position.y + size * (side.y + up.y);
        d.z = position.z + size * (side.z + up.z);
        COORD4 area;
        area.x = 0.0f;
        area.y = 0.0f;
        area.z = 1.0f;
        area.w = 1.0f;
        cFloatColor color(1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        gSharedRenderClient->mGroup = mOwnerSlot;
        gRenderManager->GetDepthOfField().DrawQuad(gAssetManager->GetBallSpriteTexture(), area, a, b,
                                                 c, d, color);
    }
    COORD4 diffuse = cRenderManager::GlobalDiffuse;
    DrawTrail();
    EAGL::TevStage::SetPS2StyleOverBright(true, false);
    cAnimActor::Update();
    EAGL::TevStage::SetPS2StyleOverBright(false, false);
    cRenderManager::GlobalDiffuse = diffuse;
    if (track == 1)
        DrawShadow();
}

// Colours what is drawn of the path by how near a swing would meet the pitch there: grey out of
// reach, yellow at both ends of the swing and green where it meets the ball best.
void cBallActor::TintNearSwing(const COORD3& point)
{
    if (!mFlagBits.mHasSwingRange)
        return;
    const COORD4 grey = {0.5f, 0.5f, 0.5f, 1.0f};
    const COORD4 yellow = {0.5f, 0.5f, 0.0f, 1.0f};
    const COORD4 green = {0.0f, 0.5f, 0.0f, 1.0f};
    cPlane plane;
    plane.mDistance = 0.0f;
    plane.mNormal = Normalize(MakeCoords(1.0f, 0.0f, 1.0f));
    float offset = SignedPlaneOffset(point, plane);
    cRenderManager::GlobalDiffuse = grey;
    if (offset > mSwingRange.x && offset < mSwingRange.z) {
        float share = 0.0f;
        if (offset >= mSwingRange.y)
            share = (mSwingRange.z - offset) / (mSwingRange.z - mSwingRange.y);
        else
            share = (offset - mSwingRange.x) / (mSwingRange.y - mSwingRange.x);
        share = CLAMP(share, 0.0f, 1.0f);
        cRenderManager::GlobalDiffuse = green * share + yellow * (1.0f - share);
    }
}

// The batter tells where a swing would meet the pitch: from, best and to are distances from home
// plate along the way to the mound.
void cBallActor::SetSwingRange(int enabled, float from, float best, float to)
{
    mFlagBits.mHasSwingRange = enabled;
    mSwingRange.x = from;
    mSwingRange.y = best;
    mSwingRange.z = to;
}

// Where the pitch is on the path that is shown for it, which a bend may have moved. 0 when it is
// not on its way.
int cBallActor::GetPathPoint(COORD3* point)
{
    if (mPitchPath) {
        float time = mScene->mDrawnLayer->GetTime();
        if (mPitchPath[0].mTime + mReleaseTime <= time && time <= mPathOffsetUntil - 1.0f / 60.0f) {
            for (int i = 0; i < kPathPoints - 1; i++) {
                float start = mPitchPath[i].mTime + mReleaseTime;
                float end = mPitchPath[i + 1].mTime + mReleaseTime;
                if (start <= time && end >= time) {
                    COORD3 from = Add(mPitchPath[i].mPosition, mPathOffset);
                    COORD3 to = Add(mPitchPath[i + 1].mPosition, mPathOffset);
                    float length = end - start;
                    if (length > 0.00001f) {
                        float share = (time - start) / length;
                        share = CLAMP(share, 0.0f, 1.0f);
                        *point = Add(Scale(from, 1.0f - share), Scale(to, share));
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

// Draws a ball at each point of the path that the pitch has passed. For a trail they shrink with
// the distance from the ball, all of them are brightened by the same amount, which grows with the
// way the pitch has gone, and only the start of the path is drawn. Returns that amount.
float cBallActor::DrawPath(int isTrail)
{
    int track = mScene->mDrawnTrack;
    cPresentationView* view = mScene->mDrawnLayer;
    cBeastLight* light = cBeastLight::Get();
    int count = kPathPoints;
    cActorRenderClient* part = (cActorRenderClient*)mModel.FindPart(kPartBall);
    EAGL::Model* model = part->mShown.mModel;
    if (isTrail)
        count = GetTrailLength();
    int drawn = 0;
    float glow = 0.0f;
    int first = -1;
    for (int i = kPathPoints - 1; i >= 0; i--) {
        if (view->GetTime() > mPitchPath[i].mTime + mReleaseTime) {
            cPlane plane;
            plane.mDistance = gBatPlane;
            plane.mNormal = Normalize(MakeCoords(1.0f, 0.0f, 1.0f));
            COORD3 point = mPitchPath[i].mPosition;
            if (!isTrail)
                AddTo(point, GetPathOffset());
            float offset = SignedPlaneOffset(point, plane);
            if (offset > -36.0f) {
                COORD4 diffuse = cRenderManager::GlobalDiffuse;
                EAGL::Transform place;
                place.BuildIdentity();
                place.BuildQT(mPitchPath[i].mOrientation.x, mPitchPath[i].mOrientation.y,
                              mPitchPath[i].mOrientation.z, mPitchPath[i].mOrientation.w, point.x,
                              point.y, point.z);
                if (isTrail) {
                    if (first == -1)
                        first = i;
                    float step = 10.0f / count;
                    glow = step * first;
                    glow *= 0.1f;
                    if (first > count)
                        break;
                    cFloatColor color(cRenderManager::GlobalDiffuse, 1.0f);
                    color.SetRed(color.GetRed() + glow);
                    color.SetGreen(color.GetGreen() + glow);
                    color.SetBlue(color.GetBlue() + glow);
                    cRenderManager::GlobalDiffuse = color.GetColor();
                    float sizeStep = 10.0f / count;
                    float size = sizeStep * drawn;
                    size *= 0.1f;
                    size = 1.0f - size;
                    place.PrependScale(size, size, size, 1.0f);
                    light->LightPlayer(part, 0, LIGHT_AREA_FIELD, 1, view, track, 0, 0.0f);
                } else {
                    TintNearSwing(point);
                    light->LightPlayer(part, 0, LIGHT_AREA_FIELD, 1, view, track, 1, 3.0f);
                }
                EAGL::TevStage::SetPS2StyleOverBright(true, false);
                drawn++;
                model->Draw(place.m);
                EAGL::TevStage::SetPS2StyleOverBright(false, false);
                cRenderManager::GlobalDiffuse = diffuse;
                light->LightPlayer(part, 0, LIGHT_AREA_FIELD, 1, view, track, 0, 0.0f);
                if (drawn > count)
                    break;
            }
        }
    }
    return glow;
}

// How strongly the trail of a pitch shows.
void cBallActor::SetTrailStrength(float value)
{
    mTrailStrength = value;
}

// How many points of the path the trail covers.
int cBallActor::GetTrailLength()
{
    return mTrailLength;
}

// How many points of the path to draw as a trail.
void cBallActor::SetTrailLength(int value)
{
    mTrailLength = value;
}

// A hot batter sees more of the pitch: the trail is longer for each hit and home run of this game,
// and for every five pitches of this turn at bat.
int cBallActor::GetDefaultTrailLength()
{
    if (!ShowsTrail())
        return 0;
    int length = 20;
    if (mScene->mMode == 7)
        return 20;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return 20;
    int hits = (int)batter->GetBattingSplitAverage(BATTING_HITS, 2, 0);
    int homeRuns = batter->GetBattingSplitStat(BATTING_HOME_RUNS, 2, 0);
    cPitchLog* log = mScene->mBackend->mConditions->mPitchLog;
    if (log) {
        int number = log->GetAtBatCount(batter->mInt708, batter->mInt704) - 1;
        cAtBat* atBat = log->GetAtBat(batter->mInt708, number, batter->mInt704);
        if (atBat) {
            int pitches = atBat->mPitchCount - 1;
            int score = 0;
            if (hits == 1)
                score = 2;
            else if (hits == 2)
                score = 3;
            else if (hits > 2)
                score = 4;
            if (homeRuns == 1)
                score += 4;
            else if (homeRuns == 2)
                score += 5;
            else if (homeRuns > 2)
                score += 7;
            score += pitches / 5;
            if (score > 14)
                length = 30;
            else if (score > 12)
                length = 29;
            else if (score == 12)
                length = 28;
            else if (score == 11)
                length = 27;
            else if (score == 10)
                length = 26;
            else if (score == 9)
                length = 25;
            else if (score == 8)
                length = 24;
            else if (score == 7)
                length = 23;
            else if (score == 6)
                length = 22;
            else if (score == 5)
                length = 21;
        }
    }
    return length;
}

// Whether the pitcher's rating is one of the four that the ball's own adjustment is for.
bool cBallActor::HasPitcherRatingKind()
{
    int code = mScene->GetPlayer(kSlotPitcher)->cPlayerRatings::Get(0);
    if (code == 2140 || code == 2122 || code == 2125 || code == 2133)
        return true;
    return false;
}

// How far the path that is shown lies from the one the ball flies.
COORD3 cBallActor::GetPathOffset()
{
    return mPathOffset;
}

// The trail is part of a real game, and an option. It is left out when the batter is on a pad that
// feels where the pitch is going.
bool cBallActor::ShowsTrail()
{
    if (mScene->GetMode() == 1 || mScene->GetMode() == 2 || mScene->GetMode() == 3 ||
        mScene->GetMode() == 8 || mScene->GetMode() == 12 ||
        !mScene->mBackend->mSettings->mShowPitchTrail)
        return false;
    return !mScene->mUnk700->mUnk3A4->HasNoBatterPad();
}

// Draws the trail of a pitch in the colour of its kind, and the ball itself brighter the further it
// has come.
void cBallActor::DrawTrail()
{
    if (!ShowsTrail())
        return;
    if (mScene->mReplay->IsActive() && HasPitcherRatingKind() &&
        mScene->mDrawnLayer->GetTime() < mReleaseTime)
        return;
    cPresentationView* view = mScene->mDrawnLayer;
    int track = mScene->mDrawnTrack;
    if (track != 1)
        return;
    cActorRenderClient* part = (cActorRenderClient*)mModel.FindPart(kPartBall);
    cBeastLight* light = cBeastLight::Get();
    mTrailStrength -= 0.1f;
    if (mTrailStrength <= 0.1f) {
        if (light)
            light->LightPlayer(part, 0, LIGHT_AREA_FIELD, 1, view, track, 0, 0.0f);
        return;
    }
    // By the kind of pitch.
    cFloatColor colors[16] = {
        gColorWhite, gColorGreen, gColorRed,   gColorOrange, gColorRed, gColorPurple,
        gColorRed,   gColorPurple, gColorWhite, gColorWhite,  gColorGreen, gColorPurple,
        gColorRed,   gColorGreen, gColorRed,   gColorWhite,
    };
    cFloatColor color = colors[mPitch];
    if (!light)
        return;
    if (mTrailStrength <= 1.0f) {
        cRenderManager::GlobalDiffuse = color.GetColor();
        float glow = DrawPath(1);
        color.SetRed(color.GetRed() + glow);
        color.SetGreen(color.GetGreen() + glow);
        color.SetBlue(color.GetBlue() + glow);
        cRenderManager::GlobalDiffuse = color.GetColor();
        light->LightPlayer(part, 0, LIGHT_AREA_FIELD, 1, view, track, 0, 0.0f);
    } else {
        cRenderManager::GlobalDiffuse = color.GetColor();
        light->LightPlayer(part, 0, LIGHT_AREA_FIELD, 1, view, track, 0, 0.0f);
    }
}

// Whether the player who has it in the hand has not got hold of it yet.
bool cBallActor::IsLooseInHand()
{
    return mLooseInHandUntil > mScene->mFrameCount * (1.0f / 60.0f);
}

// An animation shows the ball juggled for some seconds from now.
void cBallActor::SetLooseInHand(float seconds)
{
    mLooseInHandUntil = mScene->GetFrameTime() + seconds;
}

void cBallActor::UnusedBallHook() {}

// A ball that is not shown is in nobody's hand.
void cBallActor::SetModelNoPose(int noPose)
{
    mModelNoPose = noPose;
    if (noPose != 0)
        AttachToPlayer(0);
}

// The ball ends up in a player's hand. time is the scene time at which a pitch gets there. For a
// pitch that the catcher takes the radar gun shows how fast it was.
void cBallActor::Catch(cPlayer* player, float time)
{
    if (mScene->GetMode() != 3 && mScene->GetMode() != 2 && mScene->GetMode() != 4 &&
        mAction == BALL_PITCHED && player->mSlot == kSlotCatcher && mPoseState == BALL_IN_AIR) {
        cPitchRadarEvent event;
        float speed = mPlateSpeed;
        const float kFastest = 114.0f;
        const float kSlowest = 56.0f;
        speed = CLAMP(speed, kSlowest, kFastest);
        event.SetSpeed((int)(speed + 0.5f));
        event.mPitch = mScene->mUnk700->mPitcherAI->GetPitch();
        COORD3 screen = mScene->GetLayer(1)->ProjectToScreen(mPitchTarget);
        event.SetScreenPosition(screen.x, screen.y);
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_PITCH_RADAR, &event, 0, 0);
    }
    float now = mScene->GetFrameTime();
    const float kInstant = 0.0001f;
    float caughtAt = now;
    float remaining = 1.0f / 60.0f;
    int isOnTime = 1;
    if (mAction == BALL_PITCHED && time > 0.0f) {
        remaining = time - now;
        remaining = CLAMP(remaining, 0.0f, 1.0f / 30.0f);
        caughtAt = time - 1.0f / 60.0f;
        caughtAt = CLAMP(caughtAt, now - 1.0f / 60.0f + kInstant, now + 1.0f / 60.0f);
    }
    if (remaining <= 0.001f)
        isOnTime = 0;
    Advance(1, remaining);
    if (mAction == BALL_PITCHED)
        mScene->mPitchMeter->RecordCrossing();
    if (player && isOnTime)
        RecordPose(caughtAt - kInstant);
    AttachToPlayer(player);
    if (player && isOnTime) {
        player->RecordPose(caughtAt - kInstant);
        RecordPose(caughtAt);
    }
    mScene->mUnk700->mRunnerAI->ClearReferencePlayer();
}

// Changes who has the ball in their hand; 0 lets go of it. Whoever had it, or whatever ball the
// new holder had, is let go of first. The ball then counts as held, and the fielders remember who
// got to it.
void cBallActor::AttachToPlayer(cPlayer* player)
{
    if (mAttachedPlayer == player)
        return;
    if (mAttachedPlayer)
        mAttachedPlayer->mHeldBall = 0;
    if (player) {
        if (player->mHeldBall && player->mHeldBall != this)
            player->mHeldBall->AttachToPlayer(0);
        mFlagBits.mHasMoved = 1;
    }
    mAttachedPlayer = player;
    if (player) {
        int poseState = mPoseState;
        SetModelNoPose(0);
        mPoseState = BALL_IN_HAND;
        SetAction(BALL_HELD);
        player->mHeldBall = this;
        player->SetThrowReceiver(0);
        if (mScene->mUnk700 && this == mScene->mBall)
            mScene->mUnk700->mFielderAI->RecordRecentFielder(player);
        EAGL::Transform transform;
        MATRIX3 rotation;
        COORD3 hand;
        int node = mBareHandPlayer == player ? cSkeletonNodes::sLConstraint : cSkeletonNodes::sRConstraint;
        mAttachedPlayer->mNodeAB8->GetNodeTransform(node, &transform, 3);
        transform.ExtractRotTrans(&rotation, &hand);
        RecordPlaybackSample(hand, mScene->GetFrameTime(), mPosition, 1,
                             poseState == BALL_ROLLING || poseState == BALL_STOPPED);
        mFlagBits.mHitSomebody = 0;
    }
}

void cBallActor::HoldInBareHand(cPlayer* player, float seconds)
{
    if (mAttachedPlayer != player && mBareHandPlayer)
        return;
    if (seconds > 0.0f) {
        mBareHandPlayer = player;
        mBareHandUntil = player->mScene->GetFrameTime() + seconds;
    } else {
        mBareHandUntil = 0.0f;
        mBareHandPlayer = 0;
    }
}

// Where the ball will be some seconds from now.
COORD3 cBallActor::GetPositionAfter(float time)
{
    if (mAttachedPlayer != 0)
        return mPosition;
    time += mFlightTime;
    return mFlight->SamplePosition(time);
}

// How it will move then. A ball in a hand does not.
COORD3 cBallActor::GetVelocityAfter(float time)
{
    if (mAttachedPlayer != 0)
        return gZeroCoord3;
    time += mFlightTime;
    return mFlight->SampleVelocity(time);
}

// What state it will be in then.
int cBallActor::GetPoseStateAtOffset(float time)
{
    if (mAttachedPlayer)
        return mPoseState;
    time += mFlightTime;
    return mFlight->GetPoseState(time);
}

// The pitcher aims at the strike zone, and the target is that point over the plate. One that is
// below the ground is moved out along the ground instead, by no more than a foot. Once the pitch is
// on its way, its path is bent so that it does cross the target.
void cBallActor::Pitch(const COORD3& from, const COORD2& zonePoint, const COORD3& spin, float speed,
                       float timeScale)
{
    ClearPlayback();
    SetModelNoPose(0);
    mTimeScale = timeScale;
    SetAction(BALL_PITCHED);
    SetTrailLength(GetDefaultTrailLength());
    SetTrailStrength(1.1f);
    COORD3 start = from;
    mZonePoint = zonePoint;
    mPitchTarget = GetPlatePoint(zonePoint);
    if (mPitchTarget.y < 0.0f) {
        float depth = -mPitchTarget.y;
        mPitchTarget.y = 0.0f;
        depth = CLAMP(depth, 0.0f, 12.0f);
        AddTo(mPitchTarget, Scale(kHomeToMound, depth));
    }
    float lob = tanf(12.0f * 0.017453294f);
    const float maxError = 6.0f;
    COORD3 velocity = mFlight->FindVelocity(start, mPitchTarget, speed, spin, BALL_PITCHED, 5, lob,
                                            mTimeScale, 0.0f, maxError, 0);
    cBallPrediction prediction = Launch(start, mPitchTarget, velocity, spin, BALL_PITCHED, 0);
    COORD3 plateVelocity = mFlight->SampleVelocity(prediction.mOutcome.mPlateTime);
    mPlateSpeed = Length(plateVelocity);
    mPlateSpeed *= 1.0f / 17.6f;
    float plateTime = prediction.mOutcome.mPlateTime;
    mPlateSpeed /= mTimeScale;
    mFlightTime += -1.0f / 60.0f;
    if (GetPoseStateAtOffset(plateTime + 1.0f / 6.0f) == BALL_IN_AIR)
        BendPath(0.0f, plateTime, plateTime + 0.15f, mPitchTarget, 1);
    mPlateTime = plateTime;
    mReleaseSpeed = speed;
    mHitBatterCheck = 0;
    mHitBatterRegion = BODYREGION_TRUNK;
    if (mScene->mMode != 1) {
        cPitchReleasedEvent event;
        cAIManager* manager = mScene->mUnk700;
        cPitcherAI* pitcherAI = manager->mPitcherAI;
        int side = mScene->mBackend->mGame.GetState()->mState.GetFieldingSide();
        cPitcherAI::DeliveryInput delivery = *pitcherAI->GetDelivery();
        int pitch = pitcherAI->GetPitch();
        COORD2 target = pitcherAI->GetTarget();
        int eventWord = pitcherAI->GetPitchEventWord(side, pitcherAI->GetPitch());
        float accuracy = delivery.mAccuracy;
        float effectiveness = delivery.mEffectiveness;
        event.Set(target, pitch, mPlateTime, accuracy, effectiveness, eventWord,
                  manager->GetPitchCountIndex());
        RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    }
    mPlayable = PLAYABLE_UNKNOWN;
    mContactOffset = 0.0f;
    mReleaseTime = mScene->GetFrameTime();
    RecordPitchPath();
    SetSwingRange(0, 0.0f, 0.0f, 0.0f);
    mPathOffset = gZeroCoord3;
    mPathOffsetUntil = 0.0f;
}

// The points are spread evenly from the release to a tenth of a second past the plate.
void cBallActor::RecordPitchPath()
{
    if (mPitchPath) {
        float length = mPlateTime + 0.1f;
        float step = length * (1.0f / kPathPoints);
        for (int i = 0; i < kPathPoints; ++i) {
            float time = step * i;
            mPitchPath[i].mPosition = mFlight->SamplePosition(time);
            mPitchPath[i].mOrientation = mFlight->SampleOrientation(time);
            mPitchPath[i].mTime = time;
        }
    }
}

// The scene time at which the kept path of the pitch ends, or -1 when none is kept.
float cBallActor::GetPathEndTime()
{
    if (mPitchPath == 0)
        return -1.0f;
    return mPitchPath[kPathPoints - 1].mTime + mReleaseTime;
}

float cBallActor::GetThrowTime(cPlayer* player, const COORD3& from, const COORD3& to, float speed)
{
    return mFlight->GetThrowTime(player, from, to, speed);
}

float cBallActor::GetThrowSpeed(const COORD3& from, const COORD3& to, float time)
{
    return mScene->mThrowSolver->GetThrowSpeed(this, from, to, time);
}

float cBallActor::GetMaxThrowSpeed(const COORD3& from, const COORD3& to)
{
    return mScene->mThrowSolver->GetMaxThrowSpeed(this, from, to);
}

void cBallActor::Init()
{
    cAnimActor::Init();
    AttachToPlayer(0);
    mFlagBits.mHasSwingRange = 0;
    mThrower = 0;
    mReceiver = 0;
    mDrawingPlayer = 0;
    mThrowTime = 0.0f;
    mThrowTimeKnown = 0;
    mShownBareHandPlayer = 0;
    mBareHandPlayer = 0;
    mBareHandUntil = 0.0f;
    mPathOffset = gZeroCoord3;
    mPathOffsetUntil = 0.0f;
    mSwingRange.x = 0.0f;
    mSwingRange.y = 0.0f;
    mSwingRange.z = 0.0f;
    mReleaseTime = 0.0f;
    mPoseState = 0;
    mAction = BALL_HELD;
    mLastAction = BALL_HELD;
    mPitch = 15;
    mPitchTarget = gZeroCoord3;
    mZonePoint = gZeroCoord2;
    mPlateSpeed = 0.0f;
    mThrowTarget = gZeroCoord3;
    mThrowStart = gZeroCoord3;
    mTimeScale = 1.0f;
    mUnk3EC = 0.0f;
    mFlagBits.mUnk4A4_3 = 0;
    mLandingTime = 0.0f;
    mFlightTime = 0.0f;
    mReleaseSpeed = 0.0f;
    mLaunchAzimuth = 0.0f;
    mLaunchElevation = 0.0f;
    mLaunchSpeed = 0.0f;
    mContactPoint = gZeroCoord3;
    mContactOffset = 0.0f;
    mPlateTime = 0.0f;
    mFlagBits.mHitSomebody = 0;
    mFlagBits.mHitBatter = 0;
    mFlagBits.mIsHomeRun = 0;
    mFlagBits.mIsFoul = 0;
    for (int i = 0; i < 3; i++)
        mHitTargets[i] = 0;
    mZoneCenter = MakeCoords(0.0f, 29.28f, 0.0f);
    mZoneBottom = mZoneCenter;
    mZoneHalfWidth = 9.0f;
    mZoneHalfHeight = 10.2f;
    mWideZoneHalfWidth = mZoneHalfWidth * 1.8f;
    mWideZoneHalfHeight = mZoneHalfHeight * 1.5f;
    mShownTransform.BuildIdentity();
    mFlagBits.mUnk4A4_2 = 0;
    mLooseInHandUntil = 0.0f;
    mFlagBits.mMoneyBall = 0;
    mFlagBits.mMeasured = 0;
    mFlagBits.mHomeRunCounted = 0;
    mHitBatterRegion = BODYREGION_TRUNK;
    mFlagBits.mHasMoved = 1;
    mHitDistance = 0;
    mUnk4E0 = 0;
    mHitBatterCheck = 0;
    mUnkC00 = 0;
    if (mPitchPath) {
        for (int i = 0; i < kPathPoints; i++)
            mPitchPath[i].Reset();
    }
    ClearPlayback();
}

// Lets go of the ball and forgets where it was going.
void cBallActor::ResetPrediction()
{
    mFlightTime = 0.0f;
    AttachToPlayer(0);
    mBareHandPlayer = 0;
    mBareHandUntil = 0.0f;
    mReceiver = 0;
    mThrower = 0;
    mThrowTime = 0.0f;
    mReleaseSpeed = 0.0f;
    mThrowTimeKnown = 0;
    mHitDistance = 0;
    mUnk4E0 = 0;
    mFlagBits.mUnk4A4_2 = 0;
    mFlagBits.mMeasured = 0;
    mFlagBits.mHomeRunCounted = 0;
    mFlagBits.mUnk4A4_3 = 0;
}

// How long the ball still has until it comes down or arrives.
float cBallActor::GetRemainingTime()
{
    float remaining = mFlight->mEndTime - mFlightTime;
    if (remaining < 0.0f)
        remaining = 0.0f;
    return remaining;
}

// The ball is turned so that its spin lies across its path, unless it keeps the way it is turned.
cBallPrediction cBallActor::Launch(const COORD3& from, const COORD3& target, const COORD3& velocity,
                                   const COORD3& spin, int action, int keepOrientation)
{
    ResetPrediction();
    if ((GetPoseState() != BALL_BOUNCING && GetPoseState() != BALL_ROLLING &&
         GetPoseState() != BALL_STOPPED) || mAction != BALL_HIT)
        mPoseState = BALL_IN_AIR;
    SetModelNoPose(0);
    SetPosition(from);
    mFlagBits.mHasMoved = 1;
    if (action != BALL_PITCHED)
        RecordPlaybackSample(from, mScene->GetFrameTime(), from, 2, 0);
    if (mAttachedPlayer)
        AttachToPlayer(0);
    cBallPrediction prediction;
    cQuat orientation;
    if (keepOrientation) {
        orientation = mQuat;
    } else {
        COORD3 direction = Normalize(Subtract(target, from));
        COORD3 axis = Normalize(spin);
        COORD3 turn = CrossProduct(direction, axis);
        float length = Length(turn);
        length = CLAMP(length, 0.0f, 1.0f);
        float angle = asinf(length);
        turn = Normalize(turn);
        orientation = QuatFromAxisAngle(turn, angle);
    }
    mFlight->SetStart(from, target, velocity, spin, orientation, action, mTimeScale);
    mFlight->Reset();
    float seconds = mFlight->mFirstStep;
    if (action == BALL_LOOSE)
        seconds = mFlight->mFirstLooseStep;
    prediction = mFlight->Extend(seconds);
    mLandingTime = prediction.mTime;
    mFlagBits.mIsFoul = CheckFoul();
    mFlagBits.mIsHomeRun = CheckHomeRun();
    return prediction;
}

// Bends the path between two times from now.
void cBallActor::BendPath(float start, float end, float limit, const COORD3& point, int mode)
{
    if (limit > 0.0f)
        limit += mFlightTime;
    mFlight->BendPath(mFlightTime + start, mFlightTime + end, limit, point, mode);
}

void cBallActor::Deflect(int isDeflected, const COORD3& velocity, const COORD3& spin,
                         const COORD3* from, float time)
{
    int action = mAction;
    if (!isDeflected || action != BALL_HIT || mPoseState != BALL_IN_AIR) {
        action = BALL_LOOSE;
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_LOOSE, 0, 0, 0);
    }
    SetAction(action);
    COORD3 position = mPosition;
    if (from)
        position = *from;
    Launch(position, gZeroCoord3, velocity, spin, mAction, 1);
}

// Whether the pitch belongs to the group that the pitch target code handles together.
bool IsSlowPitch(int pitch)
{
    return pitch == 1 || pitch == 2 || pitch == 4 || pitch == 3 || pitch == 5 ||
           pitch == 10 || pitch == 12 || pitch == 13 || pitch == 14;
}

// Whether the pitch is outside that group.
bool IsHardPitch(int pitch)
{
    return !IsSlowPitch(pitch);
}

// A hit is foul if it leaves the bat well outside the lines, faster than 10 miles an hour and not
// too steeply, or if it hits the batter. Otherwise it is foul if one of the things it goes on to do
// happens more than 20 feet over a line, or 4 feet if that is within 41 inches of home plate.
bool cBallActor::CheckFoul()
{
    bool isFoul = false;
    if (mAction == BALL_HIT) {
        float azimuth;
        float elevation;
        float speed;
        GetLaunchParameters(azimuth, elevation, speed);
        bool isWide = (azimuth > 110.0f * 0.017453294f || azimuth < -20.0f * 0.017453294f) &&
                      speed > 10.0 * 17.6f;
        bool isDriven = isWide && elevation > -60.0f * 0.017453294f &&
                        elevation < 60.0f * 0.017453294f;
        if (isDriven || mFlagBits.mHitBatter) {
            isFoul = true;
        } else {
            int kinds[] = { FLIGHT_STOPPED, FLIGHT_STARTS_ROLLING, FLIGHT_GROUND, FLIGHT_BALLPARK,
                            FLIGHT_OVER_WALL, FLIGHT_CAUGHT_UP };
            for (int i = 0; i < 6; i++) {
                float now = mFlightTime;
                float time = FindNextEventTime(kinds[i], 0.0f);
                if (time > 0.0f) {
                    float ahead = time - now;
                    COORD3 position = GetPositionAfter(ahead);
                    const float nearHome = 1680.0f;
                    const float nearLimit = -48.0f;
                    const float farLimit = -240.0f;
                    float distance = FlatLengthSquared(Subtract(position, GetBasePosition(3)));
                    float limit = farLimit;
                    if (distance < nearHome)
                        limit = nearLimit;
                    isFoul = position.x < limit || position.z < limit;
                    if (isFoul)
                        break;
                }
            }
        }
    }
    return isFoul;
}

// Whether the hit ball lands foul, as CheckFoul found.
bool cBallActor::IsFoul()
{
    return mFlagBits.mIsFoul;
}

// Only a hit in a game, or a ball that got loose after one, can be out of everybody's reach.
bool cBallActor::IsPlayable()
{
    if (!(mAction == BALL_HIT || (mAction == BALL_LOOSE && mLastAction == BALL_HIT)))
        return true;
    if (mScene->mMode != 0)
        return true;
    return mPlayable == PLAYABLE_YES;
}

// A bunt can always be played, and so can a fair ball that goes over the wall in fair ground or
// within 100 feet of a foul pole. A foul cannot when it comes down within three and a half feet of
// the middle of the batter, within half a second, or against something in the ballpark at once or
// high up. Any other ball that goes over a wall can be played when it takes at least a second to
// get there and is less than 20 feet up, or less than 80 feet and climbing or falling steeply. A
// foul that stays inside the walls has to go more than six feet up and come down near the catcher,
// the first or third baseman, or the right or left fielder.
bool cBallActor::CheckPlayable()
{
    if (mScene->mUnk700->mUnk3A4->mOffer.IsBunt()) {
        mPlayable = PLAYABLE_YES;
        return true;
    }
    bool isFoul = IsFoul();
    cBallActor* ball = mScene->mBall;
    float overTime = GetOverWallTime();
    COORD3 landing = ball->GetPositionAfter(overTime);
    float groundTime = ball->FindNextEventTime(FLIGHT_GROUND, 0.0f);
    if (!isFoul && overTime != -1.0f) {
        if (landing.x >= 0.0f && landing.z >= 0.0f) {
            mPlayable = PLAYABLE_YES;
            return true;
        }
        const float reach = 100.0f;
        float left = FlatLengthSquared(Subtract(landing, *mScene->mCollider->GetLeftFoulPole()));
        float right = FlatLengthSquared(Subtract(landing, *mScene->mCollider->GetRightFoulPole()));
        if (left < FEET_SQUARED(reach) || right < FEET_SQUARED(reach)) {
            mPlayable = PLAYABLE_YES;
            return true;
        }
    }
    if (isFoul && groundTime != -1.0f) {
        COORD3 middle = mScene->GetCurrentBatter()->mPosition;
        middle.y += 21.0f;
        const float reach = 42.0f;
        const float reachSquared = reach * reach;
        if (DistanceSquared(middle, ball->GetPositionAfter(groundTime)) < reachSquared) {
            mPlayable = PLAYABLE_NO;
            return false;
        }
    }
    if (isFoul && groundTime != -1.0f && groundTime < 0.5f) {
        mPlayable = PLAYABLE_NO;
        return false;
    }
    if (isFoul) {
        float wallTime = ball->FindNextEventTime(FLIGHT_BALLPARK, 0.0f);
        if (wallTime > 0.0f) {
            if (wallTime < groundTime) {
                COORD3 position = ball->FindNextEvent(wallTime)->mPosition;
                if (position.y > 120.0f) {
                    mPlayable = PLAYABLE_NO;
                    return false;
                }
            } else if (wallTime < 1.5f) {
                mPlayable = PLAYABLE_NO;
                return false;
            }
        }
    }
    if (overTime >= 0.0f) {
        float time = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
        if (time < 1.0f) {
            mPlayable = PLAYABLE_NO;
            return false;
        }
        COORD3 position = ball->FindNextEvent(time)->mPosition;
        COORD3 velocity = ball->GetVelocityAfter(time);
        float speed = Length(velocity);
        float slope = velocity.y / speed;
        if (position.y < 240.0f) {
            mPlayable = PLAYABLE_YES;
            return true;
        } else if (position.y < 480.0f) {
            if (fabsf(slope) < 0.7f) {
                mPlayable = PLAYABLE_NO;
                return false;
            }
            mPlayable = PLAYABLE_YES;
            return true;
        } else if (position.y < 960.0f) {
            if (fabsf(slope) <= 0.7f) {
                mPlayable = PLAYABLE_NO;
                return false;
            }
            mPlayable = PLAYABLE_YES;
            return true;
        }
        mPlayable = PLAYABLE_NO;
        return false;
    }
    if (isFoul) {
        if (ball) {
            float peak = ball->GetPeakHeight();
            if (peak > 72.0f) {
                float time = ball->FindNextEventTime(FLIGHT_GROUND, 0.0f);
                if (time > 0.0f) {
                    const cBallFlightEntry* event = ball->FindNextEvent(time);
                    if (event) {
                        COORD3 position = event->mPosition;
                        float radius = peak * 0.375f;
                        if (IsLineupPlayerInRange(kSlotCatcher, position, radius)) {
                            mPlayable = PLAYABLE_YES;
                            return true;
                        }
                        if (IsLineupPlayerInRange(kSlotFirstBaseman, position, radius)) {
                            mPlayable = PLAYABLE_YES;
                            return true;
                        }
                        if (IsLineupPlayerInRange(kSlotThirdBaseman, position, radius)) {
                            mPlayable = PLAYABLE_YES;
                            return true;
                        }
                        if (IsLineupPlayerInRange(kSlotRightFielder, position, radius)) {
                            mPlayable = PLAYABLE_YES;
                            return true;
                        }
                        if (IsLineupPlayerInRange(kSlotLeftFielder, position, radius)) {
                            mPlayable = PLAYABLE_YES;
                            return true;
                        }
                    }
                }
            }
        }
        mPlayable = PLAYABLE_NO;
        return false;
    }
    mPlayable = PLAYABLE_YES;
    return true;
}

// Tests the distance on the ground from a fielding lineup player to the given point.
int cBallActor::IsLineupPlayerInRange(int index, COORD3 position, float radius)
{
    cPlayer* player = mScene->GetLineupPlayer(4, index);
    if (player) {
        float distanceSquared =
            (position.x - player->mPosition.x) * (position.x - player->mPosition.x) +
            (position.z - player->mPosition.z) * (position.z - player->mPosition.z);
        if (distanceSquared <= (12.0f * radius) * (12.0f * radius))
            return 1;
    }
    return 0;
}

// A fair hit is a home run when it goes over the wall in fair ground and touches nothing before
// that. One that clears the wall by more than 15 feet counts at once, any other when it is past the
// wall.
bool cBallActor::CheckHomeRun()
{
    bool isHomeRun = false;
    if (mAction == BALL_HIT) {
        if (IsFoul())
            return false;
        float overTime = FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
        float now = mFlightTime;
        if (overTime != -1.0f) {
            float touchTime = -1.0f;
            float wallTime = FindNextEventTime(FLIGHT_BALLPARK, 0.0f);
            float groundTime = FindNextEventTime(FLIGHT_GROUND, 0.0f);
            COORD3 landing = GetPositionAfter(overTime);
            if (wallTime < 0.0f)
                touchTime = groundTime;
            else if (groundTime < 0.0f)
                touchTime = wallTime;
            else
                touchTime = wallTime <= groundTime ? wallTime : groundTime;
            if (touchTime > 0.0f && touchTime < overTime)
                isHomeRun = false;
            else if (landing.x < 0.0f || landing.z < 0.0f)
                isHomeRun = false;
            else if (now > overTime || mFlight->mHeightOverWall > 180.0f)
                isHomeRun = true;
        }
    }
    return isHomeRun;
}

// Whether the hit ball leaves the ballpark, as CheckHomeRun found.
bool cBallActor::IsHomeRun()
{
    return mFlagBits.mIsHomeRun;
}

int cBallActor::IsOnZoneEdge()
{
    int isOnEdge = 0;
    COORD2 point = mZonePoint;
    COORD2 offset = gZeroCoord2;
    const float margin = 0.08f;
    offset.x = Abs(Abs(point.x) - 1.0f);
    offset.y = Abs(Abs(point.y) - 1.0f);
    if ((offset.x <= margin && Abs(point.y) <= 1.08f) ||
        (offset.y <= margin && Abs(point.x) <= 1.08f))
        isOnEdge = 1;
    return isOnEdge;
}

void cBallActor::Hit(const COORD3& from, float contactOffset, const COORD3& velocity,
                     const COORD3& spin, float timing, float leftRight)
{
    gHitLandingPoint = gZeroCoord3;
    gHitHasLanded = 0;
    mFlagBits.mHitSomebody = 0;
    mFlagBits.mHitBatter = 0;
    for (int i = 0; i < 3; i++)
        mHitTargets[i] = 0;
    mTimeScale = 1.0f;
    SetAction(BALL_HIT);
    Launch(from, gZeroCoord3, velocity, spin, BALL_HIT, 1);
    RecordPose(contactOffset);
    mFlightTime = mScene->GetFrameTime() - 1.0f / 60.0f - contactOffset;
    mLaunchAzimuth = atan2f(velocity.x, velocity.z);
    mLaunchElevation = atan2f(velocity.y, FlatLength(velocity));
    mLaunchSpeed = Length(velocity);
    mContactPoint = from;
    mContactOffset = contactOffset;
    mFlagBits.mIsFoul = CheckFoul();
    mFlagBits.mIsHomeRun = CheckHomeRun();
    if (mScene->mMode != 9) {
        CheckPlayable();
        mScene->mUnk700->mUmpireAI->BeginLiveBall(this);
    }
    cBallHitEvent event;
    event.Set(timing, leftRight, this);
    RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
}

// The ball spins backwards, tilted to the side of the throwing hand. A throw at a target below the
// ground is meant to bounce: it is aimed low and at most eight feet short. If the flight will not
// get to within five feet of the target, the time it takes is stretched to cover the rest.
void cBallActor::Throw(const COORD3& target, cPlayer* thrower, cPlayer* receiver, int isExact,
                       float milesPerHour)
{
    COORD3 from = mPosition;
    COORD3 direction = Subtract(target, from);
    COORD3 spin = Normalize(CrossProduct(direction, gUnitY));
    COORD3 tilt = Scale(Negate(gUnitY), 0.4f);
    if (thrower->IsLeftHandedThrower() == 1)
        tilt = Negate(tilt);
    spin = Scale(Normalize(Add(spin, tilt)), 400.0f);
    float speed = 0.0f;
    if (milesPerHour == 0.0f)
#line 2498 "C:/mvp2004/source/common/ai/physics/ball.cpp"
        speed = mScene->RandomFloat(200.0f, __FILE__, __LINE__);
    else if (gAnimationPreviewOn)
        speed = milesPerHour * 17.6f;
    else
        speed = thrower->mThrowSpeed;
    if (mScene->IsBetweenPlays() == 1 || gAnimationPreviewOn) {
        if (speed == 0.0f) {
            const float usual = 1320.0f;
            speed = usual;
        }
    }
    mTimeScale = 1.0f;
    SetAction(BALL_THROWN);
    COORD3 aim = target;
    bool isBelowGround = target.y < 0.0f;
    bool isBounced = isBelowGround;
    if (isBelowGround) {
        float distance = Length(Subtract(from, target));
        float gap = distance * (1.0f - gShortThrowShare);
        gap = CLAMP(gap, 0.0f, gShortThrowLimit);
        aim = Subtract(target, Scale(Normalize(Subtract(target, from)), gap));
        aim.y = 3.0f;
    }
    const float maxError = 12.0f;
    COORD3 velocity = mFlight->FindVelocity(from, aim, speed, spin, BALL_THROWN, 10,
                                            GetThrowLob(speed), mTimeScale, 0.0f, maxError, 0);
    cBallPrediction prediction = Launch(from, aim, velocity, spin, BALL_THROWN, 0);
    mFlightTime += -1.0f / 60.0f;
    if (thrower->GetUpdateHalf() == 0)
        mFlightTime += -1.0f / 60.0f;
    float arrival = prediction.mOutcome.mThrow.mArrivalTime;
    mLandingTime = arrival;
    if (isExact == 1 && !isBounced)
        BendToCatch(target, 0, -mFlightTime, arrival, -1.0f);
    mReleaseSpeed = speed;
    mThrowTarget = target;
    mThrowStart = mPosition;
    mReceiver = receiver;
    mThrower = thrower;
    mThrowTime = prediction.mTime;
    const COORD3& reached = prediction.mPosition;
    mThrowTimeKnown = DistanceSquared(reached, target) < 60.0f * 60.0f;
    if (!mThrowTimeKnown) {
        float covered = DistanceSquared(from, reached);
        float wanted = DistanceSquared(from, target);
        float stretch = covered > 0.0f ? wanted / covered : 1.0f;
        stretch = ClampBetween(1.0f, stretch, 3.0f);
        mThrowTime *= stretch;
    }
}

// The rest of the path, up to where the ball meets something, is then bent back to what it was.
void cBallActor::BendToCatch(const COORD3& point, int movesTrail, float start, float ahead,
                             float reach)
{
    if (ahead > start + 1.0f / 30.0f) {
        COORD3 target = point;
        COORD3 position = GetPositionAfter(ahead);
        if (movesTrail) {
            mPathOffset = Subtract(target, position);
            mPathOffsetUntil = mScene->GetFrameTime() + ahead;
        }
        float endTime = mFlight->FindNextEventTime(FLIGHT_GROUND, mFlightTime);
        float wallTime = mFlight->FindNextEventTime(FLIGHT_BALLPARK, mFlightTime);
        if (endTime < 0.0f || (wallTime < endTime && wallTime >= 0.0f))
            endTime = wallTime;
        if (endTime > mFlight->mEndTime)
            endTime = mFlight->mEndTime - 3.0f * (1.0f / 60.0f);
        endTime -= mFlightTime;
        if (endTime <= 0.0f)
            endTime = 0.0f;
        reach *= ahead - start;
        if (endTime > ahead + start) {
            if (reach > 0.0f &&
                DistanceSquared(position, target) > (reach * 12.0f) * (reach * 12.0f)) {
                COORD3 direction = Normalize(Subtract(target, position));
                target = Add(position, Scale(Scale(direction, reach), 12.0f));
            }
            COORD3 rest = GetPositionAfter(endTime);
            BendPath(start, ahead + start, endTime + 1.0f / 60.0f, target, 1);
            if (endTime > 0.0f)
                BendPath(ahead + start + 1.0f / 60.0f, endTime, endTime + 1.0f / 60.0f, rest, 0);
        }
    }
}

void cBallActor::LaunchDebugBall(const COORD3& from, const COORD3& velocity, const COORD3& spin)
{
    SetAction(BALL_HIT);
    Launch(from, gZeroCoord3, velocity, spin, BALL_HIT, 0);
}

// The angles and the speed that the ball left the bat with.
void cBallActor::GetLaunchParameters(float& azimuth, float& elevation, float& speed)
{
    azimuth = mLaunchAzimuth;
    elevation = mLaunchElevation;
    speed = mLaunchSpeed;
}

// When the ball goes over a wall, along its path. -1 when it does not, as for the next three.
float cBallActor::GetOverWallTime()
{
    return mFlight->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
}

// When it first comes down past ten feet.
float cBallActor::GetFallBelowTenFeetTime()
{
    return mFlight->FindNextEventTime(FLIGHT_BELOW_TEN_FEET, 0.0f);
}

// When it first hits the ground.
float cBallActor::GetFirstGroundTime()
{
    return mFlight->FindNextEventTime(FLIGHT_GROUND, 0.0f);
}

// When it first hits something in the ballpark other than the ground.
float cBallActor::GetFirstWallTime()
{
    return mFlight->FindNextEventTime(FLIGHT_BALLPARK, 0.0f);
}

// The same time as GetOverWallTime gives.
float cBallActor::GetWallClearedTime()
{
    return mFlight->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
}

// How high a hit goes.
float cBallActor::GetPeakHeight()
{
    return mFlight->mPrediction.mOutcome.mPeakHeight;
}

// How long until the ball comes down past ten feet, or not above 0 when that is over.
float cBallActor::GetTimeUntilBelowTenFeet()
{
    float eventTime = mFlight->FindNextEventTime(FLIGHT_BELOW_TEN_FEET, 0.0f);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// The same for six feet, before the ball is over a wall.
float cBallActor::GetTimeUntilBelowSixFeet()
{
    float eventTime = mFlight->FindNextEventTime(FLIGHT_FIRST_BELOW_SIX_FEET, 0.0f);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// The same for ten feet, whether or not the ball is over a wall.
float cBallActor::GetTimeUntilBelowTenFeetAgain()
{
    float eventTime = mFlight->FindNextEventTime(FLIGHT_BELOW_TEN_FEET_AGAIN, 0.0f);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// The same for five feet, whether or not the ball is over a wall.
float cBallActor::GetTimeUntilBelowFiveFeet()
{
    float eventTime = mFlight->FindNextEventTime(FLIGHT_BELOW_FIVE_FEET, 0.0f);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// Finds the first recorded event at or after a time on the predicted path.
const cBallFlightEntry* cBallActor::FindNextEvent(float time)
{
    return mFlight->FindNextEvent(time);
}

// When the ball next has an event of this kind on its path.
float cBallActor::FindNextEventTime(int kind, float time)
{
    return mFlight->FindNextEventTime(kind, time);
}

// Finds the last event before a time on the predicted path.
const cBallFlightEntry* cBallActor::FindPreviousEvent(float time)
{
    return mFlight->FindPreviousEvent(time);
}

// Which of the nine parts of the strike zone the pitch is aimed at. flip mirrors left and right.
int cBallActor::GetZoneIndex(int flip, const COORD2* point)
{
    int zone[] = {1, 0, 2, 4, 3, 5, 7, 6, 8};
    COORD2 location = mZonePoint;
    if (point)
        location = *point;
    float x = location.x;
    int column = 1;
    int row = 1;
    if (flip)
        x = -x;
    float y = location.y;
    const float high = 0.5f;
    if (x < -0.5f)
        column = 0;
    else if (x > high)
        column = 2;
    if (y < -0.5f)
        row = 0;
    else if (y > high)
        row = 2;
    return zone[row * 3 + column];
}

// Whether the pitch is aimed at a corner of the strike zone.
bool cBallActor::IsInZoneCorner()
{
    int zone = GetZoneIndex(0, 0);
    bool selected = false;
    if (zone == 1 || zone == 2 || zone == 7 || zone == 8)
        selected = true;
    return selected;
}

// The strike zone is as tall as the batter makes it. The plate faces the pitcher along the
// diagonal of the field, and the bat meets the ball a little way in front of it.
COORD3 cBallActor::GetPlatePoint(const COORD2& zonePoint)
{
    COORD3 point;
    point.x = -zonePoint.x * mZoneHalfWidth * 0.70710677f;
    point.y = zonePoint.y * (mZoneHalfHeight * GetBatterScale());
    point.z = -point.x;
    AddTo(point, GetBatterZoneCenter());
    AddTo(point, Scale(Normalize(MakeCoords(1.0f, 0.0f, 1.0f)), gBatPlane));
    return point;
}

// Does nothing in this build. Every step of the ball calls it first.
void cBallActor::BeginStep()
{
}

void cBallActor::BreakLoose()
{
    SetAction(BALL_LOOSE);
    mReceiver = 0;
    mThrower = 0;
    mThrowTime = 0.0f;
    RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_LOOSE, 0, 0, 0);
}

// The first of five kinds of events that the ball still has ahead of it, and when that is.
float cBallActor::GetFirstSelectedEventTime(int* kind)
{
    float earliest = -1.0f;
    if (kind)
        *kind = 0;
    int kinds[] = { FLIGHT_GROUND, FLIGHT_BALLPARK, FLIGHT_OVER_WALL, FLIGHT_CAUGHT_UP,
                    FLIGHT_FOUL_POLE };
    for (int i = 0; i < 5; ++i) {
        float time = FindNextEventTime(kinds[i], 0.0f);
        if (time > 0.0f && (earliest < 0.0f || time < earliest)) {
            if (kind)
                *kind = kinds[i];
            earliest = time;
        }
    }
    return earliest;
}

// Updates placement and leaves the world matrix to be rebuilt on the next use.
void cBallActor::SetPosition(const COORD3& position)
{
    cSceneObject::SetPosition(position);
}

// Updates placement from three axes and invalidates the cached world matrix.
void cBallActor::SetPosition(float x, float y, float z)
{
    cSceneObject::SetPosition(x, y, z);
}

// In the batting mini game that is whatever the ball hits, and what it is made of; the metal
// things throw sparks. The ball has to be off one of them for half a second before it can hit it
// again. In a game it is only the foul poles.
void cBallActor::RaiseCollisionEvents()
{
    if (mScene->mMode == 7) {
        for (int kind = FLIGHT_BALLPARK; kind <= FLIGHT_TRAMPOLINE; kind++) {
            float time = mFlight->FindNextEventTime(kind, mFlightTime);
            if (time > -1.0f) {
                float ahead = time - mFlightTime;
                if (ahead > 0.0f && ahead <= 1.0f / 60.0f) {
                    cTargetCollisionEvent event;
                    switch (kind) {
                    case FLIGHT_FOUL_POLE:
                        event.SetSurface(TARGET_RIGHT_FOUL_POLE);
                        break;
                    case FLIGHT_HARD_WALL:
                        event.SetSurface(TARGET_HARD_WALL);
                        break;
                    case FLIGHT_WALL:
                        event.SetSurface(TARGET_PLAIN_WALL);
                        break;
                    case FLIGHT_UNK_15:
                        event.SetSurface(TARGET_UNK_3);
                        break;
                    case FLIGHT_TARGET_50:
                        mScene->mParticles->Start(FX_HIT, &mPosition, &gUnitY, 0, 1.0f);
                        event.SetSurface(TARGET_50);
                        break;
                    case FLIGHT_TARGET_100:
                        mScene->mParticles->Start(FX_HIT, &mPosition, &gUnitY, 0, 1.0f);
                        event.SetSurface(TARGET_100);
                        break;
                    case FLIGHT_TARGET_100_B:
                        mScene->mParticles->Start(FX_HIT, &mPosition, &gUnitY, 0, 1.0f);
                        event.SetSurface(TARGET_100_B);
                        break;
                    case FLIGHT_TARGET_200:
                        mScene->mParticles->Start(FX_HIT, &mPosition, &gUnitY, 0, 1.0f);
                        event.SetSurface(TARGET_200);
                        break;
                    case FLIGHT_TARGET_400:
                        mScene->mParticles->Start(FX_HIT, &mPosition, &gUnitY, 0, 1.0f);
                        event.SetSurface(TARGET_400);
                        break;
                    case FLIGHT_TRAMPOLINE:
                        event.SetSurface(TARGET_TRAMPOLINE);
                        break;
                    case FLIGHT_BALLPARK:
                        event.SetSurface(TARGET_WALL);
                        break;
                    case FLIGHT_GROUND:
                        event.SetSurface(TARGET_GROUND);
                        break;
                    case FLIGHT_FENCE:
                        event.SetSurface(TARGET_FENCE);
                        break;
                    case FLIGHT_UNK_22:
                        event.SetSurface(TARGET_UNK_D);
                        break;
                    case FLIGHT_SECOND_FOUL_POLE:
                        event.SetSurface(TARGET_LEFT_FOUL_POLE);
                        break;
                    }
                    bool isNew = true;
                    if (kind >= FLIGHT_TARGET_50 && kind <= FLIGHT_TARGET_400) {
                        float last = mFlight->FindPreviousEventTime(kind, time);
                        if (last > 0.0f)
                            isNew = time - last >= 0.5f;
                    }
                    if (isNew)
                        RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
                }
            }
        }
    } else {
        float time = mFlight->FindNextEventTime(FLIGHT_FOUL_POLE, mFlightTime);
        if (time > -1.0f) {
            float ahead = time - mFlightTime;
            if (ahead > 0.0f && ahead <= 1.0f / 60.0f) {
                cFoulPoleCollisionEvent event;
                COORD3 position = mPosition;
                event.SetPosition(position);
                event.SetSpeed(Length(GetVelocityAfter(0.0f)));
                RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
            }
        }
    }
}

// Moves the ball on by some seconds. mode is 0 for the ball of a play and not 0 for one that is
// only run ahead: that one meets nothing on its way.
void cBallActor::Advance(int mode, float seconds)
{
    if (!ShouldUpdateBall())
        return;
    int isPractice = mScene->mMode == 1;
    if (!mAttachedPlayer && mode == 0) {
        float overTime = GetOverWallTime();
        if (overTime >= 0.0f) {
            int isDown = 0;
            if (!mAttachedPlayer) {
                if (mFlightTime > overTime)
                    isDown = mPoseState == BALL_BOUNCING;
                if (mFlightTime - 1.0f / 6.0f > overTime)
                    isDown = 1;
                if (mPoseState == BALL_CAUGHT_UP)
                    isDown = 1;
            }
            if (isDown) {
                if (mAction == BALL_THROWN && mPoseState != BALL_CAUGHT_UP &&
                    mPoseState != BALL_BOUNCING) {
                    isDown = 0;
                } else if (mAction == BALL_THROWN && mPoseState == BALL_BOUNCING) {
                    // A bounced throw only counts once a wall stands between it and home plate.
                    cPlayer* player = mScene->GetPlayer(kSlotPitcher);
                    if (player) {
                        COORD3 end;
                        COORD3 onGround = mPosition;
                        onGround.y = 0.0f;
                        if (!player->SlideAlongWalls(GetBasePosition(3), mPosition, &end, 0, 0))
                            isDown = 0;
                    }
                }
            }
            if (isDown) {
                if (!mFlagBits.mUnk4A4_2)
                    mScene->mUnk700->mUmpireAI->OnBallLeftField(this);
                mFlagBits.mUnk4A4_2 = 1;
            }
        }
    }
    if (mModelNoPose)
        return;
    BeginStep();
    if (mAttachedPlayer) {
        COORD3 hand;
        if (mAttachedPlayer->GetBodyPoints(0, 0, 0, 0, 0, &hand, 0, 0))
            SetPosition(hand);
        if (mBareHandPlayer && mScene->GetFrameTime() > mBareHandUntil)
            mBareHandPlayer = 0;
        return;
    }
    if (mScene->mMode == 5 || mScene->mMode == 2 || mScene->mMode == 3 || mScene->mMode == 4) {
        if (mAction == BALL_HIT && mPoseState == BALL_IN_AIR) {
            float endTime = mFlight->mEndTime;
            if (mFlightTime - 1.0f / 60.0f < endTime && mFlightTime >= endTime)
                RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_COLLIDE, this, 0, 0);
        }
    }
    RaiseCollisionEvents();
    if (mPoseState == BALL_CAUGHT_UP) {
        SetModelNoPose(1);
        return;
    }
    if (mPoseState == BALL_IN_HAND)
        return;
    if (mPoseState == 0)
        return;

    int hasBounced = 0;
    float from = mFlightTime;
    float time = from;
    bool isFound;
    do {
        isFound = false;
        const cBallFlightEntry* event = mFlight->FindNextEvent(time);
        if (event && mode == 0 &&
            (event->GetKind() == FLIGHT_GROUND || event->GetKind() == FLIGHT_BALLPARK ||
             event->GetKind() == FLIGHT_FOUL_POLE)) {
            float frames = (event->mTime - from) * 60.0f - 1.0f;
            if (frames >= 0.0f && frames < seconds * 60.0f) {
                if (!isPractice && mAction == BALL_PITCHED && event->mKind == FLIGHT_GROUND &&
                    event->mPoseState == BALL_IN_AIR)
                    mScene->mUnk700->OnPitchBounce();
                COORD3 position = event->mPosition;
                SetPosition(position);
                SetQuat(mFlight->SampleOrientation(GetFlightTime() + frames * (1.0f / 60.0f)));
                float sampleTime = mScene->GetFrameTime() + frames * (1.0f / 60.0f);
                RecordPose(sampleTime);
                time = event->mTime + 1.0f / 6000.0f;
                isFound = true;
                if (event->mKind == FLIGHT_GROUND)
                    RecordPlaybackSample(position, sampleTime, position, 0, 0);
                else
                    RecordPlaybackSample(position, sampleTime, position, 2, 0);
                if (event->mKind == FLIGHT_BALLPARK)
                    CheckIvyDouble();
                hasBounced = 1;
            }
        }
    } while (isFound);

    mFlightTime += seconds;
    if (mFlightTime > 1.0f / 60.0f)
        mFlight->KeepAhead(mFlightTime);
    mFlagBits.mIsFoul = CheckFoul();
    mFlagBits.mIsHomeRun = CheckHomeRun();
    if (mAction == BALL_THROWN && !mThrowTimeKnown) {
        float nearest = 0.0f;
        float distance = 0.0f;
        const float start = mLandingTime;
        const float end = mFlight->mEndTime;
        nearest = FindNearestTime(mThrowTarget, start, end, 0, &distance);
        if (nearest < mFlight->mEndTime || !mFlight->IsWithinLimit(mFlightTime)) {
            mThrowTimeKnown = 1;
            mThrowTime = nearest;
        }
    }
    COORD3 position = mFlight->SamplePosition(mFlightTime);
    int lastState = mPoseState;
    if (lastState != BALL_BOUNCING || mFlight->GetPoseState(mFlightTime) != BALL_IN_AIR)
        mPoseState = mFlight->GetPoseState(mFlightTime);
    SetPosition(position);
    SetQuat(mFlight->SampleOrientation(mFlightTime));
    if (mPoseState == BALL_IN_AIR && hasBounced)
        mPoseState = BALL_BOUNCING;
    if (!isPractice) {
        if (lastState == BALL_IN_AIR && mPoseState != BALL_IN_AIR) {
            const cBallFlightEntry* event = mFlight->FindNextEvent(mFlightTime - 1.0f / 30.0f);
            mScene->mUnk700->mUmpireAI->OnBallHitBallpark(this, event->mKind, event->mPosition);
            RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_COLLIDE, this, 0, 0);
        }
        if (mode == 0)
            UpdatePrimaryBallEvents();
    }
}

// A slow roller can get lost in the ivy of Wrigley Field's outfield wall, which makes it a ground
// rule double: about one in seven that reach the wall with no outfielder within twelve feet. The
// gaps in the ivy are left out.
void cBallActor::CheckIvyDouble()
{
    if (mScene->mMode == 0) {
        int stadium = mScene->mBackend->mConditions->mStadium;
        if ((stadium == STADIUM_WRIGNITE || stadium == STADIUM_WRIGDAY) && mAction == BALL_HIT &&
            mPoseState == BALL_ROLLING) {
            cUmpireAI* umpireAI = mScene->mUnk700->mUmpireAI;
            if (umpireAI->HasBallRuling() && !umpireAI->HasDeadBallRuling()) {
                COORD3 position = mPosition;
                if (position.x < 0.0f || position.z < 0.0f)
                    return;
                if (position.x < 300.0f)
                    return;
                if (position.x > 1150.0f && position.x < 1400.0f)
                    return;
                if (position.x > 2000.0f && position.x < 2100.0f)
                    return;
                if (position.z > 2825.0f && position.z < 2925.0f)
                    return;
                if (position.z > 1925.0f && position.z < 2075.0f)
                    return;
                if (position.z > 625.0f && position.z < 725.0f)
                    return;
                COORD3 velocity = GetVelocityAfter(0.0f);
                if (Length(velocity) > 600.0f)
                    return;
                cPlayer** players = mScene->mPlayers;
                cPlayer* left = players[6];
                cPlayer* center = players[7];
                cPlayer* right = players[8];
                float rightDistance = 0.0f;
                float centerDistance = 0.0f;
                float leftDistance = 0.0f;
                if (right)
                    rightDistance = FlatDistance(position, right->mPosition);
                if (center)
                    centerDistance = FlatDistance(position, center->mPosition);
                if (left)
                    leftDistance = FlatDistance(position, left->mPosition);
                const float reach = 144.0f;
                if (rightDistance < reach || centerDistance < reach || leftDistance < reach)
                    return;
                ShowDebugText(2.0f, 0.5f, 0.5f, "Ivy Ground Rule Double Possible");
#line 3619 "C:/mvp2004/source/common/ai/physics/ball.cpp"
                if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.15f) {
                    SetModelNoPose(1);
                    mScene->mUnk700->mUmpireAI->CallOverWall(this, PLAY_END_GROUND_RULE_DOUBLE,
                                                                      1, 0);
                }
            }
        }
    }
}

// Tests what the ball of the play may have met in the frame it just moved.
void cBallActor::UpdatePrimaryBallEvents()
{
    cBallActor* ball = mScene->mBall;
    if (ball == this && ball->mFlagBits.mHasMoved) {
        ball->CheckHitBatter();
        ball->CheckBodyHits();
        ball->CheckFlightDeflection();
        if (ball->mScene->mMode)
            ball->UpdateMiniGame();
    }
}

// The ball bounces off each of the three once, when it comes within 14 feet of the middle.
void cBallActor::CheckMiniGameTargets()
{
    if (mAction == BALL_HIT) {
        COORD3 position = mPosition;
        COORD3 previous = GetPositionAfter(-1.0f / 60.0f);
        cGeometryAnims* things = mScene->mGeometryAnims;
        const float reachSquared = 168.0f * 168.0f;
        cGeometryAnimRecord* targets[3];
        targets[0] = things->Find("bernie");
        targets[1] = things->Find("lawn");
        targets[2] = things->Find("bli1");
        for (int i = 0; i < 3; i++) {
            if (targets[i] && !mHitTargets[i]) {
                COORD3 middle = targets[i]->mActor->mPosition;
                float distance = DistanceSquared(middle, position);
                float previousDistance = DistanceSquared(middle, previous);
                if (distance < reachSquared || previousDistance < reachSquared) {
                    COORD3 normal = Normalize(Subtract(position, middle));
                    COORD3 spin = gUnitX;
                    COORD3 velocity = GetVelocityAfter(0.0f);
                    BounceBall(velocity, middle, normal, spin, mFlight->mConditions, SURFACE_BODY,
                               0);
                    mScene->mUnk700->OnBallPlayEvent(BALL_CONTACT_TARGET, this, 0, 15);
                    Deflect(0, velocity, spin, 0, 0.0f);
                    mScene->mUnk700->OnBallDeflected(BALL_CONTACT_TARGET, this, 0);
                    mHitTargets[i] = 1;
                    cTargetCollisionEvent event;
                    RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
                    mScene->mParticles->Start(FX_EXPLODE, &mPosition, &gUnitY, 0, 1.0f);
                }
            }
        }
    }
}

// The batting mini game has things that move in its ballpark.
void cBallActor::UpdateMiniGame()
{
    if (mScene->mMode == 7)
        CheckMiniGameTargets();
}

// Bounces the ball off a bag that lies between two points. 1 when one did.
int cBallActor::TryDeflection(const COORD3& from, const COORD3& to)
{
    float time = 0.0f;
    COORD3 point;
    COORD3 normal;
    int isHit = mScene->mCollider->CastRayAtBases(&from, &to, &time, &point, &normal, 1.5f);
    if (isHit) {
        COORD3 spin = gUnitX;
        COORD3 velocity = GetVelocityAfter(0.0f);
        BounceBall(velocity, point, normal, spin, mFlight->mConditions, SURFACE_BASE, 0);
        mScene->mUnk700->OnBallPlayEvent(BALL_CONTACT_BASE, this, 0, 15);
        Deflect(0, velocity, spin, &point, time);
        mScene->mUnk700->OnBallDeflected(BALL_CONTACT_BASE, this, 0);
        return 1;
    }
    return 0;
}

// Tests whether a hit met a bag in the last frame, in two parts when an event of the path lies in
// it.
void cBallActor::CheckFlightDeflection()
{
    if (mAction == BALL_HIT && mScene->mMode == 0) {
        COORD3 position = mPosition;
        COORD3 previous = GetPositionAfter(-1.0f / 60.0f);
        float previousTime = mFlightTime - 1.0f / 60.0f;
        const cBallFlightEntry* event = mFlight->mCurrent.FindNextEvent(previousTime);
        if (event && event->mTime < mFlightTime) {
            if (!TryDeflection(previous, event->mPosition))
                TryDeflection(event->mPosition, position);
        } else {
            TryDeflection(previous, position);
        }
    }
}

// A hit or a loose ball can hit the batter, the runner on third and, in a game, any of the
// fielders. The umpires come last.
void cBallActor::CheckBodyHits()
{
    if (mAction == BALL_HIT || mAction == BALL_LOOSE) {
        cTPScene* scene = mScene;
        int umpire = 0;
        int part = 0;
        const float maxSpeed = 1000.0f;
        cPlayer** players = scene->mPlayers;
        bool isSlow = Length(GetVelocityAfter(0.0f)) < 12.0f * 17.6f;
        HitBody(players[kSlotBatter], &part, maxSpeed, isSlow);
        HitBody(players[kSlotRunnerThird], &part, maxSpeed, isSlow);
        if (scene->mMode == 0) {
            HitBody(players[kSlotCatcher], &part, maxSpeed, isSlow);
            HitBody(players[kSlotPitcher], &part, maxSpeed, isSlow);
            HitBody(players[2], &part, maxSpeed, isSlow);
            HitBody(players[3], &part, maxSpeed, isSlow);
            HitBody(players[4], &part, maxSpeed, isSlow);
            HitBody(players[5], &part, maxSpeed, isSlow);
            HitBody(players[6], &part, maxSpeed, isSlow);
            HitBody(players[7], &part, maxSpeed, isSlow);
            HitBody(players[8], &part, maxSpeed, isSlow);
        }
        for (; umpire <= 3; umpire++)
            HitBody(scene->GetUmpire(umpire), &part, maxSpeed, isSlow);
    }
}

// A pitch that hits the batter gives them first base. Before it gets there the batter may see it
// coming and get out of the way.
void cBallActor::CheckHitBatter()
{
    if (mAction == BALL_PITCHED && mScene->GetRules()->mUnk50) {
        if (mScene->mUnk700->mUnk3A4->IsOtherBatterKind()) {
            int part = -1;
            cPlayer* batter = mScene->mPlayers[9];
            cBatterAI* batterAI = mScene->mUnk700->mUnk3A4;
            if (batter && batterAI->mFinishReason != 2) {
                if (batterAI->mFinishReason == 1) {
                    if (HitBody(batter, &part, 0.0f, 0) && batter->mHitBodyPart == BODYPART_NONE) {
                        batter->mHitBodyPart = part;
                        mScene->mUnk700->mUmpireAI->CallHitByPitch(batter);
                        RaiseEvent(&mScene->mSceneEventNode, PLAYEREVENT_HIT_BY_PITCH, 0, 0, 0);
                    }
                } else {
                    CheckDodge(batter);
                }
            }
        }
    }
}

// Sorts a part of the body into its region.
int cBallActor::GetBodyRegion(int part)
{
    int region = BODYREGION_TRUNK;
    switch (part) {
    case BODYPART_RIGHT_FOOT:
    case BODYPART_LEFT_FOOT:
    case BODYPART_RIGHT_SHIN:
    case BODYPART_LEFT_SHIN:
        region = BODYREGION_LOWER_LEGS;
        break;
    case BODYPART_RIGHT_UPPER_LEG:
    case BODYPART_LEFT_UPPER_LEG:
        region = BODYREGION_UPPER_LEGS;
        break;
    case BODYPART_TORSO:
    case BODYPART_BELLY:
    case BODYPART_SKELETON:
        region = BODYREGION_TRUNK;
        break;
    case BODYPART_RIGHT_UPPER_ARM:
    case BODYPART_LEFT_UPPER_ARM:
    case BODYPART_RIGHT_FOREARM:
    case BODYPART_LEFT_FOREARM:
        region = BODYREGION_ARMS;
        break;
    case BODYPART_HEAD:
    case BODYPART_HELMET:
        region = BODYREGION_HEAD;
        break;
    default:
        break;
    }
    return region;
}

void cBallActor::CheckDodge(cPlayer* batter)
{
    if (mAction == BALL_PITCHED) {
        if (mHitBatterCheck == 1) {
            if (GetPlateTime() - mFlightTime < 1.0f / 3.0f) {
                if (mHitBatterRegion == BODYREGION_ALL) {
                    mScene->mUnk700->mUnk3A4->mFinishReason = 1;
                    RaiseEvent(&mScene->mSceneEventNode, PLAYEREVENT_DODGE_PITCH, 0, 0, 0);
                } else {
                    mScene->mUnk700->mUnk3A4->mFinishReason = 2;
                    int dodges[] = { BODYREGION_LOWER_LEGS, BODYREGION_UPPER_LEGS, BODYREGION_TRUNK,
                                     BODYREGION_ARMS, BODYREGION_HEAD };
                    mHitBatterRegion = Clamp(mHitBatterRegion, (int)BODYREGION_LOWER_LEGS, (int)BODYREGION_HEAD);
                    batter->mDodgeRegion = dodges[mHitBatterRegion];
                    RaiseEvent(&mScene->mSceneEventNode, PLAYEREVENT_DODGE_PITCH, 0, 0, 0);
                }
            }
        } else if (mHitBatterCheck == 0) {
            PredictHitBatter(batter);
        }
    }
}

// Only a pitch well off the plate can. Three lines side by side are tried against the batter's
// body first, and then a wider ring around the middle one. Two of the three hitting below the
// shoulders count as a body hit that there is no getting away from.
void cBallActor::PredictHitBatter(cPlayer* batter)
{
    mHitBatterRegion = BODYREGION_TRUNK;
    if (mZonePoint.x > -1.5f && mZonePoint.x <= 1.5f) {
        mHitBatterCheck = 2;
        return;
    }
    if (!batter)
        return;
    float height = batter->mAppearance.mHeight;
    float shoulders = height * 0.76f;
    COORD3 across = { -1.0f, 0.0f, 1.0f };
    across = Normalize(across);
    batter->mInt938 = 1;
    if (!batter->mNodes618[0]->mUnk85C)
        return;
    mHitBatterCheck = 2;
    COORD3 before = GetPositionAfter(GetPlateTime() - 0.1f - mFlightTime);
    COORD3 after = GetPositionAfter(GetPlateTime() + 0.1f - mFlightTime);
    GeomIntersectionList hits;
    int part = -1;
    int count = 0;
    GeomIntersection* hit = batter->FindHit(before, after, &hits, 1, 0);
    float hitHeight = 0.0f;
    int i;
    for (i = -1; i <= 1; i++) {
        const float spacing = 2.5f;
        COORD3 end = after;
        AddTo(end, Scale(across, i * spacing));
        hit = batter->FindHit(before, end, &hits, 1, 0);
        if (hit) {
            count++;
            GeomVec4 point = hit->mPoint;
            hitHeight = point.y;
            Geom*& shape = hit->mShapeB;
            part = shape->mUserTag;
        }
    }
    if (count > 1 && hitHeight < shoulders) {
        mHitBatterCheck = 1;
        mHitBatterRegion = BODYREGION_ALL;
        return;
    }
    if (count > 0) {
        mHitBatterCheck = 1;
        mHitBatterRegion = GetBodyRegion(part);
        return;
    }
    for (i = -1; i <= 1; i++) {
        for (int j = -1; j <= 1; j++) {
            const float spacing = 5.5f;
            COORD3 end = after;
            COORD3 offset = Add(Scale(gUnitY, j), Scale(across, i));
            offset = Normalize(offset);
            ScaleBy(offset, spacing);
            AddTo(end, offset);
            hit = batter->FindHit(before, end, &hits, 1, 0);
            if (hit) {
                mHitBatterCheck = 1;
                mHitBatterRegion = GetBodyRegion(hit->mShapeB->mUserTag);
                return;
            }
        }
    }
}

// The ball bounces off, pushed clear when it would hardly move, and a batter who takes it off the
// bat fouls it off their foot or knee.
bool cBallActor::HitBody(cPlayer* person, int* part, float maxSpeed, int ignoreLowerLegs)
{
    if (!person)
        return false;
    *part = -1;
    COORD3 position = mPosition;
    COORD3 previous = GetPositionAfter(-1.0f / 60.0f);
    GeomIntersectionList hits;
    float distance;
    COORD3 middle = person->mPosition;
    middle.y += 21.0f;
    const float reach = 126.0f;
    const float reachSquared = reach * reach;
    if (DistanceSquared(middle, position) > reachSquared)
        return false;
    GeomIntersectionRecord* hit =
        (GeomIntersectionRecord*)person->FindHit(previous, position, &hits, 0, ignoreLowerLegs);
    int isLeaving = mScene->mUnk700->IsBatterLeavingBox(this, person);
    if (hit && !isLeaving) {
        unsigned int frames = mScene->mFrameCount - mLastBodyHitFrame;
        *part = hit->mShapeB->mUserTag;
        if (frames > 4) {
            float speed = Length(GetVelocityAfter(0.0f));
            mLastBodyHitFrame = mScene->mFrameCount;
            float share = hit->Distance();
            float time = (1.0f - share) * (1.0f / 60.0f);
            GeomPlane plane = hit->mPlane;
            COORD3 normal = plane.Normal();
            COORD3 point = MakeCoords(hit->mPoint);
            COORD3 offset = MakeCoords(normal);
            SetPosition(Add(point, offset));
            COORD4 velocity = MakePoint(GetVelocityAfter(0.0f));
            COORD4 bounced = BounceOffBody(hit, velocity);
            float newSpeed = v4length(bounced);
            if (newSpeed < 14.0f) {
                GeomVec4 away;
                v4copy3(&away, normal);
                v4addto(&bounced, v4scale(away, 22.0f));
            }
            if (maxSpeed > 0.0f && newSpeed > maxSpeed) {
                float scale = 1.0f / newSpeed;
                v4scaleby(&bounced, scale);
                v4scaleby(&bounced, maxSpeed);
            }
            float flightTime = mFlightTime;
            cAIManager* manager = mScene->mUnk700;
            int action = mAction;
            manager->OnBallPlayEvent(BALL_CONTACT_PLAYER, this, person, *part);
            if (mAction == BALL_HIT) {
                mFlagBits.mHitSomebody = 1;
                if (person->mSlot == kSlotBatter)
                    mFlagBits.mHitBatter = 1;
            }
            Deflect(1, MakeCoords(bounced), Scale(gUnitZ, 100.0f), 0, time);
            manager->OnBallDeflected(BALL_CONTACT_PLAYER, this, person);
            cHitByBallEvent event;
            event.Set(person, v4length(velocity), mAction, *part);
            RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
            if (person->mSlot == kSlotBatter) {
                int isChecked = manager->mUnk3A4->mOffer.IsCheckedSwing();
                int isPlainSwing = manager->mUnk3A4->mSwing.mSwingClass == 0;
                if (!isChecked && isPlainSwing && person->Get(33) != 14 && !person->mFlag04_2 &&
                    action == BALL_HIT && flightTime < 0.5f) {
                    cBatterAI* batterAI = mScene->mUnk700->mUnk3A4;
                    // The batter fouls it off their shin, or when it is lower off their foot; EA gives that one the
                    // number of the upper leg.
                    if (position.y < 6.0f)
                        person->mHitBodyPart = BODYPART_RIGHT_UPPER_LEG;
                    else
                        person->mHitBodyPart = BODYPART_RIGHT_SHIN;
                    batterAI->FinishSwing(6);
                }
            } else if (person->mSlot == kSlotPitcher) {
                mScene->mUnk700->mPitcherAI->RollPitchInjury(speed, *part);
            }
            return true;
        }
    }
    return false;
}

// In a game, a ball other than the one in play does not move unless the scene lets it.
bool cBallActor::ShouldUpdateBall()
{
    cTPScene* scene = mScene;
    if (scene->mMode == 0 && scene->mBall != this && !scene->CanSeeOffField())
        return false;
    return true;
}

// Keeps the place of the hand that draws it, for the trail and the replays.
void cBallActor::Draw(cPlayer* player)
{
    if (!gDrawPlayers)
        return;
    if (!ShouldUpdateBall())
        return;
    if (!mScene->mDrawnLayer || mScene->mDrawnLayer->mClientsOnly)
        return;
    int track = mScene->mDrawnTrack;
    ApplyTrack(track);
    mDrawingPlayer = player;
    EAGL::Transform place;
    int node;
    if (mShownBareHandPlayer == player)
        node = cSkeletonNodes::sLConstraint;
    else
        node = cSkeletonNodes::sRConstraint;
    mDrawingPlayer->mNodeAB8->GetNodeTransform(node, &place, 1);
    if (mSmoothing && mShownTransform.m.m44[3][0] != 0.0f) {
        place.m.m44[3][0] = place.m.m44[3][0] * gHeldBallSmoothing +
                            mShownTransform.m.m44[3][0] * (1.0f - gHeldBallSmoothing);
        place.m.m44[3][1] = place.m.m44[3][1] * gHeldBallSmoothing +
                            mShownTransform.m.m44[3][1] * (1.0f - gHeldBallSmoothing);
        place.m.m44[3][2] = place.m.m44[3][2] * gHeldBallSmoothing +
                            mShownTransform.m.m44[3][2] * (1.0f - gHeldBallSmoothing);
    }
    mShownTransform = place;
    if (track == 1 && place.m.m44[3][1] < 14.0f)
        DrawShadow();
    COORD4 diffuse = cRenderManager::GlobalDiffuse;
    DrawTrail();
    cAnimActor::Update();
    cRenderManager::GlobalDiffuse = diffuse;
}

// The shadow is black while the ball is in the air in the game itself, to show where it comes down.
void cBallActor::DrawShadow()
{
    if (mScene->mMode == 1)
        return;
    COORD3 position = GetPose()->mPosition;
    COORD3 shadow;
    float strength = 0.45f;
    float weakStrength = 0.33f;
    if (!mScene->mDrawnLayer->mReplay && !mScene->mReplay->IsActive() && !mAttachedPlayer) {
        strength = 1.0f;
        weakStrength = 1.0f;
    }
    COORD3 a, b, c, d;
    COORD4 area;
    area.x = 0.0f;
    area.y = 0.0f;
    area.z = 1.0f;
    area.w = 1.0f;
    cDepthOfField& effects = gRenderManager->GetDepthOfField();
    cStadium* stadium = mScene->mStadium;
    cFloatColor color(1.0f, 1.0f, 1.0f, strength, 1.0f);
    if (!stadium->HasLight())
        color.SetAlpha(weakStrength);
    COORD3 light = stadium->GetLightPosition();
    position.y -= 1.0f;
    FindShadowPoint(light, position, shadow);
    GetShadowCorners(position.y, shadow, a, b, c, d);
    const cFloatColor& tint = color;
    gSharedRenderClient->mGroup = mOwnerSlot;
    effects.DrawQuad(gAssetManager->GetBallShadowTexture(), area, a, b, c, d, tint);
}

// Where the shadow of a point falls, a little above whatever is under it.
void cBallActor::FindShadowPoint(const COORD3& light, const COORD3& point, COORD3& shadow)
{
    const float above = 0.5f;
    MATRIX4 projection;
    BuildShadowMatrix(light, projection, -1.0f);
    COORD4 projected;
    MATRIX4_vect3mult(&point, &projection, &projected);
    float scale = 1.0f;
    if (projected.w != 0.0f) {
        scale = 1.0f / projected.w;
        projected.x *= scale;
        projected.y *= scale;
        projected.z *= scale;
    }
    shadow.x = projected.x;
    shadow.y = projected.y;
    shadow.z = projected.z;
    cStadium* stadium = mScene->mStadium;
    float height = stadium->GetHeight(shadow);
    shadow.y = height + above;
}

// The corners of the square that the ball's shadow is drawn on. It grows as the ball rises, and
// more so outside a replay, where it helps the players to judge a fly ball.
void cBallActor::GetShadowCorners(float height, const COORD3& center, COORD3& a, COORD3& b,
                                  COORD3& c, COORD3& d)
{
    const float maxSize = 5.0f;
    const float minSize = 2.4f;
    float size = height * (1.0f / 35.0f);
    if (!mScene->mReplay->IsActive()) {
        COORD3 position = mScene->mBall->mPosition;
        if (position.y > 6.0f)
            size *= 1.7f;
        else
            size = 4.0f;
    }
    if (size > maxSize)
        size = maxSize;
    if (size < minSize)
        size = minSize;
    a.x = center.x + size;
    a.y = center.y;
    a.z = center.z + size;
    b.x = center.x + size;
    b.y = center.y;
    b.z = center.z - size;
    c.x = center.x - size;
    c.y = center.y;
    c.z = center.z + size;
    d.x = center.x - size;
    d.y = center.y;
    d.z = center.z - size;
}

// Nothing reads this name.
const char* gBallPlayerName = "BallPlayer";
// Whether the ball of a replay looks for the samples that the play left.
int gFindsPlaybackSamples = 1;

// Shows the ball between two recorded poses. When it is caught or picked up a little way from where
// its path had it, it is moved bit by bit on the way there so that it does not jump into the hand:
// sideways from where it was last touched, and in height from its last bounce.
void cBallActor::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cAnimActor::SetTrack(track, from, to, weight);
    float time = mScene->GetTime();
    int fromMarked, fromSample, toSample;
    float markedBlend, blend;
    if (!FindPlaybackSamples(time, &fromMarked, &fromSample, &toSample, &markedBlend, &blend))
        return;
    COORD3 rise = gZeroCoord3;
    COORD3 shift = Subtract(mPlaybackSamples[toSample].mPosition,
                            mPlaybackSamples[toSample].mFlightPosition);
    if (Length(shift) < 72.0f) {
        rise.y = shift.y;
        shift.y = 0.0f;
        if (mPlaybackSamples[toSample].mFlag)
            rise.y = 0.0f;
        int index = track;
        index = CLAMP(index, 0, 6);
        cAnimTrack& pose = mTracks[index];
        COORD3 position = pose.mPosition;
        AddTo(position, Scale(shift, markedBlend));
        AddTo(position, Scale(rise, blend));
        pose.mPosition = position;
        mPose.SetPosition(position);
    }
}

// Takes the pose of one layer: who has the ball in the hand there, and a pitch at the point of its
// path where the shown path has it.
void cBallActor::ApplyTrack(int track)
{
    const unsigned int* from = 0;
    const unsigned int* to = 0;
    cAnimActor::ApplyTrack(track, &from, &to);
    if (mNoPose) {
        mDrawingPlayer = 0;
        return;
    }
    if (gBallTuning->Override) {
        cQuat orientation =
            QuatFromAxisAngle(gBallTuning->mAxis, gBallTuning->R);
        GetPose()->SetQuat(orientation);
    }
    const unsigned int* fromWord = from;
    const unsigned int* toWord = to;
    cPlayer* fromHolder = (cPlayer*)*fromWord++;
    cPlayer* fromBareHand = (cPlayer*)*fromWord++;
    int fromLoose = *fromWord++;
    cPlayer* toHolder = (cPlayer*)*toWord++;
    cPlayer* toBareHand = (cPlayer*)*toWord++;
    int toLoose = *toWord++;
    if (!fromHolder && !toHolder) {
        mDrawingPlayer = 0;
        mShownBareHandPlayer = 0;
        mSmoothing = 0;
    } else if (fromHolder) {
        mDrawingPlayer = fromHolder;
        mShownBareHandPlayer = fromBareHand;
        mSmoothing = fromLoose != 0;
    } else {
        mDrawingPlayer = toHolder;
        mShownBareHandPlayer = toBareHand;
        mSmoothing = toLoose != 0;
    }
    if (mScene->mReplay->IsQuick()) {
        COORD3 point;
        if (GetPathPoint(&point))
            mPose.SetPosition(point);
    }
}

// Writes who holds the ball, who has it in the bare hand and whether it is loose there, after the
// base pose.
int cBallActor::SavePose(unsigned int** stream)
{
    if (mModelNoPose != 0)
        return 0;

    cAnimActor::SavePose(stream);
    unsigned int* out = *stream;
    bool isLoose = IsLooseInHand();
    SaveWord(&out, (unsigned int)mAttachedPlayer);
    SaveWord(&out, (unsigned int)mBareHandPlayer);
    SaveWord(&out, isLoose);
    *stream = out;
    return 1;
}

// Clears one layer's pose, so that the ball does not show there.
void cBallActor::ClearTrack(int track)
{
    ResetTrack(track);
    SetNoPose(1);
    mDrawingPlayer = 0;
}

// Which pitch the pitcher throws.
void cBallActor::SetPitch(int value)
{
    mPitch = value;
}

// How long the pitch takes to reach the plate, in seconds.
float cBallActor::GetPlateTime()
{
    return mPlateTime;
}

// Where and when the path goes through a plane.
int cBallActor::FindPlaneCrossing(const cPlane& plane, COORD3& position, float& time)
{
    return mFlight->FindPlaneCrossing(plane, position, time);
}

// Where the ball will be at a time, and how far from a point that is. Either may be left out (0).
void cBallActor::MeasureMeeting(float time, const COORD3& point, COORD3* meeting, float* distance)
{
    if (meeting) {
        *meeting = GetPositionAfter(time);
        if (distance)
            *distance = Length(Subtract(*meeting, point));
    } else if (distance) {
        *distance = Length(Subtract(GetPositionAfter(time), point));
    }
}

// When, between two times, the ball passes nearest to a point as seen from above, where it is then
// and how far from the point. Both of those may be left out (0).
float cBallActor::FindNearestTime(const COORD3& point, float from, float to, COORD3* meeting,
                                  float* distance)
{
    const float kTries = 23.0f;
    float nearest = 0.0f;
    COORD3 start = GetPositionAfter(from);
    COORD3 end = GetPositionAfter(to);
    COORD3 path = Subtract(end, start);
    float lengthSquared = DotProduct(path, path);
    if (lengthSquared < 1.44f) {
        nearest = to;
        MeasureMeeting(nearest, point, meeting, distance);
        return nearest;
    }
    // First as if the ball went straight from one end to the other.
    float t = DotProduct(Subtract(point, start), Subtract(end, start));
    t /= lengthSquared;
    if (t < 0.0f || t > 1.0f) {
        if (t < 0.0f)
            nearest = from;
        else if (t > 1.0f)
            nearest = to;
        MeasureMeeting(nearest, point, meeting, distance);
        return nearest;
    }
    // Then by steps along its real path, which turn round and get shorter once both ways are worse.
    const float kShare = 0.6f;
    t = from + t * kShare * (to - from);
    float step = 0.5f;
    float direction = -1.0f;
    int misses = 0;
    float least = FlatDistanceSquared(GetPositionAfter(t), point);
    float time = 0.0f;
    COORD3 position = gZeroCoord3;
    float distanceSquared = 0.0f;
    for (int i = 0; i < kTries; i++) {
        time = t + direction * step;
        position = GetPositionAfter(time);
        distanceSquared = FlatDistanceSquared(position, point);
        if (distanceSquared < least) {
            misses = 0;
            least = distanceSquared;
            t = time;
        } else {
            direction = -direction;
            misses++;
            if (misses > 1) {
                misses = 0;
                step *= 0.25f;
            }
        }
    }
    t = CLAMP(t, from, to);
    nearest = t;
    MeasureMeeting(nearest, point, meeting, distance);
    return nearest;
}

// Forgets the samples kept for the replay.
void cBallActor::ClearPlayback()
{
    mPlaybackSampleCount = 0;
}

// Keeps where the ball is for the replay. Samples of a later time are dropped.
void cBallActor::RecordPlaybackSample(COORD3 position, float time, COORD3 flightPosition,
                                      int mode, int flag)
{
    int index = mPlaybackSampleCount;
    for (int i = 0; i < mPlaybackSampleCount; ++i) {
        float sampleTime = mPlaybackSamples[i].mTime;
        if (time < sampleTime) {
            index = i;
            break;
        }
    }
    if (index < 50) {
        mPlaybackSamples[index].mTime = time;
        mPlaybackSamples[index].mPosition = position;
        mPlaybackSamples[index].mFlightPosition = flightPosition;
        mPlaybackSamples[index].mFlag = flag;
        mPlaybackSamples[index].mMode = mode;
        mPlaybackSampleCount = index + 1;
    }
}

// Finds the samples on both sides of a time and how far it is between them, and the same for the
// samples whose mode is not 0.
int cBallActor::FindPlaybackSamples(float time, int* fromMarked, int* from, int* to,
                                   float* markedBlend, float* blend)
{
    if (gFindsPlaybackSamples) {
        *fromMarked = -1;
        *from = -1;
        for (int i = 0; i < mPlaybackSampleCount; ++i) {
            float sampleTime = mPlaybackSamples[i].mTime;
            if (sampleTime < time) {
                *from = i;
                if (mPlaybackSamples[i].mMode != 0)
                    *fromMarked = i;
            }
            if (sampleTime >= time && *fromMarked >= 0 && i > 0 && mPlaybackSamples[i].mMode != 0) {
                *to = i;
                *markedBlend = (time - mPlaybackSamples[*fromMarked].mTime) /
                               (sampleTime - mPlaybackSamples[*fromMarked].mTime);
                *markedBlend = *markedBlend > 1.0f ? 1.0f
                             : *markedBlend >= 0.0f ? *markedBlend : 0.0f;

                if (*from == *to - 1) {
                    *blend = (time - mPlaybackSamples[*from].mTime) /
                             (sampleTime - mPlaybackSamples[*from].mTime);
                    *blend = *blend > 1.0f ? 1.0f : *blend >= 0.0f ? *blend : 0.0f;
                } else {
                    *blend = 0.0f;
                }
                return 1;
            }
        }
    }
    *fromMarked = 0;
    *from = 0;
    *to = 0;
    *markedBlend = 0.0f;
    *blend = 0.0f;
    return 0;
}

cBall::cBall() : cTunables(0x0F245603) {}

void cBall::Register()
{
    SetTag("bll");
    AddFloat("Fatigue", &Fatigue, "0.0,5.0,.01", "1.0");
    AddFloat("MinSpinRPM", &MinSpinRPM, "0,3000,0", "400");
    AddFloat("MaxSpinRPM", &MaxSpinRPM, "0,3000,0", "600");
}

cBall* cBall::Find(const char* name)
{
    return (cBall*)cTunablesList::Get()->Find(0x0F245603, name);
}

cTunables* cBall::Create()
{
    return new (cMemHeap::sMain) cBall;
}

cBallTunables::cBallTunables() : cTunables(0xDA319B21) {}

void cBallTunables::Register()
{
    SetTag("blt");
    AddFloat("MaxRPM", &MaxRPM, "0,3000,0", 0);
    AddFloat("MaxDistance", &MaxDistance, "0, 60, 0", 0);
    AddInt("MaxIterations", &MaxIterations, 0, 0);
    AddFloat("MinError", &MinError, "0, 100, 0", 0);
    AddFloat("mHighRangeThrowSpeed", &mHighRangeThrowSpeed, "0, 100, 0", 0);
    AddFloat("mLowRangeThrowSpeed", &mLowRangeThrowSpeed, "0, 100, 0", 0);
    AddFloat("MinThrowSpeed", &MinThrowSpeed, "0, 120, 0", 0);
    BeginGroup("Orientation");
    AddBool("Override", &Override, 0, 0);
    AddFloat("R", &R, "0,5,.05", 0);
    AddFloat("X", &mAxis.x, "-1,1,.01", 0);
    AddFloat("Y", &mAxis.y, "-1,1,.01", 0);
    AddFloat("Z", &mAxis.z, "-1,1,.01", 0);
    EndGroup("Orientation");
}

cBallTunables* cBallTunables::Find(unsigned int nameHash)
{
    return (cBallTunables*)cTunablesList::Get()->Find(0xDA319B21, nameHash, 0);
}

cTunables* cBallTunables::Create()
{
    return new (cMemHeap::sMain) cBallTunables;
}

// What the kinds of pitches are called, in the order of ePitchType.
const char* gPitchNames[16] = {
    "none",    "changeup", "curve",        "knuckle",  "screwball",    "sinker",   "slider", "splitfinger",
    "twoseam", "cutter",   "circlechange", "forkball", "knucklecurve", "palmball", "slurve", "fastball",
};

COORD3 gGravity = { 0.0f, -9.8f / 0.0254f, 0.0f };
// How much of the change of spin in a bounce there is, and how much of it pushes the ball.
float gBounceSpinScale = 3.0f;
float gBouncePushScale = 0.05f;
// The three trampolines of the batting mini game, and what a bounce takes from the ball in the four
// rings around them.
COORD3 gHitTargetPlaces[3] = {
    { 3000.0f, 0.0f, 1000.0f },
    { 2500.0f, 0.0f, 2500.0f },
    { 1000.0f, 0.0f, 3000.0f },
};
float gRingDamping[4] = { 0.0f, 0.25f, 0.75f, 1.25f };
// How much of its spin the ball keeps in a frame of flight when it spins fast and slow, and how
// fast that is, in radians a second.
float gFastSpinKept = 0.976f;
float gSlowSpinKept = 1.0f;
float gFastSpin = 2000.0f;
float gSlowSpin = 100.0f;

// Nothing is known yet. A held ball has nothing to work out.
cBallOutcome::cBallOutcome(int action) : mAction(action)
{
    switch (action) {
    case BALL_THROWN: {
        cThrowOutcome& result = mThrow;
        result.mTargetHeightTime = -1.0f;
        result.mTargetHeightPoint = gZeroCoord3;
        result.mStopTime = -1.0f;
        result.mStopPoint = gZeroCoord3;
        result.mArrivalTime = -1.0f;
        result.mHasStopped = 0;
        break;
    }
    case BALL_HIT:
        // FAKEMATCH: keeps a test of its own for each of the two.
        do { } while (0);
    case BALL_PITCHED:
        mPlateTime = -1.0f;
        break;
    }
}

cBallState::cBallState() : mEntries(0)
{
}

cBallState::cBallState(cBallFlight* flight)
{
    Reset(flight);
}

void cBallState::Reset(cBallFlight* flight)
{
    mAction = 0;
    mPose.mState = BALL_IN_AIR;
    mFrom = gZeroCoord3;
    mTarget = gZeroCoord3;
    mVelocity = gZeroCoord3;
    mSpin = gZeroCoord3;
    mTime = 0.0f;
    mTimeScale = 1.0f;
    mPastPeak = 0;
    mIsOverWall = 0;
    mNearWalls = 0;
    mRollTimer = 0.0f;
    mEventCount = 0;
    mFlight = flight;
    mEntries = flight->mEntries;
    mFinished = 0;
}

float LevelDistance(int level, float t)
{
    int i = level > 3 ? 3 : level < 0 ? 0 : level;
    const float maxT = 10.0f;
    float distance[4] = { 400.0f, 800.0f, 1200.0f, 1600.0f };
    float scale = t / maxT;
    scale = scale > 1.0f ? 1.0f : scale < 0.0f ? 0.0f : scale;
    return scale * distance[i];
}

// In the batting mini game, a hit that comes down on the grass near one of the three trampolines
// springs back, the less the further out it lands. How far out each ring goes depends on how long
// the ball was in the air. 1 when it was such a bounce.
int BounceInRings(float time, int action, int state, int& isRolling, COORD3& velocity,
                  const COORD3& position, const COORD3& normal, COORD3& spin,
                  const cBallConditions& conditions, int surface)
{
    isRolling = 0;
    if (action == BALL_HIT) {
        float distance = 0.0f;
        int nearest = 0;
        int i;
        if (state == BALL_IN_AIR && surface == SURFACE_GROUND) {
            float distances[3];
            for (i = 0; i < 3; i++)
                distances[i] = FlatDistance(position, gHitTargetPlaces[i]);
            for (i = 0; i < 3; i++) {
                if (distances[i] < distances[nearest])
                    nearest = i;
            }
            distance = distances[nearest];
        } else {
            return 0;
        }
        int ring = 4;
        for (i = 3; i >= 0; i--) {
            if (distance < LevelDistance(i, time))
                ring = i;
        }
        if (ring <= 3) {
            float damping = gRingDamping[ring];
            COORD3 roll = CrossProduct(normal, velocity);
            float scale = gBounceSpinScale * (1.0f - conditions.mSurface.mSpinKept);
            scale *= 1.0f - conditions.mSurface.mGrip;
            ScaleBy(roll, scale);
            COORD3 change = Subtract(spin, roll);
            COORD3 push = CrossProduct(change, normal);
            float grip = conditions.mSurface.mGrip;
            scale = DotProduct(velocity, normal);
            velocity = Subtract(velocity, Scale(normal, 2.0f * scale));
            scale = -scale * damping;
            COORD3 loss = Add(Scale(normal, scale), Scale(velocity, grip));
            SubtractFrom(velocity, loss);
            velocity.x = -velocity.x;
            velocity.z = -velocity.z;
            scale = (1.0f - conditions.mSurface.mSpinKept) * gBouncePushScale;
            AddTo(velocity, Scale(push, scale));
            scale = conditions.mSurface.mSpinKept;
            spin = Scale(spin, scale);
            spin = Add(spin, roll);
            return 1;
        }
    }
    return 0;
}

// Too slow a ball does not bounce but slides along the surface, and rolls the way it slides. A
// bounce loses some of its speed into the surface, and the slide and the spin feed each other.
bool BounceBall(COORD3& velocity, const COORD3& position, const COORD3& normal, COORD3& spin,
                const cBallConditions& conditions, int surface, bool isHard)
{
    bool isRolling = false;
    float into = DotProduct(velocity, normal);
    into = Abs(into);
    float least = 38.58268f;
    if ((surface == SURFACE_LEFT_WALL || surface == SURFACE_CENTER_WALL ||
         surface == SURFACE_RIGHT_WALL) && !isHard)
        least = 96.456703f;
    if (into < least) {
        velocity = Add(velocity, Scale(normal, into));
        float speed = Length(velocity);
        if (speed > 6.688f) {
            float kept = speed * (1.0f - conditions.mSurface.mGrip);
            if (conditions.mSurface.mLeastRoll > kept)
                kept = conditions.mSurface.mLeastRoll;
            ScaleBy(velocity, kept / speed);
            spin = CrossProduct(normal, velocity);
            spin = Scale(spin, gBounceSpinScale);
        } else {
            velocity = gZeroCoord3;
            spin = gZeroCoord3;
        }
        isRolling = true;
    } else {
        int isDead = 0;
        float scale = gBounceSpinScale * (1.0f - conditions.mSurface.mSpinKept);
        COORD3 roll = CrossProduct(normal, velocity);
        scale *= 1.0f - conditions.mSurface.mGrip;
        ScaleBy(roll, scale);
        COORD3 change = Subtract(spin, roll);
        COORD3 push = CrossProduct(change, normal);
        float damping = 0.0f;
        float grip = conditions.mSurface.mGrip;
        if (surface == SURFACE_GROUND) {
            const float infield = 1380.0f;
            if (position.x > 0.0f && position.z > 0.0f && position.x < infield &&
                position.z < infield)
                damping = conditions.mSurface.mInfieldDamping;
            else
                damping = conditions.mSurface.mOutfieldDamping;
        } else if (surface == SURFACE_BASE) {
            damping = 1.5f;
        } else if (surface == SURFACE_LEFT_WALL) {
            damping = isHard ? 0.6f : 0.99f;
            isDead = !isHard;
        } else if (surface == SURFACE_CENTER_WALL) {
            damping = isHard ? 0.6f : 0.99f;
            isDead = !isHard;
        } else if (surface == SURFACE_RIGHT_WALL) {
            damping = isHard ? 0.6f : 0.99f;
            isDead = !isHard;
        } else {
            damping = conditions.mWall.mDamping;
        }
        scale = DotProduct(velocity, normal);
        velocity = Subtract(velocity, Scale(normal, 2.0f * scale));
        scale = -scale * damping;
        COORD3 loss = Add(Scale(normal, scale), Scale(velocity, grip));
        SubtractFrom(velocity, loss);
        scale = (1.0f - conditions.mSurface.mSpinKept) * gBouncePushScale;
        AddTo(velocity, Scale(push, scale));
        if (isDead && Length(velocity) > 968.0f)
            ScaleBy(velocity, 0.8f);
        scale = conditions.mSurface.mSpinKept;
        spin = Scale(spin, scale);
        spin = Add(spin, roll);
    }
    return isRolling;
}

// Bounces the ball off what it meets between two points, up to three times in one frame, and moves
// it to where that leaves it. In the ballpark's nets it hangs. The first time that it passes over
// a wall is kept, and how far above the wall it was. 1 when it met something.
int cBallState::CollideWithBallpark(const COORD3& from, const COORD3& to)
{
    int testsAll = 0;
    cTPScene* scene = mFlight->mActor->mScene;
    if (scene->GetRules()->mUnk78 && (mAction == BALL_HIT || mAction == BALL_LOOSE))
        testsAll = 1;
    COORD3 start = from;
    COORD3 end = to;
    float startTime = mTime;
    float endTime = mTime + 1.0f / 60.0f;
    int state = mPose.mState;
    cBallPose pose = mPose;
    int hasHit = 0;
    int tries = 0;
    int isFound;
    do {
        COORD3 ground = gUnitY;
        int surface = -1;
        isFound = 0;
        int event = 0;
        float height = 0.0f;
        cStadium* stadium = scene->mStadium;
        if (stadium)
            height = stadium->GetHeight(end, &ground) + 1.5f;
        COORD3 hit;
        float hitTime = 0.0f;
        COORD3 normal;
        float share;
        if (end.y < height) {
            if (mPose.mState != BALL_ROLLING)
                event = FLIGHT_GROUND;
            surface = SURFACE_GROUND;
            share = 1.0f;
            if (start.y > height)
                share = Abs(start.y - height) / Abs(start.y - end.y);
            hitTime = share * (endTime - startTime);
            if (mPose.mState == BALL_ROLLING) {
                hit = end;
                if (hit.y < height)
                    hit.y = height;
            } else {
                hit = Add(Scale(Subtract(end, start), share), start);
            }
            if (hit.y < height)
                hit.y = height;
            normal = ground;
            isFound = 1;
        }
        bool isHard = false;
        int isOverWall = 0;
        if (mFlight->mUsesBallpark) {
            COORD3 facing;
            COORD3 point;
            float heightOver;
            int found = scene->mCollider->CastBallRay(&start, &end, 1.5f, mIsOverWall, testsAll,
                                                       &share, &point, &facing, &isOverWall,
                                                       &mNearWalls, &heightOver);
            if (found != -1) {
                hitTime = (endTime - startTime) * share;
                surface = found;
                hit = point;
                normal = facing;
                isFound = 1;
                event = FLIGHT_BALLPARK;
                if (surface == SURFACE_NET) {
                    isFound = 0;
                    state = BALL_CAUGHT_UP;
                    SetVelocity(gZeroCoord3);
                    SetSpin(gZeroCoord3);
                    pose.SetPosition(hit);
                    RecordPoseEvent(pose, FLIGHT_CAUGHT_UP, endTime);
                    end = hit;
                } else if (surface == SURFACE_FOUL_POLE) {
                    event = FLIGHT_FOUL_POLE;
                } else if (surface == SURFACE_TARGET_50) {
                    event = FLIGHT_TARGET_50;
                } else if (surface == SURFACE_TARGET_100) {
                    event = FLIGHT_TARGET_100;
                } else if (surface == SURFACE_TARGET_100_B) {
                    event = FLIGHT_TARGET_100_B;
                } else if (surface == SURFACE_TARGET_200) {
                    event = FLIGHT_TARGET_200;
                } else if (surface == SURFACE_TARGET_400) {
                    event = FLIGHT_TARGET_400;
                } else if (surface == SURFACE_LEFT_WALL) {
                    if (mFlight->mHardWalls[0]) {
                        isHard = true;
                        event = FLIGHT_HARD_WALL;
                    } else {
                        event = FLIGHT_WALL;
                    }
                } else if (surface == SURFACE_CENTER_WALL) {
                    if (mFlight->mHardWalls[1]) {
                        isHard = true;
                        event = FLIGHT_HARD_WALL;
                    } else {
                        event = FLIGHT_WALL;
                    }
                } else if (surface == SURFACE_RIGHT_WALL) {
                    if (mFlight->mHardWalls[2]) {
                        isHard = true;
                        event = FLIGHT_HARD_WALL;
                    } else {
                        event = FLIGHT_WALL;
                    }
                } else if (surface == SURFACE_WOOD) {
                    event = FLIGHT_UNK_15;
                } else if (surface == SURFACE_FENCE) {
                    event = FLIGHT_FENCE;
                } else if (surface == SURFACE_METAL) {
                    event = FLIGHT_UNK_22;
                } else if (surface == SURFACE_SECOND_FOUL_POLE) {
                    event = FLIGHT_SECOND_FOUL_POLE;
                }
            }
            if (isOverWall && !mFlight->HasEvent(FLIGHT_OVER_WALL)) {
                float when = (endTime - startTime) * share;
                if (isFound)
                    when -= 1.0f / 6000.0f;
                RecordPoseEvent(mPose, FLIGHT_OVER_WALL, startTime + when);
                mIsOverWall = 1;
                mFlight->SetHeightOverWall(heightOver);
            }
        }
        if (isFound) {
            hasHit = 1;
            COORD3 velocity = mVelocity;
            COORD3 spin = mSpin;
            int isRolling = 0;
            int isPlain = 1;
            if (mFlight->mActor->mScene->mMode == 7 && tries == 0) {
                if (BounceInRings(mTime, mAction, mPose.mState, isRolling, velocity, hit, normal,
                                  spin, mFlight->mConditions, surface)) {
                    isPlain = 0;
                    event = FLIGHT_TRAMPOLINE;
                }
            }
            if (isPlain)
                isRolling = BounceBall(velocity, hit, normal, spin, mFlight->mConditions, surface,
                                       isHard);
            SetVelocity(velocity);
            SetSpin(spin);
            if (isRolling) {
                if (mPose.mState != BALL_ROLLING)
                    RecordPoseEvent(pose, FLIGHT_STARTS_ROLLING, mTime);
                const float gap = 0.1f;
                float above = DotProduct(normal, Subtract(end, hit)) - gap;
                end = Subtract(end, Scale(normal, above));
                mRollTimer = 1.0f / 15.0f;
                state = BALL_ROLLING;
            } else {
                end = Add(hit, Scale(velocity, 1.0f / 60.0f - hitTime));
                state = BALL_BOUNCING;
            }
            startTime += hitTime;
            start = hit;
        } else if (mPose.mState == BALL_ROLLING) {
            mRollTimer -= 1.0f / 60.0f;
            if (mRollTimer <= 0.0f) {
                state = BALL_BOUNCING;
                RecordPoseEvent(pose, FLIGHT_GROUND, mTime);
            }
        }
        if (isFound && event) {
            pose.SetPosition(hit);
            RecordPoseEvent(pose, event, startTime);
        }
        tries++;
    } while (isFound && tries <= 2);
    if (tries > 2)
        end = from;
    mPose.mState = state;
    mPose.mPosition = end;
    return hasHit;
}

// The first event at a time or after it.
const cBallFlightEntry* cBallState::FindNextEvent(float time)
{
    if (mEntries == 0)
        return 0;
    for (int i = 0; i < mEventCount; ++i) {
        if (time <= mEntries[i].mTime)
            return &mEntries[i];
    }
    return 0;
}

// When the next event of this kind is, or -1 without one.
float cBallState::FindNextEventTime(int kind, float time)
{
    if (mEntries == 0)
        return -1.0f;
    for (int i = 0; i < mEventCount; ++i) {
        if (time <= mEntries[i].mTime && kind == mEntries[i].mKind)
            return mEntries[i].mTime;
    }
    return -1.0f;
}

// The last event before a time.
const cBallFlightEntry* cBallState::FindPreviousEvent(float time)
{
    if (mEntries == 0)
        return 0;
    for (int i = mEventCount - 1; i >= 0; --i) {
        if (time > mEntries[i].mTime)
            return &mEntries[i];
    }
    return 0;
}

// When the last event of this kind was, or -1 without one.
float cBallState::FindPreviousEventTime(int kind, float time)
{
    if (mEntries == 0)
        return -1.0f;
    for (int i = mEventCount - 1; i >= 0; --i) {
        if (time > mEntries[i].mTime && kind == mEntries[i].mKind)
            return mEntries[i].mTime;
    }
    return -1.0f;
}

// Keeps an event in the order of time while there is room.
void cBallState::InsertEvent(const cBallFlightEntry& event)
{
    if (mEntries == 0)
        return;
    float time = event.mTime;
    if (mEventCount >= 100)
        return;

    int index = -1;
    if (mEventCount == 0 || time >= mEntries[mEventCount - 1].mTime) {
        index = mEventCount;
    } else {
        for (int i = 0; i < mEventCount; ++i) {
            if (time < mEntries[i].mTime) {
                index = i;
                break;
            }
        }
    }
    if (index != -1) {
        for (int i = mEventCount; i > index; --i)
            mEntries[i] = mEntries[i - 1];
        mEntries[index] = event;
        ++mEventCount;
    }
}

// Keeps where the ball is and what state it is in as an event.
void cBallState::RecordPoseEvent(const cBallPose& pose, int kind, float time)
{
    cBallFlightEntry event(pose, kind, time);
    InsertEvent(event);
}

// Moves the ball by one frame: along its path or off what it meets, then round by its spin. Notes
// the heights it passes on the way. 1 when it met something.
int cBallState::MoveStep()
{
    int hasHit = 0;
    COORD3 from = mPose.mPosition;
    COORD3 to = Add(from, Scale(Scale(GetVelocity(), mTimeScale), 1.0f / 60.0f));
    if (CollideWithBallpark(from, to))
        hasHit = 1;
    else
        SetPosition(to);
    COORD3 now = mPose.mPosition;
    float time = mTime + 1.0f / 60.0f;
    if (!mIsOverWall) {
        if (SignOrZero(from.y - 120.0f) != SignOrZero(now.y - 120.0f)) {
            if (now.y <= 120.0f)
                RecordPoseEvent(mPose, FLIGHT_BELOW_TEN_FEET, time);
            else
                RecordPoseEvent(mPose, FLIGHT_ABOVE_TEN_FEET, time);
        } else if (SignOrZero(from.y - 72.0f) != SignOrZero(now.y - 72.0f)) {
            if (now.y <= 72.0f)
                RecordPoseEvent(mPose, FLIGHT_FIRST_BELOW_SIX_FEET, time);
        }
    }
    if (SignOrZero(from.y - 120.0f) != SignOrZero(now.y - 120.0f)) {
        if (now.y <= 120.0f)
            RecordPoseEvent(mPose, FLIGHT_BELOW_TEN_FEET_AGAIN, time);
    }
    if (SignOrZero(from.y - 60.0f) != SignOrZero(now.y - 60.0f)) {
        if (now.y <= 60.0f)
            RecordPoseEvent(mPose, FLIGHT_BELOW_FIVE_FEET, time);
    }
    const cQuat& orientation = mPose.mOrientation;
    const cQuat& turned = Add(
        orientation, Scale(SpinRate(Scale(GetSpin(), 0.104816f), orientation), 1.0f / 60.0f));
    SetOrientation(Normalize(turned));
    return hasHit;
}

// Changes the velocity by one frame of the ball's weight, the air it flies through and its spin.
// The wind blows less near the ground, and only on a hit or a loose ball. A fast spin pulls the
// ball across its path and wears off; a pitch that turns around the way it flies is pulled along
// the ball's own axis. A rolling ball that has slowed enough stops.
void cBallState::AccelerateStep()
{
    const cBallAir& air = mFlight->mConditions.mAir;
    const cBallPose& pose = mPose;
    int state = pose.mState;
    if (state == BALL_IN_HAND || state == BALL_STOPPED || state == BALL_CAUGHT_UP)
        return;
    COORD3 change = Scale(gGravity, mTimeScale);
    if (state == BALL_IN_AIR) {
        COORD3 wind = gZeroCoord3;
        cTPScene* scene = mFlight->mActor->mScene;
        cStadium* stadium = scene->mStadium;
        if (stadium && mAction != BALL_PITCHED && mAction != BALL_THROWN && scene->mMode != 9) {
            wind = stadium->GetWind();
            const float fullHeight = 3600.0f;
            float share = mPose.mPosition.y / fullHeight;
            share = CLAMP(share, 0.1f, 1.0f);
            ScaleBy(wind, share);
        }
        COORD3 stream = Subtract(wind, mVelocity);
        float speed = Length(stream);
        COORD3 direction = speed > 6.688f ? Divide(stream, speed) : gZeroCoord3;
        COORD3 drag = Scale(Scale(stream, speed), air.mDrag);
        AddTo(change, drag);
        COORD3 spin = mSpin;
        float spinSpeed = Length(spin);
        if (spinSpeed > 120.0f) {
            COORD3 lift = Scale(CrossProduct(stream, spin), air.mLift);
            AddTo(change, lift);
            float share = RangePosition(gSlowSpin, spinSpeed, gFastSpin);
            share = CLAMP(share, 0.0f, 1.0f);
            float kept = Interpolate(gSlowSpinKept, share, gFastSpinKept);
            spin = Scale(spin, kept);
            SetSpin(spin);
        } else if (spinSpeed > 30.0f && mAction == BALL_PITCHED) {
            COORD4 side = kUnitX4;
            COORD4 turned;
            cSceneObject object;
            object.SetQuat(mPose.mOrientation);
            object.TransformLocalPoint(&side, &turned);
            COORD3 pull = {turned.x, turned.y, turned.z};
            pull = Normalize(pull);
            float along = DotProduct(pull, direction);
            pull = Scale(Scale(Scale(pull, along), air.mGyro), speed);
            SubtractFrom(pull, Scale(direction, DotProduct(pull, direction)));
            AddTo(change, pull);
        }
    }
    AddTo(mVelocity, Scale(change, 1.0f / 60.0f));
    if (!mPastPeak && mVelocity.y <= 0.0f && mPose.GetState() == BALL_IN_AIR) {
        RecordPoseEvent(mPose, FLIGHT_PEAK, mTime);
        mPastPeak = 1;
    }
    if (DotProduct(mVelocity, mVelocity) < 6.688f * 6.688f && mPose.GetState() == BALL_ROLLING) {
        SetVelocity(gZeroCoord3);
        mPose.SetState(BALL_STOPPED);
        RecordPoseEvent(mPose, FLIGHT_STOPPED, mTime);
    }
}

// Looks at the prediction and moves the ball by one frame.
int cBallState::AdvancePredictionStep()
{
    int result = MoveStep();
    AccelerateStep();
    mTime += 1.0f / 60.0f;
    return result;
}

int cBallState::IsRunning()
{
    if (mFinished)
        return 0;
    if (mPose.mState == BALL_STOPPED || mPose.mState == BALL_CAUGHT_UP)
        mFinished = 1;
    return 1;
}

// Looks at the step from previous to this state for what the prediction is about. For a hit, that
// is the first touch of the ground or a wall; for a pitch or a throw, the plane through the target
// that faces the start.
int cBallState::UpdatePrediction(cBallPrediction* prediction, const cBallState* previous)
{
    int isDone = 0;
    cPlane plane = MakePlane(GetTarget(), Subtract(GetTarget(), GetFrom()));
    if (mAction == BALL_HIT) {
        if (GetPosition().y > prediction->mOutcome.mPeakHeight)
            prediction->mOutcome.mPeakHeight = GetPosition().y;
        if (SignOrZero(previous->GetPosition().y - 120.0f) !=
            SignOrZero(GetPosition().y - 120.0f)) {
            float time;
            COORD3 point = GetPosition();
            point.y = 120.0f;
            NearestPointOnSegment(previous->GetPosition(), GetPosition(), point,
                                  previous->mTime, mTime, &time);
        }
        int isDown = 0;
        if (mIsOverWall ||
            (mPose.mState != BALL_IN_AIR && previous->mPose.mState == BALL_IN_AIR) ||
            (mFlight->mActor->mScene->GetRules()->mUnk78 && mTime > 1.0f))
            isDown = 1;
        if (isDown) {
            if (!gHitHasLanded) {
                gHitLandingPoint = GetPosition();
                gHitHasLanded = 1;
            }
            isDone = 1;
            prediction->mPosition = GetPosition();
            prediction->SetTime(mTime);
        }
    } else if (mAction == BALL_PITCHED || mAction == BALL_THROWN) {
        COORD3 after = Subtract(GetPosition(), GetTarget());
        COORD3 before = Subtract(previous->GetPosition(), GetTarget());
        COORD3 back = Subtract(GetFrom(), GetTarget());
        if (mAction == BALL_THROWN) {
            float height = GetTarget().y;
            float time;
            if (previous->GetPosition().y > height && GetPosition().y <= height) {
                cPlane level = { { 0.0f, 1.0f, 0.0f }, height };
                COORD3 point;
                FindSegmentPlaneCrossing(previous->GetPosition(), GetPosition(), level, point,
                                         previous->mTime, mTime, &time);
                prediction->mOutcome.mThrow.mTargetHeightPoint = point;
                prediction->mOutcome.mThrow.mTargetHeightTime = time;
            }
            int hasStopped = 0;
            if (mPose.GetState() == BALL_IN_HAND || mPose.GetState() == BALL_CAUGHT_UP)
                hasStopped = 1;
            if (gThrowRollsToStop) {
                if (mVelocity.x * mVelocity.x + mVelocity.z * mVelocity.z < gStoppedSpeedSquared)
                    hasStopped = 1;
            } else if (previous->mPose.GetState() != BALL_ROLLING &&
                       mPose.GetState() == BALL_ROLLING) {
                hasStopped = 1;
            }
            if (mPose.mState != BALL_IN_AIR && DotProduct(after, back) < 0.0f)
                hasStopped = 1;
            if (hasStopped) {
                cThrowOutcome& thrown = prediction->GetThrow();
                if (thrown.mArrivalTime < 0.0f) {
                    COORD3 point;
                    thrown.mHasStopped = 1;
                    thrown.mStopTime = mTime;
                    thrown.mStopPoint = GetPosition();
                    FindSegmentPlaneCrossing(GetPosition(), GetPosition(), plane, point, mTime,
                                             mTime, &time);
                    prediction->Set(point, time);
                    thrown.mArrivalTime = time;
                }
                isDone = 1;
            }
        }
        if (!isDone && DotProduct(after, back) < 0.0f && DotProduct(before, back) >= 0.0f) {
            float time;
            COORD3 point;
            FindSegmentPlaneCrossing(previous->GetPosition(), GetPosition(), plane, point,
                                     previous->mTime, mTime, &time);
            prediction->Set(point, time);
            if (mAction == BALL_THROWN)
                prediction->mOutcome.mThrow.mArrivalTime = time;
            else if (mAction == BALL_PITCHED)
                prediction->mOutcome.mPlateTime = time;
            isDone = 1;
        }
    } else {
        isDone = 1;
    }
    return isDone;
}

cBallFlight::cBallFlight(cBallActor* actor, int mode)
    : mActor(actor),
      mUnk28(mode ? 2.0f : 0.5f),
      mMaxAhead(mode ? 12.25f : 2.5f),
      mTargetAhead(mode ? 13.0f : 3.5f),
      mMaxStep(mode ? 2.0f : 0.5f),
      mFirstStep(mode ? 6.0f : 2.75f),
      mFirstLooseStep(mode ? 4.0f : 2.75f),
      mCurrent(this),
      mStart(this),
      mSamples(0),
      mUsesBallpark(1)
{
    Reset();
}

cBallFlight::~cBallFlight()
{
    delete[] mSamples;
    mSamples = 0;
}

// Sets up what the ballpark does to the ball and makes room for the predicted path. The first ball
// of a scene also makes its throw solver and fills in its table, once for each team that has
// players. The table comes out the same both times.
void cBallFlight::InitSceneFlight()
{
    int stadium = mActor->mScene->mBackend->mConditions->mStadium;
    mConditions.mSurface = kDefaultBallSurface;
    mConditions.mWall = kDefaultBallWall;
    mConditions.mAir = kDefaultBallAir;
    for (int i = 0; i < 58; i++) {
        if (kBallparkConditions[i].mStadium == stadium ||
            kBallparkConditions[i].mNightStadium == stadium || i == 58) {
            mConditions.mSurface = *kBallparkConditions[i].mSurface;
            mConditions.mWall = *kBallparkConditions[i].mWall;
            mConditions.mAir = *kBallparkConditions[i].mAir;
            break;
        }
    }
    cGameSettings* settings = mActor->mScene->mBackend->mSettings;
    if (settings) {
        int wall = (mConditions.mWall.mDamping + 0.005f) * 100.0f;
        int ground = (mConditions.mSurface.mOutfieldDamping + 0.005f) * 100.0f;
        settings->SetTuning(TUNING_WALL_BOUNCE_DAMPENING_RATE, wall, 0, 0);
        settings->SetTuning(TUNING_WALL_BOUNCE_DAMPENING_RATE, wall, 1, 0);
        settings->SetTuning(TUNING_GROUND_BOUNCE_DAMPENING_RATE, ground, 0, 0);
        settings->SetTuning(TUNING_GROUND_BOUNCE_DAMPENING_RATE, ground, 1, 0);
    }
    mSampleCapacity = (int)((mUnk28 + mTargetAhead) * 60.0f) + 1;
    mSamples = new (0) cBallPose[mSampleCapacity];
    if (!mActor->mScene->mThrowSolver) {
        cThrowSolver* solver = new (0) cThrowSolver;
        mActor->mScene->mThrowSolver = solver;
        if (mActor->mScene->mMode != 1) {
            for (unsigned int side = 0; side < 2; side++) {
                if (mActor->mScene->mBackend->GetTeam(side)->mRosterCount) {
                    cPlayer* player = mActor->mScene->GetRosterPlayer(side, 0);
                    solver->BuildTable(mActor, player);
                }
            }
        }
    }
    for (int i = 0; i < 3; i++)
        mHardWalls[i] = 0;
}

void cBallFlight::SelectHardWall(int index)
{
    for (int i = 0; i < 3; i++)
        mHardWalls[i] = 0;
    index = index > 2 ? 2 : index < 0 ? 0 : index;
    mHardWalls[index] = 1;
}

void cBallFlight::SetStart(const COORD3& position, const COORD3& target, const COORD3& velocity,
                           const COORD3& spin, const cQuat& orientation, int action,
                           float timeScale)
{
    mStart.Reset(this);
    mStart.mPose.SetInAir(position);
    mStart.mPose.mOrientation = orientation;
    mStart.SetVelocity(velocity);
    mStart.SetSpin(spin);
    mStart.mAction = action;
    mStart.mFrom = position;
    mStart.mTarget = target;
    mStart.mTimeScale = timeScale;
}

void cBallFlight::Reset()
{
    cBallState& start = mStart;
    mEndTime = 0.0f;
    mStartTime = 0.0f;
    mFirstSample = 0;
    mNextSample = 0;
    mCurrent = start;
    mReachedTarget = 0;
    mPrediction = cBallPrediction(start.mAction);
}

cBallPrediction cBallFlight::Predict(float timeScale, const COORD3& from, const COORD3& target,
                                     const COORD3& velocity, const COORD3& spin, int action)
{
    cBallState saved = mCurrent;
    int reachedTarget = mReachedTarget;
    mCurrent.Reset(this);
    mCurrent.mPose.SetInAir(from);
    mCurrent.mPose.mOrientation = gIdentityQuat;
    mCurrent.SetVelocity(velocity);
    mCurrent.SetSpin(spin);
    mCurrent.mAction = action;
    mCurrent.mFrom = from;
    mCurrent.mTarget = target;
    mCurrent.mTimeScale = timeScale;
    cBallPrediction prediction(mCurrent.GetAction());
    while (mCurrent.IsRunning()) {
        cBallState previous = mCurrent;
        mCurrent.AdvancePredictionStep();
        if (mCurrent.UpdatePrediction(&prediction, &previous)) {
            mReachedTarget = 1;
            break;
        }
    }
    mCurrent = saved;
    mReachedTarget = reachedTarget;
    return prediction;
}

// Once the prediction has all it was asked about, a ball that has gone over a wall, is near one, is
// a pitch or is a throw that did not stop is predicted a short stretch at a time.
bool cBallFlight::NeedsShortSteps(const cBallPrediction& prediction)
{
    if (mReachedTarget == 0)
        return false;

    if (mCurrent.GetAction() == BALL_THROWN && mCurrent.mPose.mState == BALL_IN_AIR)
        return false;
    if (mCurrent.IsOverWall())
        return true;
    if (mCurrent.IsNearWalls())
        return true;
    if (mCurrent.GetAction() == BALL_THROWN && !prediction.mOutcome.mThrow.mHasStopped)
        return true;
    return mCurrent.GetAction() == BALL_PITCHED;
}

// How many seconds are predicted in one go.
float cBallFlight::GetStepSeconds()
{
    if (NeedsShortSteps(mPrediction)) {
        const cBallState& state = mCurrent;
        if (state.mIsOverWall != 0 || state.mAction == BALL_PITCHED)
            return 0.1f;
        return 0.25f;
    }
    return mMaxStep;
}

// Predicts more of the path when little of it is left after a time.
void cBallFlight::KeepAhead(float time)
{
    float limit = GetStepSeconds();
    if (IsWithinLimit(time) == 1) {
        float lookahead = time + mTargetAhead - mEndTime;
        if (lookahead > limit)
            lookahead = limit;
        Extend(lookahead);
    }
}

int cBallFlight::IsWithinLimit(float t)
{
    float d = mEndTime - t;
    if (d <= mMaxAhead && !mCurrent.mFinished)
        return 1;
    return 0;
}

// Predicts the path for some more seconds. Once the buffer is full the oldest samples go. Past the
// new end it goes on without keeping samples until the prediction has all it was asked about, and
// then goes back to the state at that end.
cBallPrediction cBallFlight::Extend(float seconds)
{
    cGameSettings* settings = mActor->mScene->mBackend->mSettings;
    if (settings) {
        mConditions.mWall.mDamping = settings->GetTuningShare(TUNING_WALL_BOUNCE_DAMPENING_RATE, 0);
        mConditions.mSurface.mOutfieldDamping =
            settings->GetTuningShare(TUNING_GROUND_BOUNCE_DAMPENING_RATE, 0);
    }
    cBallPrediction prediction = mPrediction;
    float end = mEndTime + seconds;
    float time = mEndTime;
    cBallState saved;
    cBallState previous;
    int isSaved = 0;
    int isShort = NeedsShortSteps(mPrediction);
    while ((!mReachedTarget || time < end) && mCurrent.IsRunning()) {
        previous = mCurrent;
        if (time < end) {
            mSamples[mNextSample] = mCurrent.mPose;
            mNextSample = (mNextSample + 1) % mSampleCapacity;
            if (mNextSample == mFirstSample) {
                mFirstSample = (mFirstSample + 1) % mSampleCapacity;
                mStartTime += 1.0f / 60.0f;
            }
            mEndTime = time;
        } else if (!isSaved) {
            isSaved = 1;
            saved = mCurrent;
        }
        time += 1.0f / 60.0f;
        mCurrent.AdvancePredictionStep();
        if (mCurrent.UpdatePrediction(&prediction, &previous))
            mReachedTarget = 1;
        if (!isShort && NeedsShortSteps(prediction)) {
            isShort = 1;
            const float limit = end;
            end = time + 0.25f;
            if (end > limit)
                end = limit;
        }
    }
    if (isSaved)
        mCurrent = saved;
    mPrediction = prediction;
    return prediction;
}

// The sample just before a time, and how far on the way to the next one the time is.
int cBallFlight::FindSampleIndex(float time, float* blend)
{
    time -= mStartTime;
    if (time < 0.0f) {
        if (blend)
            *blend = 0.0f;
        return mFirstSample;
    }
    if (time > mEndTime - mStartTime) {
        if (blend)
            *blend = 0.0f;
        int index = mNextSample - 1;
        if (index < 0)
            index = mSampleCapacity - 1;
        return index;
    }
    float wholeFrames = floor(time * 60.0f);
    if (blend)
        *blend = time * 60.0f - wholeFrames;
    return ((int)wholeFrames + mFirstSample) % mSampleCapacity;
}

// Moves the predicted path so that the ball is at point at the time end. The shift grows from start
// on (easeIn), or is there at once and fades out. limit is the time from which on the path stays
// as it was, or 0 to move all that follows as well.
void cBallFlight::BendPath(float start, float end, float limit, const COORD3& point, int easeIn)
{
    if (limit <= 0.0f || start < limit) {
        float elapsed = 1.0f / 60.0f;
        float blend;
        int index = FindSampleIndex(start, &blend);
        if (blend > 0.001f) {
            index = (index + 1) % mSampleCapacity;
            elapsed = (1.0f - blend) * (1.0f / 60.0f);
        }
        int endIndex = (FindSampleIndex(end, &blend) + 1) % mSampleCapacity;
        if (end > mEndTime)
            end = mEndTime;
        int stop = mNextSample;
        if (limit > 0.0f)
            stop = FindSampleIndex(limit + 1.0f / 60.0f, &blend);
        COORD3 old = SamplePosition(end);
        COORD3 offset = Subtract(point, old);
        COORD3 shift = gZeroCoord3;
        float duration = end - start;
        duration = duration < 1.0f / 60.0f ? 1.0f / 60.0f : duration;
        float durationSquared = duration * duration;
        while (index != stop) {
            float share = 1.0f;
            float time = elapsed;
            if (!easeIn)
                time = duration - elapsed;
            share = time * time / durationSquared;
            share = easeIn ? share : 1.0f - share;
            if (index < endIndex)
                shift = Scale(offset, share);
            mSamples[index].mPosition = Add(mSamples[index].mPosition, shift);
            elapsed += 1.0f / 60.0f;
            index = (index + 1) % mSampleCapacity;
        }
        int last = mNextSample - 1;
        if (last < 0)
            last = mSampleCapacity - 1;
        cBallState& state = mCurrent;
        state.mPose.mPosition = mSamples[last % mSampleCapacity].mPosition;
        state.SetVelocity(SampleVelocity(mEndTime - 1.0f / 60.0f));
    }
}

// The two samples around a time. At the end of the path both are the last one.
float cBallFlight::GetSamplePair(cBallPose& from, cBallPose& to, float time)
{
    float blend;
    int index = FindSampleIndex(time, &blend);
    int next = (index + 1) % mSampleCapacity;
    if (next == mNextSample)
        next = index;
    from = mSamples[index];
    to = mSamples[next];
    return blend;
}

// Where the ball is on its path at a time.
COORD3 cBallFlight::SamplePosition(float time)
{
    cBallPose from;
    cBallPose to;
    float blend = GetSamplePair(from, to, time);
    COORD3 offset = Subtract(to.GetPosition(), from.GetPosition());
    return Add(from.GetPosition(), Scale(offset, blend));
}

// Finds where and when the predicted path first goes through a plane. The time is -1 when it does
// not.
int cBallFlight::FindPlaneCrossing(const cPlane& plane, COORD3& position, float& time)
{
    int isFound = 0;
    int step = 0;
    position = gZeroCoord3;
    time = -1.0f;
    COORD3 point;
    float crossing = 0.0f;
    int next;
    for (int i = mFirstSample; i != mNextSample; i = next, step++) {
        // FAKEMATCH: the 0 does nothing. Both tests of the loop stand twice with it.
        next = 0;
        next = (i + 1) % mSampleCapacity;
        if (next == mNextSample)
            break;
        float from = step * (1.0f / 60.0f) + mStartTime;
        float to = (step + 1) * (1.0f / 60.0f) + mStartTime;
        COORD3 start = mSamples[i].GetPosition();
        COORD3 end = mSamples[next].GetPosition();
        FindSegmentPlaneCrossing(start, end, plane, point, from, to, &crossing);
        if (crossing >= from && crossing < to) {
            time = crossing;
            position = point;
            isFound = 1;
            break;
        }
        // FAKEMATCH: nothing reads it. mSampleCapacity is loaded for the next round before its first test.
        bool isInRing = next < mSampleCapacity;
    }
    return isFound;
}

// The predicted velocity, from how far the ball moves in the frame before each of the two samples
// around the time.
COORD3 cBallFlight::SampleVelocity(float time)
{
    cBallPose from;
    cBallPose to;
    cBallPose fromBefore;
    cBallPose toBefore;
    COORD3 velocity;
    COORD3 nextVelocity;
    float blend = GetSamplePair(from, to, time);
    GetSamplePair(fromBefore, from, time - 1.0f / 60.0f);
    GetSamplePair(to, toBefore, time - 1.0f / 60.0f);
    velocity = Scale(Subtract(from.GetPosition(), fromBefore.GetPosition()), 60.0f);
    nextVelocity = Scale(Subtract(toBefore.GetPosition(), to.GetPosition()), 60.0f);
    COORD3 change = Subtract(nextVelocity, velocity);
    return Add(velocity, Scale(change, blend));
}

// The predicted rotation at a time.
cQuat cBallFlight::SampleOrientation(float time)
{
    cBallPose from;
    cBallPose to;
    float blend = GetSamplePair(from, to, time);
    cQuat result;
    InterpolateTurn(result, from, to, blend);
    return result;
}

// What state the ball is in at a time: that of the nearer sample.
int cBallFlight::GetPoseState(float time)
{
    cBallPose from;
    cBallPose to;
    float blend = GetSamplePair(from, to, time);
    if (blend >= 0.5f)
        return to.mState;
    return from.mState;
}

COORD3 cBallFlight::FindVelocity(const COORD3& from, const COORD3& to, float speed,
                                 const COORD3& spin, int action, int maxTries, float lob,
                                 float timeScale, float unk4, float maxError,
                                 cBallPrediction* prediction)
{
    return mActor->mScene->mThrowSolver->FindVelocity(mActor, from, to, speed, spin, action,
                                                      maxTries, lob, timeScale, unk4, maxError,
                                                      prediction);
}

// The strike zone grows and shrinks with the batter by this.
inline float cBallActor::GetBatterScale()
{
    cPlayer* batter = mScene->mPlayers[kSlotBatter];
    if (batter)
        return batter->mModelScaleFactor;
    return 1.0f;
}
