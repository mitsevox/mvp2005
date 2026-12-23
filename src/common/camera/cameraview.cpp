// cameraview.cpp: a camera in its place. It works out its axes and its matrix, and finds in the
// scene what its settings follow. The path and the names are ours.
#include "common/main/tp.h"
#include "common/script/scriptrequest.h"
#include "eagl/eaglanim.h"
#include "common/camera/camerasettings.h"
#include "common/script/scriptflow.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/render/stadiumrender.h"
#include "gamelib/animlib/animgraph.h"
#include "common/debug/debugpages.h"
#include "gamelib/animlib/animinfo.h"
#include "common/camera/cameraview.h"
#include "common/ai/bench/benchai.h"
#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/locationobject.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/animation/animactor.h"
#include "common/animation/chooser.h"
#include "common/clamp.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/corelib/geometry.h"
#include <math.h>

extern const COORD3 gUnitX;
extern const COORD3 gUnitY;
extern const COORD3 gUnitZ;
extern const COORD3 gNoCoords;
extern int gUpdatingAnimClients;
extern bool gJamesOptimizationTest;
extern signed char lbl_806EF9C7; // the hips node
extern signed char lbl_806EF9DD; // the head node

extern "C" void v3unit(const COORD3* source, COORD3* result);
float InterpolateCubicHermite(float left, float right, float leftTangent, float rightTangent,
                              float t);
extern "C" cPlayer* fn_80179058(cBenchAI* bench);

// The player that a screen shows on their own. In progress: what the camera reads.
struct cPlayerPreview {
    char mPad0[0x224]; // 0x000 layout unknown
    cPlayer* mPlayer;  // 0x224
};
extern "C" cPlayerPreview* fn_80301FD8();

// The range and the step of a setting that is an angle in radians.
static const char* sAngleRange = "-3.1415,3.1415,.001";

// Which side of zero a number is on: 1, -1, or 0 at zero itself.
static inline float GetSign(float value) {
    if (value > 0.0f)
        return 1.0f;
    if (value < 0.0f)
        return -1.0f;
    return 0.0f;
}

// The angles of a view that looks from one point at another.
static COORD3 GetLookAngles(COORD3 from, COORD3 to) {
    COORD3 angles = gZeroCoord3;
    COORD3 direction = Subtract(to, from);
    COORD3 flat = direction;
    flat.y = 0.0f;
    angles.y = atan2f(direction.x, direction.z);
    angles.x = atan2f(direction.y, Length(flat));
    return angles;
}

// A view starts ten inches behind home plate, 45 degrees wide. In a scene it starts 200 inches up
// and turned towards second base.
cCameraView::cCameraView(cTPScene* scene) {
    SetPosition(0.0f, 0.0f, -10.0f);
    SetAngles(0.0f, 0.0f, 0.0f);
    mScene = scene;
    if (scene) {
        SetPosition(0.0f, 200.0f, 0.0f);
        SetHeadingAngle(0.7853982f);
    }
    mProjectionScale = 45.0f;
    mProjectionRatio = 1.0f;
    mTunables = 0;
    mLetterbox = 0.0f;
    mUnkB0[0] = 0.0f;
    mUnkB0[1] = 0.0f;
    mUnkB0[2] = 0.0f;
    mUnkB0[3] = 0.0f;
    mUnkB0[4] = 0.0f;
    mUnkB0[5] = 0.0f;
    mUnkB0[6] = 0.0f;
    mUnkB0[7] = 0.0f;
    mSnapOnUpdate = true;
    mTrackedActor = 0;
    mUnkD0 = 0.0f;
    mForceUpdate = true;
    mPoleAngles = gZeroCoord3;
    mViewAxisZ = gUnitZ;
    mViewAxisY = gUnitY;
    mViewAxisNegativeX = Scale(gUnitX, -1.0f);
    mScriptArguments = kNoArguments;
    RefreshViewAxes();
}

// Puts the view where its settings want it. Settings that place a camera only once leave it alone
// after that, until the view is given new ones.
void cCameraView::Place(int track) {
    if (mTunables) {
        if (mForceUpdate || mSnapOnUpdate || !mTunables->IsUpdatedOnlyOnce())
            mTunables->PlaceView(track, this, 1.0f / 60.0f, mSnapOnUpdate, mForceUpdate);
        mSnapOnUpdate = false;
        mForceUpdate = false;
    }
}

// Combines the camera's projection multiplier and adjustment into the effective scale.
float cCameraView::GetProjectionScale() const {
    return (mProjectionScale / (1.0f - mLetterbox)) * mProjectionRatio;
}

// Supplies the actor currently tracked by this view.
cAnimActor* cCameraView::GetTrackedActor() const {
    return mTrackedActor;
}

// Stores the chosen tune and sets its snap and refresh flags.
void cCameraView::SetTunables(cCameraTunables* tunables, bool snap, int updateMode) {
    mTunables = tunables;
    switch (updateMode) {
    case 1:
        mSnapOnUpdate = true;
        mForceUpdate = true;
        break;
    case 2:
        mSnapOnUpdate = false;
        mForceUpdate = false;
        break;
    case 0:
    default:
        mSnapOnUpdate = snap;
        mForceUpdate = true;
        break;
    }
}

// Supplies the three cached camera-space axes in world space.
void cCameraView::CopyViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX) const {
    *axisZ = mViewAxisZ;
    *axisY = mViewAxisY;
    *axisNegativeX = mViewAxisNegativeX;
}

// Builds the camera frame by applying pitch, yaw and roll to the cardinal axes.
void cCameraView::BuildViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX) {
    const COORD3 angles = mAngles;
    const COORD3 forward = {0.0f, 0.0f, 1.0f};
    const COORD3 up = {0.0f, 1.0f, 0.0f};
    const COORD3 left = {-1.0f, 0.0f, 0.0f};
    *axisZ = forward;
    *axisY = up;
    *axisNegativeX = left;

    static const float degreesPerRadian = 57.295773f;
    EAGL::Transform yaw;
    EAGL::Transform pitch;
    EAGL::Transform roll;

    pitch.BuildRotate(angles.x * degreesPerRadian, left.x, left.y, left.z);
    pitch.TransformVector(*axisZ, *axisZ);
    pitch.TransformVector(*axisY, *axisY);

    yaw.BuildRotate(angles.y * degreesPerRadian, up.x, up.y, up.z);
    yaw.TransformVector(*axisZ, *axisZ);
    yaw.TransformVector(*axisY, *axisY);
    yaw.TransformVector(*axisNegativeX, *axisNegativeX);

    roll.BuildRotate(angles.z * degreesPerRadian, axisZ->x, axisZ->y, axisZ->z);
    roll.TransformVector(*axisY, *axisY);
    roll.TransformVector(*axisNegativeX, *axisNegativeX);
}

// Rebuilds the axes after the view orientation changes.
void cCameraView::RefreshViewAxes() {
    BuildViewAxes(&mViewAxisZ, &mViewAxisY, &mViewAxisNegativeX);
}

// Gets the up axis and a unit normal perpendicular to the camera-to-point direction and up.
void cCameraView::BuildHeadingPlane(COORD3* axisY, COORD3* normal, const COORD3* point) const {
    COORD3 direction;
    COORD3 axisZ;
    COORD3 axisNegativeX;
    COORD3 origin = mPosition;
    CopyViewAxes(&axisZ, axisY, &axisNegativeX);
    v3sub(1, point, &origin, &direction);
    v3unitcrossprod(&direction, axisY, normal);
}

// Builds the matrix that takes a point of the ballpark to where the view has it: moved by the
// view's place and turned to its axes.
void cCameraView::RefreshViewTransform() {
    COORD3 position = mPosition;
    EAGL::Transform transform;
    EAGL::Transform rotation;
    COORD3 axisZ;
    COORD3 axisY;
    COORD3 axisNegativeX;
    CopyViewAxes(&axisZ, &axisY, &axisNegativeX);
    ScaleBy(axisZ, -1.0f);
    MATRIX4 translate = { { 1.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 1.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 1.0f, 0.0f,
                          -position.x, -position.y, -position.z, 1.0f } };
    MATRIX4 rotate = { { axisNegativeX.x, axisY.x, axisZ.x, 0.0f,
                       axisNegativeX.y, axisY.y, axisZ.y, 0.0f,
                       axisNegativeX.z, axisY.z, axisZ.z, 0.0f,
                       0.0f, 0.0f, 0.0f, 1.0f } };
    rotation.m = rotate;
    transform.m = translate;
    transform.PostMult(rotation);
    mTransform = transform;
    CacheTransposedViewTransform();
}

// Supplies the view's transform, rebuilding the cached matrix after movement.
void cCameraView::CopyViewTransform(EAGL::Transform* transform) {
    if (!mMatrixValid)
        RefreshViewTransform();
    mMatrixValid = 1;
    *transform = mTransform;
}

// Lets the view's settings draw what a programmer wants to see of them.
void cCameraView::DrawDebug() {
    if (mTunables)
        mTunables->DrawDebug(this);
}

// The player in a field slot. A replay shows who was there at the moment that it plays.
cPlayer* cCameraView::GetTrackPlayer(int track, int slot) {
    cPresentationView* layer = mScene->GetLayer(track);
    if (!layer)
        layer = mScene->GetLayer(cTPScene::kMainLayer);
    if (!layer->mReplay)
        return mScene->GetPlayer(slot);
    return mScene->mSamples.GetCachedPlayer(slot);
}

// Keeps a player in *farthest who is farther from a point than the one before.
static void KeepFarthest(cPlayer* player, cPlayer** farthest, float* distance, COORD3 point) {
    if (player) {
        float playerDistance = 0.0f;
        if (!gUpdatingAnimClients)
            playerDistance = Length(Subtract(player->GetPose()->GetPosition(), point));
        else
            playerDistance = Length(Subtract(player->GetPosition(), point));
        if (playerDistance > *distance) {
            *farthest = player;
            *distance = playerDistance;
        }
    }
}

// Keeps a player in *nearest who is nearer to a point than the one before.
static void KeepNearest(cPlayer* player, cPlayer** nearest, float* distance, COORD3 point) {
    if (player) {
        float playerDistance = 0.0f;
        if (!gUpdatingAnimClients)
            playerDistance = Length(Subtract(player->GetPose()->GetPosition(), point));
        else
            playerDistance = Length(Subtract(player->GetPosition(), point));
        if (playerDistance < *distance) {
            *nearest = player;
            *distance = playerDistance;
        }
    }
}

// The same for the player in a field slot.
static void KeepNearest(cTPScene* scene, int slot, cPlayer** nearest, float* distance,
                        COORD3 point) {
    cPlayer* player = scene->GetPlayer(slot);
    KeepNearest(player, nearest, distance, point);
}

// The field slot of each object of the list, or -1 for one that is not the player of a slot.
static int sObjectSlots[] = {
    -1, -1, -1, -1, -1, -1, -1, -1, 0, -1, 1, 2, 3, 4, 5, 6, 7, 8,
    9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, 10, 11, 12, -1, -1, -1, -1, -1, -1
};

// The slot of the player that the view's settings are about, or -1.
int cCameraView::GetTargetSlot() {
    int slot = -1;
    if (mTunables) {
        int object = mTunables->GetTargetObject();
        slot = sObjectSlots[object];
    }
    return slot;
}

// The part of a vector that goes along a direction.
static inline COORD3 GetPartAlong(const COORD3& v, const COORD3& direction) {
    COORD3 unit = Normalize(direction);
    return Scale(unit, DotProduct(v, unit));
}

// Most objects are players: the place of a player's feet, waist or head is found last, for all of
// them. A ball in a player's hand is where the player is. The shadow of a ball is raised by parm1
// feet at home plate and by parm2 feet more at parm3 feet from it, so that a camera can look up as
// the ball goes out. The shadow far out counts as nearer than it is: 650 feet are shown as 500.
int cCameraView::FindObject(int track, int object, int bodyPart, unsigned int marker,
                            COORD3* place, float parm1, float parm2, float parm3, float parm4,
                            float parm5) {
    int updating = gUpdatingAnimClients;
    *place = gZeroCoord3;
    if (!mScene)
        return 0;

    cPlayer* player = 0;
    switch (object) {
    case kCameraManualHiliteShadow: {
        *place = mScene->mReplay->GetPosition();
        cStadium* stadium = mScene->mStadium;
        place->y = stadium->GetHeight(*place) + 12.0f;
        if (mScene->mMode == 12)
            place->y = 240.0f;
        break;
    }
    case kCameraManualHilite: {
        cAnimActor* actor = mScene->mReplay->GetHighlightActor();
        if (actor) {
            cBallActor* ball = mScene->mBall;
            ball->ApplyTrack(track);
            actor->ApplyTrack(track);
            *place = actor->GetTrackPosition(track);
            player = mScene->mReplay->GetHighlightPlayer();
            if (actor == ball)
                player = ball->mDrawingPlayer;
        } else {
            *place = mScene->mReplay->GetPosition();
        }
        break;
    }
    case kCameraCenterLine: {
        COORD3 ball;
        FindObject(track, kCameraBallShadow, 0, 0, &ball, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        COORD3 line = MakeCoords(1.0f, 0.0f, 1.0f);
        *place = GetPartAlong(ball, line);
        break;
    }
    case kCameraHitVector: {
        COORD3 ball;
        if (FindObject(track, kCameraBallShadow, 0, 0, &ball, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f)) {
            float share;
            if (parm3 != 0.0f) {
                share = Length(ball) / (parm3 * 12.0f);
                share = CLAMP(share, 0.0f, 1.0f);
            } else {
                share = 1.0f;
            }
            place->y = parm1 * 12.0f + parm2 * 12.0f * share;
        }
        break;
    }
    case kCameraMarker: {
        cLocationObject* location = cLocationObject::Find(marker);
        if (!location)
            return 0;
        *place = location->GetPosition();
        break;
    }
    case kCameraNatureBall: {
        cBallActor* ball = mScene->mBall;
        ball->ApplyTrack(track);
        if (!ball->mDrawingPlayer) {
            *place = ball->GetTrackPosition(track);
        } else {
            player = ball->mDrawingPlayer;
            bodyPart = kBodyWaist;
        }
        break;
    }
    case kCameraBall: {
        if (mScene->mMode == 12) {
            place->x = place->z = 1380.0f;
            place->y = 120.0f;
            break;
        }
        cBallActor* ball = mScene->mBall;
        cPlayer* holder;
        if (!updating) {
            ball->ApplyTrack(track);
            holder = ball->mDrawingPlayer;
            if (!holder)
                *place = ball->GetTrackPosition(track);
            else
                *place = holder->GetTrackPosition(track);
        } else {
            holder = ball->mAttachedPlayer;
            if (!holder)
                *place = ball->GetPosition();
            else
                *place = holder->GetPosition();
        }
        break;
    }
    case kCameraNatureBallShadow: {
        int found = FindObject(track, kCameraNatureBall, 0, 0, place, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        place->y = 0.0f;
        if (found) {
            float share;
            if (parm3 != 0.0f) {
                share = Length(*place) / (parm3 * 12.0f);
                share = CLAMP(share, 0.0f, 1.0f);
                share = InterpolateCubicHermite(0.0f, 1.0f, 1.0f, 0.0f, share);
            } else {
                share = 1.0f;
            }
            place->y += parm1 * 12.0f + parm2 * 12.0f * share;
        }
        return found;
    }
    case kCameraBallShadowOld: {
        int found = FindObject(track, kCameraBall, 0, 0, place, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        place->y = 0.0f;
        if (found) {
            float share;
            if (parm3 != 0.0f) {
                share = Length(*place) / (parm3 * 12.0f);
                share = CLAMP(share, 0.0f, 1.0f);
                share = InterpolateCubicHermite(0.0f, 1.0f, 1.0f, 0.0f, share);
            } else {
                share = 1.0f;
            }
            place->y += parm1 * 12.0f + parm2 * 12.0f * share;
        }
        return found;
    }
    case kCameraBallShadow: {
        int found = FindObject(track, kCameraBall, 0, 0, place, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        place->y = 0.0f;
        float distance = Length(*place);
        const float farthest = 7800.0f;
        const float nearest = 4800.0f;
        if (distance > nearest) {
            COORD3 direction = Normalize(*place);
            const float limit = 6000.0f;
            float share = (distance - nearest) / (farthest - nearest);
            share = CLAMP(share, 0.0f, 1.0f);
            float shown = nearest + share * (limit - nearest);
            *place = Scale(direction, shown);
        }
        if (found) {
            float share;
            if (parm3 != 0.0f) {
                share = distance / (parm3 * 12.0f);
                share = CLAMP(share, 0.0f, 1.0f);
                share = InterpolateCubicHermite(0.0f, 1.0f, 1.0f, 0.0f, share);
            } else {
                share = 1.0f;
            }
            place->y += parm1 * 12.0f + parm2 * 12.0f * share;
            if (gJamesOptimizationTest) {
                cPresentationView* layer = mScene->GetLayer(track);
                if (!mScene->mReplay->IsActive() && !layer->mReplay) {
                    cBallActor* ball = mScene->mBall;
                    bool isSlow = true;
                    if (ball->mAction == BALL_HIT) {
                        float azimuth;
                        float elevation;
                        float speed;
                        ball->GetLaunchParameters(azimuth, elevation, speed);
                        float milesPerHour = speed * (1.0f / 17.6f);
                        isSlow = milesPerHour <= 40.0f;
                    }
                    if (isSlow && parm5 != 0.0f) {
                        share = distance / (parm5 * 12.0f);
                        share = CLAMP(share, 0.0f, 1.0f);
                        share = 1.0f - share;
                        share = InterpolateCubicHermite(0.0f, 1.0f, 1.0f, 0.0f, share);
                        float rise = share * (12.0f * parm4);
                        place->y += rise;
                    }
                }
            }
        }
        return found;
    }
    case kCameraLastHitBall: {
        cBallActor* ball = mScene->mBallSlots[mScene->mUnk6DC].mBall;
        ball->ApplyTrack(track);
        *place = ball->GetTrackPosition(track);
        break;
    }
    case kCameraHomePlate:
        *place = kBasePositions[BASE_HOME];
        break;
    case kCameraRundownTarget:
        *place = kMoundPosition;
        for (int slot = kSlotRunnerThird; slot >= kSlotBatter; slot--) {
            cPlayer* runner = GetTrackPlayer(track, slot);
            if (runner && runner->mFlag04_3) {
                player = runner;
                break;
            }
        }
        break;
    case kCameraFocusBase:
        *place = kMoundPosition;
        break;
    case kCameraPitcher:
        player = GetTrackPlayer(track, kSlotPitcher);
        break;
    case kCameraPitcherMound:
        *place = kMoundPosition;
        break;
    case kCameraCatcher:
        player = GetTrackPlayer(track, kSlotCatcher);
        break;
    case kCameraFirstBaseman:
        player = GetTrackPlayer(track, kSlotFirstBaseman);
        break;
    case kCameraSecondBaseman:
        player = GetTrackPlayer(track, kSlotSecondBaseman);
        break;
    case kCameraThirdBaseman:
        player = GetTrackPlayer(track, kSlotThirdBaseman);
        break;
    case kCameraShortStop:
        player = GetTrackPlayer(track, kSlotShortStop);
        break;
    case kCameraLeftFielder:
        player = GetTrackPlayer(track, kSlotLeftFielder);
        break;
    case kCameraCenterFielder:
        player = GetTrackPlayer(track, kSlotCenterFielder);
        break;
    case kCameraRightFielder:
        player = GetTrackPlayer(track, kSlotRightFielder);
        break;
    case kCameraBatter:
        player = GetTrackPlayer(track, kSlotBatter);
        break;
    case kCameraRunnerOnFirst:
        player = GetTrackPlayer(track, kSlotRunnerFirst);
        break;
    case kCameraRunnerOnSecond:
        player = GetTrackPlayer(track, kSlotRunnerSecond);
        break;
    case kCameraRunnerOnThird:
        player = GetTrackPlayer(track, kSlotRunnerThird);
        break;
    case kCameraFirstEventPlayer:
    case kCameraSecondEventPlayer:
    case kCameraThirdEventPlayer: {
        const TimelineEvent* event;
        switch (object) {
        case kCameraFirstEventPlayer:
            event = &mScriptArguments.mEvents[0];
            break;
        case kCameraSecondEventPlayer:
            event = &mScriptArguments.mEvents[1];
            break;
        case kCameraThirdEventPlayer:
            event = &mScriptArguments.mEvents[2];
            break;
        default:
            return 0;
        }
        player = GetTrackPlayer(track, kSlotPitcher);
        if (event->IsSet() && event->mArgument1 != -1)
            player = GetTrackPlayer(track, event->mArgument1);
        break;
    }
    case kCameraFirstEventBase:
    case kCameraSecondEventBase:
    case kCameraThirdEventBase: {
        const TimelineEvent* event;
        switch (object) {
        case kCameraFirstEventBase:
            event = &mScriptArguments.mEvents[0];
            break;
        case kCameraSecondEventBase:
            event = &mScriptArguments.mEvents[1];
            break;
        case kCameraThirdEventBase:
            event = &mScriptArguments.mEvents[2];
            break;
        default:
            return 0;
        }
        *place = kBasePositions[BASE_HOME];
        if (event->mArgument2 != -1)
            *place = kBasePositions[event->mArgument2];
        break;
    }
    case kCameraViewportTarget:
        player = (cPlayer*)GetTrackedActor();
        if (!player)
            return 0;
        break;
    case kCameraUserFielder:
        player = mScene->mUnk700->mFielderAI->GetFirstPrimaryFielder();
        if (!player)
            return 0;
        break;
    case kCameraThrowTarget: {
        player = 0;
        cBallActor* ball = mScene->mBall;
        COORD3 from;
        cPlayer* holder;
        if (!updating) {
            from = ball->GetTrackPosition(track);
            holder = ball->mDrawingPlayer;
        } else {
            from = ball->GetPosition();
            holder = ball->mAttachedPlayer;
        }
        cPlayer* fielder = mScene->mUnk700->mFielderAI->GetFirstPrimaryFielder();
        if (!fielder)
            fielder = mScene->mUnk700->mFielderAI->GetSelectedFielder();
        if (ball->mAction == BALL_HIT) {
            float distance = 12000.0f;
            KeepNearest(mScene, kSlotCenterFielder, &player, &distance, from);
            KeepNearest(mScene, kSlotRightFielder, &player, &distance, from);
            KeepNearest(mScene, kSlotLeftFielder, &player, &distance, from);
            if (fielder)
                KeepFarthest(fielder, &player, &distance, from);
        } else if (ball->mAction == BALL_THROWN) {
            float distance = 12000.0f;
            KeepNearest(ball->mReceiver, &player, &distance, from);
        } else if (holder) {
            player = holder;
        } else {
            player = fielder;
        }
        break;
    }
    case kCameraDebugPlayer:
        player = mScene->GetOnDeckBatter();
        break;
    case kCameraActor1:
    case kCameraActor1 + 1:
    case kCameraActor1 + 2:
    case kCameraActor1 + 3:
    case kCameraActor1 + 4:
    case kCameraActor1 + 5:
    case kCameraActor1 + 6:
    case kCameraActor1 + 7:
    case kCameraActor1 + 8:
    case kCameraActor1 + 9:
    case kCameraActor1 + 10:
    case kCameraActor1 + 11:
    case kCameraActor13:
        player = mScene->GetLayerPlayback(1)->GetTrackPlayer(object - kCameraActor1 + 2);
        break;
    case kCameraCreatePlayer:
        player = mScene->GetSinglePlayer();
        *place = Add(gZeroCoord3, Scale(Scale(gUnitY, 69.0f), player->mScale.y));
        return 1;
    case kCameraSpectacularCatcher: {
        TimelineEvent event =
            mScene->mSamples.FindNextEvent(PLAYEREVENT_SPECTACULAR_CATCH, -1.0f, 1);
        if (event.IsSet())
            player = GetTrackPlayer(track, event.mArgument1);
        break;
    }
    case kCameraFielderOfBall: {
        TimelineEvent event =
            mScene->mSamples.FindNextEvent(PLAYEREVENT_HIT_BALL_FIELDED, -1.0f, 1);
        if (event.IsSet())
            player = GetTrackPlayer(track, event.mArgument1);
        break;
    }
    case kCameraBaseStealer: {
        TimelineEvent event =
            mScene->mSamples.FindNextEvent(PLAYEREVENT_STEAL_PLAY_COMPLETE, -1.0f, 1);
        if (event.mArgument1 != -1)
            player = GetTrackPlayer(track, event.mArgument1);
        break;
    }
    case kCameraAwayPitcher:
        player = mScene->GetLineupPlayer(1, 0);
        break;
    case kCameraDugoutCorner: {
        cPresentationView* layer = mScene->GetLayer(track);
        if (layer) {
            int team = layer->mPlayback->mTeam;
            cStadium* stadium = mScene->mStadium;
            if (stadium)
                *place = fn_80183918(stadium, team, 0);
        }
        break;
    }
    case kCameraAwayBullpenPitcher:
        player = mScene->mUnk700->mBullpenAI->GetFirstPitcher(1);
        break;
    case kCameraHomeBullpenPitcher:
        player = mScene->mUnk700->mBullpenAI->GetFirstPitcher(0);
        break;
    case kCameraManagerAway:
        player = mScene->GetTeamManager(0, 1);
        break;
    case kCameraManagerHome:
        player = mScene->GetTeamManager(0, 0);
        break;
    case kCameraOnDeckBatter:
        player = fn_80179058(mScene->mUnk700->mBenchAI);
        break;
    case kCameraPreviewPlayer:
        player = fn_80301FD8()->mPlayer;
        break;
    case kCameraFieldingGameWall: {
        COORD3 ball;
        FindObject(track, kCameraBallShadow, 0, 0, &ball, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        COORD3 point = Scale(Scale(Normalize(MakeCoords(1.0f, 0.0f, 1.0f)), 70.0f), 12.0f);
        cPlane wall = MakePlane(point, MakeCoords(-1.0f, 0.0f, -1.0f));
        COORD3 hit = gNoCoords;
        FindSegmentPlaneCrossing(ball, MakeCoords(ball.x + 840.0f, 0.0f, ball.z + 840.0f), wall,
                                 hit, 0.0f, 0.0f, 0);
        *place = hit;
        break;
    }
    case kCameraInterceptFielder:
        break;
    case kCameraNothing:
    default:
        return 0;
    }

    if (player) {
        int flags;
        if (!updating) {
            int played = track;
            if (played >= 2 && played <= 4)
                played = 1;
            player->ApplyTrack(played);
            *place = player->GetTrackPosition(played);
            flags = cWarpObject::kPlaced;
        } else {
            *place = player->GetPosition();
            flags = cWarpObject::kPlaced | cWarpObject::kWorkPose;
        }
        switch (bodyPart) {
        case kBodyFeet:
            place->y = 0.0f;
            break;
        case kBodyWaist: {
            COORD3 hips;
            if (player->mNodeAB8->GetNode(lbl_806EF9C7, &hips, 0, 0, flags))
                place->y = hips.y;
            else
                place->y = player->mFloat350;
            break;
        }
        case kBodyHead: {
            COORD3 head;
            if (player->mNodeAB8->GetNode(lbl_806EF9DD, &head, 0, 0, flags))
                *place = head;
            else
                place->y = player->mFloat350 + 24.0f;
            break;
        }
        }
    }
    return 1;
}

// Only the dugout has a way that it faces: along its front, from one corner to the other.
void cCameraView::FindObjectDirection(int track, int object, COORD3* direction) {
    *direction = gZeroCoord3;
    if (!mScene)
        return;
    switch (object) {
    case kCameraDugoutCorner: {
        int team = 0;
        cScriptPlayback* playback = mScene->GetLayerPlayback(track);
        if (playback)
            team = playback->mTeam;
        if (mScene->mStadium) {
            COORD3 other;
            COORD3 corner;
            corner = fn_80183918(mScene->mStadium, team, 0);
            other = fn_80183918(mScene->mStadium, team, 2);
            *direction = Subtract(other, corner);
            v3unit(direction, direction);
        }
        break;
    }
    default:
        *direction = gZeroCoord3;
        break;
    }
}

// The camera keeps its angles while the ball is nearer than this to where it was hit from, in
// inches.
static float sNearBallDistance = 96.0f;

// A pole that turns with the ball turns by a share of the ball's way from the line over second
// base. It keeps its angles while the ball is close to where it was hit from or behind home plate,
// unless the ball was hit.
float cCameraView::FindObjectAngles(int track, int object, COORD3* angles, float share) {
    float speed;
    *angles = gZeroCoord3;
    if (!mScene)
        return 0.0f;

    switch (object) {
    case kCameraHitVector: {
        cBallActor* ball = mScene->mBall;
        if (!ball)
            return 0.0f;
        ball->GetLaunchParameters(angles->y, angles->x, speed);
        angles->x = angles->z = 0.0f;
        angles->y = AngleBetween(angles->y, 0.0f);
        angles->y = (angles->y - 0.7853982f) * share + 0.7853982f;
        break;
    }
    case kCameraBall:
    case kCameraBallShadow: {
        cBallActor* ball = mScene->mBall;
        if (!ball)
            return 0.0f;
        COORD3 place;
        FindObject(track, kCameraBallShadow, 0, 0, &place, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        COORD3 start = ball->GetContactPoint();
        place.x -= start.x;
        place.y = 0.0f;
        place.z -= start.z;
        float distance = Length(place);
        angles->y = atan2f(place.x, place.z);
        angles->x = angles->z = 0.0f;
        float turn = AngleBetween(angles->y, 0.7853982f);
        float behind = AngleBetween(angles->y, 3.926991f);
        float turnShare = share;
        float use = 1.0f;
        const float behindWidth = 30.0f * (3.141593f / 180.0f);
        if (ball->mAction != BALL_HIT &&
            (distance < sNearBallDistance || Abs(behind) < behindWidth))
            use = 0.0f;
        float widest = 2.3561945f;
        float centred = 0.0f;
        if (Abs(turn) > 0.7853982f)
            turn = GetSign(turn) * 0.7853982f;
        if (centred != 0.0f)
            turn += AngleBetween(0.0f, turn) * centred;
        angles->y = turn * turnShare + 0.7853982f;
        angles->y = AngleBetween(angles->y, 0.0f);
        angles->y = CLAMP(angles->y, 0.0f, 1.5707964f);
        return use;
    }
    case kCameraDugoutCorner: {
        int team = 0;
        cScriptPlayback* playback = mScene->GetLayerPlayback(track);
        if (playback)
            team = playback->mTeam;
        if (mScene->mStadium) {
            COORD3 other;
            COORD3 corner;
            corner = fn_80183918(mScene->mStadium, team, 0);
            other = fn_80183918(mScene->mStadium, team, 2);
            *angles = Subtract(other, corner);
            v3unit(angles, angles);
        }
        break;
    }
    default:
        *angles = gZeroCoord3;
        speed = 0.0f;
        break;
    }
    return 1.0f;
}

// A view that starts anew goes straight to its place; the dampings hold for one that moves on.
void cCameraView::Blend(const cCameraView& from, const cCameraView& to, int track,
                        cCameraHandheldSettings* handheld, float blend, float posDamp,
                        float pitchDamp, float headDamp, float rollDamp, float fovDamp) {
    blend = CLAMP(blend, 0.0f, 1.0f);
    COORD3 position = Add(from.GetPosition(),
                          Scale(Subtract(to.GetPosition(), from.GetPosition()), blend));
    float scale = from.GetProjectionScale() +
                  (to.GetProjectionScale() - from.GetProjectionScale()) * blend;
    COORD3 angles = gZeroCoord3;
    COORD3 fromAngles = from.GetAngles();
    COORD3 toAngles = to.GetAngles();
    angles.x = fromAngles.x + AngleBetween(toAngles.x, fromAngles.x) * blend;
    angles.y = fromAngles.y + AngleBetween(toAngles.y, fromAngles.y) * blend;
    angles.z = fromAngles.z + AngleBetween(toAngles.z, fromAngles.z) * blend;
    handheld->AddJitter(&angles, this, track);

    if (!mSnapOnUpdate) {
        position = Add(GetPosition(), Scale(Subtract(position, GetPosition()),
                                            CLAMP(1.0f - posDamp, 0.0f, 1.0f)));
        COORD3 last = GetAngles();
        COORD3 change;
        change.x = AngleBetween(angles.x, last.x);
        change.y = AngleBetween(angles.y, last.y);
        change.z = AngleBetween(angles.z, last.z);
        angles.x = last.x + change.x * (1.0f - pitchDamp);
        angles.y = last.y + change.y * (1.0f - headDamp);
        angles.z = last.z + change.z * (1.0f - rollDamp);
        scale = GetProjectionScale() + (scale - GetProjectionScale()) * (1.0f - fovDamp);
    }
    mSnapOnUpdate = false;
    COORD3 target = Add(from.GetTarget(), Scale(Subtract(to.GetTarget(), from.GetTarget()), blend));
    SetPosition(position);
    SetProjectionScale(scale);
    SetAngles(angles);
    SetTarget(target);
}
