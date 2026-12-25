// fieldermarkers.cpp: the rings and arrows that show the user their fielders, where the ball comes
// down, and the throw meter. The file's name and the names in it are ours.
#include "common/interface/fieldermarkers.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/aimanager.h"
#include "common/ai/general/basedirections.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/general/stadium.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/umpire/umpireai.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/cameraview.h"
#include "common/clamp.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ingame/feeventhandler.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/interface/pitchmeter.h"
#include "common/render/native_render_api.h"
#include "common/render/native_render_model.h"
#include "common/script/scriptcommandcontext.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/positioniterator.h"

extern "C" void fn_803188FC(cRenderClientPool* pool, int layer);
extern cRenderClientPool* lbl_8061FF44;
extern int gReplayActive;

// The pictures drawn here.
enum eMarkerPicture {
    MARKER_PICTURE_RING,
    MARKER_PICTURE_ARROW,
    MARKER_PICTURE_LANDING_SPOT,
    NUM_MARKER_PICTURES
};

// Whose arrow DrawArrow draws, for its color.
enum eFielderArrow {
    FIELDER_ARROW_SELECTED,
    FIELDER_ARROW_RELAY,
    FIELDER_ARROW_NEXT
};

bool gDrawSelectedFielderIndicator = true; // the debug menu's
int gNextUserFielder = -1;
int gWallPlay = 0;
static float sRingHeight = 0.5f;
static const char* sMarkerPictureNames[NUM_MARKER_PICTURES] = { "PZN1", "arrw", "PZN1" };
static float sUnused8061F910 = 0.5f; // nothing reads it
// How far from its arrow the name of a button stands.
static float sNextArrowOffset = 0.015f;
static float sRelayArrowOffset = 0.015f;
// The part of the way to the thrower that the throw meter goes in a frame.
static float sMeterFollow = 0.14f;
static int sMeterLineWidth = 6;
static float sHeightAboveMound = 3.5f;

EAGL::TAR* gMarkerPictures[NUM_MARKER_PICTURES];
COORD4 gMarkerPictureAreas[NUM_MARKER_PICTURES];

cFielderMarkers::cFielderMarkers(cTPScene* scene) : cAnimClient(scene)
{
    mFielders.Clear();
    mScene = scene;
}

cFielderMarkers::~cFielderMarkers()
{
    Clear();
}

void cFielderMarkers::Clear()
{
    mUnk28 = 0;
    mThrower = -1;
    mUnk34 = -1;
    mCutoffThrower = -1;
    mPicturesLoaded = 0;
    gNextUserFielder = -1;
    mMeterShown = 0;
    gWallPlay = 0;
    sRingHeight = 0.5f;
}

void cFielderMarkers::Reset()
{
    Clear();
}

void cFielderMarkers::LoadPictures()
{
    cAssetManager* assets = gAssetManager;
    for (int i = 0; i < NUM_MARKER_PICTURES; ++i) {
        gMarkerPictures[i] = assets->FindShape(sMarkerPictureNames[i], 0);
        gMarkerPictureAreas[i] = assets->GetShapeCoordinates(sMarkerPictureNames[i]);
    }
    mPicturesLoaded = 1;
}

// Everything is drawn in Update.
void cFielderMarkers::ClientSlot5()
{
}

void cFielderMarkers::HideMarks()
{
    cOverlayManager::sManager->Show(FEHANDLER_VIEW_NO_FIELDERS);
}

// Draws the marks of a frame. A replay shows only the fielders' own. During a play the user gets
// them all, and a user whose fielders run on their own gets the throws.
void cFielderMarkers::Update()
{
    fn_803188FC(lbl_8061FF44, 4);
    lbl_8061FF44->mUnk2C = 4;
    if (mScene->mDrawnTrack == cSceneBase::kMainLayer) {
        if (!mPicturesLoaded)
            LoadPictures();
        if (mScene->mReplay->IsActive() ||
            mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive()) {
            HideThrowMeter();
            HideMarks();
            mFielders.Find(mScene);
            if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() &&
                GetSceneType() != kSceneTypePreviewStadium) {
                DrawSelectedFielders();
                ShowNextFielder();
                DrawSecondFielders();
            }
        } else {
            int fieldingMode = mScene->mBackend->mSettings->mMode;
            if (HasUser()) {
                mFielders.Find(mScene);
                if (mScene->mMode != 8) {
                    DrawSelectedFielders();
                    ShowNextFielder();
                    DrawSecondFielders();
                    DrawLandingSpot();
                    UpdateThrowMeter();
                    ShowRelayMan();
                    UpdateCutoffThrow();
                }
            } else if (fieldingMode == FIELDING_MODE_ASSISTED) {
                mFielders.Find(mScene);
                UpdateThrowMeter();
                ShowRelayMan();
                UpdateCutoffThrow();
            } else {
                HideThrowMeter();
                HideMarks();
            }
        }
    }
}

inline void cFielderMarkers::cFielders::Clear()
{
    mFielderAI = 0;
    for (int i = 0; i < NUM_FIELDERS; ++i)
        mPlayers[i] = 0;
}

void cFielderMarkers::cFielders::Find(cTPScene* scene)
{
    if (GetSceneType() != kSceneTypePreviewStadium) {
        mFielderAI = scene->mUnk700->mFielderAI;
        for (cPositionIterator i(scene, POSITIONS_FIELDERS);
             i.GetPosition() != cPositionIterator::END; ++i) {
            int position = i.GetPosition();
            *(mPlayers + position) = scene->GetLineupPlayer(4, position);
        }
    }
}

void cFielderMarkers::SetRingHeight(float height)
{
    sRingHeight = height;
}

float cFielderMarkers::GetRingHeight()
{
    return sRingHeight;
}

// Draws a white or a yellow ring on the ground.
void DrawFielderRing(const COORD3* position, int white, int, float size)
{
    cDepthOfField& effects = lbl_8061FEDC->GetDepthOfField();
    unsigned int whiteColor = cFloatColor(1.0f, 1.0f, 1.0f, 0.7f, 1.0f).PackRgba();
    unsigned int yellowColor = cFloatColor(1.0f, 1.0f, 0.0f, 0.9f, 1.0f).PackRgba();
    float half = size * 45.0f;
    const float height = 2.0f;
    COORD3 corners[4] = { { -half, height, -half },
                          { -half, height, half },
                          { half, height, half },
                          { half, height, -half } };
    AddTo(corners[0], *position);
    AddTo(corners[1], *position);
    AddTo(corners[2], *position);
    AddTo(corners[3], *position);
    unsigned int color = white ? whiteColor : yellowColor;
    effects.DrawQuad(gMarkerPictures[MARKER_PICTURE_RING], gMarkerPictureAreas[MARKER_PICTURE_RING],
                     corners[0], corners[1], corners[3], corners[2], color);
}

int cFielderMarkers::HasUser()
{
    if (mScene->GetControllerSlot(4) == -1)
        return 0;
    int mode = mScene->mBackend->mSettings->mMode;
    return mode == FIELDING_MODE_MVP || mode == FIELDING_MODE_MANUAL;
}

// Draws an arrow at the edge of the screen towards a fielder that the camera does not show. Returns
// whether the fielder is out of sight, with the place and the angle of the arrow.
int cFielderMarkers::DrawArrow(cPlayer* player, int kind, COORD3* place, float* angle)
{
    cTPScene* scene = mScene;
    float scale = 1.0f;
    float heading = 0.0f;
    COORD2 edge = gZeroCoord2;
    if (place)
        *place = gZeroCoord3;
    if (angle)
        *angle = 0.0f;
    if (!player || scene->mDrawnLayer->mViewport->mLowDetail)
        return 0;

    COORD3 position = player->GetTrackPosition(cSceneBase::kMainLayer);
    position.y += 21.0f;
    COORD3 onScreen = scene->mDrawnLayer->ProjectToScreen(position);
    int isHidden = player->GetShownLevel(cSceneBase::kMainLayer) == 4;
    float left = 0.08f;
    float right = 0.92f;
    float top = 0.08f;
    float bottom = 0.92f;
    if (onScreen.x <= left || onScreen.x >= right || onScreen.y <= top || onScreen.y >= bottom)
        isHidden = 1;
    if (isHidden) {
        const float size = 0.05f;
        const float low = 0.05f;
        const float high = 0.9f;
        cRenderManager* render = lbl_8061FEDC;
        COORD3 up;
        COORD3 side;
        COORD3 forward;
        COORD3 offset = Subtract(position, scene->mDrawnLayer->mCameraView->GetPosition());
        scene->mDrawnLayer->mCameraView->CopyViewAxes(&forward, &up, &side);
        float x = DotProduct(offset, side);
        float y = DotProduct(offset, up);
        heading = atan2f(x, y);
        heading = WrapAngle(heading);
        if (heading < 0.0f)
            heading += 6.2831855f;
        edge.x = (sinf(heading) + 1.0f) * 0.5f;
        edge.y = 1.0f - (cosf(heading) + 1.0f) * 0.5f;
        edge.x = CLAMP(edge.x, low, high);
        edge.y = CLAMP(edge.y, low, high);

        cFloatColor color;
        if (kind == FIELDER_ARROW_RELAY) {
            color = cFloatColor(100, 100, 100, 255);
        } else {
            if (kind == FIELDER_ARROW_NEXT)
                color = cFloatColor(255, 80, 0, 255);
            else
                color = cFloatColor(255, 255, 0, 255);
            COORD3 way = Subtract(position, scene->mBall->GetTrackPosition(cSceneBase::kMainLayer));
            float distance = Length(way);
            float near = RangePosition(960.0f, distance, 1320.0f);
            near = 1.0f - CLAMP(near, 0.0f, 1.0f);
            color.ScaleAlpha(Interpolate(0.33f, near, 1.0f));
        }
        scale = 1.0f;
        render->DrawStamp(gMarkerPictures[MARKER_PICTURE_ARROW],
                          &gMarkerPictureAreas[MARKER_PICTURE_ARROW], edge.x * scale,
                          edge.y * scale, size * scale, size * scale, color, heading, 1);
    }
    if (place) {
        scale = 1.0f;
        *place = MakeCoords(edge.x * scale, edge.y * scale, 0.0f);
    }
    if (angle)
        *angle = heading;
    return isHidden;
}

// Shows the button that changes to the next fielder, over their head or beside their arrow.
void cFielderMarkers::ShowNextFielder()
{
    if (cOverlayManager::sManager->IsScreenOpen()) {
        if (!mScene->mUnk700->mUmpireAI->HasPlayEnded()) {
            if (gNextUserFielder != -1) {
                cPlayer* next =
                    mScene->GetLineupPlayer(mScene->GetPitchingSide(), gNextUserFielder);
                if (next) {
                    COORD3 place = gZeroCoord3;
                    float angle = 0.0f;
                    if (DrawArrow(next, FIELDER_ARROW_NEXT, &place, &angle)) {
                        angle = -angle;
                        place.z = 0.0f;
                        COORD3 way = MakeCoords(sinf(angle), cosf(angle), 0.0f);
                        COORD3 button = Add(place, Scale(way, sNextArrowOffset));
                        cOverlayManager::sManager->ShowPart(FEHANDLER_PART_NEXT_FIELDER, true,
                                                            &button);
                    } else {
                        COORD3 head = next->GetTrackPosition(cSceneBase::kMainLayer);
                        head.y += 102.0f;
                        COORD3 button =
                            mScene->GetLayer(cSceneBase::kMainLayer)->ProjectToScreen(head);
                        cOverlayManager::sManager->ShowPart(FEHANDLER_PART_NEXT_FIELDER, true,
                                                            &button);
                    }
                } else {
                    cOverlayManager::sManager->ShowPart(FEHANDLER_PART_NEXT_FIELDER, false, 0);
                }
            } else {
                cOverlayManager::sManager->ShowPart(FEHANDLER_PART_NEXT_FIELDER, false, 0);
            }
        }
    }
}

// Draws the ring under each fielder the user moves: white under the one with the ball, else yellow.
// For the first two seconds of a play more rings lie on it, and shrink.
void cFielderMarkers::DrawSelectedFielders()
{
    if (gDrawSelectedFielderIndicator && mFielders.mFielderAI->HasLivePlayState() == 1) {
        for (cPositionIterator i(mScene, POSITIONS_FIELDERS);
             i.GetPosition() != cPositionIterator::END; ++i) {
            cPlayer* player = mFielders.mPlayers[i.GetPosition()];
            if (player) {
                int isSelected = player->IsPrimaryFielder() || player->IsSecondaryFielder();
                if (mScene->mReplay->IsActive() || gReplayActive) {
                    isSelected = 0;
                    if (player->Unk80243944() || player->Unk8024394C())
                        isSelected = 1;
                }
                if (isSelected) {
                    COORD3 position = ((const cPlayer*)player)->GetPose()->GetPosition();
                    position.y = GetRingGroundHeight(mScene, position);
                    SetRingHeight(position.y);
                    if (player->GetShownLevel(cSceneBase::kMainLayer) != 4) {
                        if (mScene->mUnk700->mFielderAI->HasBothLivePlayFlags() &&
                            player->mInt460 == 0)
                            return;
                        int hasBall = mScene->mBall->mAttachedPlayer == player;
                        cLivePlayAI* livePlay = mScene->mUnk700->mFielderAI->GetPrivate();
                        bool hasEnded = mScene->mUnk700->mUmpireAI->HasPlayEnded();
                        int isNew = 0;
                        if (!hasEnded) {
                            if (!hasBall)
                                isNew = livePlay->HasFieldingDisplayTimeExpired() == 0;
                        } else {
                            HideMarks();
                        }
                        DrawFielderRing(&position, hasBall, isNew, 1.0f);
                        if (isNew) {
                            float left = 2.0f - livePlay->GetElapsedFieldingTime();
                            float size = left;
                            int rings = (int)(left * 10.0f);
                            if (player->IsInfieldSlot())
                                rings /= 2;
                            for (int ring = 1; ring < rings; ++ring) {
                                if (ring != 1 && !player->IsInfieldSlot())
                                    position.y += 0.75f;
                                DrawFielderRing(&position, hasBall, isNew, size);
                            }
                        }
                    }
                    DrawArrow(player, FIELDER_ARROW_SELECTED, 0, 0);
                }
            }
        }
    }
}

// Draws a small red ring under the fielders who are on the fielding AI's secondary list.
void cFielderMarkers::DrawSecondFielders()
{
    if (!mScene->mUnk700->mUmpireAI->HasPlayEnded() &&
        mFielders.mFielderAI->HasLivePlayState() == 1) {
        for (cPositionIterator i(mScene, POSITIONS_FIELDERS);
             i.GetPosition() != cPositionIterator::END; ++i) {
            cPlayer* player = mFielders.mPlayers[i.GetPosition()];
            if (player) {
                int isSecond = player->IsSecondaryFielder();
                if (mScene->mReplay->IsActive() || gReplayActive)
                    isSecond = player->Unk8024394C();
                if (isSecond) {
                    cRenderManager* render = lbl_8061FEDC;
                    if (player->GetShownLevel(cSceneBase::kMainLayer) != 4) {
                        unsigned int color = cFloatColor(1.0f, 0.0f, 0.0f, 0.6f, 1.0f).PackRgba();
                        COORD3 position = player->GetTrackPosition(cSceneBase::kMainLayer);
                        const float half = 35.0f;
                        const float height = GetRingHeight();
                        COORD3 corners[4] = { { -half, height, -half },
                                              { -half, height, half },
                                              { half, height, half },
                                              { half, height, -half } };
                        AddTo(corners[0], position);
                        AddTo(corners[1], position);
                        AddTo(corners[2], position);
                        AddTo(corners[3], position);
                        corners[0].y = corners[1].y = corners[2].y = corners[3].y = height;
                        render->GetDepthOfField().DrawQuad(gMarkerPictures[MARKER_PICTURE_RING],
                                                           gMarkerPictureAreas[MARKER_PICTURE_RING],
                                                           corners[0], corners[1], corners[3],
                                                           corners[2], color);
                    }
                }
            }
        }
    }
}

// Draws the ring where the ball comes down. It fades in once the ball has flown for a quarter of a
// second. At the wall it is red, and green in the ball's last second.
void cFielderMarkers::DrawLandingSpot()
{
    COORD3 spot;
    if (mFielders.mFielderAI->GetTimedFieldingPoint(&spot, 0) == 1) {
        const float delay = 0.25f;
        float flown = mScene->mBall->mFlightTime;
        if (mScene->mBackend->mSettings->mUnk38 == 1 || mScene->mMode == 9) {
            if (mScene->mBackend->mSettings->GetController(mScene->GetPitchingSide()) != -1 &&
                flown > delay) {
                const float least = 0.0f;
                const float most = 0.75f;
                const float duration = 0.5f;
                float alpha =
                    Interpolate(least, CLAMP((flown - delay) / duration, 0.0f, 1.0f), most);
                unsigned int white = cFloatColor(1.0f, 1.0f, 1.0f, alpha, 1.0f).PackRgba();
                unsigned int red = cFloatColor(1.0f, 0.0f, 0.0f, alpha, 1.0f).PackRgba();
                unsigned int green = cFloatColor(0.0f, 1.0f, 0.0f, alpha, 1.0f).PackRgba();
                unsigned int color = white;
                if (gWallPlay) {
                    color = green;
                    float left = mScene->mBall->mLandingTime - mScene->mBall->mFlightTime;
                    if (left > 1.0f)
                        color = red;
                }
                const float half = 90.0f;
                const float height = 2.0f;
                COORD3 corners[4] = {
                    { -half, height, -half }, { -half, height, half }, { half, height, half },
                    { half, height, -half }
                };
                spot.y = 0.0f;
                AddTo(corners[0], spot);
                AddTo(corners[1], spot);
                AddTo(corners[2], spot);
                AddTo(corners[3], spot);
                lbl_8061FEDC->GetDepthOfField().DrawQuad(
                    gMarkerPictures[MARKER_PICTURE_LANDING_SPOT],
                    gMarkerPictureAreas[MARKER_PICTURE_LANDING_SPOT], corners[0], corners[1],
                    corners[3], corners[2], color);
            }
        }
    }
}

// Shows the mark of the relay man beside the arrow to them, while they are out of sight.
void cFielderMarkers::ShowRelayMan()
{
    if (!mScene->mUnk700->mUmpireAI->HasPlayEnded()) {
        int isHidden = 0;
        COORD3 place = gZeroCoord3;
        float angle = 0.0f;
        int position = mFielders.mFielderAI->GetTrackedFielderSlot();
        cPlayer* relay = 0;
        if (position != -1)
            relay = mFielders.mPlayers[position];
        if (relay)
            isHidden = DrawArrow(relay, FIELDER_ARROW_RELAY, &place, &angle);
        if (cOverlayManager::sManager->IsScreenOpen()) {
            if (isHidden) {
                angle = -angle;
                place.z = 0.0f;
                COORD3 way = MakeCoords(sinf(angle), cosf(angle), 0.0f);
                COORD3 mark = Add(place, Scale(way, sRelayArrowOffset));
                cOverlayManager::sManager->ShowPart(FEHANDLER_PART_RELAY, true, &mark);
            } else {
                cOverlayManager::sManager->ShowPart(FEHANDLER_PART_RELAY, false, 0);
            }
        }
    }
}

// Follows the fielder who may throw to the cutoff man, and shows that the user can.
void cFielderMarkers::UpdateCutoffThrow()
{
    if (!mScene->mUnk700->mUmpireAI->HasPlayEnded()) {
        if (mFielders.mFielderAI->HasLivePlayState() == 1) {
            if (mCutoffThrower != -1) {
                cPlayerRunnerWatch& watch = *mFielders.mPlayers[mCutoffThrower];
                if (watch.mInt7C == 1)
                    ShowCutoffThrow();
                if (watch.mInt78 == 0) {
                    mCutoffThrower = -1;
                    watch.SetFloat90(0.0f);
                    HideCutoffThrow();
                }
            } else {
                for (cPositionIterator i(mScene, POSITIONS_FIELDERS);
                     i.GetPosition() != cPositionIterator::END; ++i) {
                    cPlayer* player = mFielders.mPlayers[i.GetPosition()];
                    if (player) {
                        cPlayerRunnerWatch& watch = *player;
                        if (watch.mInt78 == 1) {
                            mCutoffThrower = player->mInt460;
                            if (watch.mInt7C == 1)
                                ShowCutoffThrow();
                            else
                                HideCutoffThrow();
                            return;
                        }
                    }
                }
            }
        } else {
            HideCutoffThrow();
        }
    }
}

void cFielderMarkers::HideCutoffThrow()
{
    cOverlayManager::sManager->ShowPart(FEHANDLER_PART_CUTOFF_THROW, false, 0);
}

void cFielderMarkers::ShowCutoffThrow()
{
    cOverlayManager::sManager->ShowPart(FEHANDLER_PART_CUTOFF_THROW, true, 0);
}

void cFielderMarkers::HideThrowMeter()
{
    mMeterShown = 0;
    cOverlayManager::sManager->ShowPart(FEHANDLER_PART_THROW_METER, false, 0);
}

// Shows the throw meter for the fielder whose throw the user times, and a while after they let go.
void cFielderMarkers::UpdateThrowMeter()
{
    cFielderAIUnkC4* throwing = mFielders.mFielderAI->GetPrivate()->GetBaseControls();
    if (mFielders.mFielderAI->HasLivePlayState() == 1) {
        if (mThrower != -1) {
            cPlayer* thrower = mFielders.mPlayers[mThrower];
            if (thrower && throwing->mControlledFielder &&
                thrower != throwing->mControlledFielder) {
                thrower = throwing->mControlledFielder;
                mThrower = thrower->mInt460;
                throwing->SetUnkC(thrower->GetThrowMeterTunables()->GetUnkD610());
            }
            PaintThrowMeter(thrower);
            if (throwing->mUnk4 == 0 &&
                (!throwing->mControlledFielder || throwing->mUnkC <= 0.0f)) {
                mThrower = -1;
                HideThrowMeter();
            }
        } else {
            cPlayer* thrower = throwing->mControlledFielder;
            if (thrower) {
                float power = throwing->mUnk8;
                if (power > 0.0f && throwing->mUnk4 == 1) {
                    mThrower = thrower->mInt460;
                    throwing->SetUnkC(thrower->GetThrowMeterTunables()->GetUnkD610());
                    PaintThrowMeter(thrower);
                }
            }
        }
    } else {
        mThrower = -1;
        HideThrowMeter();
    }
}

// Paints the throw meter and moves it after the thrower.
void cFielderMarkers::PaintThrowMeter(cPlayer* thrower)
{
    if ((thrower && thrower->mInt460 == 0 && mScene->mUnk700->mFielderAI->HasBothLivePlayFlags())
        || mScene->mBackend->mSettings->mUnk130 != 1
        || mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive()
        || mScene->mReplay->IsActive()) {
        mMeterShown = 0;
        return;
    }
    cFielderAIUnkC4* throwing = mFielders.mFielderAI->GetPrivate()->GetBaseControls();
    int isNew = !mMeterShown;
    mMeterShown = 1;
    COORD3 position = thrower->GetPosition();
    const float above = 80.0f;
    position.y += above;
    COORD3 place = mScene->GetLayer(cSceneBase::kMainLayer)->ProjectToScreen(position);
    static COORD3 sPlace = gZeroCoord3;
    COORD3 way = Subtract(place, sPlace);
    if (!isNew)
        place = Add(sPlace, Scale(way, sMeterFollow));
    sPlace = place;

    cFloatColor palette[256];
    cFloatColor background(gMeterBackground[0], gMeterBackground[1], gMeterBackground[2], 255);
    cFloatColor end(gFatigueEnd[0], gFatigueEnd[1], gFatigueEnd[2], 255);
    cFloatColor start(gFatigueStart[0], gFatigueStart[1], gFatigueStart[2], 255);
    int i;
    for (i = 1; i < 256; ++i)
        palette[i] = background;
    float width = 1.0f - throwing->mUnk10;
    const float softness = 0.15f;
    PaintPaletteBand(start, end, palette, 1.0f, width, softness, 0.0f);
    cFloatColor line(255, 255, 255, 255);
    float power = MIN(throwing->GetUnk8(), 0.99f);
    int first = (int)((1.0f - power) * 255.0f);
    first = CLAMP(first, 0, 255);
    for (i = 255; i >= first; --i)
        palette[i].SetAlpha(1.0f);
    for (i = first; i < first + sMeterLineWidth; ++i) {
        if (i >= 0 && i < 256)
            palette[i] = line;
    }
    gAssetManager->SetShapePalette("FTM2", 1, 255, palette + 1);
    cOverlayManager::sManager->ShowPart(FEHANDLER_PART_THROW_METER, true, &place);
}

// On the mound, and in the ballpark with a hill in center field, a ring goes over the ground.
float GetRingGroundHeight(cTPScene* scene, COORD3 position)
{
    int stadium = scene->mBackend->mConditions->mStadium;
    float height = 0.5f;
    if (Length(Subtract(position, kMoundPosition)) < 144.0f || stadium == STADIUM_MINUDAY
        || stadium == STADIUM_MINUNITE)
        height = scene->mStadium->GetHeight(position) + sHeightAboveMound;
    return height;
}
