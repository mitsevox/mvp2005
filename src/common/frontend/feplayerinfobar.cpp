#include "common/frontend/feplayerinfobar.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/happiness.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/leagues.h"
#include "common/database/pitches.h"
#include "common/database/playerposition.h"
#include "common/database/season.h"
#include "common/database/staff.h"
#include "common/frontend/febutton.h"
#include "common/frontend/fechoices.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fepanel.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// A page of the bar: its title, the group of a side that shows it, and the page that takes its
// place when a pitcher follows a batter there or the other way round.
struct cPlayerInfoPage {
    int mTitle;
    char mName[16];
    int mOtherPage;
};

// The titles of the pages that not every player or every game has.
enum {
    PAGE_CONTRACT = 7255,
    PAGE_SCOUTING = 11997,
    PAGE_BATTER_CAREER = 20275,
    PAGE_PITCHER_CAREER = 20276
};

// The columns that are fractions, which have numbers of their own: of a player and of a pitcher.
enum { FRACTION_HEIGHT, FRACTION_WEIGHT };
enum { FRACTION_FASTBALL, FRACTION_PITCH2, FRACTION_PITCH3, FRACTION_PITCH4, FRACTION_PITCH5 };

// The pages of a batter.
static cPlayerInfoPage sBatterPages[] = {
    { 20273, "BATTERSTATS", 3 },
    { PAGE_BATTER_CAREER, "BCAREERSTATS", 4 },
    { 9311, "BATTING", 5 },
    { 14949, "BATTERRATINGS", 6 },
    { 7071, "BATTINGCHARTS", 7 },
    { PAGE_SCOUTING, "SCOUTING", 8 },
    { PAGE_CONTRACT, "CONTRACT", 9 }
};

// The pages of a pitcher, who has those of a batter too.
static cPlayerInfoPage sPitcherPages[] = {
    { 20274, "PITCHERSTATS", 0 },
    { PAGE_PITCHER_CAREER, "PCAREERSTATS", 1 },
    { 9310, "PITCHING", 2 },
    { 20273, "BATTERSTATS", 0 },
    { PAGE_BATTER_CAREER, "BCAREERSTATS", 1 },
    { 9311, "BATTING", 2 },
    { 14949, "BATTERRATINGS", 3 },
    { 7071, "BATTINGCHARTS", 4 },
    { PAGE_SCOUTING, "SCOUTING", 5 },
    { PAGE_CONTRACT, "CONTRACT", 6 }
};

// Shows the parts of a player's happiness as numbers. The debug menu turns it on.
bool gShowHappinessDebug = false;

// The roles that a contract promises, and the levels of play in front of them.
namespace {
const int sHitterRoleTexts[NUM_HITTER_ROLES] = { 16199, 16202, 16201, 16200 };
const int sPitcherRoleTexts[NUM_PITCHER_ROLES] = { 16205, 16204, 16203, 20031, 16206 };
const int sPromisedLevelTexts[] = { 16311, 16312, 16313, 23066 };
}

// The bar starts out empty, with no side selected.
cFEPlayerInfoBar::cFEPlayerInfoBar(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTakesButtons = false;
    mShowArrows = false;
    mPicksSide = false;
    mKeepsMovie = false;
    mWasShown = false;
    mKeepsStatSet = false;
    mTitlesDark = false;
    mPages[SIDE_LEFT] = -1;
    mPages[SIDE_RIGHT] = -1;
    mPitchers[SIDE_LEFT] = 0;
    mPitchers[SIDE_RIGHT] = 0;
    mPlayer1 = 0;
    mPlayer2 = 0;
    mOnClose = 0;
    mGame = 0;
    mTeamSide1 = NO_TEAM_SIDE;
    mTeamSide2 = NO_TEAM_SIDE;
    mSelectedSide = SIDE_NONE;
    mPanels[SIDE_LEFT] = 0;
    mPanels[SIDE_RIGHT] = 0;
    mController = PAD_ANY;
    mArrowsShown[SIDE_LEFT] = true;
    mArrowsShown[SIDE_RIGHT] = true;
}

// Stops loading the faces.
void cFEPlayerInfoBar::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Fills the lists of the pitches and of the pages, and hides both sides.
void cFEPlayerInfoBar::Init() {
    cFEMenuScreen::Init();
    cFEGridGroup* leftPitches = Get("LEFTPLAYER", true)
                                    ->AsGroup()
                                    ->Get("PITCHING", true)
                                    ->AsGroup()
                                    ->Get("CELL3", true)
                                    ->AsGridGroup();
    cFEGridGroup* rightPitches = Get("RIGHTPLAYER", true)
                                     ->AsGroup()
                                     ->Get("PITCHING", true)
                                     ->AsGroup()
                                     ->Get("CELL3", true)
                                     ->AsGridGroup();
    for (int row = 3; row <= 6; row++) {
        cFETextList* left =
            leftPitches->GetCell(row, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
        cFETextList* right =
            rightPitches->GetCell(row, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
        RefillTextList(left);
        RefillTextList(right);
    }
    FillPageLists();
    cOnDemandManager::Get()->SetFileLimit(9);
    SetVisible(false);
    SetEnabled(false);
    Get("LEFTPLAYER", true)->SetVisible(false);
    Get("RIGHTPLAYER", true)->SetVisible(false);
}

// Fills the lists of page titles of both sides. The careers only show outside a game, the scout's
// report outside a game in a franchise, but not on the retirement screen, and the contract where
// CanSeeContract allows it.
void cFEPlayerInfoBar::FillPageLists() {
    int i = 0;
    int inGame = cFEManager::Get()->GetInGame();
    cFEGroup* left = Get("LEFTPLAYER", true)->AsGroup()->Get("HSPIN", true)->AsGroup();
    cFEGroup* right = Get("RIGHTPLAYER", true)->AsGroup()->Get("HSPIN", true)->AsGroup();

    cFETextList* leftList = left->Get("BATTERS", true)->AsTextList();
    cFETextList* rightList = right->Get("BATTERS", true)->AsTextList();
    leftList->Clear();
    rightList->Clear();
    for (i = 0; i < FE_NUM_ELEMENTS(sBatterPages); i++) {
        bool onLeft = true;
        bool onRight = true;
        if (sBatterPages[i].mTitle == PAGE_SCOUTING && cFESettings::Get()->mData.mIsRetirement)
            continue;
        if (sBatterPages[i].mTitle == PAGE_BATTER_CAREER
            || sBatterPages[i].mTitle == PAGE_PITCHER_CAREER
            || sBatterPages[i].mTitle == PAGE_SCOUTING) {
            if (inGame)
                continue;
            if (sBatterPages[i].mTitle == PAGE_SCOUTING) {
                onLeft = cFESettings::Get()->IsFranchise();
                onRight = cFESettings::Get()->IsFranchise();
            }
        }
        if (sBatterPages[i].mTitle == PAGE_CONTRACT) {
            onLeft = CanSeeContract(GetPlayer1());
            onRight = CanSeeContract(GetPlayer2());
        }
        if (onLeft)
            leftList->Add(sBatterPages[i].mTitle, 0);
        if (onRight)
            rightList->Add(sBatterPages[i].mTitle, 0);
    }

    leftList = left->Get("PITCHERS", true)->AsTextList();
    rightList = right->Get("PITCHERS", true)->AsTextList();
    leftList->Clear();
    rightList->Clear();
    for (i = 0; i < FE_NUM_ELEMENTS(sPitcherPages); i++) {
        bool onLeft = true;
        bool onRight = true;
        if (sPitcherPages[i].mTitle == PAGE_SCOUTING && cFESettings::Get()->mData.mIsRetirement)
            continue;
        if (sPitcherPages[i].mTitle == PAGE_BATTER_CAREER
            || sPitcherPages[i].mTitle == PAGE_PITCHER_CAREER
            || sPitcherPages[i].mTitle == PAGE_SCOUTING) {
            if (inGame)
                continue;
            if (sPitcherPages[i].mTitle == PAGE_SCOUTING) {
                onLeft = cFESettings::Get()->IsFranchise();
                onRight = cFESettings::Get()->IsFranchise();
            }
        }
        if (sPitcherPages[i].mTitle == PAGE_CONTRACT) {
            onLeft = CanSeeContract(GetPlayer1());
            onRight = CanSeeContract(GetPlayer2());
        }
        if (onLeft)
            leftList->Add(sPitcherPages[i].mTitle, 0);
        if (onRight)
            rightList->Add(sPitcherPages[i].mTitle, 0);
    }
}

// With panels there is no selected side: the lights follow the controllers of the two users.
void cFEPlayerInfoBar::Update() {
    cFEMenuScreen::Update();
    if (HasPanels())
        SelectSide(SIDE_NONE, false);
}

// Fills the bar with players of a game, and selects a side that has one when the user does not
// pick the side.
void cFEPlayerInfoBar::ShowGamePlayers(cBackend* game, int side1, int player1, int side2,
                                       int player2, bool takesButtons, int set,
                                       CloseFunction onClose, int unused, bool showArrows,
                                       bool picksSide, bool unused2, bool keepsStatSet,
                                       const bool hideFade) {
    if (!mWasShown) {
        mWasShown = true;
        if (cFEMoviePlayer::Get()->IsPaused())
            mKeepsMovie = true;
    }
    mTakesButtons = takesButtons;
    mShowArrows = showArrows;
    mPicksSide = picksSide;
    mKeepsStatSet = keepsStatSet;
    if (hideFade) {
        Get("LEFTPLAYER", true)
            ->AsGroup()
            ->Get("BACKART", true)
            ->AsGroup()
            ->Get("BLACKFADE3", true)
            ->SetVisible(false);
        Get("RIGHTPLAYER", true)
            ->AsGroup()
            ->Get("BACKART", true)
            ->AsGroup()
            ->Get("BLACKFADE3", true)
            ->SetVisible(false);
    }
    mGame = game;
    mOnClose = onClose;
    mTeamSide1 = side1;
    mTeamSide2 = side2;
    mStatSet = set;
    mPlayer1 = player1;
    mPlayer2 = player2;
    if (!mPicksSide) {
        if (mPlayer1) {
            if (GetSelectedSide() != SIDE_LEFT)
                SelectSide(SIDE_LEFT, true);
        } else if (mPlayer2) {
            if (GetSelectedSide() != SIDE_RIGHT)
                SelectSide(SIDE_RIGHT, true);
        } else {
            if (GetSelectedSide() != SIDE_NONE)
                SelectSide(SIDE_NONE, true);
        }
    } else if (HasPanels()) {
        SelectSide(SIDE_NONE, true);
    }
    if (!mShowArrows) {
        ShowArrows(SIDE_LEFT, false);
        ShowArrows(SIDE_RIGHT, false);
    }
    FillPageLists();
    ShowSides();
    ShowPages();
    if (mTitlesDark) {
        GetPath("LEFTPLAYER/HSPIN/SG1/BATTERS")->SetHighlighted(false);
        GetPath("LEFTPLAYER/HSPIN/SG1/PITCHERS")->SetHighlighted(false);
        GetPath("RIGHTPLAYER/HSPIN/SG1/BATTERS")->SetHighlighted(false);
        GetPath("RIGHTPLAYER/HSPIN/SG1/PITCHERS")->SetHighlighted(false);
    }
}

// Fills the bar with players from the database, and selects a side that has one when the user does
// not pick the side. In a game the left one counts as a visitor and the right one as a home player.
void cFEPlayerInfoBar::ShowPlayers(unsigned int player1, unsigned int player2, bool takesButtons,
                                   int set, CloseFunction onClose, int unused, bool showArrows,
                                   bool picksSide, bool showHappiness, const bool keepsStatSet) {
    if (!mWasShown) {
        mWasShown = true;
        if (cFEMoviePlayer::Get()->IsPaused() == 1)
            mKeepsMovie = true;
    }
    mTakesButtons = takesButtons;
    mShowArrows = showArrows;
    mPicksSide = picksSide;
    mGame = 0;
    mShowHappiness = showHappiness;
    mTeamSide1 = TEAM_AWAY;
    mKeepsStatSet = keepsStatSet;
    mTeamSide2 = TEAM_HOME;
    mPlayer1 = player1;
    mPlayer2 = player2;
    mOnClose = onClose;
    mStatSet = set;
    if (!mPicksSide) {
        if (mPlayer1) {
            if (GetSelectedSide() != SIDE_LEFT)
                SelectSide(SIDE_LEFT, true);
        } else if (mPlayer2) {
            if (GetSelectedSide() != SIDE_RIGHT)
                SelectSide(SIDE_RIGHT, true);
        } else {
            if (GetSelectedSide() != SIDE_NONE)
                SelectSide(SIDE_NONE, true);
        }
    } else if (HasPanels()) {
        SelectSide(SIDE_NONE, true);
    }
    ShowArrows(SIDE_LEFT, mShowArrows);
    ShowArrows(SIDE_RIGHT, mShowArrows);
    if (!cFEManager::Get()->GetInGame()) {
        ShowHappiness(SIDE_LEFT, mShowHappiness);
        ShowHappiness(SIDE_RIGHT, mShowHappiness);
    }
    Get("LEFTPLAYER", true)->AsGroup()->Get("FACE", true)->SetVisible(false);
    Get("RIGHTPLAYER", true)->AsGroup()->Get("FACE", true)->SetVisible(false);
    FillPageLists();
    ShowSides();
    ShowPages();
    if (mTitlesDark) {
        GetPath("LEFTPLAYER/HSPIN/SG1/BATTERS")->SetHighlighted(false);
        GetPath("LEFTPLAYER/HSPIN/SG1/PITCHERS")->SetHighlighted(false);
        GetPath("RIGHTPLAYER/HSPIN/SG1/BATTERS")->SetHighlighted(false);
        GetPath("RIGHTPLAYER/HSPIN/SG1/PITCHERS")->SetHighlighted(false);
    }
}

// Shows each player that there is, with an animation when his side was hidden, and hides the whole
// bar when there is nobody. The movie behind the bar stops while it is up.
void cFEPlayerInfoBar::ShowSides() {
    cFEGroup* left = Get("LEFTPLAYER", true)->AsGroup();
    cFEGroup* right = Get("RIGHTPLAYER", true)->AsGroup();
    if (!mPlayer1) {
        left->SetVisible(false);
        left->SetEnabled(false);
        FindAnim("SHOWLEFT")->mPlaying = 0;
    } else if (!left->IsVisible()) {
        FindAnim("SHOWLEFT")->Start();
    }
    if (!mPlayer2) {
        right->SetVisible(false);
        right->SetEnabled(false);
        FindAnim("SHOWRIGHT")->mPlaying = 0;
    } else if (!right->IsVisible()) {
        FindAnim("SHOWRIGHT")->Start();
    }
    if (!mPlayer1 && !mPlayer2) {
        SetVisible(false);
        SetEnabled(false);
        PauseMovie(false);
    } else if (mPlayer1 && mPlayer2) {
        SetVisible(true);
        SetEnabled(true);
        PauseMovie(true);
        ShowPlayer(left, mPlayer1, mStatSet);
        ShowFace(left->Get("FACE", true)->AsShape(), mPlayer1);
        ShowPlayer(right, mPlayer2, mStatSet);
        ShowFace(right->Get("FACE", true)->AsShape(), mPlayer2);
    } else if (mPlayer1) {
        SetVisible(true);
        SetEnabled(true);
        PauseMovie(true);
        ShowPlayer(left, mPlayer1, mStatSet);
        if (mTakesButtons)
            SelectSide(SIDE_LEFT, false);
        ShowFace(left->Get("FACE", true)->AsShape(), mPlayer1);
    } else {
        SetVisible(true);
        SetEnabled(true);
        PauseMovie(true);
        ShowPlayer(right, mPlayer2, mStatSet);
        if (mTakesButtons)
            SelectSide(SIDE_RIGHT, false);
        ShowFace(right->Get("FACE", true)->AsShape(), mPlayer2);
    }
}

// Which club of the game the player on a side is with (TeamSide).
int cFEPlayerInfoBar::GetTeamSide(cFEGroup* side) {
    if (side == Get("LEFTPLAYER", true)->AsGroup())
        return mTeamSide1;
    if (side == Get("RIGHTPLAYER", true)->AsGroup())
        return mTeamSide2;
    return TEAM_HOME;
}

// Fills one side: who the player is and what he looks like, in the colours of his club or in those
// of no club, and all of his pages. Outside a game this year's statistics become those of last
// year in the offseason, and those of a minor leaguer's own level.
// EA's mistake: with gShowHappinessDebug on, a player of a game that is on has his star level read
// through a database pointer that is still 0.
void cFEPlayerInfoBar::ShowPlayer(cFEGroup* side, unsigned int player, int set) {
    unsigned short name[100];
    char text[100];
    cDatabaseTableManager* database = 0;
    cFEGridGroup* grid = side->Get("TOPINFO", true)->AsGroup()->Get("CELL1", true)->AsGridGroup();
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    unsigned int team;
    FindPlayerTeam(&teams, &teamSide, player);
    if (teams)
        mGame = lbl_806192E0->mGames[0];
    if (mGame) {
        teamSide = GetTeamSide(side);
        teams = mGame->mGame.GetState()->mTeams;
        team = mGame->GetTeam(teamSide)->GetTeamID();
    } else {
        database = lbl_8061930C;
        team = database->GetPlayerTeam(player);
        if (set == STATS_THIS_YEAR) {
            if (!mKeepsStatSet && team)
                set = GetLevelStatSet(database->GetTeamLevel(team), 1);
            if (set == STATS_THIS_YEAR && cSeason::Get()->IsOffseason())
                set = STATS_LAST_YEAR;
        }
    }
    if (team) {
        if (side->Find("CAPLARGE", true))
            side->Get("CAPLARGE", true)->AsShapeList()->SelectTeam(team, false);
        if (side->Find("TEAMBAR", true))
            side->Get("TEAMBAR", true)->AsShapeList()->SelectTeam(team, false);
        if (side->Find("TEAMGRAD", true))
            side->Get("TEAMGRAD", true)->AsShapeList()->SelectTeam(team, false);
    } else {
        char texture[5];
        if (side->Find("CAPLARGE", true)) {
            sprintf(texture, "%c%3d", 'g', 999);
            side->Get("CAPLARGE", true)->AsShapeList()->SetTexture(texture, true);
        }
        if (side->Find("TEAMBAR", true)) {
            sprintf(texture, "%c%3d", 'e', 999);
            side->Get("TEAMBAR", true)->AsShapeList()->SetTexture("e999", true);
        }
        if (side->Find("TEAMGRAD", true)) {
            sprintf(texture, "%c%3d", 'd', 999);
            side->Get("TEAMGRAD", true)->AsShapeList()->SetTexture("d999", true);
        }
    }

    if (mGame)
        FormatPlayerName(name, mGame, teamSide, player, FENAME_INITIAL | FENAME_DROP_FIRST);
    else
        FormatPlayerName(name, player, FENAME_INITIAL | FENAME_DROP_FIRST);
    side->Get("PLAYERNAME", true)->AsText()->SetText(name);
    int position = GetPlayerAttribute(teams, PLAYERATTRIB_PRIMARY_POSITION, teamSide, player);
    side->Get("POSITION", true)->AsText()->SetText(GetPositionName(position));
    if (!cFEManager::Get()->GetInGame())
        ::ShowHappiness(side->Get("HAPPINESS", true)->AsGroup(), player);
    sprintf(text, "%d", GetPlayerAttribute(teams, PLAYERATTRIB_JERSEYNUM, teamSide, player));
    side->Get("NUMBER", true)->AsText()->SetText(text);

    int throws = GetPlayerAttribute(teams, PLAYERATTRIB_THROWS, teamSide, player);
    grid->SetCellValue(0, 1, throws, FEELEMENT_TEXT_LIST);
    int bats = GetPlayerAttribute(teams, PLAYERATTRIB_BATS, teamSide, player);
    grid->SetCellValue(1, 1, bats, FEELEMENT_TEXT_LIST);
    int secondPosition =
        GetPlayerAttribute(teams, PLAYERATTRIB_SECONDARY_POSITION, teamSide, player);
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER || position == secondPosition)
        grid->SetCellText(2, 1, lbl_8061977C->GetText(1203), FEELEMENT_TEXT);
    else
        grid->SetCellText(2, 1, GetPositionName(secondPosition), FEELEMENT_TEXT);
    if (cFEManager::Get()->GetInGame() && cFESettings::Get()->IsFranchise()) {
        grid->SetRowVisible(3, false);
    } else {
        int birthday = GetPlayerAttribute(teams, PLAYERATTRIB_BIRTHDAY, teamSide, player);
        int age = cFESettings::Get()->IsFranchise()
                      ? GetAgeOnDay(birthday, lbl_8061930C->GetCurrentDay())
                      : GetAgeBeforeSeason(birthday);
        sprintf(text, "%d", age);
        grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
        grid->SetRowVisible(3, true);
    }
    float height = GetPlayerAttributeFloat(teams, FRACTION_HEIGHT, teamSide, player);
    int feet = (int)(height / 12.0f);
    int inches = (int)(height - feet * 12.0f);
    sprintf(text, "%d'%d\"", feet, inches);
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    float weight = GetPlayerAttributeFloat(teams, FRACTION_WEIGHT, teamSide, player);
    sprintf(text, "%.0f", weight);
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);

    if (IsPitcher(teams, teamSide, player)) {
        float stamina =
            GetPitcherAttribute(teams, PITCHATTRIB_CURRENT_STAMINA_NL, teamSide, player);
        float most = GetPitcherAttribute(teams, PITCHATTRIB_STAMINA, teamSide, player);
        float share = stamina / most * 100.0f;
        sprintf(text, "%d%%", (int)share);
        grid->Get("ENERGY", true)->AsText()->SetTextId(22317);
        grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
        side->Get("HSPIN", true)->AsGroup()->Get("PITCHERS", true)->SetVisible(true);
        side->Get("HSPIN", true)->AsGroup()->Get("BATTERS", true)->SetVisible(false);
        ShowPitcher(side, player, set);
        ShowBatter(side, player, set);
    } else {
        sprintf(text, "%d%%",
                GetPlayerAttribute(teams, PLAYERATTRIB_ENERGYLEVEL, teamSide, player));
        grid->Get("ENERGY", true)->AsText()->SetTextId(22318);
        grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
        side->Get("HSPIN", true)->AsGroup()->Get("PITCHERS", true)->SetVisible(false);
        side->Get("HSPIN", true)->AsGroup()->Get("BATTERS", true)->SetVisible(true);
        ShowBatter(side, player, set);
    }

    if (side->Find("DBGHAPPY", true))
        side->Get("DBGHAPPY", true)->SetVisible(gShowHappinessDebug);
    if (gShowHappinessDebug && side->Find("DBGHAPPY", true)) {
        float own = 0.0f;
        float club = 0.0f;
        float role = 0.0f;
        float contract = 0.0f;
        float happiness = GetPlayerHappiness(player, &own, &club, &role, &contract);
        int personality = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player);
        own *= 4.0f;
        club *= 4.0f;
        role *= 4.0f;
        contract *= 4.0f;
        int games = CountClubGames(player);
        float mostOwn = GetMostHappiness(player, personality, HAPPINESS_OWN, games) * 4.0f;
        float mostClub = GetMostHappiness(player, personality, HAPPINESS_TEAM, games) * 4.0f;
        float mostRole = GetMostHappiness(player, personality, HAPPINESS_ROLE, games) * 4.0f;
        float mostContract =
            GetMostHappiness(player, personality, HAPPINESS_CONTRACT, games) * 4.0f;
        float most = mostOwn + mostClub + mostRole + mostContract;
        happiness = happiness / 100.0f * most;
        char line[100];
        sprintf(line, "indv=%.0f/%.0f", own, mostOwn);
        side->Get("DBGHAPPY1", true)->AsText()->SetText(line);
        sprintf(line, "team=%.0f/%.0f", club, mostClub);
        side->Get("DBGHAPPY2", true)->AsText()->SetText(line);
        sprintf(line, "role=%.0f/%.0f", role, mostRole);
        side->Get("DBGHAPPY3", true)->AsText()->SetText(line);
        sprintf(line, "cont=%.0f/%.0f", contract, mostContract);
        side->Get("DBGHAPPY4", true)->AsText()->SetText(line);
        sprintf(line, "totl=%.0f/%.0f", happiness, most);
        side->Get("DBGHAPPY5", true)->AsText()->SetText(line);
        sprintf(line, "starlevel=%d",
                database->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player) + 1);
        side->Get("DBGHAPPY6", true)->AsText()->SetText(line);
        sprintf(line, "overall=%2f", GetOverallRating(GetPlayerOverall(player, 0)));
        side->Get("DBGHAPPY7", true)->AsText()->SetText(line);
    }
}

// Fills the pages that only a pitcher has. While a game is on the contract, the career and the
// scout's report stay as they are.
void cFEPlayerInfoBar::ShowPitcher(cFEGroup* side, unsigned int player, int set) {
    ShowPitchingStats(side, player, set);
    ShowPitchingRatings(side, player);
    if (!cFEManager::Get()->GetInGame()) {
        ShowContract(side, player);
        ShowPitchingCareer(side, player);
        ShowScouting(side, player);
    }
}

// Fills the page with a pitcher's statistics of a season.
void cFEPlayerInfoBar::ShowPitchingStats(cFEGroup* side, unsigned int player, int set) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGridGroup* grid =
        side->Get("PITCHERSTATS", true)->AsGroup()->Get("CELL2", true)->AsGridGroup();
    float innings =
        GetPlayerPitchingStat(teams, PITCHING_INNINGS, teamSide, player, STATS_SEASON, set)
        + GetPlayerPitchingStat(teams, PITCHING_OUTS, teamSide, player, STATS_SEASON, set) * 0.1f;
    sprintf(text, "%.1f", innings);
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerPitchingStat(teams, PITCHING_WINS, teamSide, player, STATS_SEASON, set));
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerPitchingStat(teams, PITCHING_LOSSES, teamSide, player, STATS_SEASON, set));
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerPitchingStat(teams, PITCHING_SAVES, teamSide, player, STATS_SEASON, set));
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    float average = GetPlayerPitchingAverage(teams, PITCHING_EARNED_RUN_AVERAGE, teamSide, player,
                                             STATS_SEASON, set);
    FormatEarnedRunAverage(text, average);
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerPitchingSplitStat(teams, PITCHING_STRIKEOUTS, teamSide, player,
                                       ALL_STAT_SPLITS, STATS_SEASON, set));
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerPitchingSplitStat(teams, PITCHING_WALKS, teamSide, player, ALL_STAT_SPLITS,
                                       STATS_SEASON, set));
    grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
}

// Fills the page with a pitcher's stamina, his pickoff move and his pitches with a rating for each.
// What is left of the stamina shows too, but not in an exhibition game's menus.
void cFEPlayerInfoBar::ShowPitchingRatings(cFEGroup* side, unsigned int player) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGridGroup* grid = side->Get("PITCHING", true)->AsGroup()->Get("CELL3", true)->AsGridGroup();
    int stamina = GetPitcherAttribute(teams, PITCHATTRIB_CURRENT_STAMINA_NL, teamSide, player);
    int most = GetPitcherAttribute(teams, PITCHATTRIB_STAMINA, teamSide, player);
    if (cFEManager::Get()->GetInGame() == 1 || !cFESettings::Get()->IsExhibition())
        sprintf(text, "%d/%d", stamina, most);
    else
        sprintf(text, "%d", most);
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPitcherAttribute(
                PITCHATTRIB_PICKOFF,
                GetPitcherAttribute(teams, PITCHATTRIB_PICKOFF, teamSide, player)));
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    float fastball = GetPitcherAttributeFloat(teams, FRACTION_FASTBALL, teamSide, player);
    sprintf(text, "%d", RatingToPoints(fastball));
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);

    int pitch = GetPitcherAttribute(teams, PITCHATTRIB_PITCH2_TYPE, teamSide, player);
    grid->SetCellValue(3, 0, pitch, FEELEMENT_TEXT_LIST);
    if (!pitch) {
        text[0] = 0;
        grid->GetCell(3, 0)->SetVisible(false);
    } else {
        float rating = GetPitcherAttributeFloat(teams, FRACTION_PITCH2, teamSide, player);
        sprintf(text, "%d", RatingToPoints(rating));
        grid->GetCell(3, 0)->SetVisible(true);
    }
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    pitch = GetPitcherAttribute(teams, PITCHATTRIB_PITCH3_TYPE, teamSide, player);
    grid->SetCellValue(4, 0, pitch, FEELEMENT_TEXT_LIST);
    if (!pitch) {
        text[0] = 0;
        grid->GetCell(4, 0)->SetVisible(false);
    } else {
        float rating = GetPitcherAttributeFloat(teams, FRACTION_PITCH3, teamSide, player);
        sprintf(text, "%d", RatingToPoints(rating));
        grid->GetCell(4, 0)->SetVisible(true);
    }
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    pitch = GetPitcherAttribute(teams, PITCHATTRIB_PITCH4_TYPE, teamSide, player);
    grid->SetCellValue(5, 0, pitch, FEELEMENT_TEXT_LIST);
    if (!pitch) {
        text[0] = 0;
        grid->GetCell(5, 0)->SetVisible(false);
    } else {
        float rating = GetPitcherAttributeFloat(teams, FRACTION_PITCH4, teamSide, player);
        sprintf(text, "%d", RatingToPoints(rating));
        grid->GetCell(5, 0)->SetVisible(true);
    }
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);
    pitch = GetPitcherAttribute(teams, PITCHATTRIB_PITCH5_TYPE, teamSide, player);
    grid->SetCellValue(6, 0, pitch, FEELEMENT_TEXT_LIST);
    if (!pitch) {
        text[0] = 0;
        grid->GetCell(6, 0)->SetVisible(false);
    } else {
        float rating = GetPitcherAttributeFloat(teams, FRACTION_PITCH5, teamSide, player);
        sprintf(text, "%d", RatingToPoints(rating));
        grid->GetCell(6, 0)->SetVisible(true);
    }
    grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
}

// Fills the page with the contract: its years, the money, the role it promised and what he thinks
// of it.
void cFEPlayerInfoBar::ShowContract(cFEGroup* side, unsigned int player) {
    unsigned short format[100];
    unsigned short money[50];
    unsigned short text[100];
    cDatabaseTableManager* database = lbl_8061930C;
    cFEGroup* group = side->Get("CONTRACT", true)->AsGroup();
    int years = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
    const unsigned short* yearsText =
        years == 1 ? lbl_8061977C->GetText(7263) : lbl_8061977C->GetText(7262);
    USTR_frombytes(format, (const unsigned char*)"%d %s");
    USTR_sprintf(text, format, years, yearsText);
    group->Get("CONTRACTLEN", true)->AsText()->SetText(text);
    FormatSalary(money, player);
    USTR_frombytes(format, (const unsigned char*)"%s %s %s");
    USTR_sprintf(text, format, money, lbl_8061977C->GetText(9041), lbl_8061977C->GetText(9042));
    group->Get("CONTRACT", true)->AsText()->SetText(text);

    int role = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, player);
    int levelText;
    int roleText;
    if (database->IsPitcher(player)) {
        roleText = sPitcherRoleTexts[role % NUM_PITCHER_ROLES];
        levelText = sPromisedLevelTexts[role / NUM_PITCHER_ROLES];
    } else {
        roleText = sHitterRoleTexts[role % NUM_HITTER_ROLES];
        levelText = sPromisedLevelTexts[role / NUM_HITTER_ROLES];
    }
    USTR_frombytes(format, (const unsigned char*)"%s %s");
    USTR_sprintf(text, format, lbl_8061977C->GetText(levelText), lbl_8061977C->GetText(roleText));
    group->Get("ROLE", true)->AsText()->SetText(text);
    cFEElement* mood = group->Find("HAPPYDESC", true);
    if (mood) {
        unsigned short moodText[1000];
        FormatMood(player, moodText);
        mood->AsText()->SetText(moodText);
    }
}

// Which wording of the scout's report goes with a skill from 0 to 100, counted from the first one.
// Up to the age of 22 only the stars count, for what he may become. After that it is how good he is
// now, with other words from 30 and from 35 on.
static int GetSkillWording(int age, int skill, int stars) {
    int wording = 0;
    if (skill <= 20)
        wording = 0;
    else if (skill <= 40)
        wording = 3;
    else if (skill <= 60)
        wording = 6;
    else if (skill <= 80)
        wording = 9;
    else
        wording = 12;
    if (age <= 22)
        return stars + 15;
    if (age > 29) {
        if (age <= 34)
            wording += 1;
        else
            wording += 2;
    }
    return wording;
}

// The same for how good he is overall, from 0 to 1.
static int GetOverallWording(int age, float overall, int stars) {
    int wording = 0;
    if (overall < 0.51f)
        wording = 0;
    else if (overall < 0.65f)
        wording = 3;
    else if (overall < 0.8f)
        wording = 6;
    else
        wording = 9;
    if (age <= 22)
        return stars + 12;
    if (age > 29) {
        if (age <= 34)
            wording += 1;
        else
            wording += 2;
    }
    return wording;
}

// What the scout can write about a player who does not pitch, by its place among his wordings.
enum eScoutedSkill {
    SCOUTED_CONTACT,
    SCOUTED_POWER,
    SCOUTED_SPEED,
    SCOUTED_FIELDING,
    SCOUTED_THROWING,
    NUM_SCOUTED_SKILLS
};

// The places that have wordings of their own: from the mound to right field.
enum { NUM_SCOUTED_PLACES = POSITION_RIGHT_FIELD + 1 };

// The pitches that a pitcher can have beside his fastball.
enum { NUM_OTHER_PITCHES = 4 };

// A skill of a player from 0 to 100. The two hands that pitchers throw with count the same.
static int GetScoutedSkill(cDatabaseTableManager* database, int skill, unsigned int player) {
    int value = 0;
    switch (skill) {
    case SCOUTED_CONTACT:
        value = (database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_LEFT)
                 + database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_RIGHT))
                / 2;
        break;
    case SCOUTED_POWER:
        value = (database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_LEFT)
                 + database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_RIGHT))
                / 2;
        break;
    case SCOUTED_SPEED:
        value = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SPEED, player);
        break;
    case SCOUTED_FIELDING:
        value = (int)(database->ReadAuxiliaryIntByKey(PLAYERATTRIB_FIELDING, player) * 6.666667f);
        break;
    case SCOUTED_THROWING:
        value =
            (int)(database->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWSTRENGTH, player) * 6.666667f);
        break;
    }
    return value;
}

// Looks up the wordings for the four pitches that a pitcher has beside his fastball.
static void GetPitchWordings(cDatabaseTableManager* database, unsigned int player, int* texts) {
    static const int sPitchWordings[NUM_PITCHES - 1] = {
        0,      11388, 11408, 11428, 11448, 11468, 11488, 11508,
        11528, 11548, 11568, 11588, 11608, 11628, 11648
    };
    for (int i = 0; i < NUM_OTHER_PITCHES; i++) {
        int text =
            sPitchWordings[database->ReadExtendedIntByKey(PITCHATTRIB_PITCH2_TYPE + i * 5, player)];
        texts[i] = text;
    }
}

// How good the pitch is that a wording is about: the fastball for a text that is not in the list.
static int GetPitchSkill(cDatabaseTableManager* database, int text, unsigned int player) {
    int pitch = PITCHTYPE_NONE;
    switch (text) {
    case 11368:
        pitch = PITCHTYPE_NONE;
        break;
    case 11388:
        pitch = PITCH_CHANGEUP;
        break;
    case 11408:
        pitch = PITCH_CURVE;
        break;
    case 11428:
        pitch = PITCH_KNUCKLE;
        break;
    case 11448:
        pitch = PITCH_SCREWBALL;
        break;
    case 11468:
        pitch = PITCH_SINKER;
        break;
    case 11488:
        pitch = PITCH_SLIDER;
        break;
    case 11508:
        pitch = PITCH_SPLITFINGER;
        break;
    case 11528:
        pitch = PITCH_TWOSEAM;
        break;
    case 11548:
        pitch = PITCH_CUTTER;
        break;
    case 11568:
        pitch = PITCH_CIRCLECHANGE;
        break;
    case 11588:
        pitch = PITCH_FORKBALL;
        break;
    case 11608:
        pitch = PITCH_KNUCKLECURVE;
        break;
    case 11628:
        pitch = PITCH_PALMBALL;
        break;
    case 11648:
        pitch = PITCH_SLURVE;
        break;
    }
    int skill = 0;
    if (pitch == PITCHTYPE_NONE) {
        skill = RatingToPoints(database->ReadExtendedFloatByKey(FRACTION_FASTBALL, player));
    } else {
        for (int i = 0; i < NUM_OTHER_PITCHES; i++) {
            if (database->ReadExtendedIntByKey(PITCHATTRIB_PITCH2_TYPE + i * 5, player) == pitch)
                skill =
                    RatingToPoints(database->ReadExtendedFloatByKey(FRACTION_PITCH2 + i, player));
        }
    }
    return skill;
}

// Writes the scout's report on a player: how good he is, and one or two of his skills, one only up
// to the age of 23. For a pitcher those are his pitches: the fastball takes the place of one of the
// other four, and one wording that every pitcher has goes by the fastball too.
// In a franchise the report can be wrong. The birthdays of the player and the scout and the year
// make the roll, so it stays the same all year, and the scout's eye for talent decides how often it
// is off: by one star and 10 points or by two stars and 15 points, up or down. Over the age of 30
// it is always right. In a game nothing changes.
void cFEPlayerInfoBar::ShowScouting(cFEGroup* side, unsigned int player) {
    if (cFEManager::Get()->GetInGame())
        return;
    if (side && player) {
        cFEElement* page = side->Get("SCOUTING", true);
        cFEGroup* group = page ? page->AsGroup() : 0;
        cFEElement* element = group ? group->Get("SCOUTDESC", true) : 0;
        cFEText* report = element ? element->AsText() : 0;
        if (report) {
            cDatabaseTableManager* database = lbl_8061930C;
            unsigned short text[1024] = { 0 };
            // Whose wordings a position has. A designated hitter has those of a first baseman, and
            // a reliever those of a pitcher.
            char rows[20] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 2 };
            int wordings[NUM_SCOUTED_PLACES][NUM_SCOUTED_SKILLS] = {
                { 0, 0, 0, 0, 11668 },
                { 11100, 11120, 0, 11180, 11240 },
                { 11100, 11120, 0, 0, 0 },
                { 11100, 11120, 11140, 11160, 11260 },
                { 11100, 11120, 11140, 11180, 11280 },
                { 11100, 11120, 11140, 11160, 11260 },
                { 11100, 11120, 11140, 0, 11220 },
                { 11100, 11120, 11140, 11200, 11220 },
                { 11100, 11120, 11140, 11200, 11220 }
            };
            int positions[NUM_SCOUTED_PLACES] = { 11688, 11351, 11334, 11300, 11334,
                                                  11300, 11317, 11317, 11317 };
            int mistake = 2;
            unsigned int seed = 0;
            int birthday = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, player);
            int today = database->GetCurrentDay();
            int age = (today - birthday) / 365;
            int year = GetDayDate(today).year;
            if (cFESettings::Get()->IsFranchise()) {
                unsigned int team = database->GetPlayerTeam(player);
                int level = team ? database->GetTeamLevel(team) : 0;
                unsigned int scout = database->ReadPayloadReferenceByKey(
                    GetStaffField(level == 0 ? STAFF_MLB_SCOUT : STAFF_MINORS_SCOUT),
                    database->GetLabelRowWord(0));
                seed = (birthday + database->ReadTable3IntByKey(SCOUT_BIRTHDAY, scout)) * 69069;
                float roll = ((seed >> 13) + year) % 100 * 0.01f;
                mistake = RollSkill(database->ReadTable3IntByKey(SCOUT_POTENTIAL, scout), roll);
            }
            if (age > 30)
                mistake = 2;
            int adjustment = 0;
            int stars = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
            switch (mistake) {
            case 0:
                stars -= 2;
                adjustment = -15;
                break;
            case 1:
                stars -= 1;
                adjustment = -10;
                break;
            case 4:
                stars += 2;
                adjustment = 15;
                break;
            case 3:
                stars += 1;
                adjustment = 10;
                break;
            }
            stars = Max(Min(stars, 4), 0);
            int row = rows[database->GetPlayerPosition(player)];
            float overall = GetOverallRating(GetPlayerOverall(player, 0));
            int wording = GetOverallWording(age, overall, stars);
            AppendText(text, lbl_8061977C->GetText(11998));
            AppendText(text, " ");
            AppendText(text, lbl_8061977C->GetText(positions[row] + wording));
            AppendText(text, ".  ");
            if (database->IsPitcher(player)) {
                GetPitchWordings(database, player, wordings[row]);
                wordings[row][seed & 3] = 11368;
            }
            int count = 0;
            for (int i = 0; i < NUM_SCOUTED_SKILLS; i++) {
                if (wordings[row][i])
                    count++;
            }
            int left = ((seed >> 8) + year) % Min(count, 2) + 1;
            if (age <= 23)
                left = 1;
            int pick = ((seed >> 23) + year) % count;
            while (left) {
                while (!wordings[row][pick])
                    pick = (pick + 1) % NUM_SCOUTED_SKILLS;
                int skill = database->IsPitcher(player)
                                ? GetPitchSkill(database, wordings[row][pick], player)
                                : GetScoutedSkill(database, pick, player);
                wording = GetSkillWording(age, skill + adjustment, stars);
                AppendText(text, lbl_8061977C->GetText(11999));
                AppendText(text, " ");
                AppendText(text, lbl_8061977C->GetText(wordings[row][pick] + wording));
                AppendText(text, ".  ");
                wordings[row][pick] = 0;
                pick = (pick + ((seed >> 22) + year) % count) % count;
                left--;
            }
            report->SetText(text);
        }
    }
}

// Fills the page with a pitcher's statistics of his whole career.
void cFEPlayerInfoBar::ShowPitchingCareer(cFEGroup* side, unsigned int player) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGridGroup* grid =
        side->Get("PCAREERSTATS", true)->AsGroup()->Get("CELL2", true)->AsGridGroup();
    int games = GetPlayerCareerPitchingStat(teams, CAREER_PITCHER_GAMES, teamSide, player);
    int fullInnings = GetPlayerCareerPitchingStat(teams, CAREER_INNINGS, teamSide, player);
    int outs = GetPlayerCareerPitchingStat(teams, CAREER_OUTS, teamSide, player);
    int wins = GetPlayerCareerPitchingStat(teams, CAREER_WINS, teamSide, player);
    int losses = GetPlayerCareerPitchingStat(teams, CAREER_LOSSES, teamSide, player);
    int saves = GetPlayerCareerPitchingStat(teams, CAREER_SAVES, teamSide, player);
    int strikeouts =
        GetPlayerCareerPitchingStat(teams, CAREER_PITCHER_STRIKEOUTS, teamSide, player);
    int walks = GetPlayerCareerPitchingStat(teams, CAREER_PITCHER_WALKS, teamSide, player);
    float average =
        GetPlayerCareerPitchingAverage(teams, CAREER_EARNED_RUN_AVERAGE, teamSide, player);
    sprintf(text, "%d", games);
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    float innings = fullInnings + outs * 0.1f;
    sprintf(text, "%.1f", innings);
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", wins);
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", losses);
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", saves);
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", strikeouts);
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", walks);
    grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
    FormatEarnedRunAverage(text, average);
    grid->SetCellText(7, 1, text, FEELEMENT_TEXT);
}

// Fills the pages that every player has. While a game is on the contract, the career and the
// scout's report stay as they are.
void cFEPlayerInfoBar::ShowBatter(cFEGroup* side, unsigned int player, int set) {
    ShowBattingStats(side, player, set);
    ShowBattingRatings(side, player);
    ShowBattingCharts(side, player);
    ShowOtherRatings(side, player);
    if (!cFEManager::Get()->GetInGame()) {
        ShowContract(side, player);
        ShowBattingCareer(side, player);
        ShowScouting(side, player);
    }
}

// Fills the page with the batting statistics of a season.
void cFEPlayerInfoBar::ShowBattingStats(cFEGroup* side, unsigned int player, int set) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGridGroup* grid =
        side->Get("BATTERSTATS", true)->AsGroup()->Get("CELL5", true)->AsGridGroup();
    float average = GetPlayerBattingSplitAverage(teams, BATTING_AVERAGE, teamSide, player,
                                                 ALL_STAT_SPLITS, STATS_SEASON, set);
    FormatAverage(text, average);
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerBattingSplitStat(teams, BATTING_HOME_RUNS, teamSide, player, ALL_STAT_SPLITS,
                                      STATS_SEASON, set));
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerBattingSplitStat(teams, BATTING_RUNS_BATTED_IN, teamSide, player,
                                      ALL_STAT_SPLITS, STATS_SEASON, set));
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerBattingStat(teams, BATTING_RUNS, teamSide, player, STATS_SEASON, set));
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerBattingStat(teams, BATTING_STEALS, teamSide, player, STATS_SEASON, set));
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            (int)GetPlayerBattingSplitAverage(teams, BATTING_HITS, teamSide, player,
                                              ALL_STAT_SPLITS, STATS_SEASON, set));
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);
    float onBase = GetPlayerBattingSplitAverage(teams, BATTING_ON_BASE, teamSide, player,
                                                ALL_STAT_SPLITS, STATS_SEASON, set);
    FormatAverage(text, onBase);
    grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
    float slugging = GetPlayerBattingSplitAverage(teams, BATTING_SLUGGING, teamSide, player,
                                                  ALL_STAT_SPLITS, STATS_SEASON, set);
    FormatAverage(text, slugging);
    grid->SetCellText(7, 1, text, FEELEMENT_TEXT);
}

// Fills the page with how well he hits: power and contact against each kind of pitcher, bunting and
// the discipline at the plate.
void cFEPlayerInfoBar::ShowBattingRatings(cFEGroup* side, unsigned int player) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGridGroup* grid = side->Get("BATTING", true)->AsGroup()->Get("CELL6", true)->AsGridGroup();
    sprintf(text, "%d", GetPlayerHandRating(teams, LRATTRIB_POWER, teamSide, player, SPLIT_LEFT));
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", GetPlayerHandRating(teams, LRATTRIB_CONTACT, teamSide, player, SPLIT_LEFT));
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", GetPlayerHandRating(teams, LRATTRIB_POWER, teamSide, player, SPLIT_RIGHT));
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetPlayerHandRating(teams, LRATTRIB_CONTACT, teamSide, player, SPLIT_RIGHT));
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_BUNTING,
                GetPlayerAttribute(teams, PLAYERATTRIB_BUNTING, teamSide, player)));
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_PLATEDISCIPLINE,
                GetPlayerAttribute(teams, PLAYERATTRIB_PLATEDISCIPLINE, teamSide, player)));
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);
}

// Fills the page with his hot zones against each kind of pitcher, and how much of what he hits goes
// to each field. Center field gets what the other two leave of 100, or 0 without its own number.
void cFEPlayerInfoBar::ShowBattingCharts(cFEGroup* side, unsigned int player) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGroup* group = side->Get("BATTINGCHARTS", true)->AsGroup();
    ShowHotZones(player, side, group->Get("VSLHP", true)->AsGroup(), SPLIT_LEFT);
    ShowHotZones(player, side, group->Get("VSLRP", true)->AsGroup(), SPLIT_RIGHT);
    int vsLeft = GetPlayerHandRating(teams, LRATTRIB_LF_PCT, teamSide, player, SPLIT_LEFT);
    int left =
        (int)((vsLeft + GetPlayerHandRating(teams, LRATTRIB_LF_PCT, teamSide, player, SPLIT_RIGHT))
              * 0.5f);
    sprintf(text, "%d\n", left);
    group->Get("LF", true)->AsGroup()->Get("PERCENT", true)->AsText()->SetText(text);
    vsLeft = GetPlayerHandRating(teams, LRATTRIB_RF_PCT, teamSide, player, SPLIT_LEFT);
    int right =
        (int)((vsLeft + GetPlayerHandRating(teams, LRATTRIB_RF_PCT, teamSide, player, SPLIT_RIGHT))
              * 0.5f);
    sprintf(text, "%d\n", right);
    group->Get("RF", true)->AsGroup()->Get("PERCENT", true)->AsText()->SetText(text);
    vsLeft = GetPlayerHandRating(teams, LRATTRIB_CF_PCT, teamSide, player, SPLIT_LEFT);
    int sum = vsLeft + GetPlayerHandRating(teams, LRATTRIB_CF_PCT, teamSide, player, SPLIT_RIGHT);
    int center = 0;
    if (sum)
        center = 100 - left - right;
    sprintf(text, "%d\n", center);
    group->Get("CF", true)->AsGroup()->Get("PERCENT", true)->AsText()->SetText(text);
}

// Fills the page with what else he can do: durability, running and fielding.
void cFEPlayerInfoBar::ShowOtherRatings(cFEGroup* side, unsigned int player) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGridGroup* grid =
        side->Get("BATTERRATINGS", true)->AsGroup()->Get("CELL7", true)->AsGridGroup();
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_DURABILITY,
                GetPlayerAttribute(teams, PLAYERATTRIB_DURABILITY, teamSide, player)));
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", GetPlayerAttribute(teams, PLAYERATTRIB_SPEED, teamSide, player));
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_STEALING_AGGRESSIVE,
                GetPlayerAttribute(teams, PLAYERATTRIB_STEALING_AGGRESSIVE, teamSide, player)));
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_BASERUNNING,
                GetPlayerAttribute(teams, PLAYERATTRIB_BASERUNNING, teamSide, player)));
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_FIELDING,
                GetPlayerAttribute(teams, PLAYERATTRIB_FIELDING, teamSide, player)));
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_RANGE,
                GetPlayerAttribute(teams, PLAYERATTRIB_RANGE, teamSide, player)));
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_THROWSTRENGTH,
                GetPlayerAttribute(teams, PLAYERATTRIB_THROWSTRENGTH, teamSide, player)));
    grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            GetShownPlayerAttribute(
                PLAYERATTRIB_THROWACCURACY,
                GetPlayerAttribute(teams, PLAYERATTRIB_THROWACCURACY, teamSide, player)));
    grid->SetCellText(7, 1, text, FEELEMENT_TEXT);
}

// Colors the nine parts of the strike zone by how well he hits there against one kind of pitcher.
void cFEPlayerInfoBar::ShowHotZones(unsigned int player, cFEGroup* side, cFEGroup* zones,
                                    int split) {
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    int rating = GetPlayerHandRating(teams, LRATTRIB_HIT_UL, teamSide, player, split);
    zones->Get("UL", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_CL, teamSide, player, split);
    zones->Get("CL", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_LL, teamSide, player, split);
    zones->Get("LL", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_UM, teamSide, player, split);
    zones->Get("UM", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_CM, teamSide, player, split);
    zones->Get("CM", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_LM, teamSide, player, split);
    zones->Get("LM", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_UR, teamSide, player, split);
    zones->Get("UR", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_CR, teamSide, player, split);
    zones->Get("CR", true)->AsShapeList()->SetIndex(rating);
    rating = GetPlayerHandRating(teams, LRATTRIB_HIT_LR, teamSide, player, split);
    zones->Get("LR", true)->AsShapeList()->SetIndex(rating);
}

// Fills the page with the batting statistics of his whole career.
void cFEPlayerInfoBar::ShowBattingCareer(cFEGroup* side, unsigned int player) {
    char text[100];
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEGridGroup* grid =
        side->Get("BCAREERSTATS", true)->AsGroup()->Get("CELL2", true)->AsGridGroup();
    int games = GetPlayerCareerBattingStat(teams, CAREER_GAMES, teamSide, player);
    int hits = GetPlayerCareerBattingStat(teams, CAREER_HITS, teamSide, player);
    float average = GetPlayerCareerBattingAverage(teams, CAREER_BATTING_AVERAGE, teamSide, player);
    int homeRuns = GetPlayerCareerBattingStat(teams, CAREER_HOME_RUNS, teamSide, player);
    int runsBattedIn = GetPlayerCareerBattingStat(teams, CAREER_RUNS_BATTED_IN, teamSide, player);
    int runs = GetPlayerCareerBattingStat(teams, CAREER_RUNS, teamSide, player);
    int steals = GetPlayerCareerBattingStat(teams, CAREER_STEALS, teamSide, player);
    sprintf(text, "%d", games);
    grid->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", hits);
    grid->SetCellText(1, 1, text, FEELEMENT_TEXT);
    FormatAverage(text, average);
    grid->SetCellText(2, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", homeRuns);
    grid->SetCellText(3, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", runsBattedIn);
    grid->SetCellText(4, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", runs);
    grid->SetCellText(5, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", steals);
    grid->SetCellText(6, 1, text, FEELEMENT_TEXT);
}

// Finds the side whose panel belongs to a controller. 0 for a controller that has none; the number
// of the side is not written then.
cFEGroup* cFEPlayerInfoBar::FindSide(int pad, int* side) {
    if (mPanels[SIDE_LEFT]->GetController() == pad) {
        *side = SIDE_LEFT;
        return Get("LEFTPLAYER", true)->AsGroup();
    }
    if (mPanels[SIDE_RIGHT]->GetController() == pad) {
        *side = SIDE_RIGHT;
        return Get("RIGHTPLAYER", true)->AsGroup();
    }
    return 0;
}

// With panels, shows the player before the one on the user's side. Otherwise the arrow lights up,
// the one on the right when no side is selected, and the screen picks the player.
bool cFEPlayerInfoBar::OnUp(int pad) {
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group) {
            group->Get("UP", true)->AsButton()->SetPressed(true);
            if (side == SIDE_LEFT) {
                if (mPlayer1) {
                    SetPlayer1(mPanels[SIDE_LEFT]->SelectPreviousPlayer());
                    return true;
                }
            } else if (mPlayer2) {
                SetPlayer2(mPanels[SIDE_RIGHT]->SelectPreviousPlayer());
                return true;
            }
        }
    } else if (mShowArrows && IsPadAllowed(pad)) {
        cFEGroup* group = mSelectedSide == SIDE_LEFT ? Get("LEFTPLAYER", true)->AsGroup()
                                                     : Get("RIGHTPLAYER", true)->AsGroup();
        group->Get("UP", true)->AsButton()->SetPressed(true);
    }
    return false;
}

// Lets the arrow go out again. With panels the button goes no further, also when the controller has
// no side.
bool cFEPlayerInfoBar::OnUpReleased(int pad) {
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group)
            group->Get("UP", true)->AsButton()->SetPressed(false);
        return true;
    }
    if (IsPadAllowed(pad)) {
        cFEGroup* group = mSelectedSide == SIDE_LEFT ? Get("LEFTPLAYER", true)->AsGroup()
                                                     : Get("RIGHTPLAYER", true)->AsGroup();
        group->Get("UP", true)->AsButton()->SetPressed(false);
    }
    return false;
}

// The same as OnUp for the player after this one.
bool cFEPlayerInfoBar::OnDown(int pad) {
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group) {
            group->Get("DOWN", true)->AsButton()->SetPressed(true);
            if (side == SIDE_LEFT) {
                if (mPlayer1) {
                    SetPlayer1(mPanels[SIDE_LEFT]->SelectNextPlayer());
                    return true;
                }
            } else if (mPlayer2) {
                SetPlayer2(mPanels[SIDE_RIGHT]->SelectNextPlayer());
                return true;
            }
        }
    } else if (mShowArrows && IsPadAllowed(pad)) {
        cFEGroup* group = mSelectedSide == SIDE_LEFT ? Get("LEFTPLAYER", true)->AsGroup()
                                                     : Get("RIGHTPLAYER", true)->AsGroup();
        group->Get("DOWN", true)->AsButton()->SetPressed(true);
    }
    return false;
}

// The same for the other arrow, but the button of a controller without a side goes on.
bool cFEPlayerInfoBar::OnDownReleased(int pad) {
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group) {
            group->Get("DOWN", true)->AsButton()->SetPressed(false);
            return true;
        }
    } else if (IsPadAllowed(pad)) {
        cFEGroup* group = mSelectedSide == SIDE_LEFT ? Get("LEFTPLAYER", true)->AsGroup()
                                                     : Get("RIGHTPLAYER", true)->AsGroup();
        group->Get("DOWN", true)->AsButton()->SetPressed(false);
    }
    return false;
}

// Turns to the next page of the user's side, or of the selected side.
bool cFEPlayerInfoBar::OnNext(int pad) {
    if (!IsVisible())
        return false;
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group) {
            group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNext(true);
            ShowPages();
            return true;
        }
    } else if (IsPadAllowed(pad)) {
        cFEGroup* group;
        int side = GetSelectedSide();
        if (side == SIDE_NONE)
            return false;
        if (side == SIDE_LEFT) {
            if (!GetPlayer1())
                return false;
            group = Get("LEFTPLAYER", true)->AsGroup();
        } else {
            if (!GetPlayer2())
                return false;
            group = Get("RIGHTPLAYER", true)->AsGroup();
        }
        group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNext(true);
    }
    return true;
}

// Lets the arrow beside the title go out again.
bool cFEPlayerInfoBar::OnNextReleased(int pad) {
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group)
            group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    } else if (IsPadAllowed(pad)) {
        cFEGroup* group;
        int side = GetSelectedSide();
        if (side == SIDE_NONE)
            return false;
        if (side == SIDE_LEFT) {
            if (!GetPlayer1())
                return false;
            group = Get("LEFTPLAYER", true)->AsGroup();
        } else {
            if (!GetPlayer2())
                return false;
            group = Get("RIGHTPLAYER", true)->AsGroup();
        }
        group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    }
    return true;
}

// Turns back to the page before.
bool cFEPlayerInfoBar::OnPrevious(int pad) {
    if (!IsVisible())
        return false;
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group) {
            group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
            ShowPages();
            return true;
        }
    } else if (IsPadAllowed(pad)) {
        cFEGroup* group;
        int side = GetSelectedSide();
        if (side == SIDE_NONE)
            return false;
        if (side == SIDE_LEFT) {
            if (!GetPlayer1())
                return false;
            group = Get("LEFTPLAYER", true)->AsGroup();
        } else {
            if (!GetPlayer2())
                return false;
            group = Get("RIGHTPLAYER", true)->AsGroup();
        }
        group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
    }
    return true;
}

// Lets the other arrow beside the title go out again.
bool cFEPlayerInfoBar::OnPreviousReleased(int pad) {
    if (HasPanels()) {
        int side;
        cFEGroup* group = FindSide(pad, &side);
        if (group)
            group->Get("HSPIN", true)
                ->AsGroup()
                ->Get("SG1", true)
                ->AsSpinGroup()
                ->OnPreviousReleased();
    } else if (IsPadAllowed(pad)) {
        cFEGroup* group;
        int side = GetSelectedSide();
        if (side == SIDE_NONE)
            return false;
        if (side == SIDE_LEFT) {
            if (!GetPlayer1())
                return false;
            group = Get("LEFTPLAYER", true)->AsGroup();
        } else {
            if (!GetPlayer2())
                return false;
            group = Get("RIGHTPLAYER", true)->AsGroup();
        }
        group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    }
    return true;
}

// Selects the left side when both have a player and the user picks the side. The screen gets the
// button too.
bool cFEPlayerInfoBar::OnLeft(int pad) {
    if (!HasPanels() && mPicksSide && mPlayer1 && mPlayer2 && IsPadAllowed(pad))
        SelectSide(SIDE_LEFT, false);
    return false;
}

// The same for the right side.
bool cFEPlayerInfoBar::OnRight(int pad) {
    if (!HasPanels() && mPicksSide && mPlayer1 && mPlayer2 && IsPadAllowed(pad))
        SelectSide(SIDE_RIGHT, false);
    return false;
}

// Closes the bar.
bool cFEPlayerInfoBar::OnButton3(int pad) {
    if (mTakesButtons && IsPadAllowed(pad)) {
        FrontendAudio::Get()->Play(160);
        SetVisible(false);
        SetEnabled(false);
        PauseMovie(false);
        if (mOnClose)
            mOnClose();
        return true;
    }
    return false;
}

// Whether the page with the contract shows: outside a game, in a franchise with a budget or in
// owner mode, for the players of the user's own four clubs.
bool cFEPlayerInfoBar::CanSeeContract(unsigned int player) {
    bool canSee = false;
    if (!cFEManager::Get()->GetInGame()) {
        cFESettings* settings = cFESettings::Get();
        if (settings->IsFranchise()
            && (lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1 || settings->IsOwner())) {
            cDatabaseTableManager* database = lbl_8061930C;
            if (database->CountLabelRows()) {
                unsigned int organization = database->GetLabelRowWord(0);
                unsigned int majors = database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
                unsigned int tripleA = database->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
                unsigned int doubleA = database->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
                unsigned int singleA = database->ReadPayloadIntByKey(ORG_TEAM_A, organization);
                unsigned int team = database->GetPlayerTeam(player);
                if (team
                    && (team == majors || team == tripleA || team == doubleA || team == singleA))
                    canSee = true;
            }
        }
    }
    return canSee;
}

// The group of the selected side, or 0 when that side has no player.
cFEGroup* cFEPlayerInfoBar::GetSelectedGroup() {
    cFEGroup* group = 0;
    int side = GetSelectedSide();
    if (side != SIDE_NONE) {
        if (side == SIDE_LEFT) {
            if (GetPlayer1())
                group = Get("LEFTPLAYER", true)->AsGroup();
        } else {
            if (GetPlayer2())
                group = Get("RIGHTPLAYER", true)->AsGroup();
        }
    }
    return group;
}

// Whether a side shows a pitcher.
int cFEPlayerInfoBar::IsPitcherOn(int side) {
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side == SIDE_LEFT ? Get("LEFTPLAYER", true)->AsGroup()
                                                 : Get("RIGHTPLAYER", true)->AsGroup());
    }
    return IsPitcher(teams, teamSide, side == SIDE_LEFT ? mPlayer1 : mPlayer2);
}

// Before the buttons: remembers the page of the selected side, and whether a pitcher is on it.
void cFEPlayerInfoBar::Unk238() {
    cFEGroup* group = GetSelectedGroup();
    if (group) {
        cFETextList* batters = group->GetPath("HSPIN/SG1/BATTERS")->AsTextList();
        cFETextList* pitchers = group->GetPath("HSPIN/SG1/PITCHERS")->AsTextList();
        mBatterPage = batters->GetIndex();
        int side = GetSelectedSide();
        int& pitcher = side == SIDE_LEFT ? mPitchers[SIDE_LEFT] : mPitchers[SIDE_RIGHT];
        pitcher = IsPitcherOn(side);
        int& page = side == SIDE_LEFT ? mPages[SIDE_LEFT] : mPages[SIDE_RIGHT];
        page = pitcher ? pitchers->GetIndex() : batters->GetIndex();
    }
}

// After the buttons: when a pitcher has taken the place of a batter or the other way round, turns
// to the page that shows the same about him.
// EA's mistake: the tables count every page, but the lists leave out those that do not show. In a
// game, where the careers are left out, a pitcher after a batter on "BATTING" gets "BATTERRATINGS".
void cFEPlayerInfoBar::Unk240() {
    if (!HasPanels()) {
        cFEGroup* group = GetSelectedGroup();
        if (group) {
            cFETextList* batters = group->GetPath("HSPIN/SG1/BATTERS")->AsTextList();
            cFETextList* pitchers = group->GetPath("HSPIN/SG1/PITCHERS")->AsTextList();
            if (batters->GetIndex() == mBatterPage) {
                int wasPitcher =
                    GetSelectedSide() == SIDE_LEFT ? mPitchers[SIDE_LEFT] : mPitchers[SIDE_RIGHT];
                int pitcher = IsPitcherOn(GetSelectedSide());
                if (wasPitcher != pitcher) {
                    int page =
                        GetSelectedSide() == SIDE_LEFT ? mPages[SIDE_LEFT] : mPages[SIDE_RIGHT];
                    if (page != -1) {
                        if (pitcher)
                            pitchers->SetIndex(sBatterPages[page].mOtherPage);
                        else
                            batters->SetIndex(sPitcherPages[page].mOtherPage);
                    }
                }
            }
            ShowPages();
        }
    }
}

// Shows the page of each side that has a player.
void cFEPlayerInfoBar::ShowPages() {
    if (mPlayer1)
        ShowPage(Get("LEFTPLAYER", true)->AsGroup(), mPlayer1);
    if (mPlayer2)
        ShowPage(Get("RIGHTPLAYER", true)->AsGroup(), mPlayer2);
}

// Shows the page of a side whose title its list is on, and hides the others. A top prospect gets
// his mark, also the one on the page itself.
void cFEPlayerInfoBar::ShowPage(cFEGroup* side, unsigned int player) {
    cInGameTeam* teams = 0;
    int teamSide = NO_TEAM_SIDE;
    if (mGame) {
        teams = mGame->mGame.GetState()->mTeams;
        teamSide = GetTeamSide(side);
    }
    cFEElement* prospect = side->Find("TOPPROSPECT", false);
    if (prospect) {
        bool isProspect =
            GetPlayerAttribute(teams, PLAYERATTRIB_TOPPROSPECT, teamSide, player) == 1;
        prospect->SetVisible(isProspect);
    }
    cFETextList* list = side->Get("HSPIN", true)->AsGroup()->Get("PITCHERS", true)->AsTextList();
    int i;
    for (i = 0; i < FE_NUM_ELEMENTS(sPitcherPages); i++) {
        cFEElement* page = side->Find(sPitcherPages[i].mName, true);
        if (page)
            page->SetVisible(false);
    }
    list = side->Get("HSPIN", true)->AsGroup()->Get("BATTERS", true)->AsTextList();
    for (i = 0; i < FE_NUM_ELEMENTS(sBatterPages); i++) {
        cFEElement* page = side->Find(sBatterPages[i].mName, true);
        if (page)
            page->SetVisible(false);
    }
    cFEElement* page;
    if (IsPitcher(teams, teamSide, player)) {
        int shown = 0;
        list = side->Get("HSPIN", true)->AsGroup()->Get("PITCHERS", true)->AsTextList();
        const unsigned short* title = list->GetTextAt(list->GetIndex());
        for (i = 0; i < FE_NUM_ELEMENTS(sPitcherPages); i++) {
            if (USTR_strcmp(lbl_8061977C->GetText(sPitcherPages[i].mTitle), title) == 0) {
                shown = i;
                break;
            }
        }
        page = side->Find(sPitcherPages[shown].mName, true);
        if (page)
            page->SetVisible(true);
    } else {
        int shown = 0;
        list = side->Get("HSPIN", true)->AsGroup()->Get("BATTERS", true)->AsTextList();
        const unsigned short* title = list->GetTextAt(list->GetIndex());
        for (i = 0; i < FE_NUM_ELEMENTS(sBatterPages); i++) {
            if (USTR_strcmp(lbl_8061977C->GetText(sBatterPages[i].mTitle), title) == 0) {
                shown = i;
                break;
            }
        }
        page = side->Find(sBatterPages[shown].mName, true);
        if (page)
            page->SetVisible(true);
    }
    if (page) {
        cFEElement* prospect = page->AsGroup()->Find("TOPPROSPECT", true);
        if (prospect) {
            bool isProspect =
                GetPlayerAttribute(teams, PLAYERATTRIB_TOPPROSPECT, teamSide, player) == 1;
            prospect->SetVisible(isProspect);
        }
    }
}

// Lights up the selected side. With panels, lights up each side whose panel has a user instead.
void cFEPlayerInfoBar::SelectSide(int side, bool always) {
    cFEGroup* leftSide = Get("LEFTPLAYER", true)->AsGroup();
    cFEGroup* rightSide = Get("RIGHTPLAYER", true)->AsGroup();
    bool right = rightSide->GetPath("HSPIN/SG1/PITCHERS")->mHighlighted;
    bool left = leftSide->GetPath("HSPIN/SG1/PITCHERS")->mHighlighted;
    if (HasPanels()) {
        bool changed = false;
        if (right != mPanels[SIDE_RIGHT]->HasUser()) {
            right = mPanels[SIDE_RIGHT]->HasUser();
            changed = true;
        }
        if (left != mPanels[SIDE_LEFT]->HasUser()) {
            left = mPanels[SIDE_LEFT]->HasUser();
            changed = true;
        }
        if (!changed && !always)
            return;
    } else if (side == SIDE_LEFT) {
        left = true;
        right = false;
    } else if (side == SIDE_RIGHT) {
        right = true;
        left = false;
    } else if (side == SIDE_NONE) {
        left = false;
        right = false;
    }
    mSelectedSide = side;
    leftSide->GetPath("HSPIN/SG1/PITCHERS")->SetHighlighted(left);
    leftSide->GetPath("HSPIN/SG1/BATTERS")->SetHighlighted(left);
    rightSide->GetPath("HSPIN/SG1/PITCHERS")->SetHighlighted(right);
    rightSide->GetPath("HSPIN/SG1/BATTERS")->SetHighlighted(right);
    if (GetPlayer1()) {
        Get("ARROWSLEFT", true)->SetVisible(left == true && mArrowsShown[SIDE_LEFT] == true);
        leftSide->GetPath("HSPIN/SG1/PREV")->SetVisible((left && mPicksSide) || !mPicksSide);
        leftSide->GetPath("HSPIN/SG1/NEXT")->SetVisible((left && mPicksSide) || !mPicksSide);
    }
    if (GetPlayer2()) {
        Get("ARROWSRIGHT", true)->SetVisible(right == true && mArrowsShown[SIDE_RIGHT] == true);
        rightSide->GetPath("HSPIN/SG1/PREV")->SetVisible((right && mPicksSide) || !mPicksSide);
        rightSide->GetPath("HSPIN/SG1/NEXT")->SetVisible((right && mPicksSide) || !mPicksSide);
    }
    leftSide->SetEnabled(left);
    rightSide->SetEnabled(right);
    if (!HasPanels()) {
        if (side != SIDE_LEFT) {
            leftSide->Get("HSPIN", true)
                ->AsGroup()
                ->Get("SG1", true)
                ->AsSpinGroup()
                ->OnPreviousReleased();
            leftSide->Get("HSPIN", true)
                ->AsGroup()
                ->Get("SG1", true)
                ->AsSpinGroup()
                ->OnNextReleased();
        }
        if (side != SIDE_RIGHT) {
            rightSide->Get("HSPIN", true)
                ->AsGroup()
                ->Get("SG1", true)
                ->AsSpinGroup()
                ->OnPreviousReleased();
            rightSide->Get("HSPIN", true)
                ->AsGroup()
                ->Get("SG1", true)
                ->AsSpinGroup()
                ->OnNextReleased();
        }
    }
    if (mTitlesDark == true) {
        GetPath("LEFTPLAYER/HSPIN/SG1/BATTERS")->SetHighlighted(false);
        GetPath("LEFTPLAYER/HSPIN/SG1/PITCHERS")->SetHighlighted(false);
        GetPath("RIGHTPLAYER/HSPIN/SG1/BATTERS")->SetHighlighted(false);
        GetPath("RIGHTPLAYER/HSPIN/SG1/PITCHERS")->SetHighlighted(false);
    }
}

// The side that is selected.
int cFEPlayerInfoBar::GetSelectedSide() {
    return mSelectedSide;
}

// The bar has nothing for the pointer.
bool cFEPlayerInfoBar::Unk248(cFEElement* element) {
    return false;
}

// Shows or hides the arrows for the next player on a side, and remembers that for SelectSide.
void cFEPlayerInfoBar::ShowArrows(int side, bool visible) {
    if (side == SIDE_LEFT) {
        Get("ARROWSLEFT", true)->SetVisible(visible);
        mArrowsShown[side] = visible;
    } else if (side == SIDE_RIGHT) {
        Get("ARROWSRIGHT", true)->SetVisible(visible);
        mArrowsShown[side] = visible;
    }
}

// Shows or hides the face that tells how happy the player on a side is.
void cFEPlayerInfoBar::ShowHappiness(int side, bool visible) {
    if (side == SIDE_LEFT)
        GetPath("LEFTPLAYER/TOPINFO/HAPPINESS")->SetVisible(visible);
    else if (side == SIDE_RIGHT)
        GetPath("RIGHTPLAYER/TOPINFO/HAPPINESS")->SetVisible(visible);
}

// Takes the player off a side that was clicked, and tells the panel of that side.
bool cFEPlayerInfoBar::Unk258(cFEElement* element, int cell, int row, int column) {
    if (element == GetPath("LEFTPLAYER/RIGHTCLICKBOX")) {
        if (mPanels[SIDE_LEFT]) {
            FrontendAudio::Get()->Play(163);
            mPanels[SIDE_LEFT]->OnPlayerInfoHidden();
            SetPlayer1(0);
            return true;
        }
    } else if (element == GetPath("RIGHTPLAYER/RIGHTCLICKBOX")) {
        if (mPanels[SIDE_RIGHT]) {
            FrontendAudio::Get()->Play(163);
            mPanels[SIDE_RIGHT]->OnPlayerInfoHidden();
            SetPlayer2(0);
            return true;
        }
    }
    return false;
}

// Turns both lists of a side to a title. A list without it stays where it is.
// EA's mistake: some screens ask for 3202, 9039, 9043 or 9281. No page has those titles, so the
// bar stays on the page it was on.
void cFEPlayerInfoBar::SetPage(int side, int title) {
    cFEGroup* group = side == SIDE_LEFT ? Get("LEFTPLAYER", true)->AsGroup()
                                        : Get("RIGHTPLAYER", true)->AsGroup();
    cFESpinGroup* spin = group->Get("HSPIN", true)->AsGroup()->Get("SG1", true)->AsSpinGroup();
    for (int i = 0; i < 2; i++) {
        cFETextList* list = i == 0 ? spin->Get("BATTERS", true)->AsTextList()
                                   : spin->Get("PITCHERS", true)->AsTextList();
        int index = list->Find(title);
        if (index != -1)
            list->SetIndex(index);
    }
    ShowPages();
}

// Stops the movie behind the bar, or lets it go on once the bar or both of its sides are hidden. A
// movie that stood still before the bar first came up stays so.
void cFEPlayerInfoBar::PauseMovie(bool pause) {
    if (pause) {
        cFEMoviePlayer::Get()->Pause(1, 1);
    } else if (!mKeepsMovie) {
        if (!IsVisible()
            || (!Get("LEFTPLAYER", true)->IsVisible() && !Get("RIGHTPLAYER", true)->IsVisible()))
            cFEMoviePlayer::Get()->Pause(0, 0);
    }
}

// Whether the bar listens to a controller.
bool cFEPlayerInfoBar::IsPadAllowed(int pad) {
    if (mController == PAD_OWNER) {
        int owner = cFESettings::Get()->mData.mController;
        return pad == owner || owner == PAD_ANY;
    }
    return mController == PAD_ANY || pad == mController;
}

// Keeps the panel of a side.
void cFEPlayerInfoBar::SetPanel(cFEPanel* panel, int side) {
    if (side == SIDE_LEFT)
        mPanels[SIDE_LEFT] = panel;
    else if (side == SIDE_RIGHT)
        mPanels[SIDE_RIGHT] = panel;
}

// Loads a player's face, from the game's copy of him while a game is on.
void cFEPlayerInfoBar::ShowFace(cFEShape* shape, unsigned int player) {
    if (cFEManager::Get()->GetInGame()) {
        cPlayer* gamePlayer = GetSceneAt(0)->FindPlayer(player);
        cOnDemandManager::Get()->LoadFace(shape, gamePlayer);
    } else {
        cOnDemandManager::Get()->LoadFaceByKey(shape, player);
    }
}

// Writes what a player thinks of his contract and, once his club has played 20 games, of the role
// he has. Empty for a player without a club or a contract.
void cFEPlayerInfoBar::FormatMood(unsigned int player, unsigned short* text) {
    static const int sContractMoods[5][3] = {
        { 19825, 19826, 19827 },
        { 19828, 19829, 19830 },
        { 19831, 19832, 19833 },
        { 19834, 19835, 19836 },
        { 19837, 19838, 19839 }
    };
    static const int sRoleMoods[5][3] = {
        { 19840, 19841, 19842 },
        { 19843, 19844, 19845 },
        { 19846, 19847, 19848 },
        { 19849, 19850, 19851 },
        { 19852, 19853, 19854 }
    };
    float own = 0.0f;
    float club = 0.0f;
    float role = 0.0f;
    float contract = 0.0f;
    if (!lbl_8061930C->GetPlayerTeam(player)
        || !lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player)) {
        text[0] = 0;
        return;
    }
    GetPlayerHappiness(player, &own, &club, &role, &contract);
    int personality = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player);
    int games = CountClubGames(player);
    role /= GetMostHappiness(player, personality, HAPPINESS_ROLE, games);
    contract /= GetMostHappiness(player, personality, HAPPINESS_CONTRACT, games);
    int contractMood = 0;
    if (contract < 0.2f)
        contractMood = 0;
    else if (contract < 0.3f)
        contractMood = 1;
    else if (contract < 0.45f)
        contractMood = 2;
    else if (contract < 0.6f)
        contractMood = 3;
    else
        contractMood = 4;
    int wording = (int)(GetPlayerTextSeed(player) & 0xFF) % 3;
    int contractText = sContractMoods[contractMood][wording];
    int roleMood = 0;
    if (role < 0.2f)
        roleMood = 0;
    else if (role < 0.35f)
        roleMood = 1;
    else if (role < 0.5f)
        roleMood = 2;
    else if (role < 0.75f)
        roleMood = 3;
    else
        roleMood = 4;
    int roleWording = (int)(GetPlayerTextSeed(player) & 0xFF00) % 3;
    int roleText = sRoleMoods[roleMood][roleWording];
    bool tellsRole = games >= 20;
    char name[100];
    lbl_8061930C->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, player, name);
    USTR_decodehex(text, (const unsigned char*)name);
    AppendText(text, lbl_8061977C->GetText(contractText));
    if (tellsRole) {
        AppendText(text, lbl_8061977C->GetText(3004));
        AppendText(text, lbl_8061977C->GetText(roleText));
    }
}

// The last button goes to the screen.
bool cFEPlayerInfoBar::OnButton4(int pad) {
    return false;
}
