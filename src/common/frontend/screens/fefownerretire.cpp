#include "common/frontend/screens/fefownerretire.h"

#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ownerfinances.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEFOwnerRetire::cFEFOwnerRetire(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Has nothing of its own to give back.
cFEFOwnerRetire::~cFEFOwnerRetire() {}

// The clubs of an organization, by level.
struct OrganizationClubs {
    OrganizationClubs() {}
    // Looks up the clubs of an organization.
    OrganizationClubs(cDatabaseTableManager* database, unsigned int organization) {
        mTeams[kTeamLevelMajor] = database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        mTeams[kTeamLevelAAA] = database->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        mTeams[kTeamLevelAA] = database->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        mTeams[kTeamLevelA] = database->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    }

    unsigned int mTeams[kTeamLevelCount];
};

// Counts the awards of the year and sums the career up: the logos of the four clubs, the years, the
// wins and losses, the worth of the club, the rating of the ballpark in percent, how often each
// title and award was won, and how much the fans care. The award for the best reliever is counted
// but does not show.
void cFEFOwnerRetire::OnEnter() {
    char text[128];
    unsigned short money[128];

    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* database = gDatabase;
    mCell = Get("CELL", true)->AsGridGroup();
    if (cSeason::Get()->IsRegularSeasonOver())
        cSeason::Get()->CountAwards(0);
    else if (cSeason::Get()->ArePlayoffsOver() || cSeason::Get()->IsPlayoffs())
        cSeason::Get()->CountAwards(1);

    unsigned int organization = database->GetLabelRowWord(0);
    OrganizationClubs clubs;
    clubs = OrganizationClubs(database, organization);
    Get("TEAMLOGO", true)->AsShapeList()->SelectTeam(clubs.mTeams[kTeamLevelMajor], false);
    Get("TEAMLOGOA", true)->AsShapeList()->SelectTeam(clubs.mTeams[kTeamLevelA], false);
    Get("TEAMLOGOAA", true)->AsShapeList()->SelectTeam(clubs.mTeams[kTeamLevelAA], false);
    Get("TEAMLOGOAAA", true)->AsShapeList()->SelectTeam(clubs.mTeams[kTeamLevelAAA], false);

    int years = GetDayDate(database->GetCurrentDay()).year;
    if (cSeason::Get()->IsOffseason())
        ++years;
    years -= kFirstOwnerYear;
    if (years == 1)
        sprintf(text, "%d Year", years);
    else if (years > 0)
        sprintf(text, "%d Years", years);
    else
        sprintf(text, "<1 Year");
    Get("YEARS", true)->AsText()->SetText(text);

    sprintf(text, "%d-%d", database->ReadLookupTailIntByKey(0, clubs.mTeams[kTeamLevelMajor]),
            database->ReadLookupTailIntByKey(1, clubs.mTeams[kTeamLevelMajor]));
    Get("WINLOSS", true)->AsText()->SetText(text);
    FormatMoney(money, GetClubValue(), 0, 0);
    Get("DOLLARS", true)->AsText()->SetText(money);
    sprintf(text, "%d", (int)(database->GetOwnerFinances()->GetBallparkRating() * 100.0f + 0.5f));
    Get("STADVALUE", true)->AsText()->SetText(text);

    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_WORLD_SERIES, organization));
    mCell->SetCellText(0, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_LEAGUE_SERIES, organization));
    mCell->SetCellText(1, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d",
            database->ReadSecondaryPayloadIntByKey(HONOR_DIVISION_SERIES, organization));
    mCell->SetCellText(2, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_MVP, organization));
    mCell->SetCellText(3, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_ALL_STAR_MVP, organization));
    mCell->SetCellText(4, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_CY_YOUNG, organization));
    mCell->SetCellText(5, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_ROOKIE, organization));
    mCell->SetCellText(6, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_GOLD_GLOVE, organization));
    mCell->SetCellText(7, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_SILVER_SLUGGER, organization));
    mCell->SetCellText(8, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_AAA_TITLE, organization));
    mCell->SetCellText(9, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_AA_TITLE, organization));
    mCell->SetCellText(10, 1, text, FEELEMENT_TEXT);
    sprintf(text, "%d", database->ReadSecondaryPayloadIntByKey(HONOR_A_TITLE, organization));
    mCell->SetCellText(11, 1, text, FEELEMENT_TEXT);

    unsigned int userOrganization = gDatabase->GetLabelRowWord(0);
    int ratingText = GetFanInterestText(
        gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, userOrganization));
    Get("OWNERRATINGVAL", true)->AsText()->SetTextId(ratingText);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept(0);
}

// Moves up in the list.
bool cFEFOwnerRetire::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list stops scrolling.
bool cFEFOwnerRetire::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list.
bool cFEFOwnerRetire::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list stops scrolling.
bool cFEFOwnerRetire::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The only command ends the season of the franchise and goes on to the ADVANCE screen.
void cFEFOwnerRetire::OnNavBar(int command, int pad) {
    if (!command) {
        cSeason::Get()->End(0);
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}
