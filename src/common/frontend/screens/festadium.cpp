#include "common/frontend/screens/festadium.h"

#include "common/assetmanager/assetmanager.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/feunlockables.h"
#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/render/native_render_api.h"

#include <stdio.h>
#include <string.h>

// The names of the pictures of the stadiums.
extern const char* lbl_8061A5AC[];

// What the ballparks are like, by their numbers: how many seats they have.
static const int sCapacities[] = {
    49115, 45050, 49033, 50345, 43500, 40120, 50449, 56000, 34898, 42059, 48678, 43389,
    40793, 41900, 40950, 43662, 48190, 42500, 38365, 36331, 45016, 47772, 41584, 57405,
    50516, 43772, 50091, 47098, 39558, 57478, 47690, 39000, 74483, 30274, 35000, 35000,
    32000, 55600, 45919, 46500, 55000, 67544, 33000, 34000, 52416, 62382, 18572, 21780,
    17000, 12000, 9453,  9134,  10570, 15685, 14350, 17000};

// When they opened.
static const char* sOpenings[] = {
    "1 Apr, 1994",  "19 Apr, 1966", "31 Mar, 1998", "12 May, 1966", "12 Apr, 2004",
    "11 Apr, 2000", "26 Apr, 1995", "10 Apr, 1962", "20 Apr, 1912", "28 Mar, 2003",
    "3 Apr, 1982",  "4 Apr, 1994",  "10 Apr, 1973", "30 Mar, 2001", "30 Mar, 2000",
    "17 Apr, 1968", "6 Apr, 1992",  "8 Apr, 2004",  "31 Mar, 2001", "5 Apr, 1993",
    "9 Apr, 1962",  "15 Jul, 1999", "31 Mar, 2000", "17 Apr, 1964", "5 Jun, 1989",
    "31 Mar, 1998", "29 Mar, 1997", "18 Apr, 1991", "20 Apr, 1916", "18 Apr, 1923",
    "1965 - 1999",  "1970 - 2002",  "1932 - 1993",  "1912 - 1970",  "1912 - present",
    "1909 - 1970",  "1903 - 1961",  "2003 - 2004",  "1961 - 1981",  "1977 - 2004",
    "1911 - 1957",  "1969 - 2003",  "1909 - 1954",  "1920 - 1966",  "1912 - 1999",
    "1971 - 2003",  "5 Apr, 2004",  "5 Apr, 2004",  "5 Apr, 2004",  "5 Apr, 2004",
    "5 Apr, 2004",  "5 Apr, 2004",  "5 Apr, 2004",  "5 Apr, 2004",  "5 Apr, 2004",
    "5 Apr, 2004"};

// What grows there.
static const char* sTurfs[] = {
    "Bermuda Grass", "Bermuda Grass",   "Bermuda Grass",   "Grass",
    "Grass",         "Grass",           "Grass",           "Bermuda Grass",
    "Bluegrass",     "Grass",           "Artificial Turf", "Bluegrass",
    "Grass",         "Grass",           "Bermuda Grass",   "Bluegrass",
    "Bluegrass",     "Grass",           "Grass",           "Bermuda Grass",
    "Grass",         "Grass",           "Bluegrass",       "Bluegrass",
    "AstroGrass",    "Artificial Turf", "Bermuda Grass",   "Bluegrass",
    "Bluegrass",     "Bluegrass",       "Artificial Turf", "Grass",
    "Bluegrass",     "Grass",           "Grass",           "Grass",
    "Grass",         "Artificial Turf", "Grass",           "AstroGrass",
    "Grass",         "Bermuda Grass",   "Grass",           "Grass",
    "Bluegrass",     "Artificial Turf", "Grass",           "Bermuda Grass",
    "Grass",         "Bluegrass",       "Grass",           "Grass",
    "Grass",         "Bermuda Grass",   "Grass",           "Grass"};

// How much room there is beyond the foul lines.
static const char* sFoulGrounds[] = {
    "Small",      "Average",    "Average",    "Large",   "Average", "Small",      "Average",
    "Large",      "Very Small", "Small",      "Small",   "Small",   "Small",      "Average",
    "Average",    "Very Large", "Average",    "Average", "Average", "Average",    "Average",
    "Average",    "Average",    "Very Large", "Average", "Small",   "Average",    "Average",
    "Very Small", "Average",    "Average",    "Average", "Average", "Average",    "Very Small",
    "Average",    "Average",    "Large",      "Average", "Large",   "Very Large", "Average",
    "Average",    "Average",    "Small",      "Average", "Average", "Average",    "Average",
    "Average",    "Average",    "Average",    "Average", "Average", "Average",    "Average"};

// How many fans came to a game on average, or 0 where that is not known.
static const int sAttendances[] = {
    31818, 41675, 31105, 37634, 40589, 23962, 29595, 43065, 35028, 28237, 23490, 22400,
    21031, 25461, 38121, 27179, 34300, 37531, 21107, 22091, 0,     36305, 40232, 28979,
    23457, 16139, 29399, 24437, 39138, 47788, 0,     0,     0,     0,     0,     0,
    0,     23796, 0,     -1,    0,     0,     0,     0,     0,     0,     0,     0,
    0,     0,     0,     0,     0,     0,     0,     0};

// The usual wind, in miles an hour.
static const unsigned char sWindSpeeds[] = {13, 6,  8,  10, 12, 11, 7,  5, 13, 10, 0,  10, 9, 9,
                                            12, 13, 8,  10, 7,  11, 8,  7, 14, 8,  11, 0,  9, 13,
                                            13, 10, 0,  10, 15, 10, 13, 7, 8,  18, 9,  0,  9, 10,
                                            12, 10, 16, 12, 6,  10, 5,  8, 8,  8,  10, 6,  5, 8};

// How likely there is one, in percent.
static const unsigned char sWindChances[] = {
    60, 80, 40, 80, 80, 80, 80, 80, 80, 80, 0,  80, 60, 60, 20, 80, 80, 80, 80,
    50, 50, 80, 80, 80, 40, 0,  80, 80, 80, 80, 0,  50, 0,  50, 50, 50, 50, 80,
    50, 0,  50, 0,  50, 50, 50, 0,  50, 50, 50, 50, 50, 50, 50, 50, 50, 50};

// Where it blows, one of 16 directions.
static const int sWindDirections[] = {10, 14, 12, 2,  14, 14, 6,  12, 10, 12, 0,  10, 4,  2,
                                      6,  10, 6,  12, 10, 6,  6,  12, 14, 0,  6,  0,  10, 12,
                                      2,  0,  14, 12, 10, 12, 10, 10, 6,  0,  2,  0,  0,  12,
                                      14, 2,  14, 14, 15, 13, 1,  14, 14, 14, 13, 12, 2,  14};

// Which way the field lies, in degrees.
static const short sHeadings[] = {
    180, 70,  45,  180, 45,  210, 45,  45, 90,  180, 90,  60, 45,  180, 60,  90,  60,  45, 150,
    135, 135, 100, 135, 135, 45,  135, 60, 180, 60,  135, 45, 135, 0,   90,  135, 90,  0,  90,
    0,   45,  135, 0,   90,  90,  0,   0,  45,  90,  135, 90, 45,  135, 135, 135, 135, 135};

// How far the fences are from home plate, in feet, from left field to right field. Nothing
// reads them.
static const int sFences[][5] = {
    {332, 388, 400, 381, 325}, {333, 370, 404, 370, 333}, {328, 376, 402, 376, 335},
    {330, 372, 402, 375, 330}, {330, 371, 408, 371, 330}, {346, 402, 422, 379, 330},
    {347, 390, 415, 375, 350}, {330, 385, 395, 385, 330}, {315, 379, 420, 380, 302},
    {328, 379, 404, 370, 325}, {343, 385, 408, 367, 327}, {325, 368, 410, 375, 325},
    {330, 375, 400, 375, 330}, {342, 374, 400, 378, 356}, {315, 362, 435, 373, 326},
    {330, 362, 400, 362, 330}, {333, 364, 410, 373, 318}, {315, 360, 400, 360, 315},
    {329, 369, 401, 369, 330}, {330, 385, 434, 385, 345}, {340, 365, 440, 375, 325},
    {331, 390, 405, 386, 326}, {335, 364, 404, 420, 307}, {338, 378, 410, 378, 338},
    {328, 378, 400, 375, 328}, {315, 371, 407, 371, 322}, {335, 380, 400, 385, 330},
    {347, 375, 400, 375, 347}, {355, 368, 400, 368, 353}, {318, 399, 408, 385, 314},
    {330, 375, 400, 375, 330}, {340, 365, 440, 375, 325}, {0, 0, 0, 0, 0},
    {328, 383, 387, 380, 366}, {340, 365, 440, 375, 325}, {365, 400, 435, 375, 300},
    {424, 423, 421, 373, 326}, {315, 360, 400, 360, 315}, {315, 360, 400, 360, 315},
    {325, 375, 404, 375, 325}, {280, 447, 483, 449, 258}, {0, 0, 0, 0, 0},
    {334, 395, 468, 390, 331}, {351, 379, 422, 354, 310}, {340, 365, 440, 370, 325},
    {0, 0, 0, 0, 0},           {330, 360, 420, 360, 335}, {325, 360, 410, 365, 325},
    {340, 365, 440, 375, 325}, {325, 385, 400, 385, 325}, {325, 385, 400, 385, 325},
    {300, 385, 400, 385, 300}, {340, 365, 440, 375, 325}, {340, 365, 440, 375, 325},
    {340, 365, 440, 375, 325}, {340, 365, 440, 375, 325}};

// Whether a ballpark that is a reward shows before it is bought.
static const int sRewardKnown[] = {1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1};

// The controllers of the two sides work the screen; it has none yet.
cFEStadium::cFEStadium(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPage = PAGE_MENU;
    mMenu = 0;
    mPicture1 = 0;
    mNameRow = 0;
    mNames = 0;
    mNameSpin = 0;
    mOwnerName = 0;
    mWindSpeedRow = 0;
    mWindSpeeds = 0;
    mWindSpeedSpin = 0;
    mWindDirectionRow = 0;
    mWindDirections = 0;
    mWindDirectionSpin = 0;
    mTimeRow = 0;
    mTimes = 0;
    mTimeSpin = 0;
    mMowPatternRow = 0;
    mMowPatterns = 0;
    mMowPatternSpin = 0;
    mArt = 0;
    mTeamLogo = 0;
    mDetailsTeamLogo = 0;
    mLogoA = 0;
    mLogoAA = 0;
    mLogoAAA = 0;
    mDetailsMenu = 0;
    mNavBar = 0;
    mClassicLogo = 0;
    mDetailsClassicLogo = 0;
    mPads[0] = 5;
    mPads[1] = 5;
    strcpy(mPictureName, "");
}

// Finds the elements, adds the three logos of the minor leagues and has the view start from the
// left end of the picture.
void cFEStadium::Init() {
    cFEMenuScreen::Init();
    mMenu = Get("MENU", true)->AsGridGroup();
    mPicture1 = Get("STADIUMPIC1", true)->AsShape();
    mPicture2 = Get("STADIUMPIC2", true)->AsShape();
    mArt = Get("05ART", true)->AsGroup();
    mTeamLogo = Get("TEAMLOGO2", true)->AsShapeList();
    mDetailsTeamLogo = GetPath("STADIUMOVERLAY/TEAMLOGO1")->AsShapeList();
    mClassicLogo = Get("CLASSICLOGO1", true)->AsShape();
    mDetailsClassicLogo = GetPath("STADIUMOVERLAY/CLASSICLOGO2")->AsShape();
    cGameSettings* settings = lbl_806192E0->mGames[0]->GetSettings();
    mPads[0] = settings->mControllerSlots[0];
    mPads[1] = settings->mControllerSlots[1];
    char logo[16];
    sprintf(logo, "g%d", 997);
    int value = mTeamLogo->GetCount();
    mLogoAA = value;
    mTeamLogo->Add(logo, value, true);
    mDetailsTeamLogo->Add(logo, value, true);
    value++;
    mLogoAAA = value;
    sprintf(logo, "g%d", 998);
    mTeamLogo->Add(logo, value, true);
    mDetailsTeamLogo->Add(logo, value, true);
    value++;
    mLogoA = value;
    sprintf(logo, "g%d", 994);
    mTeamLogo->Add(logo, value, true);
    mDetailsTeamLogo->Add(logo, value, true);
    mTimeRow = mMenu->GetPath("X0Y0")->AsGroup();
    mTimeSpin = mTimeRow->GetPath("SG")->AsSpinGroup();
    mTimes = mTimeSpin->GetPath("GAMETIME")->AsTextList();
    mNameRow = mMenu->GetPath("X0Y1")->AsGroup();
    mNameSpin = mNameRow->GetPath("SG")->AsSpinGroup();
    mNames = mNameSpin->GetPath("NAME")->AsTextList();
    mOwnerName = mNameSpin->Get("CREATEBP", true)->AsText();
    mOwnerName->SetVisible(false);
    cFEGroup* details = Get("STADIUMOVERLAY", true)->AsGroup();
    details->SetVisible(false);
    Get("LOCKEDART", true)->SetVisible(false);
    Get("SEMILOCKEDART", true)->SetVisible(false);
    mDetailsMenu = Get("MENU2", true)->AsGridGroup();
    mWindSpeedRow = mDetailsMenu->GetPath("X0Y0")->AsGroup();
    mWindSpeedSpin = mWindSpeedRow->GetPath("SG")->AsSpinGroup();
    mWindSpeeds = mWindSpeedSpin->GetPath("WINDVELOCITY")->AsTextList();
    mWindDirectionRow = mDetailsMenu->GetPath("X0Y1")->AsGroup();
    mWindDirectionSpin = mWindDirectionRow->GetPath("SG")->AsSpinGroup();
    mWindDirections = mWindDirectionSpin->GetPath("WINDDIR")->AsTextList();
    mMowPatternRow = mDetailsMenu->GetPath("X0Y2")->AsGroup();
    mMowPatternSpin = mMowPatternRow->GetPath("SG")->AsSpinGroup();
    mMowPatterns = mMowPatternSpin->GetPath("MOWPATTERNS")->AsTextList();
    int layer = details->mLayer + 1;
    details->Get("TITLES", true)->SetLayer(layer);
    details->Get("INFO", true)->SetLayer(layer);
    details->Get("FC1", true)->SetLayer(layer);
    details->Get("FIELD", true)->SetLayer(layer);
    details->Get("BLACK", true)->SetLayer(layer);
    details->Get("LOCKART", true)->SetLayer(layer);
    details->Get("LOCKTEXT", true)->SetLayer(layer);
    if (lbl_8061FEDC->GetWideAspectMode() || lbl_8061FEDC->GetWideAspectOverride()) {
        mViewWidth = 0.75f;
        mViewAcceleration = 0.00045f;
    } else if (lbl_8061FEDC->GetRenderWidth() == 800) {
        mViewWidth = 0.6f;
        mViewAcceleration = 0.00025f;
    } else {
        mViewWidth = 0.5f;
        mViewAcceleration = 0.00025f;
    }
    mViewLeft = 0.0f;
    mViewDirection = 1.0f;
    mViewTopSpeed = 0.025f;
    mLastFrame = 0;
    mViewSpeed = 0.0f;
}

// Lists the ballparks, notes which of them a random choice can pick, and starts on the one the game
// has now. The home run derby starts in Detroit at night.
void cFEStadium::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->ReleaseFinished();
    cFEMoviePlayer::Get()->Pause(1, 1);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->AddAccept(COMMAND_ACCEPT);
    mNames->AddStadiums(false, true, true);
    mUnlockedCount = 0;
    mStartsGame = false;
    for (int i = 0; i < mNames->GetCount(); i++) {
        if (!IsLocked(mNames->GetValueAt(i)) && mNames->GetValueAt(i) != PARK_OWNER) {
            mUnlocked[mUnlockedCount++] = mNames->GetValueAt(i);
        }
    }
    int time;
    int park;
    if (cFESettings::Get()->IsHomeRunDerby() == 1) {
        park = BALLPARK_DET;
        time = TIME_NIGHT;
    } else {
        park = lbl_806192E0->mGames[0]->mConditions->mPark;
        time = lbl_806192E0->mGames[0]->mConditions->mTimeOfDay;
    }
    mNames->SelectValue(park);
    ShowLogos(park);
    FillTimes(park, time, mTimes, mTimeRow);
    cOnDemandManager::Get()->SetFileLimit(10);
    cFEPictureFader::Get()->Reset();
    mMenu->SetHighlighted(true);
    ShowPictures();
    mMenu->SetRow(1);
    FillWind(park);
    mWindDirections->SetIndex(sWindDirections[park]);
    gAssetManager->SetMowPattern(kMowPatternNone);
    FillMowPatterns(park);
    UpdateNavBar();
}

// Loads the pictures of the ballpark at the time picked and at the next one. A locked ballpark has
// a lock over its picture, or in place of it when it is a secret.
void cFEStadium::ShowPictures() {
    float fadeSpeed = 0.025f;
    int time = mTimes->GetValue();
    mTimes->Next();
    int nextTime = mTimes->GetValue();
    mTimes->Previous();
    int park = mNames->GetValue();
    int stadium = GetStadium(park, time);
    int nextStadium = GetStadium(park, nextTime);
    int reward = cFEUnlockables::FindStadium(park);
    cFEGroup* art;
    if (IsLocked(mNames->GetValue())) {
        if (sRewardKnown[reward]) {
            cFEPictureFader::Get()->ShowStadium(mPicture1, lbl_8061A5AC[stadium], mPicture2,
                                                lbl_8061A5AC[nextStadium], fadeSpeed, true);
            strcpy(mPictureName, lbl_8061A5AC[stadium]);
            art = Get("SEMILOCKEDART", true)->AsGroup();
            art->SetVisible(true);
            Get("LOCKEDART", true)->SetVisible(false);
            Get("UNLOCKEDART", true)->SetVisible(true);
        } else {
            mPicture1->SetVisible(false);
            art = Get("LOCKEDART", true)->AsGroup();
            art->SetVisible(true);
            Get("SEMILOCKEDART", true)->SetVisible(false);
            Get("UNLOCKEDART", true)->SetVisible(false);
        }
    } else {
        cFEPictureFader::Get()->ShowStadium(mPicture1, lbl_8061A5AC[stadium], mPicture2,
                                            lbl_8061A5AC[nextStadium], fadeSpeed, true);
        strcpy(mPictureName, lbl_8061A5AC[stadium]);
        Get("LOCKEDART", true)->SetVisible(false);
        Get("SEMILOCKEDART", true)->SetVisible(false);
        Get("UNLOCKEDART", true)->SetVisible(true);
    }
    if (park == PARK_OWNER) {
        if (!lbl_8061930C->GetOwnerStadium()->IsBuilt()) {
            mNames->SetVisible(true);
            mOwnerName->SetVisible(false);
        } else {
            unsigned short text[50];
            mNames->SetVisible(false);
            mOwnerName->SetVisible(true);
            USTR_sprintf(text, lbl_8061977C->GetText(5339), GetOwnerStadiumName());
            mOwnerName->SetText(text);
        }
    } else {
        mNames->SetVisible(true);
        mOwnerName->SetVisible(false);
    }
}

// Shows the ballpark at the other time of day.
void cFEStadium::FadeToOtherPicture() {
    cFEPictureFader::Get()->Reverse();
}

// The directions go to the rows of the page that shows.
bool cFEStadium::OnLeft(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnLeft();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnLeft();
        }
    }
    return true;
}

// The same for a direction that is let go.
bool cFEStadium::OnLeftReleased(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnLeftReleased();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnLeftReleased();
        }
    }
    return true;
}

// The same to the right.
bool cFEStadium::OnRight(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnRight();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnRight();
        }
    }
    return true;
}

// The same for a direction that is let go.
bool cFEStadium::OnRightReleased(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnRightReleased();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnRightReleased();
        }
    }
    return true;
}

// Skips the pattern of the grass when it cannot be changed.
bool cFEStadium::OnUp(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnUp();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnUp();
            if (!mMowPatternSpin->IsEnabled() && mDetailsMenu->GetRow() == 2)
                mDetailsMenu->OnUp();
        }
    }
    return true;
}

// The same for a direction that is let go.
bool cFEStadium::OnUpReleased(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnUpReleased();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnUpReleased();
        }
    }
    return true;
}

// The same the other way.
bool cFEStadium::OnDown(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnDown();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnDown();
            if (!mMowPatternSpin->IsEnabled() && mDetailsMenu->GetRow() == 2)
                mDetailsMenu->OnDown();
        }
    }
    return true;
}

// The same for a direction that is let go.
bool cFEStadium::OnDownReleased(int pad) {
    if (IsPadAllowed(pad)) {
        if (mPage == PAGE_MENU) {
            mMenu->OnDownReleased();
        } else if (mPage == PAGE_DETAILS) {
            mDetailsMenu->OnDownReleased();
        }
    }
    return true;
}

// Another ballpark has its own times, wind, logo, grass and picture, and another time has its own
// picture.
void cFEStadium::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mNameSpin) {
        int park = mNames->GetValue();
        int time = mTimes->GetValue();
        FillWind(park);
        mWindDirections->SetIndex(sWindDirections[park]);
        FillTimes(park, time, mTimes, mTimeRow);
        ShowLogos(park);
        FillMowPatterns(park);
        cFEPictureFader::Get()->Clear();
        ShowPictures();
        if (IsLocked(mNames->GetValue())) {
            mTimes->SetEnabled(false);
            mTimeRow->SetEnabled(false);
        }
        if (mPage == PAGE_DETAILS)
            ShowDetails();
    } else if (spin == mTimeSpin) {
        FadeToOtherPicture();
    } else if (spin == mMowPatternSpin) {
        cAssetManager* assets = gAssetManager;
        assets->SetMowPattern(mMowPatterns->GetValue());
    }
    UpdateNavBar();
}

// Hands the ballpark, the time and the wind to the game, unless the ballpark is locked. The climate
// is that of the first club that plays there.
void cFEStadium::OnExited() {
    int stadium = 0;
    int time = 0;
    int park = mNames->GetValue();
    GetChoice(mNames, &stadium, mTimes, &time);
    cDatabaseTableManager* database = lbl_8061930C;
    int reward = cFEUnlockables::FindStadium(mNames->GetValue());
    int profile = database->GetSelectedStoredRow();
    if (reward == -1 || (profile != -1 && database->GetRowSecondaryFlag(profile, reward))) {
        int choice = mWindSpeeds->GetIndex();
        int speed;
        if (choice == 0)
            speed = GetBallparkWindSpeed(mNames->GetValue());
        else if (choice == 1)
            speed = -1;
        else
            speed = (choice - 2) * 5;
        int direction = mWindDirections->GetIndex();
        int climate = 0;
        for (int team = 0; team < NUM_TEAMS; team++) {
            if (park == GetTeamBallpark(team)) {
                unsigned int key = cFESettings::GetTeamKey(team);
                climate = lbl_8061930C->ReadLookupIntByKey(TEAM_CLIMATEZONE, key);
                break;
            }
        }
        lbl_806192E0->mGames[0]->mConditions->mClimate = climate;
        lbl_806192E0->mGames[0]->mConditions->SetStadium(stadium);
        lbl_806192E0->mGames[0]->SetTimeOfDay(time);
        lbl_806192E0->mGames[0]->mConditions->mWindSpeed = speed;
        lbl_806192E0->mGames[0]->mConditions->mWindDirection = direction;
        if (mStartsGame == true)
            lbl_806192E0->mGames[0]->OnStartOfGame();
    }
}

// Goes on to the game or back, turns the page, loads a ballpark or picks one at random.
void cFEStadium::OnNavBar(int command, int pad) {
    if (!IsPadAllowed(pad))
        return;
    switch (command) {
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        cFESettings::Get()->mData.mController = pad;
        break;
    }
    case COMMAND_ACCEPT: {
        MarkEntered();
        if (cFESettings::Get()->IsExhibition() == 1)
            mStartsGame = true;
        cFESettings::Get()->mData.mController = pad;
        cFEScreenName name;
        const char* screen = "ADVANCE";
        int stadium = 0;
        int time = 0;
        GetChoice(mNames, &stadium, mTimes, &time);
        lbl_806192E0->mGames[0]->mConditions->SetStadium(stadium);
        name = screen;
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_DETAILS:
        SwitchPage();
        break;
    case COMMAND_LOAD: {
        MarkEntered();
        cFEScreenData* data = &cFESettings::Get()->mData;
        data->SetUnk4C4(cFECardAccess::ACTION_LOAD, 0x2131311, 0x10000,
                        lbl_8061977C->GetText(1566));
        cFEScreenName name;
        name = "LOAD";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_RANDOM:
        PickRandom();
        UpdateNavBar();
        FrontendAudio::Get()->Play(157);
        break;
    }
}

// Lets go of the pictures.
void cFEStadium::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureFader::Get()->Stop();
    cOnDemandManager::Get()->ClearStadiums();
    cOnDemandManager::Get()->DeleteStadiumBuffers();
    cOnDemandManager::Get()->CancelLoads();
    cFEPictureFader::Get()->Reset();
}

// Moves the view slowly from one end of the picture to the other and back. It slows down near an
// end and turns there.
void cFEStadium::Update() {
    if (mLastFrame != 0) {
        cAssetManager* assets = gAssetManager;
        const char* texture1 = mPicture1->GetTexture();
        const char* texture2 = mPicture2->GetTexture();
        COORD4 coordinates = assets->GetShapeCoordinates(texture1);
        float seconds = (cFEManager::sFrameCount - mLastFrame) * (1.0f / 60.0f);
        const float edge = 0.02f;
        if (mViewLeft < edge && mViewDirection > 0.0f)
            mViewSpeed += mViewAcceleration;
        if (mViewLeft + mViewWidth > 1.0f - edge && mViewDirection > 0.0f)
            mViewSpeed -= mViewAcceleration;
        if (mViewLeft + mViewWidth > 1.0f - edge && mViewDirection < 0.0f)
            mViewSpeed += mViewAcceleration;
        if (mViewLeft < edge && mViewDirection < 0.0f)
            mViewSpeed -= mViewAcceleration;
        if (mViewSpeed > mViewTopSpeed) {
            mViewSpeed = mViewTopSpeed;
        } else if (mViewSpeed < 0.0f) {
            mViewSpeed = 0.0f;
            mViewDirection = -mViewDirection;
        }
        float distance = mViewSpeed * seconds * mViewDirection;
        float left = mViewLeft + distance;
        float right = left + mViewWidth;
        if (right > 1.0f) {
            float excess = right - 1.0f;
            mViewDirection = -mViewDirection;
            left -= excess;
            mViewSpeed = 0.0f;
        } else if (left < 0.0f) {
            float excess = -left;
            mViewSpeed = 0.0f;
            mViewDirection = -mViewDirection;
            left += excess;
        }
        mViewLeft = left;
        coordinates.x = mViewLeft;
        coordinates.z = mViewWidth;
        assets->SetShapeCoordinates(texture1, &coordinates);
        assets->SetShapeCoordinates(texture2, &coordinates);
    }
    mLastFrame = cFEManager::sFrameCount;
}

// Lists the times that the ballpark can be played in and selects the wanted one. A day game stands in
// for an evening or a night game that the ballpark does not have. Without one the evening and the
// night stand in for each other, and for the day. The row, if there is one, can be used unless there
// is exactly one time.
void cFEStadium::FillTimes(int park, int time, cFETextList* times, cFEGroup* row) {
    int count = 0;
    bool hasDay = false;
    times->Clear();
    if (HasStadium(park, TIME_DAY) == 1) {
        if (park == BALLPARK_ASTR || park == BALLPARK_MIN || park == BALLPARK_TB ||
            park == BALLPARK_OLYM)
            times->Add(17860, TIME_DAY);
        else
            times->Add(3411, TIME_DAY);
        count++;
        hasDay = true;
    } else if (time == TIME_DAY) {
        time = TIME_EVENING;
    }
    if (HasStadium(park, TIME_EVENING) == 1) {
        times->Add(3404, TIME_EVENING);
        count++;
    } else if (time == TIME_EVENING) {
        if (hasDay == true)
            time = TIME_DAY;
        else
            time = TIME_NIGHT;
    }
    if (HasStadium(park, TIME_NIGHT) == 1) {
        times->Add(3410, TIME_NIGHT);
        count++;
    } else if (time == TIME_NIGHT) {
        if (hasDay == true)
            time = TIME_DAY;
        else
            time = TIME_EVENING;
    }
    if (row) {
        row->SetEnabled(count > 0);
        row->GetPath("SG")->AsSpinGroup()->SetEnabled(count > 0);
        times->SetEnabled(count > 0);
        row->SetEnabled(count != 1);
    }
    times->SelectValue(time);
}

// The stadium and the time of day that the two lists show.
void cFEStadium::GetChoice(cFETextList* names, int* stadium, cFETextList* times, int* time) {
    int park = names->GetValue();
    int value = times->GetValue();
    *stadium = GetStadium(park, value);
    *time = value;
}

// Shows whose ballpark it is on the page that is up: a club of the majors or a minor league by its
// logo, and a ballpark that is nobody's home by the logo of the classics.
void cFEStadium::ShowLogos(int park) {
    int team = GetBallparkTeam(park, 1, 1);
    if (park < FIRST_NEUTRAL_BALLPARK) {
        unsigned int key = cFESettings::GetTeamKey(team);
        mTeamLogo->SetVisible(true);
        mDetailsTeamLogo->SetVisible(true);
        mTeamLogo->SelectTeam(key, false);
        mDetailsTeamLogo->SelectTeam(key, false);
    } else if (park != PARK_OWNER) {
        if (park >= FIRST_AA_BALLPARK && park < FIRST_A_BALLPARK) {
            mTeamLogo->SetIndex(mLogoAA);
            mDetailsTeamLogo->SetIndex(mLogoAA);
        } else if (park >= FIRST_MINOR_LEAGUE_BALLPARK && park < FIRST_AA_BALLPARK) {
            mTeamLogo->SetIndex(mLogoAAA);
            mDetailsTeamLogo->SetIndex(mLogoAAA);
        } else if (park >= FIRST_A_BALLPARK && park < PARK_OWNER) {
            mTeamLogo->SetIndex(mLogoA);
            mDetailsTeamLogo->SetIndex(mLogoA);
        } else if (!IsNeutralBallpark(park)) {
            mTeamLogo->SetIndex(mLogoAAA);
            mDetailsTeamLogo->SetIndex(mLogoAAA);
        }
    }
    if (IsNeutralBallpark(park)) {
        mTeamLogo->SetVisible(false);
        mDetailsTeamLogo->SetVisible(false);
        mDetailsClassicLogo->SetVisible(mPage == PAGE_DETAILS);
        mClassicLogo->SetVisible(mPage == PAGE_MENU);
    } else {
        if (mPage == PAGE_DETAILS) {
            mDetailsTeamLogo->SetVisible(true);
            mTeamLogo->SetVisible(false);
        } else if (mPage == PAGE_MENU) {
            mDetailsTeamLogo->SetVisible(false);
            mTeamLogo->SetVisible(true);
        }
        mDetailsClassicLogo->SetVisible(false);
        mClassicLogo->SetVisible(false);
    }
    if (park == PARK_OWNER) {
        cOwnerStadium* stadium = lbl_8061930C->GetOwnerStadium();
        mTeamLogo->SetVisible(false);
        if (stadium->IsBuilt()) {
            unsigned int key =
                lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, stadium->GetStoredKey());
            mDetailsTeamLogo->SelectTeam(key, false);
            mDetailsTeamLogo->SetVisible(true);
        } else {
            mDetailsTeamLogo->SetVisible(false);
        }
    }
}

// Shows the club and the city of the ballpark on the second page. The name that the user has given to
// a ballpark of their own never shows: the club's name replaces it at once.
void cFEStadium::ShowTeam(int park) {
    int team = GetBallparkTeam(park, 1, 1);
    cFEGroup* details = Get("STADIUMOVERLAY", true)->AsGroup();
    if (park < FIRST_NEUTRAL_BALLPARK || park == PARK_OWNER) {
        cFEText* name = details->Get("TEAMNAME", true)->AsText();
        if (park == PARK_OWNER) {
            name->SetText(GetOwnerStadiumName());
            team = cFESettings::FindTeam(lbl_8061930C->ReadPayloadIntByKey(
                ORG_TEAM_MLB, lbl_8061930C->GetOwnerStadium()->GetStoredKey()));
        } else {
            cFESettings::GetTeamKey(team);
        }
        name->SetTextId(GetTeamName1Id(team));
        details->Get("CITYNAME", true)->AsText()->SetTextId(GetTeamCityId(team));
    } else if (IsNeutralBallpark(park)) {
        details->Get("TEAMNAME", true)
            ->AsText()
            ->SetText(lbl_8061977C->GetText(GetSpecialStadiumTeamNameId(park)));
        details->Get("CITYNAME", true)
            ->AsText()
            ->SetText(lbl_8061977C->GetText(GetSpecialStadiumCityId(park)));
    } else if (park >= FIRST_MINOR_LEAGUE_BALLPARK && park < PARK_OWNER) {
        details->Get("TEAMNAME", true)->AsText()->SetText(lbl_8061977C->GetText(22004));
        details->Get("CITYNAME", true)->AsText()->SetText(lbl_8061977C->GetText(22004));
    } else {
        details->Get("TEAMNAME", true)->AsText()->SetText(lbl_8061977C->GetText(18275));
        details->Get("CITYNAME", true)->AsText()->SetText(lbl_8061977C->GetText(18275));
    }
}

// The usual wind in the ballpark, in miles an hour.
int GetBallparkWindSpeed(int park) {
    return sWindSpeeds[park];
}

// The direction the wind usually has there.
int GetBallparkWindDirection(int park) {
    return sWindDirections[park];
}

// How likely there is a wind, in percent.
int GetBallparkWindChance(int park) {
    return sWindChances[park];
}

// Which way the field lies.
int GetBallparkHeading(int park) {
    return sHeadings[park];
}

// How many seats the ballpark has. The owner's has as many as were built.
int GetBallparkCapacity(int park) {
    if (park == PARK_OWNER) {
        cSeatingUpgrade* seats = (cSeatingUpgrade*)lbl_8061930C->GetOwnerStadium()->GetUpgrade(1);
        return seats->GetCapacity(seats->GetLevel());
    }
    return sCapacities[park];
}

// What grows in the ballpark.
const char* GetBallparkTurf(int park) {
    return sTurfs[park];
}

// The day, or the years, that it was open.
const char* GetBallparkOpening(int park) {
    return sOpenings[park];
}

// How much room it has beyond the foul lines.
const char* GetBallparkFoulGround(int park) {
    return sFoulGrounds[park];
}

// How many fans come to a game on average.
int GetBallparkAttendance(int park) {
    return sAttendances[park];
}

// Whether the ballpark is a reward that the profile in use has not bought. Without a profile all
// rewards are locked.
bool cFEStadium::IsLocked(int park) {
    cDatabaseTableManager* database = lbl_8061930C;
    int profile = database->GetSelectedStoredRow();
    int reward = cFEUnlockables::FindStadium(park);
    if (reward != -1 && (profile == -1 || !database->GetRowSecondaryFlag(profile, reward)))
        return true;
    return false;
}

// Turns to the other page. The second one hides the row with the time and the arrows of the
// ballpark's name.
void cFEStadium::SwitchPage() {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    bool isNeutral = IsNeutralBallpark(mNames->GetValue());
    switch (mPage) {
    case PAGE_MENU:
        mPage = PAGE_DETAILS;
        navBar->Add(2, 13596, COMMAND_DETAILS);
        ShowDetails();
        mArt->SetVisible(false);
        mTeamLogo->SetVisible(false);
        mDetailsClassicLogo->SetVisible(isNeutral);
        mClassicLogo->SetVisible(false);
        Get("STADIUMOVERLAY", true)->SetVisible(true);
        mMenu->GetCell(0, 0)->SetVisible(false);
        mMenu->GetPath("X0Y1/SG/NEXT")->SetVisible(false);
        mMenu->GetPath("X0Y1/SG/PREV")->SetVisible(false);
        break;
    case PAGE_DETAILS:
        mPage = PAGE_MENU;
        navBar->Add(2, 13595, COMMAND_DETAILS);
        navBar->AddBack(COMMAND_BACK);
        Get("STADIUMOVERLAY", true)->SetVisible(false);
        mDetailsClassicLogo->SetVisible(false);
        mClassicLogo->SetVisible(isNeutral);
        mMenu->GetCell(0, 0)->SetVisible(true);
        mMenu->GetPath("X0Y1/SG/NEXT")->SetVisible(true);
        mMenu->GetPath("X0Y1/SG/PREV")->SetVisible(true);
        mArt->SetVisible(true);
        mDetailsTeamLogo->SetVisible(false);
        mTeamLogo->SetVisible(mNames->GetValue() != PARK_OWNER);
        break;
    }
    FrontendAudio::Get()->Play(163);
}

// The name of the user's own ballpark: one of the game's, or one the user typed.
const unsigned short* cFEStadium::GetOwnerStadiumName() {
    cStadiumOptions* names = lbl_8061930C->GetOwnerStadium()->GetOptions(0);
    int selection = names->GetSelection();
    if (selection == 0)
        return ((cStadiumNames*)names)->GetTypedName();
    return lbl_8061977C->GetText(names->GetOption(selection));
}

// Fills the second page. A locked ballpark that is a secret shows nothing but its lock, and without
// a profile every locked one does.
void cFEStadium::ShowDetails() {
    int park = mNames->GetValue();
    int stadium = GetStadium(park, mTimes->GetValue());
    cFEGroup* details = Get("STADIUMOVERLAY", true)->AsGroup();
    cFEGroup* info = details->Get("INFO", true)->AsGroup();
    int reward = cFEUnlockables::FindStadium(park);
    cDatabaseTableManager* database = lbl_8061930C;
    int profile = database->GetSelectedStoredRow();
    if (reward != -1 && (profile == -1 || !database->GetRowSecondaryFlag(profile, reward) &&
                                              !sRewardKnown[reward])) {
        char text[1] = "";
        details->Get("POLOGROUNDS", true)->AsText()->SetText(text);
        details->Get("TITLES", true)->SetVisible(false);
        details->Get("INFO", true)->SetVisible(false);
        details->Get("FIELD", true)->SetVisible(false);
        details->Get("LOCKTEXT", true)->SetVisible(true);
        details->Get("LOCKART", true)->SetVisible(true);
    } else {
        cFEShape* field = Get("FIELD", true)->AsShape();
        if (park == PARK_OWNER) {
            int selection = lbl_8061930C->GetOwnerStadium()->GetOptions(2)->GetSelection();
            cOnDemandManager::Get()->LoadSetupPart(field, 2, selection);
        } else {
            cOnDemandManager::Get()->LoadField(field, stadium);
        }
        details->Get("POLOGROUNDS", true)->AsText()->SetText(mNames->GetTextAt(mNames->GetIndex()));
        details->Get("TITLES", true)->SetVisible(true);
        details->Get("INFO", true)->SetVisible(true);
        details->Get("LOCKTEXT", true)->SetVisible(false);
        details->Get("LOCKART", true)->SetVisible(false);
    }
    char text[128];
    info->Get("DATE", true)->AsText()->SetText(GetBallparkOpening(park));
    ShowLogos(park);
    ShowTeam(park);
    cFEText* turf = info->Get("TURFTYPE", true)->AsText();
    if (park == PARK_OWNER) {
        cStadiumOptions* turfs = lbl_8061930C->GetOwnerStadium()->GetOptions(8);
        turf->SetTextId(turfs->GetOption(turfs->GetSelection()));
    } else {
        turf->SetText(GetBallparkTurf(park));
    }
    int capacity = GetBallparkCapacity(park);
    if (capacity <= 0) {
        sprintf(text, "N/A");
    } else {
        int rest = capacity % 1000;
        capacity /= 1000;
        if (rest < 10)
            sprintf(text, "%d,00%d", capacity, rest);
        else if (rest < 100)
            sprintf(text, "%d,0%d", capacity, rest);
        else
            sprintf(text, "%d,%d", capacity, rest);
    }
    info->Get("SEATS", true)->AsText()->SetText(text);
    int attendance = GetBallparkAttendance(park);
    if (cFESettings::Get()->IsOwner() && park == PARK_OWNER)
        attendance = lbl_8061930C->GetOwnerFinances()->GetLedger()->GetAverageAttendance();
    if (attendance <= 0) {
        info->Get("ATTEND", true)->AsText()->SetText("N/A");
    } else {
        int rest = attendance % 1000;
        attendance /= 1000;
        if (rest < 10)
            sprintf(text, "%d,00%d", attendance, rest);
        else if (rest < 100)
            sprintf(text, "%d,0%d", attendance, rest);
        else
            sprintf(text, "%d,%d", attendance, rest);
        info->Get("ATTEND", true)->AsText()->SetText(text);
    }
    info->Get("FOUL", true)->AsText()->SetText(GetBallparkFoulGround(park));
    mMenu->SetHighlighted(true);
}

// A locked ballpark, and the user's own before it is built, can be neither chosen nor looked at.
// The user's own can be loaded in a dynasty and for an exhibition game; the others offer a random
// choice.
void cFEStadium::UpdateNavBar() {
    if (IsLocked(mNames->GetValue())) {
        mNavBar->Remove(2);
        mNavBar->Remove(0);
    } else {
        mNavBar->Add(2, mPage == PAGE_DETAILS ? 13596 : 13595, COMMAND_DETAILS);
        mNavBar->AddAccept(COMMAND_ACCEPT);
    }
    if (mNames->GetValue() == PARK_OWNER) {
        if (!lbl_8061930C->GetOwnerStadium()->IsBuilt()) {
            mNavBar->Remove(2);
            mNavBar->Remove(0);
        } else {
            mNavBar->AddAccept(COMMAND_ACCEPT);
            mNavBar->Add(2, mPage == PAGE_DETAILS ? 13596 : 13595, COMMAND_DETAILS);
        }
        if (cFESettings::Get()->IsDynasty() || cFESettings::Get()->IsExhibition())
            mNavBar->Add(3, 23929, COMMAND_LOAD);
        else
            mNavBar->Remove(3);
    } else {
        mNavBar->Add(3, 15525, COMMAND_RANDOM);
    }
}

// Lists the winds: the usual one, one at random, and 0 to 30 miles an hour in steps of five. In
// the franchise mode it starts with the random one. The domes have no wind to pick.
void cFEStadium::FillWind(int park) {
    int speed = sWindSpeeds[park];
    mWindSpeeds->Clear();
    mWindSpeeds->Add(19751 + speed, 0);
    mWindSpeeds->Add(15504, 0);
    for (int textId = 19782; textId <= 19788; textId++)
        mWindSpeeds->Add(textId, 0);
    if (cFESettings::Get()->IsFranchise())
        mWindSpeeds->SetIndex(1);
    else
        mWindSpeeds->SetIndex(0);
    if (park == BALLPARK_ASTR || park == BALLPARK_MIN || park == BALLPARK_TB ||
        park == BALLPARK_OLYM) {
        mWindDirectionRow->SetEnabled(false);
        mWindSpeedRow->SetEnabled(false);
    } else {
        mWindDirectionRow->SetEnabled(true);
        mWindSpeedRow->SetEnabled(true);
    }
}

// Lists the patterns that the grass can be mowed in, the first of them one at random. Some ballparks
// have only that one, those with artificial turf have only one that is theirs, and the one that the
// user has built starts with the pattern it was built with.
void cFEStadium::FillMowPatterns(int park) {
    mMowPatterns->Clear();
    if (IsNeutralBallpark(park) || park == FIRST_A_BALLPARK || park == PARK_SPRING_1 ||
        park == PARK_SPRING_2 || park == BALLPARK_RFK || park == BALLPARK_BOS ||
        park == BALLPARK_NYY) {
        mMowPatterns->Add(15525, kMowPatternNone);
        mMowPatterns->SelectValue(kMowPatternNone);
        mMowPatternSpin->SetEnabled(false);
        gAssetManager->SetMowPattern(kMowPatternNone);
    } else if (park == BALLPARK_HIRA || park == BALLPARK_OLYM || park == BALLPARK_ASTR ||
               park == BALLPARK_TB || park == BALLPARK_TOR || park == BALLPARK_MIN ||
               park == BALLPARK_VETE) {
        mMowPatterns->Add(5363, kMowPattern3);
        mMowPatterns->SelectValue(kMowPattern3);
        mMowPatternSpin->SetEnabled(false);
        gAssetManager->SetMowPattern(kMowPattern3);
    } else {
        mMowPatterns->Add(15525, kMowPatternNone);
        mMowPatterns->Add(5370, kMowPattern0);
        mMowPatterns->Add(5371, kMowPattern1);
        mMowPatterns->Add(23711, kMowPattern2);
        mMowPatternSpin->SetEnabled(true);
        if (cFESettings::Get()->IsOwner() && park == PARK_OWNER &&
            lbl_8061930C->GetOwnerStadium()->IsBuilt()) {
            switch (lbl_8061930C->GetOwnerStadium()->GetOptions(9)->GetSelection()) {
            case 0:
                mMowPatterns->SelectValue(kMowPattern0);
                gAssetManager->SetMowPattern(kMowPattern0);
                return;
            case 1:
                mMowPatterns->SelectValue(kMowPattern1);
                gAssetManager->SetMowPattern(kMowPattern1);
                return;
            }
        }
        mMowPatterns->SelectValue(kMowPatternNone);
        gAssetManager->SetMowPattern(kMowPatternNone);
    }
}

// Whether the picture and the facts of a locked ballpark show anyway.
int IsRewardStadiumKnown(int reward) {
    return sRewardKnown[reward];
}

// Goes to one of the ballparks that are not locked, at any time of day.
void cFEStadium::PickRandom() {
    int park = mUnlocked[GetRandom(mUnlockedCount)];
    mNames->SelectValue(park);
    int time = GetRandom(NUM_TIMES);
    FillWind(park);
    mWindDirections->SetIndex(sWindDirections[park]);
    FillTimes(park, time, mTimes, mTimeRow);
    ShowLogos(park);
    if (mMenu->GetRow() == 0 && mTimes->GetCount() == 1)
        mMenu->SetRow(1);
    FillMowPatterns(park);
    cFEPictureFader::Get()->Clear();
    ShowPictures();
    if (mPage == PAGE_DETAILS)
        ShowDetails();
}

// Only the controllers of the two sides can use the screen.
bool cFEStadium::IsPadAllowed(int pad) {
    if (pad == mPads[0] || pad == mPads[1])
        return true;
    return false;
}
