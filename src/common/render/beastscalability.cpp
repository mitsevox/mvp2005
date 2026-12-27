// beastscalability.cpp: how much detail the game draws. See beastscalability.h. Built inside
// render_all.cpp; the file name is ours.
#include "common/render/beastscalability.h"

cLevelOfDetail* gLevelOfDetail = 0;

// There is one for the whole game.
cLevelOfDetail::cLevelOfDetail()
{
    mScalability = 0;
    gLevelOfDetail = this;
}

// The record belongs to the list of tuning records.
cLevelOfDetail::~cLevelOfDetail()
{
}

// The limits are the same for the whole game.
void cLevelOfDetail::LoadRecord()
{
    mScalability = cBeastScalability::Find("gclod");
}

// Loads the limits.
void cLevelOfDetail::Initialize()
{
    LoadRecord();
}

// A view can be of more than one kind. The one that is tested last wins.
int cLevelOfDetail::GetLevel(const cBeastScalability* scalability, int importance, int isHomeRunDerby,
                             int isOutOfGame, int isJumbotron)
{
    int view = LOD_VIEW_INGAME;
    if (isHomeRunDerby)
        view = LOD_VIEW_HRD;
    if (isOutOfGame)
        view = LOD_VIEW_OUTOFGAME;
    if (isJumbotron)
        view = LOD_VIEW_JUMBOTRON;
    for (int i = 0; i < cBeastScalability::NUM_LIMITS; ++i) {
        if (importance > scalability->mPlayerLodMinImportance[view][i])
            return i;
    }
    return cBeastScalability::NUM_LIMITS;
}

// Uses the limits that were loaded.
int cLevelOfDetail::GetLevel(int importance, int isHomeRunDerby, int isOutOfGame, int isJumbotron)
{
    return GetLevel(mScalability, importance, isHomeRunDerby, isOutOfGame, isJumbotron);
}

const char* gScalabilityTypeName = "cBeastScalability";

// Everything is on except the live pictures on the big screen.
cBeastScalability::cBeastScalability() : cTunables(0xCED26CE8)
{
    mEnableHelmetEnvironmentMaps = true;
    mEnableDustCloudEffect = true;
    mEnableFrontendMovies = true;
    mScreenResIndex = 0;
    mEnablePlayerShadows = true;
    mDisplayCrowds = true;
    mDisplayUmpires = true;
    mDisplayPipWindows = true;
    mEnableLiveJumbotrons = false;
    mDisplayCatcherInBatterPitcherView = true;
}

// The members, under EA's names.
void cBeastScalability::Register()
{
    SetTag("lod");
    const char* range = "0,1000,1";
    AddInt("PLAYER_LOD_0_INGAME_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_INGAME][0], range, 0);
    AddInt("PLAYER_LOD_1_INGAME_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_INGAME][1], range, 0);
    AddInt("PLAYER_LOD_2_INGAME_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_INGAME][2], range, 0);
    AddInt("PLAYER_LOD_0_OUTOFGAME_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_OUTOFGAME][0], range, 0);
    AddInt("PLAYER_LOD_1_OUTOFGAME_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_OUTOFGAME][1], range, 0);
    AddInt("PLAYER_LOD_2_OUTOFGAME_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_OUTOFGAME][2], range, 0);
    AddInt("PLAYER_LOD_0_HRD_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_HRD][0], range, 0);
    AddInt("PLAYER_LOD_1_HRD_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_HRD][1], range, 0);
    AddInt("PLAYER_LOD_2_HRD_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_HRD][2], range, 0);
    AddInt("PLAYER_LOD_0_JUMBOTRON_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_JUMBOTRON][0], range, 0);
    AddInt("PLAYER_LOD_1_JUMBOTRON_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_JUMBOTRON][1], range, 0);
    AddInt("PLAYER_LOD_2_JUMBOTRON_MIN_IMPORTANCE", &mPlayerLodMinImportance[LOD_VIEW_JUMBOTRON][2], range, 0);
    AddBool("ENABLE_HELMET_ENVIRONMENT_MAPS", &mEnableHelmetEnvironmentMaps, 0, 0);
    AddBool("ENABLE_DUST_CLOUD_EFFECT", &mEnableDustCloudEffect, 0, 0);
    AddBool("ENABLE_FRONTEND_MOVIES", &mEnableFrontendMovies, 0, 0);
    AddInt("SCREEN_RES_INDEX", &mScreenResIndex, 0, 0);
    AddBool("ENABLE_LIVE_JUMBOTRONS", &mEnableLiveJumbotrons, 0, 0);
    AddBool("ENABLE_PLAYER_SHADOWS", &mEnablePlayerShadows, 0, 0);
    AddBool("DISPLAY_CROWDS", &mDisplayCrowds, 0, 0);
    AddBool("DISPLAY_UMPIRES", &mDisplayUmpires, 0, 0);
    AddBool("DISPLAY_PIP_WINDOWS", &mDisplayPipWindows, 0, 0);
    AddBool("DISPLAY_CATCHER_IN_BATTER_PITCHER_VIEW", &mDisplayCatcherInBatterPitcherView, 0, 0);
}

// Supplies a new scalability record to the tuning registry.
cTunables* cBeastScalability::Create()
{
    return new (cMemHeap::sMain) cBeastScalability;
}

// Looks up the scalability record under the supplied name.
cBeastScalability* cBeastScalability::Find(const char* name)
{
    return (cBeastScalability*)cTunablesList::Get()->Find(0xCED26CE8, name);
}
