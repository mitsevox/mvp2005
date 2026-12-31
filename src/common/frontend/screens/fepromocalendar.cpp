#include "common/frontend/screens/fepromocalendar.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerpromotions.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/feutil.h"

#include <string.h>

cFENavBar* cFEPromoCalendarCell::sNavBar = 0;
cFEGroup* cFEPromoCalendarCell::sDetails = 0;
cOwnerPromotions* cFEPromoCalendarCell::sPromotions = 0;

// The calendar goes away, and with it what all squares share.
cFEPromoCalendarCell::~cFEPromoCalendarCell() {
    sNavBar = 0;
    sDetails = 0;
    sPromotions = 0;
}

// Gives the square its elements, and finds what all squares share.
void cFEPromoCalendarCell::SetElements(cFEGroup* group, cFEButton* highlight) {
    cFECalendarCell::SetElements(group, highlight);
    cFEGroup* contents = mGroup->Get("CONTENTS", true)->AsGroup();
    contents->Get("OPPONENT", true)->SetVisible(false);
    contents->Get("BACKING", true)->SetVisible(false);
    contents->Get("TOGGLE", true)->SetVisible(false);
    if (!sNavBar)
        sNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (!sPromotions)
        sPromotions = gDatabase->GetOwnerFinances()->GetPromotions();
    if (!sDetails)
        sDetails = cFEManager::Get()->FindScreen("PROMOCALENDAR")->Get("RIGHTBAR", true)->AsGroup();
}

// Hides the sign of a promotion before the square shows its day again.
void cFEPromoCalendarCell::Refresh() {
    mPromotion->SetVisible(false);
    cFECalendarCell::Refresh();
}

// The square shows the two games of a doubleheader by turns when the club plays them at home.
int cFEPromoCalendarCell::TakesTurns() {
    if (mGame != kNoGame
        && cSeason::Get()->mCalendar->GetSide(cFESettings::Get()->mData.mTeamLevel, mGame, sTeam)
               == TEAM_HOME)
        return true;
    return false;
}

// Shows the logo of the other club, whether the game has been played, and whether it has a
// promotion.
void cFEPromoCalendarCell::ShowGame(bool isPlayed, int game) {
    cFEGroup* contents = mGroup->Get("CONTENTS", true)->AsGroup();
    cFEElement* played = contents->Find("PLAYEDGAME", true);
    contents->SetVisible(true);
    cFEElement* logo = contents->Find("TEAMLOGO", true);
    if (logo) {
        if (cSeason::Get()->mCalendar->IsTeamInGame(cFESettings::Get()->mData.mTeamLevel, game, sTeam)
            == 1) {
            logo->AsShapeList()->SelectTeam(mOpponent, false);
            logo->SetVisible(true);
        } else {
            logo->SetVisible(false);
        }
    }
    if (played)
        played->SetVisible(isPlayed || gDatabase->IsGamePlayed(game, kTeamLevelMajor));
    mPromotion->SetVisible(sPromotions->HasPromotion(game));
}

// Takes the game away from a day on which the club is not at home: only an all-star game in its own
// park counts beside the home games.
int cFEPromoCalendarCell::CheckKind(int game) {
    if (mKind == CALENDAR_DAY_AWAY) {
        return DropGames();
    } else if (mKind == CALENDAR_DAY_PLAYED) {
        cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
        cDatabaseTableManager* database = gDatabase;
        int team = cFESettings::FindTeam(sTeam);
        int level = database->GetTeamLevel(sTeam);
        int isHost = HostsAllStarGame(team, database->GetGameDay(game, level));
        if (calendar->GetSide(level, game, sTeam) == TEAM_AWAY
            || (calendar->IsAllStarGame(game, level) && !isHost))
            return DropGames();
    } else if (mKind == CALENDAR_DAY_ALL_STAR) {
        if (!HostsAllStarGame(cFESettings::FindTeam(sTeam), cSeason::Get()->mDay))
            return DropGames();
    }
    return mKind;
}

// Shows the details of the game, and the button when a promotion can be booked for it.
void cFEPromoCalendarCell::OnSelected() {
    cFECalendarCell::OnSelected();
    ::ShowHomeGame(sDetails, GetShownGame(), sTeam);
    if (CanBook())
        sNavBar->Add(0, 16, -1);
    else
        sNavBar->Remove(0);
}

// Whether the club is at home for a game that has no promotion yet.
bool cFEPromoCalendarCell::CanBook() {
    bool canBook = mKind == CALENDAR_DAY_HOME || mKind == CALENDAR_DAY_ALL_STAR;
    if (canBook) {
        int game = mGame;
        int secondGame = mSecondGame;
        cOwnerPromotions* promotions = gDatabase->GetOwnerFinances()->GetPromotions();
        canBook = !promotions->HasPromotion(game);
        if (!canBook && secondGame > kNoGame)
            canBook = !promotions->HasPromotion(secondGame);
    }
    return canBook;
}

// Shows the details of the other game of a doubleheader.
void cFEPromoCalendarCell::OnGameChanged() {
    ::ShowHomeGame(sDetails, GetShownGame(), sTeam);
}

// Turns the menus to the major league club until the screen is gone.
cFEPromoCalendar::cFEPromoCalendar(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFECalendar(name, visible, enabled, x, y, width, height, layer), mLastTeam(0) {
    mLastTeam = cFESettings::Get()->mData.GetLevelTeam();
    cFESettings::Get()->mData.SetTeamLevel(kTeamLevelMajor);
}

// Turns the menus back to the club that they showed before.
cFEPromoCalendar::~cFEPromoCalendar() {
    int level = gDatabase->GetTeamLevel(mLastTeam);
    cFESettings::Get()->mData.SetTeamLevel(level);
}

// Gives each day its sign for a promotion.
void cFEPromoCalendar::Init() {
    cFECalendar::Init();
    cFEGridGroup* promotions = Get("PROMOGRID", true)->AsGridGroup();
    for (int week = 0; week < NUM_WEEKS; ++week) {
        for (int weekday = 0; weekday < NUM_WEEKDAYS; ++weekday)
            ((cFEPromoCalendarCell*)GetCell(week, weekday))->mPromotion =
                promotions->GetCell(week, weekday);
    }
}

// Shows the details of the day that is selected first.
void cFEPromoCalendar::OnEnter() {
    cFECalendar::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(-2);
    unsigned int team = cFESettings::Get()->mData.GetLevelTeam();
    unsigned int organization = gDatabase->GetOrganization(team);
    mTeam = gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    GetSelectedCell()->OnSelected();
}

// The square with this number, counted row by row.
cFECalendarCell* cFEPromoCalendar::GetCell(int index) {
    return &mDays[index / NUM_WEEKDAYS][index % NUM_WEEKDAYS];
}

// The square of a day of the week.
cFECalendarCell* cFEPromoCalendar::GetCell(int week, int weekday) {
    return &mDays[week][weekday];
}

// Goes to the screen that books a promotion for the games of the day.
void cFEPromoCalendar::OnDayPicked(cFECalendarCell* cell) {
    int game = cell->mGame;
    int secondGame = cell->mSecondGame;
    cFEScreenData& data = cFESettings::Get()->mData;
    data.mPromotionGame = game;
    data.mPromotionSecondGame = secondGame;
    MarkEntered();
    cFEScreenName name;
    name = "PROMO";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Starts at the next home game, or at today when the club has none left.
void cFEPromoCalendar::ShowToday() {
    int game = cSeason::Get()->mCalendar->FindGame(0, kSearchForward, kGameNotPlayed, 0, mTeam,
                                                   kOpponentAny, TEAM_HOME, 0, kNoDivision);
    if (game != kNoGame)
        ShowDay(gDatabase->GetGameDay(game, kTeamLevelMajor));
    else
        cFECalendar::ShowToday();
}
