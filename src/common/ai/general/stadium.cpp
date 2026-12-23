// The ballpark actor, its lighting, and the names of the stadium assets.
// Retail calls to Random at 0x80182600 and 0x80182A98 carry the stadium.cpp path.
// The inner source placement of the lighting and asset helpers is provisional.
#include "common/ai/general/stadium.h"
#include "common/clamp.h"
#include "common/animation/chooser.h"
#include "common/debug/debugpages.h"
#include "common/frontend/screens/festadium.h"
#include "gamelib/gamelib.h"
#include "common/ai/general/locationobject.h"
#include "common/ai/scenes/scene.h"
#include "common/render/native_render_api.h"
#include "common/render/stadiumanims.h"
#include <string.h>

// The share of the way that the wind turns in a frame to its next direction.
float gWindTurnShare = 0.01f;

extern "C" int fn_80183EA0(cStadium* stadium, cStadiumComponentSource* source, int component);
extern "C" void fn_80185E38(cStadiumScoreboard* scoreboard);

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
    mNamedResourceCount = 0;
    mModelMarkerCount = 0;
    mTransformMarkerCount = 0;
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

// Finds a side's places in the dugout: the manager near a back corner, and seven players in two
// staggered rows on both sides of the middle. The ballpark's file can move each of them.
void cStadium::LoadDugoutActors(int side)
{
    const float spacing = 57.0f;
    float shifts[8] = { 0.0f, 0.0f, 6.0f, -12.0f, -9.0f, 12.0f, 12.0f, -9.0f };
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
    for (i = 1; i < 8; ++i) {
        COORD3 direction;
        if (i % 2 == 0)
            direction = left;
        else
            direction = right;
        int place = (i - 1) / 2 + 1;
        mBenchPlaces[side][i].mPosition =
            Subtract(Add(middle, Scale(direction, place * spacing)), Scale(direction, 0.5f * spacing));
        AddTo(mBenchPlaces[side][i].mPosition, Scale(direction, shifts[i]));
    }

    COORD3 front = Subtract(mDugoutCorners[side][DUGOUT_CORNER_FRONT_LEFT],
                            mDugoutCorners[side][DUGOUT_CORNER_BACK_LEFT]);
    float heading = GetHeading(front);
    for (i = 0; i < 8; ++i)
        mBenchPlaces[side][i].mRotation = heading;

    for (i = 0; i < 8; ++i) {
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

    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_BACK_LEFT, mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_BACK_LEFT]);
    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_BACK_RIGHT, mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_BACK_RIGHT]);
    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_FRONT_LEFT, mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_FRONT_LEFT]);
    ReadMarkerPosition(MARKER_HOME_DUGOUT_CORNER_FRONT_RIGHT, mDugoutCorners[TEAM_HOME][DUGOUT_CORNER_FRONT_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_BACK_LEFT, mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_BACK_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_BACK_RIGHT, mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_BACK_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_FRONT_LEFT, mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_FRONT_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_DUGOUT_CORNER_FRONT_RIGHT, mDugoutCorners[TEAM_AWAY][DUGOUT_CORNER_FRONT_RIGHT]);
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

    ReadMarkerPosition(MARKER_HOME_BULLPEN_MOUND_LEFT, mBullpenSpots[TEAM_HOME][BULLPEN_MOUND_LEFT]);
    ReadMarkerPosition(MARKER_HOME_BULLPEN_MOUND_RIGHT, mBullpenSpots[TEAM_HOME][BULLPEN_MOUND_RIGHT]);
    ReadMarkerPosition(MARKER_HOME_BULLPEN_PLATE_LEFT, mBullpenSpots[TEAM_HOME][BULLPEN_PLATE_LEFT]);
    ReadMarkerPosition(MARKER_HOME_BULLPEN_PLATE_RIGHT, mBullpenSpots[TEAM_HOME][BULLPEN_PLATE_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_MOUND_LEFT, mBullpenSpots[TEAM_AWAY][BULLPEN_MOUND_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_MOUND_RIGHT, mBullpenSpots[TEAM_AWAY][BULLPEN_MOUND_RIGHT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_PLATE_LEFT, mBullpenSpots[TEAM_AWAY][BULLPEN_PLATE_LEFT]);
    ReadMarkerPosition(MARKER_AWAY_BULLPEN_PLATE_RIGHT, mBullpenSpots[TEAM_AWAY][BULLPEN_PLATE_RIGHT]);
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
    mBaseWindDirection *= 60.0f;
    mBaseWindDirection -= direction * 22.5f;
    mBaseWindSpeed *= 17.6f;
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

// Applies the scale read from the stadium's net placement model.
void cStadium::SetNetScale(float scale)
{
    if (mNetScale != scale)
        mNetScale = scale;
}

// Tests which side of the boundary edge the point lies on in the field plane.
bool cStadium::IsPositiveXZTriangle(const COORD3& a, const COORD3& b, const COORD3& c)
{
    return (b.x * c.z - b.z * c.x - a.x * c.z + a.z * c.x + a.x * b.z - a.z * b.x) > 0.0f;
}

cSceneObject* cStadium::GetPose()
{
    return this;
}

const cSceneObject* cStadium::GetPose() const
{
    return this;
}

// The packed tint the scene passes to the irradiance blend.
EAGL::Colour cStadium::GetIrradianceColour()
{
    return mIrradianceColour;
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

// Applies the environment's packed colour to the stadium lighting.
void cStadium::SetIrradianceColour(EAGL::Colour colour)
{
    mIrradianceColour = ConvertStadiumColour(colour);
}

// Records an optional named attachment supplied by the stadium loader.
void cStadium::AddNamedResource(void* resource, const char* name)
{
    if (mNamedResourceCount < 8) {
        mNamedResources[mNamedResourceCount].mResource = resource;
        strncpy(mNamedResources[mNamedResourceCount].mName, name, 32);
        mNamedResources[mNamedResourceCount].mName[31] = '\0';
        ++mNamedResourceCount;
    }
}

// Copies the loader's name and placement for a stadium model element.
void cStadium::AddModelMarker(void* resource, const COORD3& position, const char* name)
{
    if (mModelMarkerCount < 64) {
        strncpy(mModelMarkers[mModelMarkerCount].mName, name, 32);
        mModelMarkers[mModelMarkerCount].mName[31] = '\0';
        mModelMarkers[mModelMarkerCount].mResource = resource;
        mModelMarkers[mModelMarkerCount].mPosition = position;
        ++mModelMarkerCount;
    }
}

// Copies a stadium model element into the group with runtime transforms.
void cStadium::AddTransformMarker(void* resource, const COORD3& position, const char* name)
{
    if (mTransformMarkerCount < 16) {
        strncpy(mTransformMarkers[mTransformMarkerCount].mName, name, 32);
        mTransformMarkers[mTransformMarkerCount].mName[31] = '\0';
        mTransformMarkers[mTransformMarkerCount].mResource = resource;
        mTransformMarkers[mTransformMarkerCount].mPosition = position;
        ++mTransformMarkerCount;
    }
}

// Pairs the first matching resource prefix with its placement and attachment slot.
void cStadium::SetResourcePosition(const char* name, const COORD3& position)
{
    int length = strlen(name);
    for (int i = 0; i < mNamedResourceCount; ++i) {
        if (strncmp(name, mNamedResources[i].mName, length) == 0) {
            mNamedResources[i].mIndex = i;
            mNamedResources[i].mPosition = position;
            if (i <= 2) {
                mNamedResources[i].mSlot = i;
            } else {
                mNamedResources[i].mSlot = 1;
            }
            break;
        }
    }
}

// Selects the flag slot for a stadium model component.
int RemapStadiumComponentIndex(int index)
{
    switch (index) {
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
        return index - 1;
    case 8:
    case 9:
    case 10:
        return index - 2;
    default:
        return index;
    }
}

// Updates the source component and optionally publishes its flag to the model.
void cStadium::UpdateComponentFlag(int component, cStadiumComponentFlags* destination,
                                   cStadiumComponentSource* source, bool publish)
{
    int flag = fn_80183EA0(this, source, component);
    if (publish)
        SetRenderCollectionComponentFlag(destination, RemapStadiumComponentIndex(component), flag);
}

// Measures the scoreboard's frame distance from a celebration effect.
int StadiumFrameDistance(int difference)
{
    if (difference > 0)
        return difference;
    return -difference;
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
    mDisplayState = 2;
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
    mDisplayState = 0;
    GetScene()->mGeometryAnims->Start(saHOME_HR_CELEBRATION);
}

// The celebration is over, or was never needed: everything stops moving.
void cStadiumScoreboard::StopCelebration()
{
    mDisplayState = 1;
    mDisplayTime = 0.0f;
    GetScene()->mGeometryAnims->Stop(saHOME_HR_CELEBRATION);
}

// Chooses one of four scoreboard variants from the scene's setting.
void cStadiumScoreboard::SelectGameVariant(int setting)
{
    int variant = 0;
    if (setting > 1) {
        if (setting <= 3)
            variant = 1;
        else if (setting <= 5)
            variant = 2;
        else
            variant = 3;
    }
    SetGameVariant(variant);
}

// Updates the scoreboard display and selects its variant for the current inning.
void cStadiumScoreboard::RefreshInningDisplay()
{
    fn_80185E38(this);
    cTPScene* scene = (cTPScene*)mOwner;
    SelectGameVariant(scene->mBackend->mGame.mState->mState.mInning);
}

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

// Writes the selected stadium asset key for callers building its resource paths.
void CopyStadiumAssetName(char* output, int stadium)
{
    strcpy(output, gStadiumAssetNames[stadium]);
}
