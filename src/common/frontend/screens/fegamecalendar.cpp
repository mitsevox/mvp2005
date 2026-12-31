#include "common/frontend/screens/fegamecalendar.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerpromotions.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/standings.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fenotifiedsimprog.h"
#include "common/frontend/screens/feplayoffs.h"
#include "common/frontend/screens/fesimprogress.h"
#include "common/frontend/screens/feftopbar.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realstd/ustr.h"
#include "common/audio/audio.h"
#include "common/calendar.h"

#include <stdio.h>
#include <string.h>

// The buttons of the bar below the calendar.
enum eGameCalendarCommand {
    GAME_CALENDAR_VIEW_DAY,
    GAME_CALENDAR_PLAY_TO_DAY,
    GAME_CALENDAR_PLAY_PAST_DAY,
    GAME_CALENDAR_SHOW_PROMOTIONS
};

int cFEGameCalendarCell::sShowsPromotions = 0;

// The calendar goes away: the next one starts without the promotions.
cFEGameCalendarCell::~cFEGameCalendarCell() {
    sShowsPromotions = false;
}

// Hides the sign of a promotion before the square shows its day again.
void cFEGameCalendarCell::Refresh() {
    mPromotion->SetVisible(false);
    cFECalendarCell::Refresh();
}

// Shows the other club, and the score of a game that has been played, with a sign beside it: in
// gold when the club won, in red when it lost.
void cFEGameCalendarCell::ShowGame(bool isPlayed, int game) {
    char score[16];
    unsigned int opponent = mOpponent;
    cFEGroup* contents = mGroup->Get("CONTENTS", true)->AsGroup();
    cFEText* opponentName = contents->Get("OPPONENT", true)->AsText();
    cFETextList* result = contents->Get("TOGGLE", true)->AsTextList();
    cFEElement* played = contents->Find("PLAYEDGAME", true);
    cFEElement* backing = contents->Get("BACKING", true);
    int level = gDatabase->GetTeamLevel(sTeam);
    contents->SetVisible(true);
    cFEElement* logo = contents->Find("TEAMLOGO", true);
    if (logo) {
        if (cSeason::Get()->mCalendar->IsTeamInGame(level, game, sTeam)) {
            logo->AsShapeList()->SetFind(false);
            logo->AsShapeList()->SelectTeam(opponent, false);
            logo->SetVisible(true);
        } else {
            logo->SetVisible(false);
        }
    }

    if (isPlayed) {
        int awayRuns = gDatabase->GetGameRuns(game, TEAM_AWAY, level);
        int homeRuns = gDatabase->GetGameRuns(game, TEAM_HOME, level);
        if (awayRuns > homeRuns)
            sprintf(score, "%d-%d", awayRuns, homeRuns);
        else
            sprintf(score, "%d-%d", homeRuns, awayRuns);
        opponentName->SetText(score);
        played->SetVisible(true);
        backing->SetVisible(true);
        if (cSeason::Get()->mCalendar->IsTeamInGame(level, game, sTeam)) {
            cFloatColor color(240, 210, 30, 255);
            if (cSeason::Get()->mCalendar->DidWin(game, sTeam)) {
                result->SetIndex(0);
            } else {
                result->SetIndex(1);
                color.Set(176.0f, 0.0f, 0.0f, 1.0f);
            }
            result->ShowColor(color);
            result->SetColors(color);
            result->SetVisible(true);
        } else {
            result->SetVisible(false);
        }
        opponentName->SetVisible(true);
    } else {
        if (played)
            played->SetVisible(false);
        result->SetVisible(false);
    }

    if (sShowsPromotions)
        mPromotion->SetVisible(
            gDatabase->GetOwnerFinances()->GetPromotions()->HasPromotion(game));
}

// Shows the other club's short name. An owner also sees how many people came to the park.
void cFEGameCalendarCell::OnSelected() {
    char text[32];
    char name[8];
    if ((mKind == CALENDAR_DAY_UNKNOWN || mKind == CALENDAR_DAY_HOME || mKind == CALENDAR_DAY_AWAY
         || mKind == CALENDAR_DAY_ALL_STAR)
        && mOpponent != 0) {
        cFEGroup* contents = mGroup->Get("CONTENTS", true)->AsGroup();
        cFEText* opponent = contents->Get("OPPONENT", true)->AsText();
        unsigned int team = mOpponent;
        if (mKind == CALENDAR_DAY_ALL_STAR)
            team = cFESettings::GetTeamKey(GetBallparkTeam(GetAllStarBallpark(mDate.year), 0, 0));
        gDatabase->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, team, name);
        opponent->SetText(name);
        opponent->SetVisible(true);
        contents->Get("BACKING", true)->SetVisible(true);
    }

    if (cFESettings::Get()->IsOwner()) {
        cFEScreen* calendar = cFEManager::Get()->GetScreen("GAMECALENDAR");
        cFEText* attendance = calendar->Get("ATTENDANCEVAL", true)->AsText();
        cFEText* average = calendar->Get("AVGATTENDVAL", true)->AsText();
        if (gDatabase->GetTeamLevel(sTeam) == kTeamLevelMajor) {
            int value = gDatabase->GetOwnerFinances()->GetLedger()->GetAverageAttendance();
            if (value != -1) {
                sprintf(text, "%d", value);
                average->SetText(text);
            } else {
                average->SetTextId(6731);
            }
            int game;
            int secondGame = kNoGame;
            if (mSecondGame != kNoGame) {
                game = mGame;
                secondGame = mSecondGame;
            } else {
                game = mGame;
            }
            if (game != kNoGame) {
                bool isHost = false;
                int isAllStarGame =
                    cSeason::Get()->mCalendar->IsAllStarGame(game, kTeamLevelMajor);
                unsigned int organization = gDatabase->GetLabelRowWord(0);
                if (isAllStarGame) {
                    int team = cFESettings::FindTeam(
                        gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, organization));
                    if (HostsAllStarGame(team, cSeason::Get()->GetCurrentDay()))
                        isHost = true;
                }
                if ((gDatabase->GetGameTeam(game, TEAM_HOME, kTeamLevelMajor) == sTeam || isHost)
                    && gDatabase->IsGamePlayed(game, kTeamLevelMajor)
                    && !cSeason::Get()->IsSpringTraining()) {
                    int people = gDatabase->GetOwnerFinances()->GetLedger()->GetAttendance(game);
                    if (secondGame != kNoGame) {
                        if (gDatabase->IsGamePlayed(secondGame, kTeamLevelMajor)) {
                            sprintf(text, "%d / %d", people,
                                    gDatabase->GetOwnerFinances()->GetLedger()->GetAttendance(
                                        secondGame));
                        } else {
                            sprintf(text, "%d", people);
                        }
                    } else {
                        sprintf(text, "%d", people);
                    }
                    attendance->SetText(text);
                } else {
                    attendance->SetTextId(6731);
                }
            } else {
                attendance->SetTextId(6731);
            }
        }
    }
}

// Leaves only the logo of the other club, except on a day with a score.
void cFEGameCalendarCell::OnDeselected() {
    cFEGroup* contents = mGroup->Get("CONTENTS", true)->AsGroup();
    if (mKind == CALENDAR_DAY_PLAYED) {
        contents->Get("OPPONENT", true)->SetVisible(true);
        contents->Get("BACKING", true)->SetVisible(true);
    } else {
        contents->Get("OPPONENT", true)->SetVisible(false);
        contents->Get("BACKING", true)->SetVisible(false);
    }
}

// The square shows the two games of a doubleheader by turns once the second has been played.
int cFEGameCalendarCell::TakesTurns() {
    int level = gDatabase->GetTeamLevel(sTeam);
    return gDatabase->IsGamePlayed(mSecondGame, level);
}

// Starts with no elements.
cFEGameCalendar::cFEGameCalendar(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFECalendar(name, visible, enabled, x, y, width, height, layer), mSimulation(0),
      mTeamLogo(0), mTeamName(0), mNavBar(0) {}

// Takes the elements beside the calendar, and gives each day its sign for a promotion.
void cFEGameCalendar::Init() {
    cFECalendar::Init();
    cFEGridGroup* promotions = Get("PROMOGRID", true)->AsGridGroup();
    for (int week = 0; week < NUM_WEEKS; ++week) {
        for (int weekday = 0; weekday < NUM_WEEKDAYS; ++weekday)
            ((cFEGameCalendarCell*)GetCell(week, weekday))->mPromotion =
                promotions->GetCell(week, weekday);
    }
    cFEGroup* side = Get("RIGHTSIDE", true)->AsGroup();
    mTeamName = side->Get("ABBREVTEAMNAME", true)->AsTextList();
    mTeamLogo = side->Get("TEAMLOGO", true)->AsShapeList();
    mAttendanceTitle = Get("ATTENDANCE", true)->AsText();
    mAttendance = Get("ATTENDANCEVAL", true)->AsText();
    mAverageTitle = Get("AVGATTENDANCE", true)->AsText();
    mAverage = Get("AVGATTENDVAL", true)->AsText();
}

// Shows the attendance to an owner who looks at the major league club, and says what to do when the
// season has been played on.
void cFEGameCalendar::OnEnter() {
    cFECalendar::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(0, 16, -1);
    mNavBar->AddBack(-2);
    if (cFESettings::Get()->IsOwner()) {
        if (gDatabase->GetTeamLevel(mTeam) == kTeamLevelMajor
            && !cSeason::Get()->IsSpringTraining()) {
            mNavBar->Add(2, 5902, GAME_CALENDAR_SHOW_PROMOTIONS);
            mAttendanceTitle->SetVisible(true);
            mAttendance->SetVisible(true);
            mAverageTitle->SetVisible(true);
            mAverage->SetVisible(true);
        } else {
            mAttendanceTitle->SetVisible(false);
            mAttendance->SetVisible(false);
            mAverageTitle->SetVisible(false);
            mAverage->SetVisible(false);
        }
    } else {
        mAttendanceTitle->SetVisible(false);
        mAttendance->SetVisible(false);
        mAverageTitle->SetVisible(false);
        mAverage->SetVisible(false);
    }
    mSimulation = (cFENotifiedSimProg*)cFEManager::Get()->FindScreen("NOTIFIEDSIMPROG");
    mSimulation->SetEndCallback(OnSimulationDone);
    mSimulation->SetDoneCallback(OnSeasonPartOver);
    mSimulation->SetStopCallback(OnSimulationStopped);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_ROSTER_INVALID)
        mSimulation->ShowRosters();
    if (cSeason::Get()->IsSpringTraining())
        ((cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR"))->LockLeague(true);
}

// Takes the button away while the player is on a square without a day.
void cFEGameCalendar::Update() {
    cFEScreen::Update();
    if (GetSelectedCell()->mKind == CALENDAR_DAY_NONE)
        mNavBar->Remove(0);
    else
        mNavBar->Add(0, 16, -1);
}

// The name of the club never lights up.
void cFEGameCalendar::SetEnabled(bool enabled) {
    cFECalendar::SetEnabled(enabled);
    mTeamName->SetHighlighted(false);
}

// Fills the logo and the name with the clubs of the user's organization.
void cFEGameCalendar::SetUpMonths() {
    cFECalendar::SetUpMonths();
    cDatabaseTableManager* database = gDatabase;
    mTeamLogo->Clear();
    unsigned int organization = database->GetLabelRowWord(0);
    cOrganizationWalk walk;
    walk.Start(0, organization);
    for (unsigned int team = walk.GetTeam(); team != 0; team = walk.GetNext()) {
        mTeamLogo->AddTeamByKey(team);
        mTeamName->AddTeamByKey(team);
    }
    mTeamLogo->SelectTeamByKey(mTeam);
    mTeamName->SelectTeamByKey(mTeam);
}

// The square with this number, counted row by row.
cFECalendarCell* cFEGameCalendar::GetCell(int index) {
    return &mDays[index / NUM_WEEKDAYS][index % NUM_WEEKDAYS];
}

// The square of a day of the week.
cFECalendarCell* cFEGameCalendar::GetCell(int week, int weekday) {
    return &mDays[week][weekday];
}

// Shows what belongs to the month beside the calendar.
void cFEGameCalendar::OnMonthShown() {
    Get("MONTH", true)->AsText()->SetTextId(GetMonthAbbreviationId(mMonth));
    ShowMonthRecord();
    ShowGamesBehind(mTeam);
}

// Shows how many games the club is behind the first of its division, or nothing outside the regular
// season.
void cFEGameCalendar::ShowGamesBehind(unsigned int team) {
    char text[50];
    if (cSeason::Get()->IsRegularSeason()) {
        int level = gDatabase->GetTeamLevel(team);
        int division = gDatabase->ReadLookupIntByKey(TEAM_DIVISION, team);
        sprintf(text, "%.1f", cSeason::Get()->GetStandings(level)->GetGamesBehind(division, team));
        GetPath("RIGHTSIDE/GB")->AsText()->SetText(text);
    } else {
        GetPath("RIGHTSIDE/GB")->SetVisible(false);
        GetPath("RIGHTSIDE/GBTXT")->SetVisible(false);
    }
}

// Shows what the club won and lost in the month.
void cFEGameCalendar::ShowMonthRecord() {
    unsigned short text[12];
    int wins = 0;
    int losses = 0;
    cSeason::Get()->mCalendar->GetMonthRecord(mTeam, mMonth, &wins, &losses);
    USTR_sprintf(text, gLocale->GetText(9013), wins, losses);
    Get("RIGHTSIDE", true)->AsGroup()->Get("WLNUMBER", true)->AsText()->SetText(text);
}

// Shows the club of another league.
void cFEGameCalendar::OnTeamChanged(unsigned int team) {
    mTeamLogo->SelectTeamByKey(team);
    mTeamName->SelectTeamByKey(team);
    ShowGamesBehind(team);
}

// Asks what to do with the day. The season can only be played up to a day that is still to come,
// and not up to a day off after the last game.
void cFEGameCalendar::OnDayPicked(cFECalendarCell* cell) {
    if (cell->mKind != CALENDAR_DAY_NONE) {
        int level = gDatabase->GetTeamLevel(mTeam);
        int day = GetDayNumber(cell->mDate);
        bool isOver = cell->mKind == CALENDAR_DAY_PLAYED || IsPast(cell->mDate)
                      || (day == cSeason::Get()->GetCurrentDay()
                          && cSeason::Get()->mCalendar->IsDayPlayed(day, level));
        if (isOver) {
            AskWhatToDo(false);
        } else {
            int games = gDatabase->CountGames(level);
            int lastDay = gDatabase->GetGameDay(games - 1, level);
            if (cell->mKind == CALENDAR_DAY_OFF && day > lastDay)
                TellAfterSeason(level, lastDay);
            else
                AskWhatToDo(true);
        }
    }
}

// Whether the day is before today. The year is not looked at.
bool cFEGameCalendar::IsPast(PackedCalendarDate date) {
    PackedCalendarDate today = GetDayDate(cSeason::Get()->GetCurrentDay());
    if (date.month > today.month)
        return false;
    if (date.month == today.month && date.day >= today.day)
        return false;
    return true;
}

// Tells the user on which day the season of the level ends.
void cFEGameCalendar::TellAfterSeason(int level, int lastDay) {
    unsigned short dateText[32];
    unsigned short text[100];
    DatabaseLocaleResources* resources = gLocale;
    PackedCalendarDate date = GetDayDate(lastDay);
    FormatDate(&date, dateText, FEDATE_MONTH_AND_DAY);
    USTR_substitute2(text, resources->GetText(17972), resources->GetText(GetLevelText(level)),
                     dateText);
    cFEPopup* popup = mPopup;
    popup->Set(this, IgnoreAnswer, 0, text, 1, -1, 1, resources->GetText(9950), 0, 0, 0, 0, false);
    mPopup->Open();
}

// Asks whether to see the games of the day or to play the season up to it.
void cFEGameCalendar::AskWhatToDo(bool maySimulate) {
    if (maySimulate)
        mPopup->Set(this, OnDayAnswer, OnBackFromQuestion, 0, 4, -1, 1, 6403, 6406, 6402, 9951, 0,
                    false);
    else
        mPopup->Set(this, OnPastDayAnswer, OnBackFromQuestion, 0, 2, -1, 1, 6403, 9951, 0, 0, 0,
                    false);
    mPopup->Open();
}

// Does what the user picked for a day that is still to come.
void cFEGameCalendar::OnDayAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        owner->OnNavBar(GAME_CALENDAR_VIEW_DAY, 0);
        break;
    case 1:
        owner->OnNavBar(GAME_CALENDAR_PLAY_TO_DAY, 0);
        break;
    case 2:
        owner->OnNavBar(GAME_CALENDAR_PLAY_PAST_DAY, 0);
        break;
    }
}

// Shows the games of a day that is over.
void cFEGameCalendar::OnPastDayAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 0)
        owner->OnNavBar(GAME_CALENDAR_VIEW_DAY, 0);
}

// Goes on after the season was played. value is what the season was started with: 0 up to the day,
// 1 past it. Up to the day the games of that day come next, unless the playoffs are past round 2.
// Otherwise it shows the results of the playoffs when round 0 or 1 is over at every level, and
// selects today when no such round is on.
void cFEGameCalendar::OnSimulationDone(int cancelled, int value) {
    cFEGameCalendar* calendar =
        (cFEGameCalendar*)cFEManager::Get()->FindScreen("GAMECALENDAR");
    SetSimulated(true);
    ((cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR"))->ShowTeam();
    cFESettings::Get()->mData.SetDayToCurrent();
    if (!cancelled) {
        int round = GetPlayoffRound(kTeamLevelMajor);
        if (value == 0 && round <= 2) {
            cFEScreenName name;
            name = "STARTDAY";
            calendar->SetQuiet(1);
            cFEManager::Get()->GoToScreen(name.mText, calendar);
        } else if (round == 0 || round == 1) {
            bool isOver = true;
            for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level)
                isOver = isOver && IsPlayoffRoundOver(level);
            if (isOver == true) {
                cFESimProgress* progress =
                    (cFESimProgress*)cFEManager::Get()->GetScreen("SIMPROGRESS");
                progress->SetEndCallback(OnSimulationDone);
                progress->ShowPlayoffResults();
            }
        } else {
            calendar->ShowToday();
        }
    }
}

// Goes to the screen that ends this part of the season.
void cFEGameCalendar::OnSeasonPartOver() {
    cFEGameCalendar* calendar = (cFEGameCalendar*)cFEManager::Get()->GetScreen("GAMECALENDAR");
    calendar->SetQuiet(1);
    cFEScreenName name;
    if (cSeason::Get()->IsPlayoffs()) {
        if (IsWorldChampion(gDatabase->GetLabelRowWord(0)))
            name = "WINNER";
        else
            name = "PLAYOFFEND";
    } else if (cSeason::Get()->IsSpringTraining()) {
        name = "SPRINGEND";
    } else if (cFESettings::Get()->IsDynasty()) {
        name = "SEASONEND";
    } else {
        name = "BACK";
    }
    cFEManager::Get()->GoToScreen(name.mText, calendar);
}

// Shows the results of the days that were played.
void cFEGameCalendar::OnSimulationStopped() {
    ((cFEGameCalendar*)cFEManager::Get()->FindScreen("GAMECALENDAR"))->RefreshMonth();
}

// Lights the calendar up again when the user leaves the question.
bool cFEGameCalendar::OnBackFromQuestion() {
    cFEManager::Get()->FindScreen("GAMECALENDAR")->SetHighlighted(true);
    return true;
}

// Shows the attendance and the promotions to an owner only for the major leagues.
void cFEGameCalendar::OnTopBarChange(int league, int team) {
    if (cFESettings::Get()->IsOwner()) {
        if (league == kTeamLevelMajor) {
            mNavBar->Add(2, 5902, GAME_CALENDAR_SHOW_PROMOTIONS);
            mAttendanceTitle->SetVisible(true);
            mAttendance->SetVisible(true);
            mAverageTitle->SetVisible(true);
            mAverage->SetVisible(true);
        } else {
            mNavBar->Remove(2);
            mAttendanceTitle->SetVisible(false);
            mAttendance->SetVisible(false);
            mAverageTitle->SetVisible(false);
            mAverage->SetVisible(false);
        }
    }
    cFECalendar::OnTopBarChange(league, team);
}

// Shows the games of the day, plays the season up to it or past it, or turns the signs of the
// promotions on and off.
void cFEGameCalendar::OnNavBar(int command, int pad) {
    int day;
    switch (command) {
    case GAME_CALENDAR_VIEW_DAY: {
        cFEScreenName name;
        name = "VIEWDAYSGAMES";
        cFECalendarCell* cell = GetSelectedCell();
        cFESettings::Get()->mData.mDate = cell->mDate;
        MarkEntered();
        SetQuiet(1);
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case GAME_CALENDAR_PLAY_TO_DAY:
        day = GetDayNumber(GetSelectedCell()->mDate);
        mSimulation->PlayToDay(day, 1, 0, 0, 0);
        break;
    case GAME_CALENDAR_PLAY_PAST_DAY:
        day = GetDayNumber(GetSelectedCell()->mDate);
        mSimulation->PlayPastDay(day, 1, 0, 0, 1);
        break;
    case GAME_CALENDAR_SHOW_PROMOTIONS: {
        FrontendAudio::Get()->Play(157);
        cFEGameCalendarCell::sShowsPromotions ^= 1;
        int textId = cFEGameCalendarCell::sShowsPromotions ? 5903 : 5902;
        mNavBar->Add(2, textId, GAME_CALENDAR_SHOW_PROMOTIONS);
        RefreshMonth();
        break;
    }
    default:
        cFECalendar::OnNavBar(command, pad);
        break;
    }
}
