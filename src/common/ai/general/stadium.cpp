// The ballpark actor, its lighting, and the names of the stadium assets.
// Retail calls to Random at 0x80182600 and 0x80182A98 carry the stadium.cpp path.
// The inner source placement of the lighting and asset helpers is provisional.
#include "common/ai/general/stadium.h"
#include "common/clamp.h"
#include "common/animation/chooser.h"
#include "common/camera/camerasettings.h"
#include "common/camera/presentationcamera.h"
#include "common/debug/debugpages.h"
#include "common/frontend/screens/festadium.h"
#include "eagl/tevstage.h"
#include "gamelib/corelib/geometry.h"
#include "gamelib/gamelib.h"
#include "common/ai/general/basedirections.h"
#include "common/ai/general/locationobject.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/render/native_render_api.h"
#include "common/render/stadiumanims.h"
#include "common/assetmanager/assetmanager.h"
#include "common/render/actorrenderclient.h"
#include "common/render/debugtext.h"
#include "common/render/scenerender.h"
#include "common/render/scenerenderer.h"
#include <string.h>

extern ResourceTagStore* lbl_8061EA68;
extern bool gDrawStadium;
extern bool gDraw3DCrowd;
extern int gHide2DCrowd;
extern bool gEnableStadiumMemoryQuota;
void UpdateResourcePollerTime(ResourcePoller* poller);
extern ResourcePoller* lbl_8061EAE4;

// Asset keys in stadium selection order, including the separately indexed night variants.
const char* gStadiumAssetNames[NUM_STADIUM_ASSETS] = {
    "arliday", "bankday", "bushday", "comeday", "usceday", "coorday",
    "crosday", "dodgday", "anahday", "fenwday", "forbday", "gabaday",
    "grifday", "jacoday", "kaufday", "millday", "minuday", "netwday",
    "orioday", "sbcpday", "petoday", "citiday", "pncpday", "poloday",
    "propday", "safeday", "sheaday", "shibday", "skydday", "spotday",
    "turnday", "wrigday", "yankday", "a001day", "venuday", "a002day",
    "a003day", "min1day", "min2day", "fencday", "rfksday", "arlinite",
    "banknite", "bushnite", "comenite", "uscenite", "coornite", "dodgnite",
    "anahnite", "fenwnite", "gabanite", "jaconite", "kaufnite", "millnite",
    "minunite", "netwnite", "orionite", "sbcpnite", "petonite", "citinite",
    "pncpnite", "propnite", "safenite", "sheanite", "skydnite", "tigrnite",
    "turnnite", "wrignite", "yanknite", "astrdome", "metrdome", "olymdome",
    "tropdome", "veteday", "qualnite", "clevday", "metpnite", "hiranite",
    "aaa1nite", "aaa2nite", "aaa3nite", "aa01nite", "aa02nite", "aa03nite",
    "rfksnite", "venunite", "cineday",
};

// The squares of the stands by the names of their groups. The numbers are the square's place along
// the third base line and along the first base line.
const char* gStadiumSectionNames[NUM_STADIUM_SECTIONS] = {
    "cull-1_0_-1", "cull-1_0_0", "cull-1_0_1", "cull-1_0_2",
    "cull0_0_-1", "cull0_0_0", "cull0_0_1", "cull0_0_2",
    "cull1_0_-1", "cull1_0_0", "cull1_0_1", "cull1_0_2",
    "cull2_0_-1", "cull2_0_0", "cull2_0_1", "cull2_0_2",
};

const char* gFieldGroupNames[NUM_FIELD_GROUPS] = {
    "fieldLOD", "linecurve", "fnoise", "fglow0", "smudge", "gline0", "track", "warn", "fieldLOD1",
};

// The part of the ballpark's model that is the mound, for the players' shadows.
cActorRenderClient* gMoundPart = 0;

// The share of the way that the wind turns in a frame to its next direction.
float gWindTurnShare = 0.01f;

// Switches for what is drawn. All but gDrawNetPart and gUseCheapField are in the debug menu.
bool gDrawSky = true;
bool gDrawField = true;
bool gDrawNet = true; // hides the net's group of the model
bool gDrawNetPart = true; // skips the whole part; nothing changes it
bool gDrawCameraMen = true;
// Leaves out what gUseCheapField does, and the glow, the grass lines and the track.
bool gUseSuperCheapField = false;
bool gUseCheapField = false; // leaves out the noise, the smudges and the curved lines

// The hashed names of the places that a ballpark's file can mark.
enum {
    MARKER_HOME_DUGOUT_CORNER_BACK_LEFT = 0xC031E9EB,
    MARKER_HOME_DUGOUT_CORNER_BACK_RIGHT = 0xC6DDEEFE,
    MARKER_HOME_DUGOUT_CORNER_FRONT_LEFT = 0xEE407A43,
    MARKER_HOME_DUGOUT_CORNER_FRONT_RIGHT = 0xB6BE8A56,
    MARKER_AWAY_DUGOUT_CORNER_BACK_LEFT = 0x4E6CB254,
    MARKER_AWAY_DUGOUT_CORNER_BACK_RIGHT = 0x1C71C487,
    MARKER_AWAY_DUGOUT_CORNER_FRONT_LEFT = 0x43D44FCC,
    MARKER_AWAY_DUGOUT_CORNER_FRONT_RIGHT = 0xBECD10FF,
    MARKER_HOME_ON_DECK_CIRCLE = 0x226778D4,
    MARKER_AWAY_ON_DECK_CIRCLE = 0x5398E83D,
    MARKER_HOME_BULLPEN_MOUND_LEFT = 0xC43304EE,
    MARKER_HOME_BULLPEN_MOUND_RIGHT = 0x4B026A61,
    MARKER_HOME_BULLPEN_PLATE_LEFT = 0x67672681,
    MARKER_HOME_BULLPEN_PLATE_RIGHT = 0x54BABE54,
    MARKER_AWAY_BULLPEN_MOUND_LEFT = 0x05F000D7,
    MARKER_AWAY_BULLPEN_MOUND_RIGHT = 0xC45EE36A,
    MARKER_AWAY_BULLPEN_PLATE_LEFT = 0xA924226A,
    MARKER_AWAY_BULLPEN_PLATE_RIGHT = 0xCE17375D,
    MARKER_HOME_DUGOUT_ENTRANCE = 0xA11D9236,
    MARKER_AWAY_DUGOUT_ENTRANCE = 0xE4687FDF
};

// Makes the ballpark without any of its models. Until its file says otherwise it has a light.
cStadium::cStadium(cTPScene* scene)
    : cAnimActor(15, scene), mIrradianceColour(0)
{
    mHasLight = 1;
    mScene = scene;
    mNetGroup = 0;
    mCameraManCount = 0;
    mCamAlignedCount = 0;
    mUserAlignedCount = 0;
    mLightPosition = gZeroCoord3;
    InitStadium();
}

// Rebuilds the stored positions and dugout actor slots before setting up the wind.
void cStadium::InitStadium()
{
    mHomeAtThirdBase = false;
    LoadPositionMarkers();
    LoadDugoutActors();
    LoadAdditionalMarkers();
    InitWind();
}

// Refreshes stadium placement when the scene resets its actors.
void cStadium::ResetStadium()
{
    InitStadium();
}

// The matrix of a rotation.
EAGL::Transform QuatToTransform(const cQuat& quat)
{
    EAGL::Transform transform;
    float scale = 2.0f;
    float x2 = quat.x * scale;
    float y2 = quat.y * scale;
    float z2 = quat.z * scale;
    float wx = quat.w * x2;
    float wy = quat.w * y2;
    float wz = quat.w * z2;
    float xx = quat.x * x2;
    float xy = quat.x * y2;
    float xz = quat.x * z2;
    float yy = quat.y * y2;
    float yz = quat.y * z2;
    float zz = quat.z * z2;
    transform.m.m44[0][0] = 1.0f - (yy + zz);
    transform.m.m44[1][0] = xy - wz;
    transform.m.m44[2][0] = xz + wy;
    transform.m.m44[3][0] = 0.0f;
    transform.m.m44[0][1] = xy + wz;
    transform.m.m44[1][1] = 1.0f - (xx + zz);
    transform.m.m44[2][1] = yz - wx;
    transform.m.m44[3][1] = 0.0f;
    transform.m.m44[0][2] = xz - wy;
    transform.m.m44[1][2] = yz + wx;
    transform.m.m44[2][2] = 1.0f - (xx + yy);
    transform.m.m44[3][2] = 0.0f;
    transform.m.m44[0][3] = 0.0f;
    transform.m.m44[1][3] = 0.0f;
    transform.m.m44[2][3] = 0.0f;
    transform.m.m44[3][3] = 1.0f;
    return transform;
}

// The turn that points the z axis along a direction. The position isn't used.
EAGL::Transform MakeFacingTransform(const COORD3& position, const COORD3& direction)
{
    COORD3 forward;
    forward.x = 0.0f;
    forward.y = 0.0f;
    forward.z = 1.0f;
    EAGL::Transform transform;
    float share = DotProduct(forward, direction);
    if (Abs(Abs(share) - 1.0f) < 0.0001f) {
        for (int i = 0; i < 16; ++i)
            transform.m.m[i] = 0.0f;
        transform.m.m44[2][2] = direction.z;
        transform.m.m44[0][0] = 1.0f;
        transform.m.m44[1][1] = 1.0f;
        transform.m.m44[3][3] = 1.0f;
    } else {
        cQuat turn = QuatBetween(forward, direction);
        transform = QuatToTransform(turn);
    }
    return transform;
}

// Finds a side's places in the dugout, all along its back wall: the manager near a corner, and
// seven players by turns to the right and to the left of the middle, with uneven gaps between them.
// The ballpark's file can move each of them.
void cStadium::LoadDugoutActors(int side)
{
    const float spacing = 57.0f;
    float shifts[NUM_BENCH_PLACES] = { 0.0f, 0.0f, 6.0f, -12.0f, -9.0f, 12.0f, 12.0f, -9.0f };
    COORD3 middle = Scale(Add(mDugoutCorners[side][DUGOUT_CORNER_BACK_LEFT],
                              mDugoutCorners[side][DUGOUT_CORNER_BACK_RIGHT]), 0.5f);
    COORD3 left = Subtract(mDugoutCorners[side][DUGOUT_CORNER_BACK_LEFT], middle);
    v3unit(&left, &left);
    COORD3 right = Subtract(mDugoutCorners[side][DUGOUT_CORNER_BACK_RIGHT], middle);
    v3unit(&right, &right);
    mBenchPlaces[side][0].mPosition =
        Add(mDugoutCorners[side][DUGOUT_CORNER_BACK_LEFT], Scale(right, 36.0f));
    AddTo(middle, Scale(right, 24.0f));

    int i;
    for (i = 1; i < NUM_BENCH_PLACES; ++i) {
        COORD3 direction;
        if (i % 2 == 0)
            direction = left;
        else
            direction = right;
        int place = (i - 1) / 2 + 1;
        mBenchPlaces[side][i].mPosition =
            Subtract(Add(middle, Scale(direction, place * spacing)),
                     Scale(direction, 0.5f * spacing));
        AddTo(mBenchPlaces[side][i].mPosition, Scale(direction, shifts[i]));
    }

    COORD3 front = Subtract(mDugoutCorners[side][DUGOUT_CORNER_FRONT_LEFT],
                            mDugoutCorners[side][DUGOUT_CORNER_BACK_LEFT]);
    float heading = GetHeading(front);
    for (i = 0; i < NUM_BENCH_PLACES; ++i)
        mBenchPlaces[side][i].mRotation = heading;

    for (i = 0; i < NUM_BENCH_PLACES; ++i) {
        char name[64];
        if (side == TEAM_HOME)
            sprintf(name, "HomeDugoutActor%02d", i);
        else
            sprintf(name, "AwayDugoutActor%02d", i);
        const cLocationObject* marker = cLocationObject::Find(HashString(name, 0));
        if (marker) {
            mBenchPlaces[side][i].mPosition = marker->GetPosition();
            mBenchPlaces[side][i].mRotation = marker->mRotation * (3.1415927f / 180.0f);
        }
    }
}

// Loads the separate actor positions for both clubhouses.
void cStadium::LoadDugoutActors()
{
    LoadDugoutActors(0);
    LoadDugoutActors(1);
}

// Finds the corners of the dugouts and the on-deck circles. The home side is at third base unless
// the ballpark's file puts its dugout on the other side.
void cStadium::LoadPositionMarkers()
{
    COORD3 homeBackLeft = { 720.0f, -36.0f, -1080.0f };
    COORD3 homeBackRight = { 360.0f, -36.0f, -1080.0f };
    COORD3 homeFrontLeft = { 720.0f, -36.0f, -1000.0f };
    COORD3 homeFrontRight = { 360.0f, -36.0f, -1000.0f };
    cStadiumLocation homeOnDeck = { { -1000.0f, 0.0f, -1000.0f }, 0.0f };
    COORD3 awayBackLeft = { -1080.0f, -36.0f, 360.0f };
    COORD3 awayBackRight = { -1080.0f, -36.0f, 720.0f };
    COORD3 awayFrontLeft = { -1000.0f, -36.0f, 360.0f };
    COORD3 awayFrontRight = { -1000.0f, -36.0f, 720.0f };
    cStadiumLocation awayOnDeck = { { -1000.0f, 0.0f, -1000.0f }, 0.0f };

    mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_BACK_LEFT] = homeBackLeft;
    mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_BACK_RIGHT] = homeBackRight;
    mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_FRONT_LEFT] = homeFrontLeft;
    mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_FRONT_RIGHT] = homeFrontRight;
    mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_BACK_LEFT] = awayBackLeft;
    mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_BACK_RIGHT] = awayBackRight;
    mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_FRONT_LEFT] = awayFrontLeft;
    mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_FRONT_RIGHT] = awayFrontRight;
    mOnDeckCircles[TEAM_HOME] = homeOnDeck;
    mOnDeckCircles[TEAM_AWAY] = awayOnDeck;

    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_BACK_LEFT,
                       mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_BACK_LEFT]);
    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_BACK_RIGHT,
                       mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_BACK_RIGHT]);
    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_FRONT_LEFT,
                       mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_FRONT_LEFT]);
    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_FRONT_RIGHT,
                       mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_FRONT_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_BACK_LEFT,
                       mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_BACK_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_BACK_RIGHT,
                       mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_BACK_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_FRONT_LEFT,
                       mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_FRONT_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_FRONT_RIGHT,
                       mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_FRONT_RIGHT]);
    ReadMarkerLocation(MARKER_HOME_ON_DECK_CIRCLE, mOnDeckCircles[TEAM_HOME]);
    ReadMarkerLocation(MARKER_AWAY_ON_DECK_CIRCLE, mOnDeckCircles[TEAM_AWAY]);

    if (mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_BACK_RIGHT].z <= 0.0f)
        mHomeAtThirdBase = true;
    else
        mHomeAtThirdBase = false;
}

// Finds the mounds and the plates of the two bullpens.
void cStadium::LoadAdditionalMarkers()
{
    COORD3 homeMoundLeft = { 1800.0f, 0.0f, -360.0f };
    COORD3 homeMoundRight = { 1800.0f, 0.0f, -300.0f };
    COORD3 homePlateLeft = { 2400.0f, 0.0f, -360.0f };
    COORD3 homePlateRight = { 2400.0f, 0.0f, -300.0f };
    COORD3 awayMoundLeft = { -300.0f, 0.0f, 1800.0f };
    COORD3 awayMoundRight = { -360.0f, 0.0f, 1800.0f };
    COORD3 awayPlateLeft = { -300.0f, 0.0f, 2400.0f };
    COORD3 awayPlateRight = { -360.0f, 0.0f, 2400.0f };

    mBullpenSpots[TEAM_HOME][BULLPEN_MOUND_LEFT] = homeMoundLeft;
    mBullpenSpots[TEAM_HOME][BULLPEN_MOUND_RIGHT] = homeMoundRight;
    mBullpenSpots[TEAM_HOME][BULLPEN_PLATE_LEFT] = homePlateLeft;
    mBullpenSpots[TEAM_HOME][BULLPEN_PLATE_RIGHT] = homePlateRight;
    mBullpenSpots[TEAM_AWAY][BULLPEN_MOUND_LEFT] = awayMoundLeft;
    mBullpenSpots[TEAM_AWAY][BULLPEN_MOUND_RIGHT] = awayMoundRight;
    mBullpenSpots[TEAM_AWAY][BULLPEN_PLATE_LEFT] = awayPlateLeft;
    mBullpenSpots[TEAM_AWAY][BULLPEN_PLATE_RIGHT] = awayPlateRight;

    ReadMarkerPosition(MARKER_HOME_BULLPEN_MOUND_LEFT,
                       mBullpenSpots[TEAM_HOME][BULLPEN_MOUND_LEFT]);
    ReadMarkerPosition(MARKER_HOME_BULLPEN_MOUND_RIGHT,
                       mBullpenSpots[TEAM_HOME][BULLPEN_MOUND_RIGHT]);
    ReadMarkerPosition(MARKER_HOME_BULLPEN_PLATE_LEFT,
                       mBullpenSpots[TEAM_HOME][BULLPEN_PLATE_LEFT]);
    ReadMarkerPosition(MARKER_HOME_BULLPEN_PLATE_RIGHT,
                       mBullpenSpots[TEAM_HOME][BULLPEN_PLATE_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_MOUND_LEFT,
                       mBullpenSpots[TEAM_AWAY][BULLPEN_MOUND_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_MOUND_RIGHT,
                       mBullpenSpots[TEAM_AWAY][BULLPEN_MOUND_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_PLATE_LEFT,
                       mBullpenSpots[TEAM_AWAY][BULLPEN_PLATE_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_PLATE_RIGHT,
                       mBullpenSpots[TEAM_AWAY][BULLPEN_PLATE_RIGHT]);
}

// Tells which side of the field a team walks out from.
bool cStadium::IsDugoutAtThirdBase(int side)
{
    side = mScene->ResolveSide(side);
    if (side == TEAM_HOME)
        return mHomeAtThirdBase;
    return !mHomeAtThirdBase;
}

// Copies the position of a known marker; missing markers leave the destination alone.
bool cStadium::ReadMarkerPosition(unsigned int nameHash, COORD3& position)
{
    const cLocationObject* marker = cLocationObject::Find(nameHash);
    if (marker) {
        position = marker->GetPosition();
        return true;
    }
    return false;
}

// Copies a marker's full placement when the stadium needs its rotation as well.
bool cStadium::ReadMarkerLocation(unsigned int nameHash, cStadiumLocation& location)
{
    const cLocationObject* marker = cLocationObject::Find(nameHash);
    if (marker) {
        location.mPosition = marker->GetPosition();
        location.mRotation = marker->mRotation;
        return true;
    }
    return false;
}

// Advances the wind after the normal actor callback.
void cStadium::ClientSlot5()
{
    cAnimActor::ClientSlot5();
    UpdateWind();
}

// Picks the wind of the game: the one that was chosen for it, or a random one after what the
// ballpark is known for. From here on its speed is in inches a second and its direction in radians.
void cStadium::InitWind()
{
    cTPScene* scene = GetScene();
    const cGameConditions* conditions = scene->mBackend->mConditions;
    int speed = conditions->mWindSpeed;
    int park = conditions->mPark;
    int direction = conditions->mWindDirection;
    if (speed == -1) {
#line 498 "C:/mvp2004/source/common/ai/general/stadium.cpp"
        if (scene->RandomFloat(1.0f, __FILE__, __LINE__) < GetBallparkWindChance(park)) {
#line 501 "C:/mvp2004/source/common/ai/general/stadium.cpp"
            mBaseWindSpeed = 0.5f + scene->RandomFloat(1.0f, __FILE__, __LINE__);
            mBaseWindSpeed *= GetBallparkWindSpeed(park);
        } else {
#line 508 "C:/mvp2004/source/common/ai/general/stadium.cpp"
            mBaseWindSpeed = 1.0f + scene->RandomFloat(5.0f, __FILE__, __LINE__);
        }
    } else {
        mBaseWindSpeed = speed;
    }
    mBaseWindSpeed = CLAMP(mBaseWindSpeed, 0.0f, 30.0f);

    mBaseWindDirection = 0.0f;
    mBaseWindSpeed *= 17.6f;
    mBaseWindDirection *= 60.0f;
    mBaseWindDirection -= direction * 22.5f;
    mBaseWindDirection += 180.0f;
    mBaseWindDirection += GetBallparkHeading(park);
    mBaseWindDirection *= 3.1415927f / 180.0f;
    mWindSpeed = mBaseWindSpeed;
    mWindDirection = mBaseWindDirection;
    mNextWindSpeed = mWindSpeed;
    mNextWindDirection = mWindDirection;
    UpdateWindVector();
    mWindTimer = 120;
}

// Turns the speed and the direction of the wind into a vector along the ground.
void cStadium::UpdateWindVector()
{
    cSceneObject heading;
    heading.SetAngles(0.0f, mWindDirection, 0.0f);
    COORD4 forward = { 0.0f, 0.0f, mWindSpeed, 1.0f };
    COORD4 wind;
    heading.TransformLocalPoint(&forward, &wind);
    mWind = MakeCoords(wind.x, 0.0f, wind.z);
}

// Lets the wind change while there is a game. Every two seconds it would be drawn again around the
// wind of the game, but the share it may differ by is 0, so it only goes back to that one.
void cStadium::UpdateWind()
{
    if (!gWindActive && mScene->mUnk700 && !mScene->mUnk700->GetEventCode()) {
        if (--mWindTimer <= 0) {
            mWindTimer = 120;
            const float range = 0.0f;
#line 583 "C:/mvp2004/source/common/ai/general/stadium.cpp"
            float change = range * GetScene()->RandomFloat(1.0f, __FILE__, __LINE__);
            float turn = 0.0f;
            mNextWindSpeed = mBaseWindSpeed + mBaseWindSpeed * change;
            mNextWindDirection = WrapAngle(mBaseWindDirection + turn);
        }
        if (mNextWindSpeed != mWindSpeed || mNextWindDirection != mWindDirection) {
            mWindSpeed = mNextWindSpeed;
            mWindDirection += AngleBetween(mNextWindDirection, mWindDirection) * gWindTurnShare;
            mWindDirection = WrapAngle(mWindDirection);
            UpdateWindVector();
        }
    }
}

// Draws the flat pictures one by one, each turned to the camera at its own place. Owner mode leaves
// out the ones that do not belong to the ballpark as it was built.
void cStadium::DrawCamAligned(const EAGL::Transform& facing)
{
    cActorRenderClient* part = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_CAM_ALIGNED);
    ResourceModelVisibility* visibility = 0;
    if (lbl_8061EA68->mIsOwnerBallpark) {
        visibility = &lbl_8061E978->GetStadiumVisibility()->mCamAligned;
        lbl_8061EA68->ShowTaggedGroups(lbl_8061E978->GetCamAlignedModel(), visibility, 1, 0);
    }
    if (part) {
        for (int i = 0; i < mCamAlignedCount; ++i) {
            if (visibility && visibility->mIsHidden[visibility->mGroupEntries[i]] == 1)
                continue;
            for (int j = 0; j < mCamAlignedCount; ++j) {
                if (i == j)
                    mCamAligned[j].mGroup->mIsVisible = 1;
                else
                    mCamAligned[j].mGroup->mIsVisible = 0;
            }
            EAGL::Transform place;
            EAGL::Transform turn = facing;
            turn.m.m44[0][3] = 0.0f;
            turn.m.m44[1][3] = 0.0f;
            turn.m.m44[2][3] = 0.0f;
            place = turn;
            place.m.m44[3][0] = mCamAligned[i].mPosition.x;
            place.m.m44[3][1] = mCamAligned[i].mPosition.y;
            place.m.m44[3][2] = mCamAligned[i].mPosition.z;
            part->Draw(place.m, 0);
        }
    }
}

// Applies the scale read from the stadium's net placement model.
void cStadium::SetNetScale(float scale)
{
    if (mNetScale != scale)
        mNetScale = scale;
}

// Draws the net behind home plate. Some cameras hide it, and in scene mode 7 it is gone once the
// ball is hit unless the camera is behind home plate or still shows the batter.
void cStadium::DrawNet()
{
    bool isHidden = false;
    cTPScene* scene = GetScene();
    if (scene->mDrawnLayer->mCameraView && scene->mDrawnLayer->mCameraView->GetTunables())
        isHidden = scene->mDrawnLayer->mCameraView->GetTunables()->IsNetHidden();
    if (scene->mMode == 7) {
        cPresentationCamera* camera = scene->GetLayerCamera(cTPScene::kMainLayer);
        if (scene->mBall->mAction == BALL_HIT && !camera->IsBattingView()
            && !camera->IsSeenFromBehindHome())
            isHidden = true;
    }
    cActorModelPart* net = mModel.FindPart(STADIUM_PART_NET);
    if (net && gDrawNet && !isHidden) {
        if (mNetGroup)
            mNetGroup->mIsVisible = 1;
    } else {
        if (mNetGroup)
            mNetGroup->mIsVisible = 0;
    }
    if (net && gDrawNetPart) {
        gRenderManager->DisableDepthWrites();
        net->Draw();
        gRenderManager->EnableDepthWrites();
    }
}

// Draws seats, and has the 3D spectators in them drawn from now on.
static inline void DrawSeats(cActorModelPart* seats, cCrowdRender* crowd)
{
    seats->Draw();
    crowd->mIsShown = 1;
}

// Draws the ballpark from the back to the front, all but what one can see through. A small picture
// in the corner of the screen gets only the field.
void cStadium::Update()
{
    if (lbl_8061EAE4)
        UpdateResourcePollerTime(lbl_8061EAE4);
    ResourceTagStore* store = lbl_8061EA68;
    cTPScene* scene = GetScene();
    cCameraView* camera = scene->mDrawnLayer->mCameraView;
    int wallHeight = GetResourceTagValue(store, "WallHeight");
    RegisterResourceTag(store, "WarningTrack", wallHeight);
    store->CullRemovableModel();
    EAGL::TevStage::SetPS2StyleOverBright(true, false);

    // The sky goes along with the camera.
    bool lowDetail = GetScene()->mDrawnLayer->mViewport->mLowDetail;
    if (!lowDetail) {
        cActorRenderClient* sky = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_SKY);
        if (sky && gDrawSky) {
            gRenderManager->SetFog(0);
            EAGL::Transform place;
            COORD3 position = camera->GetPosition();
            place.BuildTranslate(position.x, 0.0f, position.z);
            gRenderManager->DisableDepthWrites();
            sky->Draw(place.m, 0);
            gRenderManager->SetFog(1);
            gRenderManager->EnableDepthWrites();
        }
    }
    if (store->mIsOwnerBallpark) {
        int background = store->mBackground;
        if (background == 0)
            mModel.FindPart(STADIUM_PART_BACKGROUND0)->Draw();
        if (background == 1)
            mModel.FindPart(STADIUM_PART_BACKGROUND1)->Draw();
        if (background == 2)
            mModel.FindPart(STADIUM_PART_BACKGROUND2)->Draw();
    }

    if (camera) {
        float scale = camera->GetProjectionScale();
        SetNetScale(scale);
    }
    SelectFieldGroups(lowDetail);
    cActorModelPart* field = mModel.FindPart(STADIUM_PART_FIELD);
    if (field && gDrawField)
        field->Draw();
    gMoundPart = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_MOUND);
    if (store->mIsOwnerBallpark)
        mModel.FindPart(STADIUM_PART_TRACK)->Draw();

    if (!lowDetail) {
        CullSections();
        cActorModelPart* stadium = mModel.FindPart(STADIUM_PART_STADIUM);
        if (stadium && gDrawStadium) {
            stadium->Draw();
            mModel.FindPart(STADIUM_PART_REMOVABLE)->Draw();
        }

        bool drawSeats = true;
        if (scene->mMode != 12) {
            cCrowdRender* crowd = scene->mCrowd;
            if (crowd && gDraw3DCrowd)
                crowd->Draw3D();
            cActorModelPart* seats = mModel.FindPart(STADIUM_PART_CROWD);
            if (seats && gDrawSeats && drawSeats && !gHide2DCrowd)
                DrawSeats(seats, crowd);
            ResourceTagStore* tags = lbl_8061EA68;
            int seatLevel = GetResourceTagValue(tags, "Seat");
            scene->IsLivePlayShown();
            if (tags->mIsOwnerBallpark) {
                if (seatLevel > 0) {
                    seats = mModel.FindPart(STADIUM_PART_CROWD_SECTION1);
                    if (seats && gDrawSeats && drawSeats && !gHide2DCrowd)
                        DrawSeats(seats, scene->mCrowd574);
                }
                if (seatLevel > 1) {
                    seats = mModel.FindPart(STADIUM_PART_CROWD_SECTION2);
                    if (seats && gDrawSeats && drawSeats && !gHide2DCrowd)
                        DrawSeats(seats, scene->mCrowd578);
                }
                if (seatLevel > 2) {
                    seats = mModel.FindPart(STADIUM_PART_CROWD_SECTION3);
                    if (seats && gDrawSeats && drawSeats && !gHide2DCrowd)
                        DrawSeats(seats, scene->mCrowd57C);
                }
                if (seatLevel > 3) {
                    seats = mModel.FindPart(STADIUM_PART_CROWD_SECTION4);
                    if (seats && gDrawSeats && drawSeats && !gHide2DCrowd)
                        DrawSeats(seats, scene->mCrowd580);
                }
                if (seatLevel > 4) {
                    seats = mModel.FindPart(STADIUM_PART_CROWD_SECTION5);
                    if (seats && gDrawSeats && drawSeats && !gHide2DCrowd)
                        DrawSeats(seats, scene->mCrowd584);
                }
            }
        }

        COORD3 ball, batter, pitcher;
        ball.x = 0.0f;
        ball.y = 36.0f;
        ball.z = 0.0f;
        batter = pitcher = ball;
        cTPScene* game = GetScene();
        int track = game->mDrawnTrack;
        if (gDrawCameraMen) {
            if (game->mBall)
                ball = game->mBall->GetTrackPosition(track);
            cPlayer* player = game->GetCurrentBatter();
            if (player)
                batter = player->GetTrackPosition(track);
            player = game->GetPlayer(kSlotPitcher);
            if (player)
                pitcher = player->GetTrackPosition(track);
            DrawCameraMen(ball, batter, pitcher);
        }

        EAGL::Transform facing;
        GetScene()->mDrawnLayer->mCameraView->CopyFacingTransform(&facing);
        cActorModelPart* alphaBlend = mModel.FindPart(STADIUM_PART_ALPHA_BLEND);
        gRenderManager->DisableDepthWrites();
        alphaBlend->Draw();
        gRenderManager->EnableDepthWrites();
        cActorModelPart* colourAdd = mModel.FindPart(STADIUM_PART_COLOUR_ADD);
        gRenderManager->DisableDepthWrites();
        colourAdd->Draw();
        gRenderManager->EnableDepthWrites();
        cFilmGrain* grain = lbl_8061E978->GetFilmGrain();
        if (grain->IsOn() && game->mBackend->GetSettings()->mUnk150 == 1)
            grain->Draw();
    }
    EAGL::TevStage::SetPS2StyleOverBright(false, false);
    if (gEnableStadiumMemoryQuota)
        DrawMemoryQuota();
}

// Finds the top of the steps that lead into a side's dugout.
COORD3 cStadium::GetDugoutEntrance(int side)
{
    side = GetScene()->ResolveSide(side);
    COORD3 entrance;
    if (side == TEAM_AWAY) {
        entrance.x = -540.0f;
        entrance.y = 0.0f;
        entrance.z = 360.0f;
    } else {
        entrance.x = 540.0f;
        entrance.y = 0.0f;
        entrance.z = -360.0f;
    }
    const cLocationObject* marker = cLocationObject::Find(
        side == TEAM_HOME ? MARKER_HOME_DUGOUT_ENTRANCE : MARKER_AWAY_DUGOUT_ENTRANCE);
    if (marker)
        entrance = marker->GetPosition();
    return entrance;
}

// Gives one of the corners of a side's dugout.
COORD3 cStadium::GetDugoutCorner(int side, int corner)
{
    side = GetScene()->ResolveSide(side);
    return mDugoutCorners[side][corner];
}

// Gives the place where a side's next batter waits.
COORD3 cStadium::GetOnDeckSpot(int side)
{
    side = GetScene()->ResolveSide(side);
    return mOnDeckCircles[side].mPosition;
}

// Gives the way that the next batter faces there.
float cStadium::GetOnDeckHeading(int side)
{
    side = GetScene()->ResolveSide(side);
    return mOnDeckCircles[side].mRotation;
}

// Gives a mound or a plate of a side's bullpen.
COORD3 cStadium::GetBullpenSpot(int side, int spot)
{
    side = GetScene()->ResolveSide(side);
    return mBullpenSpots[side][spot];
}

// Gives a place on a side's bench. The manager's stands in for one that there isn't.
COORD3 cStadium::GetBenchSpot(int side, int place)
{
    if ((unsigned int)place > NUM_BENCH_PLACES)
        place = 0;
    side = GetScene()->ResolveSide(side);
    return mBenchPlaces[side][place].mPosition;
}

// Gives the way that the player at a place on the bench faces.
float cStadium::GetBenchHeading(int side, int place)
{
    if ((unsigned int)place > NUM_BENCH_PLACES)
        place = 0;
    side = GetScene()->ResolveSide(side);
    return mBenchPlaces[side][place].mRotation;
}

// Picks the groups of the field that this picture shows: the plain field for a small one, and
// everything else for the others, less what the debug menu leaves out.
void cStadium::SelectFieldGroups(bool lowDetail)
{
    cActorRenderClient* field = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_FIELD);
    if (!field)
        return;
    RenderModelGroupSlots* groups = field->mShown.GetGroupSlots();
    if (lowDetail) {
        for (int i = 0; i < groups->mCount; ++i)
            groups->Disable(i);
        if (groups->HasGroup(FIELD_GROUP_LOD))
            groups->Enable(FIELD_GROUP_LOD);
    } else {
        for (int i = 0; i < groups->mCount; ++i)
            groups->Enable(i);
        if (groups->HasGroup(FIELD_GROUP_LINE_CURVE))
            groups->Disable(FIELD_GROUP_LINE_CURVE);
        cTPScene* scene = GetScene();
        if (scene && scene->mDrawnLayer && scene->mDrawnLayer->mCamera) {
            cPresentationCamera* camera = scene->mDrawnLayer->mCamera;
            if (!scene->IsScriptHeld() && !scene->mReplay->IsActive()
                && !scene->mDrawnLayer->mReplay && camera->IsBattingView()
                && !camera->mDebugCameraOn && !camera->IsPitcherView()
                && groups->HasGroup(FIELD_GROUP_LINE_CURVE))
                groups->Disable(FIELD_GROUP_LINE_CURVE);
        }
        if (gUseCheapField || gUseSuperCheapField) {
            if (groups->HasGroup(FIELD_GROUP_NOISE))
                groups->Disable(FIELD_GROUP_NOISE);
            if (groups->HasGroup(FIELD_GROUP_SMUDGE))
                groups->Disable(FIELD_GROUP_SMUDGE);
            if (groups->HasGroup(FIELD_GROUP_LINE_CURVE))
                groups->Disable(FIELD_GROUP_LINE_CURVE);
            if (gUseSuperCheapField) {
                if (groups->HasGroup(FIELD_GROUP_GLOW))
                    groups->Disable(FIELD_GROUP_GLOW);
                if (groups->HasGroup(FIELD_GROUP_GRASS_LINE))
                    groups->Disable(FIELD_GROUP_GRASS_LINE);
                if (groups->HasGroup(FIELD_GROUP_TRACK))
                    groups->Disable(FIELD_GROUP_TRACK);
            }
        }
        groups->Disable(FIELD_GROUP_LOD);
    }
}

// Hides a square of a model when the camera can't see the box around it. Tells whether it can: a
// square that the model does not have counts as seen.
bool cStadium::CullSection(RenderModelGroupSlots* groups, int section)
{
    bool isVisible = true;
    if (groups->HasGroup(section)) {
        COORD3 min, max;
        groups->GetBounds(section, min, max);
        if (!gRenderManager->GetViewVolume()->IsBoxVisible(min, max)) {
            groups->Disable(section);
            isVisible = false;
        }
    }
    return isVisible;
}

// The number that a square of the ballpark has in the crowd's own list. The squares that no seats
// lie in share the last one.
int GetCrowdSection(int section)
{
    switch (section) {
    case 3:
    case 7:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        return 15;
    case 4:
    case 5:
    case 6:
        return section - 1;
    case 8:
    case 9:
    case 10:
        return section - 2;
    default:
        return section;
    }
}

// Shows a square of a model only when the camera can see it, and tells the crowd whether to draw
// the spectators there.
void cStadium::CullSection(int section, cCrowdRender* crowd, RenderModelGroupSlots* groups,
                           bool cullCrowd)
{
    bool isVisible = CullSection(groups, section);
    if (cullCrowd)
        crowd->SetSectionVisible(GetCrowdSection(section), isVisible);
}

// Hides the squares of a model that the camera can't see, all but the one around home plate.
void cStadium::CullSections(cCrowdRender* crowd, RenderModelGroupSlots* groups, bool cullCrowd)
{
    groups->EnableAll();
    cCameraView* camera = GetScene()->mDrawnLayer->mCameraView;
    COORD3 ahead, up, side;
    COORD3 position = camera->GetPosition();
    camera->CopyViewAxes(&ahead, &up, &side);
    CullSection(0, crowd, groups, cullCrowd);
    CullSection(1, crowd, groups, cullCrowd);
    CullSection(4, crowd, groups, cullCrowd);
    CullSection(2, crowd, groups, cullCrowd);
    CullSection(3, crowd, groups, cullCrowd);
    CullSection(6, crowd, groups, cullCrowd);
    CullSection(7, crowd, groups, cullCrowd);
    CullSection(8, crowd, groups, cullCrowd);
    CullSection(9, crowd, groups, cullCrowd);
    CullSection(10, crowd, groups, cullCrowd);
    CullSection(11, crowd, groups, cullCrowd);
    CullSection(12, crowd, groups, cullCrowd);
    CullSection(13, crowd, groups, cullCrowd);
    CullSection(14, crowd, groups, cullCrowd);
    CullSection(15, crowd, groups, cullCrowd);
}

// The same for the seats of a part of owner mode's ballpark, once it has been built.
void cStadium::CullSeats(cActorRenderClient* seats, cCrowdRender* crowd)
{
    if (crowd->mIsShown)
        CullSections(crowd, seats->mShown.GetGroupSlots(), false);
}

// Hides what the camera can't see of the stands and of the crowd in them.
void cStadium::CullSections()
{
    cActorRenderClient* stadium = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_STADIUM);
    cActorRenderClient* seats = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_CROWD);
    if (stadium && seats) {
        RenderModelGroupSlots* stadiumGroups = stadium->mShown.GetGroupSlots();
        RenderModelGroupSlots* seatGroups = seats->mShown.GetGroupSlots();
        cTPScene* scene = GetScene();
        cCrowdRender* crowd = scene->mCrowd;
        CullSections(crowd, stadiumGroups, true);
        CullSections(crowd, seatGroups, false);
        if (lbl_8061EA68 && lbl_8061EA68->mIsOwnerBallpark) {
            CullSeats((cActorRenderClient*)mModel.FindPart(STADIUM_PART_CROWD_SECTION0),
                      scene->mCrowd570);
            CullSeats((cActorRenderClient*)mModel.FindPart(STADIUM_PART_CROWD_SECTION1),
                      scene->mCrowd574);
            CullSeats((cActorRenderClient*)mModel.FindPart(STADIUM_PART_CROWD_SECTION2),
                      scene->mCrowd578);
            CullSeats((cActorRenderClient*)mModel.FindPart(STADIUM_PART_CROWD_SECTION3),
                      scene->mCrowd57C);
            CullSeats((cActorRenderClient*)mModel.FindPart(STADIUM_PART_CROWD_SECTION4),
                      scene->mCrowd580);
            CullSeats((cActorRenderClient*)mModel.FindPart(STADIUM_PART_CROWD_SECTION5),
                      scene->mCrowd584);
        }
    }
}

// Warns the artists on the screen when a ballpark's models or textures take up more memory than
// they may. Owner mode's ballpark may have larger models.
void cStadium::DrawMemoryQuota()
{
    float x = 0.28f;
    float y = 0.4f;
    const float line = 0.04f;
    const StadiumFileSizes& sizes = lbl_8061E978->GetStadiumFileSizes();
    int geometry = sizes.mModels + sizes.mAnimatedModels;
    int textures = sizes.mTextureMemory;
    if (lbl_8061EA68->mIsOwnerBallpark)
        geometry -= 150 * 1024;
    if (geometry > 1000 * 1024) {
        if (gGameLoop->GetScene(0) != GetScene())
            x += 0.5f;
        char text[256];
        int excess = geometry - 1000 * 1024;
        float kilobytes = excess / 1024.0f;
        PrintDebugText(x, y, "Stadium geometry memory quota exceeded.");
        y += line;
        if (kilobytes >= 0.1f)
            sprintf(text, "Geometry quota exceeded by: %.1fK", kilobytes);
        else
            sprintf(text, "Geometry quota exceeded by: %d bytes", excess);
        PrintDebugText(x, y, text);
        y += line;
    }
    if (textures > 2500 * 1024) {
        if (gGameLoop->GetScene(0) != GetScene())
            x += 0.5f;
        char text[256];
        int excess = textures - 2500 * 1024;
        float kilobytes = excess / 1024.0f;
        PrintDebugText(x, y, "PS2 stadium texture memory quota exceeded.");
        y += line;
        if (kilobytes >= 0.1f)
            sprintf(text, "PS2 Texture quota exceeded by: %.1fK", kilobytes);
        else
            sprintf(text, "PS2 Texture quota exceeded by: %d bytes", excess);
        PrintDebugText(x, y, text);
        y += line;
    }
}

// Writes the selected stadium asset key for callers building its resource paths.
void CopyStadiumAssetName(char* output, int stadium)
{
    strcpy(output, gStadiumAssetNames[stadium]);
}

float gMoundFrontLength = 12.0f; // how far the top of the mound reaches to the front of the rubber

// Finds the height of the pitcher's mound under a point: 10 inches at the top around the rubber,
// and from there an even slope down to the edge of a circle 18 feet wide. Returns false outside
// the circle.
static bool GetMoundHeight(COORD3* point, COORD3* normal, float* height)
{
    static const float moundRadius = 108.0f;
    static const float topRadius = 30.0f;
    static const float topHeight = 10.0f;
    static COORD3 rubber = kMoundPosition;
    static COORD3 center = Subtract(rubber, MakeCoords(25.256001f, 0.0f, 25.256001f));
    point->y = 0.0f;
    *height = 0.0f;
    COORD3 offset = Subtract(*point, center);
    if (Abs(offset.x) < moundRadius && Abs(offset.z) < moundRadius) {
        float length = Length(offset);
        if (length < moundRadius) {
            COORD3 direction = Subtract(*point, rubber);
            float distance = Length(direction);
            bool isInFront = false;
            if (Abs(direction.z) < -direction.x || Abs(direction.x) < -direction.z)
                isInFront = true;
            if (distance < topRadius && !isInFront) {
                *normal = gUnitY;
                *height = topHeight;
                return true;
            }

            // The way from the rubber through the point goes on to the edge of the circle: reach is
            // how many times as far as the point that is.
            COORD3 from = rubber;
            COORD3 to = *point;
            COORD3 middle = center;
            float radius = moundRadius;
            float x = to.x - from.x;
            float z = to.z - from.z;
            float a = x * x + z * z;
            float b = 2.0f * ((to.x - from.x) * (from.x - middle.x)
                              + (to.z - from.z) * (from.z - middle.z));
            float c = (middle.x * middle.x + middle.z * middle.z)
                    + (from.x * from.x + from.z * from.z)
                    - 2.0f * (middle.x * from.x + middle.z * from.z) - radius * radius;
            float reach = (Sqrt(b * b - 4.0f * a * c) - b) / (2.0f * a);

            float edge = distance * reach;
            float share;
            if (isInFront)
                share = (distance - gMoundFrontLength) / (edge - gMoundFrontLength);
            else
                share = (distance - topRadius) / (edge - topRadius);
            share = CLAMP(share, 0.0f, 1.0f);
            float slopeHeight = (1.0f - share) * topHeight;
            ScaleBy(direction, reach);
            direction.y = -10.0f;
            *normal = Normalize(Subtract(gUnitY, ProjectOnto(gUnitY, direction)));
            *height = slopeHeight;
            return true;
        }
    }
    *normal = gUnitY;
    *height = 0.0f;
    return false;
}

// Tests which side of the boundary edge the point lies on in the field plane.
bool cStadium::IsPositiveXZTriangle(const COORD3& a, const COORD3& b, const COORD3& c)
{
    return (b.x * c.z - b.z * c.x - a.x * c.z + a.z * c.x + a.x * b.z - a.z * b.x) > 0.0f;
}

// Tells whether a point is in a side's dugout, or as far again behind it.
bool cStadium::IsInDugout(const COORD3& point, int side)
{
    COORD3 frontLeft = mDugoutCorners[side][DUGOUT_CORNER_FRONT_LEFT];
    COORD3 frontRight = mDugoutCorners[side][DUGOUT_CORNER_FRONT_RIGHT];
    COORD3 backLeft = mDugoutCorners[side][DUGOUT_CORNER_BACK_LEFT];
    COORD3 backRight = mDugoutCorners[side][DUGOUT_CORNER_BACK_RIGHT];
    backLeft = Add(backLeft, Subtract(backLeft, frontLeft));
    backRight = Add(backRight, Subtract(backRight, frontRight));
    if (IsPositiveXZTriangle(point, frontLeft, frontRight)
        && IsPositiveXZTriangle(point, frontRight, backRight)
        && IsPositiveXZTriangle(point, backRight, backLeft)
        && IsPositiveXZTriangle(point, backLeft, frontLeft))
        return true;
    return false;
}

// The floor of a dugout is lower than the field. A point less than 20 feet behind the foul lines
// is in neither of the two.
bool cStadium::GetDugoutHeight(COORD3 point, int side, float* height)
{
    *height = 0.0f;
    const float limit = -240.0f;
    if (point.x >= limit && point.z >= limit)
        return false;
    if (IsInDugout(point, side)) {
        *height = mDugoutCorners[side][DUGOUT_CORNER_FRONT_LEFT].y;
        return true;
    }
    return false;
}

// The hill in centre field: a line along its foot, which way it faces and how steep it is.
static COORD3 gHillStart = { 2900.0f, 0.0f, 4122.0f };
static COORD3 gHillEnd = { 3790.0f, 0.0f, 3300.0f };
static COORD3 gHillNormal = { -0.23570226f, 0.94280905f, -0.23570226f };
static float gHillSlope = 4.0f; // inches along the ground for an inch up

// Finds the height under a point: that of the pitcher's mound, of the hill in centre field that one
// ballpark has, or 0.
float cStadium::GetHeight(COORD3 point, COORD3* normal)
{
    float height = 0.0f;
    if (GetMoundHeight(&point, normal, &height))
        return height;
    int stadium = mScene->mBackend->mConditions->mStadium;
    if (stadium == STADIUM_MINUDAY || stadium == STADIUM_MINUNITE) {
        float side = point.z * -1.0833334f - point.x;
        if (side < -7411.0f) {
            int segment = 0;
            side = DistanceToGroundSegment(point, gHillStart, gHillEnd, 0, &segment);
            if (segment && side < 280.0f) {
                side = side / gHillSlope;
                *normal = gHillNormal;
                return side;
            }
        }
    }
    *normal = gUnitY;
    return 0.0f;
}

// Only level ground is looked for: the mound and the hill are left out.
bool cStadium::FindGround(COORD3 from, COORD3 to, COORD3* point, COORD3* normal, float* share)
{
    if (from.y > 0.0f && to.y < 0.0f) {
        float fall = Abs(from.y - to.y);
        float above = Abs(from.y);
        *share = above / fall;
        COORD3 path = Subtract(to, from);
        *point = Add(from, Scale(path, *share));
        *normal = gUnitY;
        return true;
    }
    return false;
}

// The ballpark is its own pose: where it is placed.
cSceneObject* cStadium::GetPose()
{
    return this;
}

// The same for a ballpark that may not change.
const cSceneObject* cStadium::GetPose() const
{
    return this;
}

// Tells the ballpark whether its model has a light. The picture is cleared to black either way.
void cStadium::SetHasLight(int hasLight)
{
    mHasLight = hasLight;
    unsigned int colour = hasLight ? cFloatColor(0.0f, 0.0f, 0.0f, 1.0f, 1.0f).PackRgba()
                                   : cFloatColor(0.0f, 0.0f, 0.0f, 1.0f, 1.0f).PackRgba();
    GetScene()->SetBackgroundColour(colour);
}

// Converts a packed RGBA resource colour to the stadium's ARGB irradiance tint.
EAGL::Colour ConvertStadiumColour(EAGL::Colour colour)
{
    return EAGL::Colour(((colour.c & 0x000000FF) << 24) |
                        ((colour.c & 0xFF000000) >> 8) |
                        ((colour.c & 0x00FF0000) >> 8) |
                        ((colour.c & 0x0000FF00) >> 8));
}

// Chooses the fixed base tint assigned to the selected stadium asset group.
void cStadium::SetDefaultIrradianceColour(int stadium)
{
    EAGL::Colour warmTint = ConvertStadiumColour(EAGL::Colour(0x281E1E00));
    EAGL::Colour neutralTint = ConvertStadiumColour(EAGL::Colour(0x1E1E1E00));
    switch (stadium) {
    case 0 ... 40:
    case 73:
    case 86:
        mIrradianceColour = warmTint;
        break;
    case 41 ... 72:
    case 74 ... 85:
        mIrradianceColour = neutralTint;
        break;
    }
}

// The packed tint the scene passes to the irradiance blend.
EAGL::Colour cStadium::GetIrradianceColour()
{
    return mIrradianceColour;
}

// Applies the environment's packed colour to the stadium lighting.
void cStadium::SetIrradianceColour(EAGL::Colour colour)
{
    mIrradianceColour = ConvertStadiumColour(colour);
}

// Takes over a group of the camera men's model. Where it is comes later, by its name.
void cStadium::AddCameraMan(EAGL::Model::Group* group, const char* name)
{
    if (mCameraManCount < MAX_CAMERA_MEN) {
        mCameraMen[mCameraManCount].mGroup = group;
        strncpy(mCameraMen[mCameraManCount].mName, name, STADIUM_NAME_LENGTH);
        mCameraMen[mCameraManCount].mName[STADIUM_NAME_LENGTH - 1] = '\0';
        ++mCameraManCount;
    }
}

// Takes over a flat picture that faces the camera, and where it is.
void cStadium::AddCamAligned(EAGL::Model::Group* group, const COORD3& position, const char* name)
{
    if (mCamAlignedCount < MAX_CAM_ALIGNED) {
        strncpy(mCamAligned[mCamAlignedCount].mName, name, STADIUM_NAME_LENGTH);
        mCamAligned[mCamAlignedCount].mName[STADIUM_NAME_LENGTH - 1] = '\0';
        mCamAligned[mCamAlignedCount].mGroup = group;
        mCamAligned[mCamAlignedCount].mPosition = position;
        ++mCamAlignedCount;
    }
}

// Takes over a part that the game turns by itself, and where it is.
void cStadium::AddUserAligned(EAGL::Model::Group* group, const COORD3& position, const char* name)
{
    if (mUserAlignedCount < MAX_USER_ALIGNED) {
        strncpy((mUserAligned + mUserAlignedCount)->mName, name, STADIUM_NAME_LENGTH);
        (mUserAligned + mUserAlignedCount)->mName[STADIUM_NAME_LENGTH - 1] = '\0';
        (mUserAligned + mUserAlignedCount)->mGroup = group;
        (mUserAligned + mUserAlignedCount)->mPosition = position;
        ++mUserAlignedCount;
    }
}

// Places the first camera man whose name starts with this one. The first three film the batter,
// the ball and the pitcher, and any others the ball.
void cStadium::SetCameraManPosition(const char* name, const COORD3& position)
{
    int length = strlen(name);
    for (int i = 0; i < mCameraManCount; ++i) {
        if (strncmp(name, mCameraMen[i].mName, length) == 0) {
            mCameraMen[i].mIndex = i;
            mCameraMen[i].mPosition = position;
            if (i <= CAMERA_MAN_PITCHER) {
                mCameraMen[i].mTarget = i;
            } else {
                mCameraMen[i].mTarget = CAMERA_MAN_BALL;
            }
            break;
        }
    }
}

// Draws the camera men one by one, each turned to the player or the ball that they film.
void cStadium::DrawCameraMen(const COORD3& ball, const COORD3& batter, const COORD3& pitcher)
{
    cActorRenderClient* part = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_CAMERAMEN);
    COORD3 ballSpot = ball;
    ballSpot.y = 0.0f;
    COORD3 batterSpot = batter;
    batterSpot.y = 0.0f;
    COORD3 pitcherSpot = pitcher;
    pitcherSpot.y = 0.0f;
    if (part) {
        for (int i = 0; i < mCameraManCount; ++i) {
            const cStadiumCameraMan& man = mCameraMen[i];
            for (int j = 0; j < mCameraManCount; ++j) {
                if (i == j)
                    mCameraMen[j].mGroup->mIsVisible = 1;
                else
                    mCameraMen[j].mGroup->mIsVisible = 0;
            }
            EAGL::Transform place;
            COORD3 direction;
            switch (man.mTarget) {
            case CAMERA_MAN_BATTER:
                direction = Normalize(Subtract(batterSpot, man.mPosition));
                break;
            case CAMERA_MAN_BALL:
                direction = Normalize(Subtract(ballSpot, man.mPosition));
                break;
            case CAMERA_MAN_PITCHER:
                direction = Normalize(Subtract(pitcherSpot, man.mPosition));
                break;
            }
            EAGL::Transform turn = MakeFacingTransform(man.mPosition, direction);
            place.BuildTranslate(-man.mPosition.x, 0.0f, -man.mPosition.z);
            place.AppendMatrix(&turn.m);
            place.AppendTranslate(man.mPosition.x, 0.0f, man.mPosition.z);
            part->Draw(place.m, 0);
        }
    }
}

// Joins the scoreboard to the scene, with nothing on it yet.
cStadiumScoreboard::cStadiumScoreboard(cTPScene* scene) : cAnimClient(scene)
{
    ResetDisplay();
}

// Takes the scoreboard out of the scene.
cStadiumScoreboard::~cStadiumScoreboard()
{
}

// Starts the scoreboard at its reset display with an empty timer.
void cStadiumScoreboard::ResetDisplay()
{
    mDisplayState = DISPLAY_IDLE;
    mDisplayTime = 0.0f;
}

// Returns the scoreboard to its default display when the scene restarts.
void cStadiumScoreboard::Reset()
{
    ResetDisplay();
}

// Sets off what moves in the ballpark for a home run, and times the celebration from this frame.
void cStadiumScoreboard::StartCelebration()
{
    mDisplayTime = GetScene()->GetFrameTime();
    mDisplayState = DISPLAY_CELEBRATE;
    GetScene()->mGeometryAnims->Start(saHOME_HR_CELEBRATION);
}

// The celebration is over, or was never needed: everything stops moving.
void cStadiumScoreboard::StopCelebration()
{
    mDisplayState = DISPLAY_STOP;
    mDisplayTime = 0.0f;
    GetScene()->mGeometryAnims->Stop(saHOME_HR_CELEBRATION);
}

// The number of lights between two of them, whichever comes first.
int StadiumFrameDistance(int difference)
{
    if (difference > 0)
        return difference;
    return -difference;
}

// Puts the game on the scoreboard, a digit at a time: the number of the player at bat, the count,
// the inning, both clubs' errors, hits and runs, and the runs of the first nine innings. The boards
// have one digit for an inning and for the errors.
void cStadiumScoreboard::UpdateDigits()
{
    cTPScene* scene = GetScene();
    cBackend* backend = scene->mBackend;
    cTextureAnims* anims = scene->mTextureAnims;
    cInGameState* state = backend->mGame.mState;
    cInGameTeam& home = state->mTeams[TEAM_HOME];
    cInGameTeam& visitors = state->mTeams[TEAM_AWAY];

    int side = state->GetBattingSide();
    cInGameTeam& batting = state->mTeams[side];
    cPlayerRatings& batter = *scene->GetPlayerByID(
        side, batting.mPlayers.mEntries[batting.GetCurrentBatterIndex()].mPlayerID);
    int number = batter.Get(PLAYERATTRIB_JERSEYNUM);
    const int numberOnes = number % 10;
    const int numberTens = number / 10 % 10;
    const int balls = state->GetBalls();
    const int strikes = state->GetStrikes();
    const int outs = state->GetOuts();
    const int inning = (state->GetInning() + 1) % 10;

    const int homeErrors = home.GetErrors() % 10;
    const int homeHitsOnes = home.GetHits() % 10;
    const int homeHitsTens = home.GetHits() / 10 % 10;
    const int homeRunsOnes = home.GetRuns() % 10;
    const int homeRunsTens = home.GetRuns() / 10 % 10;
    const int visitorErrors = visitors.GetErrors() % 10;
    const int visitorHitsOnes = visitors.GetHits() % 10;
    const int visitorHitsTens = visitors.GetHits() / 10 % 10;
    const int visitorRunsOnes = visitors.GetRuns() % 10;
    const int visitorRunsTens = visitors.GetRuns() / 10 % 10;

    anims->SetFrame(saSCOREBOARD_ABT, numberTens, 0);
    anims->SetFrame(saSCOREBOARD_ABO, numberOnes, 0);
    anims->SetFrame(saSCOREBOARD_BALL, balls, 0);
    anims->SetFrame(saSCOREBOARD_STRK, strikes, 0);
    anims->SetFrame(saSCOREBOARD_OUT, outs, 0);
    anims->SetFrame(saSCOREBOARD_INN, inning, 0);
    anims->SetFrame(saSCOREBOARD_HOME_ERRORS, homeErrors, 0);
    anims->SetFrame(saSCOREBOARD_HOME_HITS_ONES, homeHitsOnes, 0);
    anims->SetFrame(saSCOREBOARD_HOME_HITS_TENS, homeHitsTens, 0);
    anims->SetFrame(saSCOREBOARD_HOME_SCORE_ONES, homeRunsOnes, 0);
    anims->SetFrame(saSCOREBOARD_HOME_SCORE_TENS, homeRunsTens, 0);
    anims->SetFrame(saSCOREBOARD_VISIT_ERRORS, visitorErrors, 0);
    anims->SetFrame(saSCOREBOARD_VISIT_HITS_ONES, visitorHitsOnes, 0);
    anims->SetFrame(saSCOREBOARD_VISIT_HITS_TENS, visitorHitsTens, 0);
    anims->SetFrame(saSCOREBOARD_VISIT_SCORE_ONES, visitorRunsOnes, 0);
    anims->SetFrame(saSCOREBOARD_VISIT_SCORE_TENS, visitorRunsTens, 0);
    anims->SetFrame(saSCOREBOARD_HI1,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(0) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI1,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(0) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI2,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(1) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI2,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(1) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI3,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(2) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI3,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(2) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI4,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(3) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI4,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(3) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI5,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(4) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI5,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(4) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI6,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(5) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI6,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(5) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI7,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(6) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI7,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(6) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI8,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(7) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI8,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(7) % 10, 0);
    anims->SetFrame(saSCOREBOARD_HI9,
                    backend->mGame.mState->mTeams[TEAM_HOME].GetInningRuns(8) % 10, 0);
    anims->SetFrame(saSCOREBOARD_VI9,
                    backend->mGame.mState->mTeams[TEAM_AWAY].GetInningRuns(8) % 10, 0);
}

// Shows how the infield dirt looks: each step has more wear.
void cStadiumScoreboard::SetDirtWear(int wear)
{
    GetScene()->mTextureAnims->SetFrame(saDIRT_WEAR, wear, 0);
}

// The dirt wears as the game goes on: a step more from the third, the fifth and the seventh inning.
// The innings are counted from 0.
void cStadiumScoreboard::WearDirt(int inning)
{
    int wear = 0;
    if (inning > 1) {
        if (inning <= 3)
            wear = 1;
        else if (inning <= 5)
            wear = 2;
        else
            wear = 3;
    }
    SetDirtWear(wear);
}

// Shows what the owner chose for the ballpark: the colours, and the name on the sign.
void cStadiumScoreboard::ShowOwnerChoices()
{
    ResourceTagStore* store = lbl_8061EA68;
    cTextureAnims* anims = GetScene()->mTextureAnims;
    anims->SetFrame(saWALL_COLOUR, store->mWallColour, 0);
    if (store->mFarWallColour == 4)
        anims->SetFrame(saWALL_COLOUR2, store->mWallColour, 0);
    else
        anims->SetFrame(saWALL_COLOUR2, store->mFarWallColour - 1, 0);
    anims->SetFrame(saPRESS_BOX, store->mPressBoxColour, 0);
    anims->SetFrame(saSEAT_COLOUR, store->mSeatColour, 0);
    anims->SetFrame(saSEAT_COLOUR1, store->mUpperSeatColour, 0);
    anims->SetFrame(saGRASS_COLOUR, store->mGrass, 0);
    int event = saNAME00;
    int left = ResourceTagStore::kStadiumNameLength;
    int* letter = store->mNameLetters;
    for (; left; --left) {
        anims->SetFrame(event++, letter[0], letter[1]);
        letter += 2;
    }
    store->SpellStadiumName();
}

// Puts the game on the scoreboard, and gives the infield dirt the wear of the inning.
void cStadiumScoreboard::RefreshInningDisplay()
{
    UpdateDigits();
    cTPScene* scene = (cTPScene*)mOwner;
    WearDirt(scene->mBackend->mGame.mState->mState.mInning);
}

// Runs the lights of the ballparks that celebrate a home run, and puts them out when it is over.
// Each ballpark has its own: four lights that take turns, one that blinks, or a row of 4 or 20
// along which three neighbours at a time are lit.
void cStadiumScoreboard::ClientSlot5()
{
    ResourceTagStore* store = lbl_8061EA68;
    int stadium = GetScene()->mBackend->mConditions->mStadium;
    if (store->mHasNewChoices) {
        ShowOwnerChoices();
        store->mHasNewChoices = 0;
    }
    float now = GetScene()->GetFrameTime();
    if (mDisplayState == DISPLAY_CELEBRATE) {
        float time = now - mDisplayTime;
        cTextureAnims* anims = GetScene()->mTextureAnims;
        switch (stadium) {
        case STADIUM_MILLDAY:
        case STADIUM_MILLNITE: {
            const float start = 1.0f;
            const float rate = 2.0f;
            float step = (time - start) * rate;
            int light = -1;
            if (step > 0.0f && step < 4.0f)
                light = (int)step;
            switch (light) {
            case 0:
                anims->SetFrame(saLITUP00, 1, 0);
                break;
            case 1:
                anims->SetFrame(saLITUP00, 0, 0);
                anims->SetFrame(saLITUP01, 1, 0);
                break;
            case 2:
                anims->SetFrame(saLITUP01, 0, 0);
                anims->SetFrame(saLITUP02, 1, 0);
                break;
            case 3:
                anims->SetFrame(saLITUP02, 0, 0);
                anims->SetFrame(saLITUP03, 1, 0);
                break;
            }
            break;
        }
        case STADIUM_COMEDAY:
        case STADIUM_SHEADAY:
        case STADIUM_COMENITE:
        case STADIUM_SHEANITE: {
            const float off = 0.1f;
            const float on = 0.1f;
            anims->SetFrame(saLITUP00, time - (int)(time / (off + on)) * (off + on) >= off, 0);
            break;
        }
        case STADIUM_VENUDAY:
        case STADIUM_DODGNITE:
        case STADIUM_VENUNITE:
            if (store->mIsOwnerBallpark) {
                if (GetResourceTagValue(store, "Celebration") == 5) {
                    float step = 0.25f;
                    for (int i = 0; i < 4; ++i) {
                        int light = (int)(time / step) % 4;
                        if (StadiumFrameDistance(light - i) <= 1)
                            anims->SetFrame(saLITUP00 + i, 1, 0);
                        else
                            anims->SetFrame(saLITUP00 + i, 0, 0);
                    }
                }
            } else {
                float step = 0.05f;
                for (int i = 0; i < 20; ++i) {
                    int light = (int)(time / step) % 20;
                    if (StadiumFrameDistance(light - i) <= 1)
                        anims->SetFrame(saLITUP00 + i, 1, 0);
                    else
                        anims->SetFrame(saLITUP00 + i, 0, 0);
                }
            }
            break;
        case STADIUM_PNCPDAY:
        case STADIUM_PNCPNITE: {
            const float off = 0.1f;
            const float on = 0.1f;
            anims->SetFrame(saLITUP00, time - (int)(time / (off + on)) * (off + on) >= off, 0);
            break;
        }
        }
    }
    if (mDisplayState == DISPLAY_STOP) {
        cTextureAnims* anims = GetScene()->mTextureAnims;
        switch (stadium) {
        case STADIUM_MILLDAY:
        case STADIUM_MILLNITE:
            anims->SetFrame(saLITUP00, 0, 0);
            anims->SetFrame(saLITUP01, 0, 0);
            anims->SetFrame(saLITUP02, 0, 0);
            anims->SetFrame(saLITUP03, 0, 0);
            break;
        case STADIUM_SHEADAY:
        case STADIUM_SHEANITE:
            anims->SetFrame(saLITUP00, 0, 0);
            break;
        case STADIUM_COMEDAY:
        case STADIUM_COMENITE:
            anims->SetFrame(saLITUP00, 0, 0);
            anims->SetFrame(saLITUP01, 0, 0);
        case STADIUM_VENUDAY:
        case STADIUM_DODGNITE:
        case STADIUM_VENUNITE:
            if (store->mIsOwnerBallpark) {
                if (GetResourceTagValue(store, "Celebration") == 5) {
                    for (int i = 0; i < 4; ++i)
                        anims->SetFrame(saLITUP00 + i, 0, 0);
                }
            } else {
                for (int i = 0; i < 20; ++i)
                    anims->SetFrame(saLITUP00 + i, 0, 0);
            }
            break;
        case STADIUM_PNCPDAY:
        case STADIUM_PNCPNITE:
            anims->SetFrame(saLITUP00, 0, 0);
            break;
        }
        mDisplayState = DISPLAY_IDLE;
    }
}

// Turns one of the marks that the game turns by itself. The angles are in degrees.
void cStadium::SetUserAlignedAngles(const char* name, const COORD3& angles)
{
    ResourceModelVisibility* visibility = &lbl_8061E978->GetStadiumVisibility()->mUserAligned;
    if (visibility) {
        ResourceModelVisibility::Entry* entries = visibility->mEntries;
        if (entries) {
            for (int i = 0; i < visibility->mEntryCount; ++i) {
                if (strcmp(name, entries[i].mName) == 0) {
                    cStadiumUserAligned& mark = mUserAligned[i];
                    mark.mAngles = angles;
                    mark.mTransform.BuildSRT(1.0f, 1.0f, 1.0f, angles.x, angles.y, angles.z,
                                             mark.mPosition.x, mark.mPosition.y, mark.mPosition.z);
                }
            }
        }
    }
}

// Draws the marks at the bases. The one at first base spins, the one at second base rolls over and
// the other two lie still.
void cStadium::DrawUserAligned(const EAGL::Transform& facing)
{
    static COORD3 first;
    static COORD3 second;
    static COORD3 still;
    cActorRenderClient* part = (cActorRenderClient*)mModel.FindPart(STADIUM_PART_USER_ALIGNED);
    ResourceModelVisibility* visibility = &lbl_8061E978->GetStadiumVisibility()->mUserAligned;
    first.x = 0.0f;
    first.y += 10.01f;
    first.z = 0.0f;
    second.x += 10.0f;
    second.y = 0.0f;
    second.z = 0.0f;
    still.x = 0.0f;
    still.y = 0.01f;
    still.z = 0.0f;
    SetUserAlignedAngles("FirstBase", first);
    SetUserAlignedAngles("SecondBase", second);
    SetUserAlignedAngles("ThirdBase", still);
    SetUserAlignedAngles("HomeBase", still);
    if (part) {
        for (int i = 0; i < mUserAlignedCount; ++i) {
            int element = 0;
            if (visibility)
                element = visibility->mGroupEntries[i];
            for (int j = 0; j < mUserAlignedCount; ++j) {
                if (i == j)
                    mUserAligned[j].SetVisible(1);
                else
                    mUserAligned[j].SetVisible(0);
            }
            part->Draw(mUserAligned[element].mTransform.m, 0);
        }
    }
}
