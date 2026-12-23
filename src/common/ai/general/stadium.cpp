// The ballpark actor, its lighting, and the names of the stadium assets.
// Retail calls to Random at 0x80182600 and 0x80182A98 carry the stadium.cpp path.
// The inner source placement of the lighting and asset helpers is provisional.
#include "common/ai/general/stadium.h"
#include "common/ai/general/locationobject.h"
#include "common/ai/scenes/scene.h"
#include "common/render/native_render_api.h"
#include "common/render/stadiumanims.h"
#include <string.h>

extern "C" int fn_80183EA0(cStadium* stadium, cStadiumComponentSource* source, int component);
extern "C" void fn_80185E38(cStadiumScoreboard* scoreboard);

// Rebuilds the stored positions and dugout actor slots before setting up the wind.
void cStadium::InitStadium()
{
    mDugoutSideOrder = 0;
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

// Loads the separate actor positions for both clubhouses.
void cStadium::LoadDugoutActors()
{
    LoadDugoutActors(0);
    LoadDugoutActors(1);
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
