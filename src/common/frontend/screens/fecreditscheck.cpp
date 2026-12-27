#include "common/frontend/screens/fecreditscheck.h"

#include "common/assetmanager/texturesetsource.h"
#include "common/clamp.h"
#include "common/database/databaseindex.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/mvppoints.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"

#include <stdio.h>

// The ways to list the credits, by the kind of game that earns them.
enum eCreditCategory { CREDITS_GAMES, CREDITS_SHOWDOWN, CREDITS_MINIGAMES, CREDITS_ALL };

// The pictures that go with the goals: four icons, the logo of the club or the face of the batter
// that has to be beaten, and none for a number that is no goal.
enum eCreditPicture {
    PICTURE_PITCHING,
    PICTURE_BATTING,
    PICTURE_GAME,
    PICTURE_RUNNING,
    PICTURE_LOGO,
    PICTURE_FACE,
    PICTURE_NONE
};

// The names of the goals and their pictures.
const int cFECreditsCheck::sTextIds[NUM_POINTS_GOALS] = {
    17900, 17902, 17903, 17904, 17905, 17906, 17907, 22010, 22012, 22013, 22014, 17908, 17909,
    17910, 17911, 17913, 17914, 22015, 22016, 17945, 17946, 22017, 22018, 17953, 22019, 17947,
    17948, 17949, 17950, 17951, 17952, 22020, 17954, 22021, 22022, 17955, 17956, 22023, 22024,
    22025, 22026, 22027, 22028, 22029, 22030, 22031, 22032, 22033, 22034, 22035, 22036, 22037,
    22038, 17958, 20149, 20154, 22039, 22040, 22041, 22042, 22043, 20155, 20148, 20159, 20150,
    20151, 20152, 20153, 22044, 20156, 20157, 20158, 20160, 20162, 23600, 23601, 23602, 23603,
    23604, 23609, 23608, 23607, 23606, 23605, 23610, 23611, 23612, 23613, 23614, 23619, 23618,
    23617, 23616, 23615, 23900, 23901, 23902, 23903, 23904, 23624, 23623, 23622, 23621, 23620
};
const unsigned int cFECreditsCheck::sPictures[NUM_POINTS_GOALS] = {
    PICTURE_GAME, PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING,
    PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING, PICTURE_PITCHING, PICTURE_PITCHING,
    PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING,
    PICTURE_RUNNING, PICTURE_RUNNING, PICTURE_RUNNING, PICTURE_PITCHING, PICTURE_LOGO,
    PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO,
    PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO,
    PICTURE_LOGO, PICTURE_LOGO, PICTURE_LOGO, PICTURE_GAME, PICTURE_GAME, PICTURE_GAME,
    PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE,
    PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE,
    PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE,
    PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE,
    PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE,
    PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE, PICTURE_FACE,
    PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING,
    PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING, PICTURE_BATTING,
    PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING,
    PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING,
    PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING,
    PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING, PICTURE_PITCHING
};

// The goals of each category.
const int cFECreditsCheck::sAllGoals[NUM_POINTS_GOALS] = {
    GOAL_EXTRA_INNING_WIN, GOAL_TEN_RUNS, GOAL_TWO_HOME_RUNS, GOAL_GRAND_SLAM, GOAL_BAT_600,
    GOAL_BAT_800, GOAL_BAT_1000, GOAL_TRIPLE, GOAL_TEN_STRIKEOUTS, GOAL_FIFTEEN_STRIKEOUTS,
    GOAL_TWENTY_STRIKEOUTS, GOAL_COMPLETE_GAME, GOAL_SHUTOUT, GOAL_NO_HITTER, GOAL_PERFECT_GAME,
    GOAL_STEAL_HOME, GOAL_TWO_STEALS, GOAL_FOUR_TEAM_STEALS, GOAL_THROW_OUT_AT_HOME,
    GOAL_BEAT_NYY, GOAL_BEAT_BOS, GOAL_BEAT_FLA, GOAL_BEAT_HOU, GOAL_BEAT_CHC, GOAL_BEAT_PHI,
    GOAL_BEAT_ANA, GOAL_BEAT_SF, GOAL_BEAT_SEA, GOAL_BEAT_NYM, GOAL_BEAT_TOR, GOAL_BEAT_BAL,
    GOAL_BEAT_LA, GOAL_BEAT_ATL, GOAL_BEAT_TEX, GOAL_BEAT_MIN, GOAL_MINORS_LEVEL_1,
    GOAL_MINORS_LEVEL_2, GOAL_MINORS_LEVEL_3, GOAL_SHOWDOWN_DOWD, GOAL_SHOWDOWN_BURNITZ,
    GOAL_SHOWDOWN_FINLEY, GOAL_SHOWDOWN_GONZALEZ, GOAL_SHOWDOWN_ABREU, GOAL_SHOWDOWN_BELTRAN,
    GOAL_SHOWDOWN_BELTRE, GOAL_SHOWDOWN_BLALOCK, GOAL_SHOWDOWN_CABRERA, GOAL_SHOWDOWN_CASTILLA,
    GOAL_SHOWDOWN_DUNN, GOAL_SHOWDOWN_GLAUS, GOAL_SHOWDOWN_LOWELL, GOAL_SHOWDOWN_ALOU,
    GOAL_SHOWDOWN_CHAVEZ, GOAL_SHOWDOWN_PUJOLS, GOAL_SHOWDOWN_THOME, GOAL_SHOWDOWN_GIAMBI,
    GOAL_SHOWDOWN_CHOI, GOAL_SHOWDOWN_ORTIZ, GOAL_SHOWDOWN_BURRELL, GOAL_SHOWDOWN_DYE,
    GOAL_SHOWDOWN_EDMONDS, GOAL_SHOWDOWN_SOSA, GOAL_SHOWDOWN_RODRIGUEZ, GOAL_SHOWDOWN_RAMIREZ,
    GOAL_SHOWDOWN_SEXSON, GOAL_SHOWDOWN_LOPEZ, GOAL_SHOWDOWN_DELGADO, GOAL_SHOWDOWN_THOMAS,
    GOAL_SHOWDOWN_BIGGIO, GOAL_SHOWDOWN_BAGWELL, GOAL_SHOWDOWN_SHEFFIELD,
    GOAL_SHOWDOWN_PALMEIRO, GOAL_SHOWDOWN_BOONE, GOAL_SHOWDOWN_HELTON, GOAL_BATTING_MINIGAME,
    GOAL_BATTING_MINIGAME + 1, GOAL_BATTING_MINIGAME + 2, GOAL_BATTING_MINIGAME + 3,
    GOAL_BATTING_MINIGAME + 4, GOAL_BATTING_MINIGAME_COUNT, GOAL_BATTING_MINIGAME_COUNT + 1,
    GOAL_BATTING_MINIGAME_COUNT + 2, GOAL_BATTING_MINIGAME_COUNT + 3,
    GOAL_BATTING_MINIGAME_COUNT + 4, GOAL_PITCHING_MINIGAME_1, GOAL_PITCHING_MINIGAME_1 + 1,
    GOAL_PITCHING_MINIGAME_1 + 2, GOAL_PITCHING_MINIGAME_1 + 3, GOAL_PITCHING_MINIGAME_1 + 4,
    GOAL_PITCHING_MINIGAME_1_COUNT, GOAL_PITCHING_MINIGAME_1_COUNT + 1,
    GOAL_PITCHING_MINIGAME_1_COUNT + 2, GOAL_PITCHING_MINIGAME_1_COUNT + 3,
    GOAL_PITCHING_MINIGAME_1_COUNT + 4, GOAL_PITCHING_MINIGAME_2, GOAL_PITCHING_MINIGAME_2 + 1,
    GOAL_PITCHING_MINIGAME_2 + 2, GOAL_PITCHING_MINIGAME_2 + 3, GOAL_PITCHING_MINIGAME_2 + 4,
    GOAL_PITCHING_MINIGAME_2_COUNT, GOAL_PITCHING_MINIGAME_2_COUNT + 1,
    GOAL_PITCHING_MINIGAME_2_COUNT + 2, GOAL_PITCHING_MINIGAME_2_COUNT + 3,
    GOAL_PITCHING_MINIGAME_2_COUNT + 4
};
const int cFECreditsCheck::sGameGoals[NUM_GAME_GOALS] = {
    GOAL_EXTRA_INNING_WIN, GOAL_TEN_RUNS, GOAL_TWO_HOME_RUNS, GOAL_GRAND_SLAM, GOAL_BAT_600,
    GOAL_BAT_800, GOAL_BAT_1000, GOAL_TRIPLE, GOAL_TEN_STRIKEOUTS, GOAL_FIFTEEN_STRIKEOUTS,
    GOAL_TWENTY_STRIKEOUTS, GOAL_COMPLETE_GAME, GOAL_SHUTOUT, GOAL_NO_HITTER, GOAL_PERFECT_GAME,
    GOAL_STEAL_HOME, GOAL_TWO_STEALS, GOAL_FOUR_TEAM_STEALS, GOAL_THROW_OUT_AT_HOME,
    GOAL_BEAT_NYY, GOAL_BEAT_BOS, GOAL_BEAT_FLA, GOAL_BEAT_HOU, GOAL_BEAT_CHC, GOAL_BEAT_PHI,
    GOAL_BEAT_ANA, GOAL_BEAT_SF, GOAL_BEAT_SEA, GOAL_BEAT_NYM, GOAL_BEAT_TOR, GOAL_BEAT_BAL,
    GOAL_BEAT_LA, GOAL_BEAT_ATL, GOAL_BEAT_TEX, GOAL_BEAT_MIN, GOAL_MINORS_LEVEL_1,
    GOAL_MINORS_LEVEL_2, GOAL_MINORS_LEVEL_3
};
const int cFECreditsCheck::sShowdownGoals[NUM_SHOWDOWN_GOALS] = {
    GOAL_SHOWDOWN_DOWD, GOAL_SHOWDOWN_BURNITZ, GOAL_SHOWDOWN_FINLEY, GOAL_SHOWDOWN_GONZALEZ,
    GOAL_SHOWDOWN_ABREU, GOAL_SHOWDOWN_BELTRAN, GOAL_SHOWDOWN_BELTRE, GOAL_SHOWDOWN_BLALOCK,
    GOAL_SHOWDOWN_CABRERA, GOAL_SHOWDOWN_CASTILLA, GOAL_SHOWDOWN_DUNN, GOAL_SHOWDOWN_GLAUS,
    GOAL_SHOWDOWN_LOWELL, GOAL_SHOWDOWN_ALOU, GOAL_SHOWDOWN_CHAVEZ, GOAL_SHOWDOWN_PUJOLS,
    GOAL_SHOWDOWN_THOME, GOAL_SHOWDOWN_GIAMBI, GOAL_SHOWDOWN_CHOI, GOAL_SHOWDOWN_ORTIZ,
    GOAL_SHOWDOWN_BURRELL, GOAL_SHOWDOWN_DYE, GOAL_SHOWDOWN_EDMONDS, GOAL_SHOWDOWN_SOSA,
    GOAL_SHOWDOWN_RODRIGUEZ, GOAL_SHOWDOWN_RAMIREZ, GOAL_SHOWDOWN_SEXSON, GOAL_SHOWDOWN_LOPEZ,
    GOAL_SHOWDOWN_DELGADO, GOAL_SHOWDOWN_THOMAS, GOAL_SHOWDOWN_BIGGIO, GOAL_SHOWDOWN_BAGWELL,
    GOAL_SHOWDOWN_SHEFFIELD, GOAL_SHOWDOWN_PALMEIRO, GOAL_SHOWDOWN_BOONE, GOAL_SHOWDOWN_HELTON
};
const int cFECreditsCheck::sMinigameGoals[NUM_MINIGAME_GOALS] = {
    GOAL_BATTING_MINIGAME, GOAL_BATTING_MINIGAME + 1, GOAL_BATTING_MINIGAME + 2,
    GOAL_BATTING_MINIGAME + 3, GOAL_BATTING_MINIGAME + 4, GOAL_BATTING_MINIGAME_COUNT,
    GOAL_BATTING_MINIGAME_COUNT + 1, GOAL_BATTING_MINIGAME_COUNT + 2,
    GOAL_BATTING_MINIGAME_COUNT + 3, GOAL_BATTING_MINIGAME_COUNT + 4, GOAL_PITCHING_MINIGAME_1,
    GOAL_PITCHING_MINIGAME_1 + 1, GOAL_PITCHING_MINIGAME_1 + 2, GOAL_PITCHING_MINIGAME_1 + 3,
    GOAL_PITCHING_MINIGAME_1 + 4, GOAL_PITCHING_MINIGAME_1_COUNT, GOAL_PITCHING_MINIGAME_1_COUNT
    + 1, GOAL_PITCHING_MINIGAME_1_COUNT + 2, GOAL_PITCHING_MINIGAME_1_COUNT + 3,
    GOAL_PITCHING_MINIGAME_1_COUNT + 4, GOAL_PITCHING_MINIGAME_2, GOAL_PITCHING_MINIGAME_2 + 1,
    GOAL_PITCHING_MINIGAME_2 + 2, GOAL_PITCHING_MINIGAME_2 + 3, GOAL_PITCHING_MINIGAME_2 + 4,
    GOAL_PITCHING_MINIGAME_2_COUNT, GOAL_PITCHING_MINIGAME_2_COUNT + 1,
    GOAL_PITCHING_MINIGAME_2_COUNT + 2, GOAL_PITCHING_MINIGAME_2_COUNT + 3,
    GOAL_PITCHING_MINIGAME_2_COUNT + 4
};

// Starts with nothing looked up or chosen.
cFECreditsCheck::cFECreditsCheck(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mScreenTitle = 0;
    mCell = 0;
    mCategorySpin = 0;
    mProfile = 0;
    mCategory = 0;
    mFirstRow = 0;
    mPictureRow = -1;
}

// Shows the user's name and credits, fills the choice of the category and lists the credits earned
// in games.
void cFECreditsCheck::OnEnter() {
    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* database = gDatabase;
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    mUser = Get("USER", true)->AsGroup();
    mScreenTitle = Get("SCREENTITLE", true)->AsText();
    mCell = Get("CELL", true)->AsGridGroup();
    mCategorySpin = Get("SG1", true)->AsSpinGroup();

    unsigned short name[9];
    char number[400];
    mProfile = database->GetSelectedStoredRow();
    database->CopyRowLabel(mProfile, name, 9);
    mUser->Get("USERNAME", true)->AsText()->SetText(name);
    sprintf(number, "%d", database->GetRowColumn(mProfile, PROFILE_CREDITS));
    mUser->Get("CREDITS", true)->AsText()->SetText(number);

    mCategory = CREDITS_GAMES;
    cFETextList* categories = mCategorySpin->Get("CATEGORY", true)->AsTextList();
    categories->Clear();
    categories->Add(16760, CREDITS_GAMES);
    categories->Add(16761, CREDITS_SHOWDOWN);
    categories->Add(23625, CREDITS_MINIGAMES);
    categories->Add(16766, CREDITS_ALL);
    categories->SetValue(mCategory);
    UpdateList();
    UpdatePictures();
}

// Follows the list as it scrolls: other rows in view need other pictures.
void cFECreditsCheck::Update() {
    cFEMenuScreen::Update();
    int row = mCell->GetFirstVisibleRow();
    if (row != mFirstRow) {
        mFirstRow = row;
        UpdatePictures();
    }
}

// Leaves the screen.
bool cFECreditsCheck::OnBack(int pad) {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in the list of credits.
bool cFECreditsCheck::OnUp(int pad) {
    UpdatePictures();
    mCell->OnUp();
    return true;
}

// Up was let go: the list of credits stops scrolling.
bool cFECreditsCheck::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of credits.
bool cFECreditsCheck::OnDown(int pad) {
    UpdatePictures();
    mCell->OnDown();
    return true;
}

// Down was let go: the list of credits stops scrolling.
bool cFECreditsCheck::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Turns the category back.
bool cFECreditsCheck::OnLeft(int pad) {
    mCategorySpin->OnPrevious(true);
    return true;
}

// Stops turning the category back.
bool cFECreditsCheck::OnLeftReleased(int pad) {
    mCategorySpin->OnPreviousReleased();
    return true;
}

// Turns the category on.
bool cFECreditsCheck::OnRight(int pad) {
    mCategorySpin->OnNext(true);
    return true;
}

// Stops turning the category on.
bool cFECreditsCheck::OnRightReleased(int pad) {
    mCategorySpin->OnNextReleased();
    return true;
}

// The pointer selects a row.
bool cFECreditsCheck::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        mCell->SetRow(column);
        return true;
    }
    return false;
}

// Another category was chosen: lists it and loads its pictures afresh.
void cFECreditsCheck::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mCategorySpin) {
        mCategory = spin->Get("CATEGORY", true)->AsTextList()->GetValue();
        cOnDemandManager::Get()->CancelLoads();
        cOnDemandManager::Get()->SetFileLimit(9);
        mPictureRow = -1;
        UpdateList();
        UpdatePictures();
    }
}

// Lists the goals of the category: the icon, the name, what it is worth, and for a goal that the
// user has reached a mark, another one if it can be reached again. With fewer than four goals the
// parts of the empty rows leave the screen, but the cell that goes with them is the one a row
// further down. No category has so few.
void cFECreditsCheck::UpdateList() {
    const int* goals = 0;
    int count = 0;
    if (mCategory == CREDITS_GAMES) {
        goals = sGameGoals;
        count = NUM_GAME_GOALS;
    } else if (mCategory == CREDITS_SHOWDOWN) {
        goals = sShowdownGoals;
        count = NUM_SHOWDOWN_GOALS;
    } else if (mCategory == CREDITS_MINIGAMES) {
        goals = sMinigameGoals;
        count = NUM_MINIGAME_GOALS;
    } else if (mCategory == CREDITS_ALL) {
        goals = sAllGoals;
        count = NUM_POINTS_GOALS;
    }

    mCell->SetRowCount(count, false);
    mCell->Init();
    for (int i = 0; i < count; ++i) {
        unsigned int picture = GetPicture(goals[i]);
        if (picture <= PICTURE_RUNNING)
            mCell->SetCellValue(i, 0, picture, FEELEMENT_SHAPE_LIST);
        mCell->SetCellText(i, 1, gLocale->GetText(sTextIds[goals[i]]),
                           FEELEMENT_TEXT_BUTTON);
        char points[400];
        sprintf(points, "%d", GetGoalPoints(goals[i]));
        mCell->SetCellText(i, 2, points, FEELEMENT_TEXT_BUTTON);
        if (gDatabase->TestRowBit(mProfile, goals[i]))
            mCell->SetCellValue(i, 3, IsRepeatableGoal(goals[i]) ? 1 : 0, FEELEMENT_SHAPE_LIST);
        else
            mCell->SetCellVisible(i, 3, false);
    }

    if (count > 4)
        GetPath("ART/SCROLLBAR")->SetVisible(true);
    else
        GetPath("ART/SCROLLBAR")->SetVisible(false);
    if (count <= 3) {
        mCell->SetCellVisible(4, 0, false);
        GetPath("ART/TEXTFIELDS/BLACK3")->SetVisible(false);
        GetPath("ART/CREDITSBOX/RT4")->SetVisible(false);
        GetPath("ART/CREDITSBOX/ORANGESTRIPE3")->SetVisible(false);
        GetPath("ART/CHECKBOXES/RT4")->SetVisible(false);
    } else {
        mCell->SetCellVisible(4, 0, true);
        GetPath("ART/TEXTFIELDS/BLACK3")->SetVisible(true);
        GetPath("ART/CREDITSBOX/RT4")->SetVisible(true);
        GetPath("ART/CREDITSBOX/ORANGESTRIPE3")->SetVisible(true);
        GetPath("ART/CHECKBOXES/RT4")->SetVisible(true);
    }
    if (count <= 2) {
        mCell->SetCellVisible(3, 0, false);
        GetPath("ART/TEXTFIELDS/BLACK2")->SetVisible(false);
        GetPath("ART/CREDITSBOX/RT3")->SetVisible(false);
        GetPath("ART/CREDITSBOX/ORANGESTRIPE2")->SetVisible(false);
        GetPath("ART/CHECKBOXES/RT3")->SetVisible(false);
    } else {
        mCell->SetCellVisible(3, 0, true);
        GetPath("ART/TEXTFIELDS/BLACK2")->SetVisible(true);
        GetPath("ART/CREDITSBOX/RT3")->SetVisible(true);
        GetPath("ART/CREDITSBOX/ORANGESTRIPE2")->SetVisible(true);
        GetPath("ART/CHECKBOXES/RT3")->SetVisible(true);
    }
    mCell->SetHighlightsRow(true);
    mCell->SetHighlighted(true);
}

// What a goal has for a picture.
unsigned int cFECreditsCheck::GetPicture(int goal) {
    if (goal < 0 || goal >= NUM_POINTS_GOALS)
        return PICTURE_NONE;
    return sPictures[goal];
}

// Shows the pictures of the rows in view: an icon, the logo of the club that has to be beaten, or
// the face of the batter. The first row with a face ends the update when the list has not moved.
// When it has moved up, the faces are loaded from the last row in view: but whether there is one to
// load is asked of the row that is as far from the top. In the list of all goals, where icons and
// faces meet, a row with an icon can lose it that way and get the face of Jon Dowd.
void cFECreditsCheck::UpdatePictures() {
    int visibleCount = mCell->GetVisibleRowCount();
    int firstRow = mCell->GetFirstVisibleRow();
    const int* goals = 0;
    int count = 0;
    if (mCategory == CREDITS_GAMES) {
        goals = sGameGoals;
        count = NUM_GAME_GOALS;
    } else if (mCategory == CREDITS_SHOWDOWN) {
        goals = sShowdownGoals;
        count = NUM_SHOWDOWN_GOALS;
    } else if (mCategory == CREDITS_MINIGAMES) {
        goals = sMinigameGoals;
        count = NUM_MINIGAME_GOALS;
    } else if (mCategory == CREDITS_ALL) {
        goals = sAllGoals;
        count = NUM_POINTS_GOALS;
    }

    for (int i = 0; i < MIN(count, visibleCount); ++i) {
        int row = firstRow + i;
        unsigned int picture = GetPicture(goals[row]);
        if (picture <= PICTURE_RUNNING) {
            cFEShape* face = mCell->GetCell(row, 0)->Get("PLAYERS", true)->AsShape();
            face->SetVisible(false);
            cOnDemandManager::Get()->RemoveShape(face);
            mCell->GetCell(row, 0)->Get("LOGO", true)->SetVisible(false);
            mCell->GetCell(row, 0)->Get("ICONS", true)->SetVisible(true);
        } else if (picture == PICTURE_LOGO) {
            cFEShape* face = mCell->GetCell(row, 0)->Get("PLAYERS", true)->AsShape();
            face->SetVisible(false);
            cOnDemandManager::Get()->RemoveShape(face);
            mCell->GetCell(row, 0)->Get("ICONS", true)->SetVisible(false);
            cFEShapeList* logo = mCell->GetCell(row, 0)->Get("LOGO", true)->AsShapeList();
            logo->SetVisible(true);
            switch (goals[row]) {
            case GOAL_BEAT_NYY:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_NY_YANKEES), false);
                break;
            case GOAL_BEAT_BOS:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_BOSTON), false);
                break;
            case GOAL_BEAT_FLA:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_FLORIDA), false);
                break;
            case GOAL_BEAT_HOU:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_HOUSTON), false);
                break;
            case GOAL_BEAT_CHC:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_CHI_CUBS), false);
                break;
            case GOAL_BEAT_PHI:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_PHILADELPHIA), false);
                break;
            case GOAL_BEAT_ANA:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_ANAHEIM), false);
                break;
            case GOAL_BEAT_SF:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_SAN_FRANCISCO), false);
                break;
            case GOAL_BEAT_SEA:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_SEATTLE), false);
                break;
            case GOAL_BEAT_NYM:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_NY_METS), false);
                break;
            case GOAL_BEAT_TOR:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_TORONTO), false);
                break;
            case GOAL_BEAT_BAL:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_BALTIMORE), false);
                break;
            case GOAL_BEAT_LA:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_LOS_ANGELES), false);
                break;
            case GOAL_BEAT_ATL:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_ATLANTA), false);
                break;
            case GOAL_BEAT_TEX:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_TEXAS), false);
                break;
            case GOAL_BEAT_MIN:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_MINNESOTA), false);
                break;
            default:
                logo->SelectTeam(cFESettings::GetTeamKey(TEAMID_NY_YANKEES), false);
                break;
            }
        } else if (picture == PICTURE_FACE) {
            if (mPictureRow == firstRow)
                break;
            int faceRow;
            if (mPictureRow < firstRow) {
                faceRow = row;
            } else {
                int rowsLeft = MIN(count, visibleCount) - i;
                int rowAbove = firstRow - 1;
                faceRow = rowAbove + rowsLeft;
            }
            mCell->GetCell(faceRow, 0)->Get("LOGO", true)->SetVisible(false);
            mCell->GetCell(faceRow, 0)->Get("ICONS", true)->SetVisible(false);
            cFEShape* face = mCell->GetCell(faceRow, 0)->Get("PLAYERS", true)->AsShape();
            unsigned int player;
            switch (goals[faceRow]) {
            case GOAL_SHOWDOWN_DOWD:
                player = HashScopedTableKey("Jon", "Dowd");
                break;
            case GOAL_SHOWDOWN_BURNITZ:
                player = HashScopedTableKey("Jeromy", "Burnitz");
                break;
            case GOAL_SHOWDOWN_FINLEY:
                player = HashScopedTableKey("Steve", "Finley");
                break;
            case GOAL_SHOWDOWN_GONZALEZ:
                player = HashScopedTableKey("Luis", "Gonzalez");
                break;
            case GOAL_SHOWDOWN_ABREU:
                player = HashScopedTableKey("Bobby", "Abreu");
                break;
            case GOAL_SHOWDOWN_BELTRAN:
                player = HashScopedTableKey("Carlos", "Beltran");
                break;
            case GOAL_SHOWDOWN_BELTRE:
                player = HashScopedTableKey("Adrian", "Beltre");
                break;
            case GOAL_SHOWDOWN_BLALOCK:
                player = HashScopedTableKey("Hank", "Blalock");
                break;
            case GOAL_SHOWDOWN_CABRERA:
                player = HashScopedTableKey("Miguel", "Cabrera");
                break;
            case GOAL_SHOWDOWN_CASTILLA:
                player = HashScopedTableKey("Vinny", "Castilla");
                break;
            case GOAL_SHOWDOWN_DUNN:
                player = HashScopedTableKey("Adam", "Dunn");
                break;
            case GOAL_SHOWDOWN_GLAUS:
                player = HashScopedTableKey("Troy", "Glaus");
                break;
            case GOAL_SHOWDOWN_LOWELL:
                player = HashScopedTableKey("Mike", "Lowell");
                break;
            case GOAL_SHOWDOWN_ALOU:
                player = HashScopedTableKey("Moises", "Alou");
                break;
            case GOAL_SHOWDOWN_CHAVEZ:
                player = HashScopedTableKey("Eric", "Chavez");
                break;
            case GOAL_SHOWDOWN_PUJOLS:
                player = HashScopedTableKey("Albert", "Pujols");
                break;
            case GOAL_SHOWDOWN_THOME:
                player = HashScopedTableKey("Jim", "Thome");
                break;
            case GOAL_SHOWDOWN_GIAMBI:
                player = HashScopedTableKey("Jason", "Giambi");
                break;
            case GOAL_SHOWDOWN_CHOI:
                player = HashScopedTableKey("Hee Seop", "Choi");
                break;
            case GOAL_SHOWDOWN_ORTIZ:
                player = HashScopedTableKey("David", "Ortiz");
                break;
            case GOAL_SHOWDOWN_BURRELL:
                player = HashScopedTableKey("Pat", "Burrell");
                break;
            case GOAL_SHOWDOWN_DYE:
                player = HashScopedTableKey("Jermaine", "Dye");
                break;
            case GOAL_SHOWDOWN_EDMONDS:
                player = HashScopedTableKey("Jim", "Edmonds");
                break;
            case GOAL_SHOWDOWN_SOSA:
                player = HashScopedTableKey("Sammy", "Sosa");
                break;
            case GOAL_SHOWDOWN_RODRIGUEZ:
                player = HashScopedTableKey("Alex", "Rodriguez");
                break;
            case GOAL_SHOWDOWN_RAMIREZ:
                player = HashScopedTableKey("Manny", "Ramirez");
                break;
            case GOAL_SHOWDOWN_SEXSON:
                player = HashScopedTableKey("Richie", "Sexson");
                break;
            case GOAL_SHOWDOWN_LOPEZ:
                player = HashScopedTableKey("Javy", "Lopez");
                break;
            case GOAL_SHOWDOWN_DELGADO:
                player = HashScopedTableKey("Carlos", "Delgado");
                break;
            case GOAL_SHOWDOWN_THOMAS:
                player = HashScopedTableKey("Frank", "Thomas");
                break;
            case GOAL_SHOWDOWN_BIGGIO:
                player = HashScopedTableKey("Craig", "Biggio");
                break;
            case GOAL_SHOWDOWN_BAGWELL:
                player = HashScopedTableKey("Jeff", "Bagwell");
                break;
            case GOAL_SHOWDOWN_SHEFFIELD:
                player = HashScopedTableKey("Gary", "Sheffield");
                break;
            case GOAL_SHOWDOWN_PALMEIRO:
                player = HashScopedTableKey("Rafael", "Palmeiro");
                break;
            case GOAL_SHOWDOWN_BOONE:
                player = HashScopedTableKey("Bret", "Boone");
                break;
            case GOAL_SHOWDOWN_HELTON:
                player = HashScopedTableKey("Todd", "Helton");
                break;
            default:
                player = HashScopedTableKey("Jon", "Dowd");
                break;
            }
            cOnDemandManager::Get()->RemoveShape(face);
            face->SetVisible(false);
            cOnDemandManager::Get()->LoadFaceByKey(face, player);
        }
    }
    mPictureRow = firstRow;
}
