// stadiumpages.cpp: the debug menu's pages for the ballpark: its light, its crowd and the rain, and the
// colours and parts of a ballpark that the user has put together. Included by debug_all.cpp. The file
// name is ours.
#include "common/debug/debugpages.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/inifile.h"
#include "common/render/particles.h"
#include "common/render/rain.h"

#include <string.h>

void RegisterResourceTag(ResourceTagStore* store, const char* name, int value);

extern ResourceTagStore* lbl_8061EA68;

// Blows up some dust on the field.
void TestParticleSystem()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    COORD3 position = {72.0f, 6.0f, 0.0f};
    COORD3 direction = {0.0f, 0.0f, 1.0f};
    scene->mParticles->Start(FX_DUSTSLIDE, &position, &direction, 0, 1.0f);
    HideDebugMenu();
}

// What is drawn of the ballpark and its crowd.
bool gDisplayStadiumMarkers = false;
bool gDisplayMemoryUsage = false;
bool gDraw3DCrowd = true;
bool gDraw3DCrowdInPlays = true;
int gHide2DCrowd = 0;
bool gDraw3DCrowdStatistics = false;
bool gOverride3DCrowdFrame = false;
int g3DOverrideFrame = 0;
bool gEnableStadiumMemoryQuota = false;
// The two switches of the particles, which are drawn only with both on: the detail of the scene that
// is drawn, and the menu's.
int gShowParticles = 1;
bool gDrawParticles = true;
// What the page of the ballpark that the user has put together sets. Nothing reads gShowClipBox.
bool gShowClipBox = false;
bool gCycleGeometry = false;
// The kind of rain.
eRainPattern gRainPattern = RAIN_NONE;

// Gives the rain the pattern picked in the menu.
void ChangeRainPattern()
{
    if (gRain)
        gRainPattern = gRain->SetPattern(gRainPattern, 1);
}

// The brightest light that the page can set.
static const COORD3 kBrightestIrradiance = {255.0f, 255.0f, 255.0f};

// Lays out the page. The options file can turn its two settings for the ballpark's memory on.
cStadiumRenderPage::cStadiumRenderPage(cMenuPages* parent)
    : cMenuPages(parent),
      mIrradianceAdjustmentRGB("Irradiance Adjustment (RGB)", 0, 0, gZeroCoord3, gZeroCoord3,
                               kBrightestIrradiance, 1.0f),
      mDisplayStadiumMarkers("Display Stadium Markers", false),
      mDisplayMemoryUsage("Display Memory Usage", false),
      mDrawParticles("Draw Particles", true),
      mRainPattern("Rain Pattern", (int*)&gRainPattern, gRainPattern, 1, 0, 3),
      mSetRainPattern("Set Rain Pattern", ChangeRainPattern),
      mDraw2DCrowd("Draw 2D Crowd", true),
      mDraw3DCrowd("Draw 3D Crowd", true),
      mDraw3DCrowdInPlays("Draw 3D Crowd in Plays", true),
      mDraw3DCrowdStatistics("Draw 3D Crowd Statistics", false),
      mOverride3DCrowdFrame("Override 3D Crowd Frame", false),
      m3DOverrideFrame("3D Override Frame", 0, 1, 0, 168),
      mEnableStadiumMemoryQuota("Enable Stadium Memory Quota", false),
      mTestParticleSystem("Test Particle System", TestParticleSystem)
{
    if (lbl_80621580->GetInt("display_stadium_mem_usage", 0))
        gDisplayMemoryUsage = true;
    if (lbl_80621580->GetInt("enable_stadium_mem_quota", 0))
        gEnableStadiumMemoryQuota = true;
    AddItem(&mIrradianceAdjustmentRGB);
    AddItem(&mDisplayStadiumMarkers);
    AddItem(&mDisplayMemoryUsage);
    AddItem(&mDrawParticles);
    AddItem(&mDraw2DCrowd);
    AddItem(&mDraw3DCrowd);
    AddItem(&mDraw3DCrowdInPlays);
    AddItem(&mDraw3DCrowdStatistics);
    AddItem(&mOverride3DCrowdFrame);
    AddItem(&m3DOverrideFrame);
    AddItem(&mEnableStadiumMemoryQuota);
    AddItem(&mTestParticleSystem);
    AddItem(&mRainPattern);
    AddItem(&mSetRainPattern);
}

// Takes a button and hands the values on to the game.
void cStadiumRenderPage::HandleButton(int button)
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (scene) {
        cStadium* stadium = scene->mStadium;
        if (stadium) {
            unsigned char red = mIrradianceAdjustmentRGB.GetValueX();
            unsigned char green = mIrradianceAdjustmentRGB.GetValueY();
            unsigned char blue = mIrradianceAdjustmentRGB.GetValueZ();
            stadium->SetIrradianceColour(EAGL::Colour((red << 24) | (green << 16) | (blue << 8)));
        }
    }
    gDisplayStadiumMarkers = mDisplayStadiumMarkers.GetValue();
    gDisplayMemoryUsage = mDisplayMemoryUsage.GetValue();
    gDrawParticles = mDrawParticles.GetValue();
    gHide2DCrowd = !mDraw2DCrowd.GetValue();
    gDraw3DCrowd = mDraw3DCrowd.GetValue();
    gDraw3DCrowdInPlays = mDraw3DCrowdInPlays.GetValue();
    gDraw3DCrowdStatistics = mDraw3DCrowdStatistics.GetValue();
    gOverride3DCrowdFrame = mOverride3DCrowdFrame.GetValue();
    g3DOverrideFrame = m3DOverrideFrame.GetValue();
    gEnableStadiumMemoryQuota = mEnableStadiumMemoryQuota.GetValue();
    gRainPattern = (eRainPattern)mRainPattern.GetValue();
    cMenuPages::HandleButton(button);
}

// Shows the two settings for the ballpark's memory and the colour of its irradiance. The other
// lines keep what they had.
void cStadiumRenderPage::Enter()
{
    mDisplayMemoryUsage.SetValue(gDisplayMemoryUsage);
    mEnableStadiumMemoryQuota.SetValue(gEnableStadiumMemoryQuota);
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (scene) {
        cStadium* stadium = scene->mStadium;
        if (stadium) {
            EAGL::Colour colour = stadium->GetIrradianceColour();
            unsigned char red = colour.c >> 16;
            unsigned char green = colour.c >> 8;
            unsigned char blue = colour.c;
            mIrradianceAdjustmentRGB.SetValueX(red);
            mIrradianceAdjustmentRGB.SetValueY(green);
            mIrradianceAdjustmentRGB.SetValueZ(blue);
        }
    }
    cMenuPages::Enter();
}

// Lays out the page.
cCreateVenuePage::cCreateVenuePage(cMenuPages* parent)
    : cMenuPages(parent),
      mShowClipBox("Show Clip Box", false),
      mCycleGeometry("CycleGeometry", false),
      mSetWallColour("Set Wall Colour", 0, 1, 0, 3),
      mSetFarWallColour("Set Far Wall Colour", 0, 1, 4, 6),
      mSetPressBoxColour("Set Press Box Colour", 0, 1, 0, 2),
      mSetSeatColour("Set Seat Colour", 0, 1, 0, 3),
      mSetUpperSeatColour("Set Upper Seat Colour", 0, 1, 0, 3),
      mSetGrassColour("Set Grass Colour", 0, 1, 0, 2),
      mSetCelebrationLevel("Set Celebration Level", 0, 1, 1, 6)
{
    ResourceTagStore* tags = lbl_8061EA68;
    AddItem(&mShowClipBox);
    AddItem(&mCycleGeometry);
    AddItem(&mSetWallColour);
    AddItem(&mSetFarWallColour);
    AddItem(&mSetSeatColour);
    AddItem(&mSetUpperSeatColour);
    AddItem(&mSetGrassColour);
    AddItem(&mSetCelebrationLevel);
    AddItem(&mSetPressBoxColour);
    for (int i = 0; i < tags->count; i++) {
        mParts[i].SetHighest(5);
        mParts[i].SetLabel(tags->tags[i].name);
        mParts[i].SetValue(tags->tags[i].value);
        if (strcmp(tags->tags[i].name, "WarningTrack"))
            AddItem(&mParts[i]);
    }
}

// Shows the colours of the ballpark that is put together and its celebration level.
void cCreateVenuePage::Enter()
{
    ResourceTagStore* tags = lbl_8061EA68;
    mSetSeatColour.SetValue(tags->mSeatColour);
    mSetUpperSeatColour.SetValue(tags->mUpperSeatColour);
    mSetWallColour.SetValue(tags->mWallColour);
    mSetPressBoxColour.SetValue(tags->mPressBoxColour);
    mSetFarWallColour.SetValue(tags->mFarWallColour);
    mSetGrassColour.SetValue(tags->mGrass);
    mSetCelebrationLevel.SetValue(tags->mCelebrationLevel);
    cMenuPages::Enter();
}

// Takes a button and hands the values on to the game.
void cCreateVenuePage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
    ResourceTagStore* tags = lbl_8061EA68;
    for (int i = 0; i < tags->count; i++) {
        const char* name = tags->tags[i].name;
        int value = mParts[i].GetValue();
        if (value > 5)
            value = 5;
        if (strcmp(name, "WarningTrack"))
            RegisterResourceTag(tags, name, value);
    }
    int upperSeats = mSetUpperSeatColour.GetValue();
    int seats = mSetSeatColour.GetValue();
    int wall = mSetWallColour.GetValue();
    int pressBox = mSetPressBoxColour.GetValue();
    int farWall = mSetFarWallColour.GetValue();
    int grass = mSetGrassColour.GetValue();
    int celebration = mSetCelebrationLevel.GetValue() - 1;
    gShowClipBox = mShowClipBox.GetValue();
    gCycleGeometry = mCycleGeometry.GetValue();
    tags->mUpperSeatColour = upperSeats;
    tags->mSeatColour = seats;
    tags->mWallColour = wall;
    tags->mFarWallColour = farWall;
    tags->mPressBoxColour = pressBox;
    tags->mGrass = grass;
    tags->mCelebrationLevel = celebration;
    lbl_8061E978->ShowStadiumGroups();
    tags->mHasNewChoices = 1;
}
