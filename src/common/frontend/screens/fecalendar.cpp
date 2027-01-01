#include "common/frontend/screens/fecalendar.h"

#include "common/calendar.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/febutton.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/screens/fecalendarcell.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// What a day with two games shows, one after the other.
enum eDoubleheaderPhase {
    DOUBLEHEADER_OFF = -1,
    DOUBLEHEADER_GAME_1_TITLE,
    DOUBLEHEADER_GAME_1,
    DOUBLEHEADER_GAME_2_TITLE,
    DOUBLEHEADER_GAME_2,
    NUM_DOUBLEHEADER_PHASES
};

const int kDoubleheaderFrames = 60;
const int kMaxMonthGames = 62;

// What shows now, and the frame at which the next part comes.
int gDoubleheaderPhase = DOUBLEHEADER_OFF;
int gDoubleheaderFrame = 0;

bool cFECalendar::sSimulated = false;
unsigned int cFECalendarCell::sTeam = 0;
cFEGroup* cFECalendarCell::sSelectedGroup = 0;

// Which part of a doubleheader the calendar shows now.
int GetDoubleheaderPhase() {
    return gDoubleheaderPhase;
}

// Shows this part of a doubleheader for a second.
void RestartDoubleheaderTimer() {
    gDoubleheaderFrame = cFEManager::sFrameCount + kDoubleheaderFrames;
}

// The month has a doubleheader, so its squares take turns; or there is none.
void SetDoubleheaderTurns(bool on) {
    if (on) {
        gDoubleheaderPhase = DOUBLEHEADER_GAME_1_TITLE;
        RestartDoubleheaderTimer();
    } else {
        gDoubleheaderPhase = DOUBLEHEADER_OFF;
    }
}

// Goes on to the next part of a doubleheader when its time has come. Returns whether it did.
bool UpdateDoubleheaderPhase() {
    if (gDoubleheaderPhase != DOUBLEHEADER_OFF && cFEManager::sFrameCount >= gDoubleheaderFrame) {
        gDoubleheaderPhase = (gDoubleheaderPhase + 1) % NUM_DOUBLEHEADER_PHASES;
        RestartDoubleheaderTimer();
        return true;
    }
    return false;
}

// Starts with no elements and no day.
cFECalendarCell::cFECalendarCell() {
    mGroup = 0;
    mHighlight = 0;
    Clear();
}

// Empties the square, and takes the team away that all squares share.
void cFECalendarCell::Clear() {
    mKind = CALENDAR_DAY_OFF;
    mDate.day = 0;
    mDate.month = 3;
    mDate.year = 1000;
    sTeam = 0;
    mOpponent = 0;
    mGame = kNoGame;
    mSecondGame = kNoGame;
    mShownGame = kNoGame;
}

// Draws the square: the number of the day, and the game the way the kind of day wants it.
void cFECalendarCell::Refresh() {
    unsigned short text[52];
    char number[4];
    int game = 0;
    int level = gDatabase->GetTeamLevel(GetTeam());
    cFEGroup* contents = mGroup->Get("CONTENTS", true)->AsGroup();
    cFEText* day = mGroup->Get("DAY", true)->AsText();
    cFEShapeList* box = mGroup->Get("BOX", true)->AsShapeList();
    contents->Get("STAR", true)->SetVisible(false);
    cFEGroup* doubleheader = mGroup->Get("DH", true)->AsGroup();
    doubleheader->SetVisible(false);
    contents->SetVisible(true);

    bool played = mGame != kNoGame && gDatabase->IsGamePlayed(mGame, level);
    bool hasSecond = mSecondGame != kNoGame;
    bool secondPlayed = !hasSecond || gDatabase->IsGamePlayed(mSecondGame, level);

    int titleId = 0;
    sprintf(number, "%d", mDate.day);
    day->SetText(number);
    day->SetVisible(true);

    if (hasSecond && TakesTurns()) {
        switch (GetDoubleheaderPhase()) {
        case DOUBLEHEADER_GAME_1_TITLE:
            game = mGame;
            titleId = 12101;
            break;
        case DOUBLEHEADER_GAME_2_TITLE:
            game = mSecondGame;
            titleId = 12102;
            break;
        case DOUBLEHEADER_GAME_2:
            game = mSecondGame;
            break;
        case DOUBLEHEADER_GAME_1:
            game = mGame;
            break;
        }
    } else {
        game = mGame;
    }

    int lastGame = mShownGame;
    mShownGame = game;
    if (lastGame != kNoGame && game != lastGame && mGroup == sSelectedGroup)
        OnGameChanged();

    if (mKind == CALENDAR_DAY_UNKNOWN) {
        if (played && secondPlayed)
            mKind = CALENDAR_DAY_PLAYED;
        else if (gDatabase->GetGameTeam(game, TEAM_AWAY, level) == GetTeam())
            mKind = CALENDAR_DAY_AWAY;
        else if (GetTeam() == gDatabase->GetGameTeam(game, TEAM_HOME, level))
            mKind = CALENDAR_DAY_HOME;
        else
            mKind = CALENDAR_DAY_ALL_STAR;
    } else if ((mKind == CALENDAR_DAY_HOME || mKind == CALENDAR_DAY_AWAY ||
                mKind == CALENDAR_DAY_ALL_STAR) &&
               played && secondPlayed) {
        mKind = CALENDAR_DAY_PLAYED;
    }
    mKind = CheckKind(game);

    if (hasSecond && TakesTurns() &&
        (GetDoubleheaderPhase() == DOUBLEHEADER_GAME_2_TITLE ||
         GetDoubleheaderPhase() == DOUBLEHEADER_GAME_1_TITLE)) {
        const unsigned short* format = gLocale->GetText(4799);
        USTR_sprintf(text, format, gLocale->GetText(titleId));
        doubleheader->Get("TX1", true)->AsText()->SetText(text);
        doubleheader->SetVisible(true);
        contents->SetVisible(false);
        return;
    }

    mOpponent = 0;
    switch (mKind) {
    case CALENDAR_DAY_NONE:
        day->SetVisible(false);
        box->SetVisible(false);
        contents->SetVisible(false);
        return;
    case CALENDAR_DAY_PLAYED:
        if (cSeason::Get()->mCalendar->FindAllStarGame(level) == game) {
            mOpponent =
                GetAllStarOpponent(gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, GetTeam()));
            contents->Get("STAR", true)->SetVisible(true);
        } else {
            mOpponent = cSeason::Get()->mCalendar->GetOpponent(level, game, GetTeam());
        }
        ShowPlayedGame(game);
        break;
    case CALENDAR_DAY_HOME:
        mOpponent = gDatabase->GetGameTeam(game, TEAM_AWAY, level);
        ShowHomeGame(game);
        break;
    case CALENDAR_DAY_AWAY:
        mOpponent = gDatabase->GetGameTeam(game, TEAM_HOME, level);
        ShowAwayGame(game);
        break;
    case CALENDAR_DAY_OFF:
        contents->SetVisible(false);
        break;
    case CALENDAR_DAY_ALL_STAR:
        mOpponent = GetAllStarOpponent(gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, GetTeam()));
        contents->Get("STAR", true)->SetVisible(true);
        ShowAllStarGame(game);
        break;
    }
    box->SetVisible(true);
    if (mKind != CALENDAR_DAY_ALL_STAR)
        box->SetIndex(mKind);
    else
        box->SetIndex(CALENDAR_DAY_OFF);
}

// Marks the square when its day is today.
void cFECalendarCell::ShowToday() {
    PackedCalendarDate today = GetDayDate(cSeason::Get()->GetCurrentDay());
    if (mDate.month == today.month && mDate.day == today.day && mDate.year == today.year)
        mHighlight->SetSelected(true);
    else
        mHighlight->SetSelected(false);
}

// Draws the square again if a game of its day can still change it.
void cFECalendarCell::Update() {
    if (mKind == CALENDAR_DAY_HOME || mKind == CALENDAR_DAY_AWAY ||
        (mKind == CALENDAR_DAY_PLAYED && mSecondGame != kNoGame) ||
        mKind == CALENDAR_DAY_ALL_STAR)
        Refresh();
    ShowToday();
}

// Starts with no elements and no season.
cFECalendar::cFECalendar(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer),
      mMonths(0), mCells(0), mHighlights(0), mPopup(0), mMonth(3), mTeam(0), mYear(-1),
      mGameCount(0), mLastWeek(0), mLastWeekday(0), mPlayoffRound(-1) {
    SetTeamPictureSearch(1);
}

// Takes the elements of the calendar and gives each square its own.
void cFECalendar::Init() {
    cFEMenuScreen::Init();
    cFEScreen* calendar = cFEManager::Get()->GetScreen("CALENDAR");
    mMonths = calendar->Get("TOPBAR", true)->AsGroup()->Get("SGMONTHS", true)->AsSpinGroup();
    mCells = calendar->Get("CALENDAR", true)->AsGroup()->Get("CELL", true)->AsGridGroup();
    mHighlights = calendar->Get("CELLHIGHLIGHTS", true)->AsGridGroup();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    if (cSeason::Get()->IsSpringTraining())
        cFESettings::Get()->mData.SetTeamLevel(kTeamLevelMajor);
    for (int week = 0; week < NUM_WEEKS; ++week) {
        for (int weekday = 0; weekday < NUM_WEEKDAYS; ++weekday) {
            GetCell(week, weekday)
                ->SetElements(
                    mCells->GetCell(week, weekday),
                    mHighlights->GetCell(week, weekday)->Get("SELECTED", true)->AsButton());
        }
    }
    mCells->SetSoundEnabled(false);
    mTeam = cFESettings::Get()->mData.GetLevelTeam();
    mPlayoffRound = GetPlayoffRound(gDatabase->GetTeamLevel(mTeam));
    SetSimulated(false);
}

// Spring training has no minor leagues, so the top bar stays on the majors.
void cFECalendar::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (cSeason::Get()->IsSpringTraining())
        ((cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR"))->LockLeague(true);
}

// The selection is in the days of the month and not in the list of months.
void cFECalendar::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled) {
        mHighlights->SetHighlighted(true);
        mMonths->SetHighlighted(false);
    } else {
        SetHighlighted(false);
    }
}

// Another team was picked in the top bar: shows its games.
void cFECalendar::OnTopBarChange(int league, int team) {
    mTeam = team;
    OnTeamChanged(team);
    RefreshMonth();
}

// Fills the list of months: from that of the first game to that of the last one, whatever the
// level. The first and the last days of the season can be left over from the month before.
void cFECalendar::SetUpMonths() {
    cDatabaseTableManager* database = gDatabase;
    int teamLevel = database->GetTeamLevel(mTeam);
    mGameCount = gDatabase->CountGames(teamLevel);
    cFETextList* months = mMonths->Get("MONTH", true)->AsTextList();

    char year[5];
    int firstDay = database->GetGameDay(0, 0);
    for (int level = 0; level < kTeamLevelCount; ++level) {
        if (database->CountGames(level)) {
            int day = database->GetGameDay(0, level);
            if (day < firstDay)
                firstDay = day;
        }
    }
    PackedCalendarDate first = GetDayDate(firstDay);

    int lastDay = 0;
    for (int level = 0; level < kTeamLevelCount; ++level) {
        int count = database->CountGames(level);
        if (count > 0) {
            int day = database->GetGameDay(count - 1, level);
            if (day > lastDay)
                lastDay = day;
        }
    }
    PackedCalendarDate last = GetDayDate(lastDay);
    int lastMonth = last.month - 1;

    mYear = last.year;
    sprintf(year, "%d", mYear);
    mMonths->Get("YEAR", true)->AsText()->SetText(year);

    mFirstMonth = first.month - 1;
    int leftOver = GetFirstDayLeftOver(first.month);
    if (leftOver && first.day >= leftOver)
        ++mFirstMonth;
    mMonth = mFirstMonth;

    int weekday = GregorianWeekday(lastMonth, 1, mYear);
    if (GetDaysInMonth(lastMonth, mYear) == 30 && weekday > 5) {
        if (last.day > NUM_CELLS - weekday)
            ++lastMonth;
    } else if (GetDaysInMonth(lastMonth, mYear) == 31 && weekday > 4) {
        if (last.day > NUM_CELLS - weekday)
            ++lastMonth;
    }

    int count = months->GetCount();
    for (int i = 0; i < count; ++i)
        months->Remove(0);
    int textId = 0;
    for (int month = mFirstMonth; month <= lastMonth; ++month) {
        switch (month) {
        case 2:
            textId = 6762;
            break;
        case 3:
            textId = 6763;
            break;
        case 4:
            textId = 6764;
            break;
        case 5:
            textId = 6765;
            break;
        case 6:
            textId = 6766;
            break;
        case 7:
            textId = 6767;
            break;
        case 8:
            textId = 6768;
            break;
        case 9:
            textId = 6769;
            break;
        case 10:
            textId = 6770;
            break;
        }
        months->Add(textId, 0);
    }
    if (months->GetCount() == 1)
        mMonths->SetArrowsVisible(false);
    else
        mMonths->SetArrowsVisible(true);

    for (int week = 0; week < NUM_WEEKS; ++week) {
        for (int column = 0; column < NUM_WEEKDAYS; ++column)
            GetCell(week, column)->Clear();
    }
}

// Shows the month and the day that the screen was left with, or today.
void cFECalendar::OnBeforeEnterAnim() {
    mTeam = cFESettings::Get()->mData.GetLevelTeam();
    SetUpMonths();
    bool setToDefaults = cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS);
    if (setToDefaults == true) {
        ShowTeam();
    } else {
        int index = 0;
        int monthIndex = 0;
        int month = 0;
        cFESettings::Get()->mData.GetCalendarMonth(&month, &index, &monthIndex);
        mMonth = month;
        int week = GetWeek(index);
        int weekday = GetWeekday(index);
        mCells->SetSelection(week, weekday);
        mHighlights->SetSelection(week, weekday);
        mMonths->SetIndex(monthIndex);
        OnTeamChanged(mTeam);
        RefreshMonth();
    }
}

// Shows the team on the current day.
void cFECalendar::ShowTeam() {
    OnTeamChanged(mTeam);
    ShowToday();
}

// Shows the month of the current day and selects the day.
void cFECalendar::ShowToday() {
    ShowDay(cSeason::Get()->GetCurrentDay());
}

// Shows the month of a day of the season and selects the day.
void cFECalendar::ShowDay(int day) {
    PackedCalendarDate date = GetDayDate(day);
    int monthIndex = GetMonthIndex(date.month - 1, date.day);
    if (monthIndex < mMonths->Get("MONTH", true)->AsTextList()->GetCount()) {
        mMonths->SetIndex(monthIndex);
        mMonth = date.month - 1;
        int leftOver = GetFirstDayLeftOver(date.month);
        int index;
        if (leftOver > 0 && leftOver <= date.day)
            index = date.day - leftOver;
        else
            index = date.day - 1 + GregorianWeekday(date.month - 1, 1, date.year);
        mCells->SetSelection(GetWeek(index), GetWeekday(index));
        mHighlights->SetSelection(GetWeek(index), GetWeekday(index));
        RefreshMonth();
    }
}

// The week that a square is in.
int cFECalendar::GetWeek(int index) {
    return index / NUM_WEEKDAYS;
}

// The day of the week that a square stands for.
int cFECalendar::GetWeekday(int index) {
    return index % NUM_WEEKDAYS;
}

// Fills the squares for the month that shows. Days left over from the month before come first.
void cFECalendar::RefreshMonth() {
    SetDoubleheaderTurns(false);
    for (int week = 0; week < NUM_WEEKS; ++week) {
        for (int weekday = 0; weekday < NUM_WEEKDAYS; ++weekday)
            GetCell(week, weekday)->Clear();
    }
    GetCell(0, 0)->SetTeam(mTeam);

    int leftOver = GetFirstDayLeftOver(mMonth);
    if (leftOver == 0)
        FillMonth(0);
    else
        FillMonth(FillLastDays(mMonth - 1, leftOver, 0));

    for (int week = 0; week < NUM_WEEKS; ++week) {
        for (int weekday = 0; weekday < NUM_WEEKDAYS; ++weekday)
            GetCell(week, weekday)->OnDeselected();
    }
    UpdateSelection(true);
}

// Fills the squares from the first of the month on. index is the square it is in when days of the
// month before come first, and 0 when the weekday of the first decides it.
void cFECalendar::FillMonth(int index) {
    int games[kMaxMonthGames];
    cFECalendarCell* cell = 0;
    int count = cSeason::Get()->mCalendar->ListMonthGames(mTeam, games, kMaxMonthGames, mMonth);
    int level = gDatabase->GetTeamLevel(mTeam);
    PackedCalendarDate date;
    date.year = mYear;
    date.month = mMonth + 1;
    if (index == 0) {
        index = GregorianWeekday(mMonth, 1, mYear);
        for (int i = 0; i < index; ++i) {
            date.day = 0;
            cell = GetCell(i);
            cell->SetDay(CALENDAR_DAY_NONE, date, kNoGame, kNoGame);
        }
    }

    int first = kNoGame;
    int second = kNoGame;
    int days = GetDaysInMonth(mMonth, mYear);
    for (int day = 1; day <= days; ++index, ++day) {
        if (index < NUM_CELLS)
            cell = GetCell(index);
        else
            break;
        bool hasGame = FindGames(games, count, day, &first, &second, level);
        date.day = day;
        if (!hasGame)
            cell->SetDay(CALENDAR_DAY_OFF, date, kNoGame, kNoGame);
        else
            cell->SetDay(CALENDAR_DAY_UNKNOWN, date, first, second);
    }

    for (int i = index; i < NUM_CELLS; ++i) {
        date.day = 0;
        cell = GetCell(i);
        cell->SetDay(CALENDAR_DAY_NONE, date, kNoGame, kNoGame);
    }
    OnMonthShown();
}

// Fills squares, from index on, with the days that are left over from a month. Returns the square
// after them.
int cFECalendar::FillLastDays(int month, int day, int index) {
    int games[kMaxMonthGames];
    cFECalendarCell* cell = 0;
    int days = GetDaysInMonth(month, mYear);
    int count = cSeason::Get()->mCalendar->ListMonthGames(mTeam, games, kMaxMonthGames, month);
    int level = gDatabase->GetTeamLevel(mTeam);
    int first = kNoGame;
    int second = kNoGame;
    PackedCalendarDate date;
    date.month = month + 1;
    date.year = mYear;
    for (int i = day; i <= days; ++i) {
        cell = GetCell(index);
        date.day = i;
        if (!FindGames(games, count, i, &first, &second, level))
            cell->SetDay(CALENDAR_DAY_OFF, date, kNoGame, kNoGame);
        else
            cell->SetDay(CALENDAR_DAY_UNKNOWN, date, first, second);
        ++index;
    }
    return index;
}

// Looks up the games of a day of the month: one, or two when the team plays a doubleheader.
// Returns whether there is any.
bool cFECalendar::FindGames(const int* games, int count, int day, int* first, int* second,
                            int level) {
    *first = kNoGame;
    *second = kNoGame;
    cDatabaseTableManager* database = gDatabase;
    PackedCalendarDate date;
    for (int i = 0; i < count; ++i) {
        date = GetDayDate(database->GetGameDay(games[i], level));
        if (day == date.day) {
            if (*first != kNoGame) {
                *second = games[i];
                SetDoubleheaderTurns(true);
                break;
            }
            *first = games[i];
        }
    }
    bool hasGame = false;
    if (*first != kNoGame)
        hasGame = true;
    return hasGame;
}

// The month at a place in the list of months.
int cFECalendar::GetMonthAt(int index) {
    return mFirstMonth + index;
}

// The place in the list of months where a day shows: one month on when it is left over.
int cFECalendar::GetMonthIndex(int month, int day) {
    int index;
    if (month < mFirstMonth) {
        index = 0;
    } else {
        int leftOver = GetFirstDayLeftOver(month + 1);
        if (leftOver && day >= leftOver) {
            int first = mFirstMonth - 1;
            index = month - first;
        } else {
            index = month - mFirstMonth;
        }
    }
    return index;
}

// The first day of a month that does not fit in its five weeks, or 0 when all of them do. Here the
// months count from 1 for January.
int cFECalendar::GetFirstDayLeftOver(int month) {
    int weekday = GregorianWeekday(month - 1, 1, mYear);
    if (GetDaysInMonth(month - 1, mYear) == 30 && weekday > 5)
        return NUM_CELLS + 1 - weekday;
    if (GetDaysInMonth(month - 1, mYear) == 31 && weekday > 4)
        return NUM_CELLS + 1 - weekday;
    return 0;
}

// Whether the squares have to be drawn again: a doubleheader goes on to its next part, or days were
// simulated.
bool cFECalendar::MustUpdate() {
    if ((UpdateDoubleheaderPhase() && !sSimulated) || sSimulated == true)
        return true;
    return false;
}

// Follows the list of months, the doubleheaders and what a simulation changes.
void cFECalendar::OnEndFrame() {
    if (!IsEnabled())
        return;
    bool changed = false;
    int index = mMonths->Get("MONTH", true)->AsTextList()->GetIndex();
    int level = gDatabase->GetTeamLevel(mTeam);
    int month = GetMonthAt(index);
    int round = GetPlayoffRound(level);
    if (month != mMonth) {
        mMonth = month;
        changed = true;
    }
    if (changed) {
        RefreshMonth();
    } else if (MustUpdate()) {
        SetSimulated(false);
        if (round == -1) {
            int gameCount = gDatabase->CountGames(level);
            if (gameCount > mGameCount) {
                cFESettings::Get()->mStampFlags = FE_STAMP_FLAG_SET_TO_DEFAULTS;
                SetUpMonths();
                ShowToday();
            } else {
                for (int week = 0; week < NUM_WEEKS; ++week) {
                    for (int weekday = 0; weekday < NUM_WEEKDAYS; ++weekday)
                        GetCell(week, weekday)->Update();
                }
                OnMonthShown();
            }
        } else if (mPlayoffRound < 0) {
            mPlayoffRound = 0;
            cFESettings::Get()->mStampFlags = FE_STAMP_FLAG_SET_TO_DEFAULTS;
            OnBeforeEnterAnim();
        } else {
            cFESettings::Get()->mStampFlags = 0;
            int gameCount = gDatabase->CountGames(level);
            PackedCalendarDate last =
                GetDayDate(gDatabase->GetGameDay(gameCount - 1, level));
            int lastIndex = mMonths->Get("MONTH", true)->AsTextList()->GetCount() - 1;
            if (last.month - 1 > GetMonthAt(lastIndex))
                SetUpMonths();
            RefreshMonth();
        }
    }
    UpdateSelection(false);
}

// Keeps the month and the day for when the screen comes back.
void cFECalendar::OnExited() {
    int index = mCells->GetRow() * NUM_WEEKDAYS + mCells->GetColumn();
    cFESettings::Get()->mData.SetCalendarMonth(mMonth, index,
                                        mMonths->Get("MONTH", true)->AsTextList()->GetIndex());
}

// The accept button on the frame of a square picks the day.
bool cFECalendar::OnClick(cFEElement* element) {
    if (element->mType == FEELEMENT_BUTTON && strcmp(element->mName, "SELECTED") == 0) {
        OnNavBar(-1, 0);
        return true;
    }
    return false;
}

// Keeps the selected square, to see whether the selection moves.
void cFECalendar::OnBeginFrame() {
    mLastWeek = mHighlights->GetRow();
    mLastWeekday = mHighlights->GetColumn();
}

// Tells the squares when the selection moved, or always.
void cFECalendar::UpdateSelection(bool always) {
    int week = mHighlights->GetRow();
    int weekday = mHighlights->GetColumn();
    if (mLastWeek != week || mLastWeekday != weekday || always) {
        GetCell(mLastWeek, mLastWeekday)->OnDeselected();
        GetCell(week, weekday)->OnSelected();
    }
}

// The square that is selected.
cFECalendarCell* cFECalendar::GetSelectedCell() {
    return GetCell(mCells->GetRow(), mCells->GetColumn());
}

// Goes back, or picks the selected day.
void cFECalendar::OnNavBar(int command, int pad) {
    switch (command) {
    case -2: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case -1: {
        cFECalendarCell* cell = GetCell(mHighlights->GetRow(), mHighlights->GetColumn());
        mCells->SetSelection(mHighlights->GetRow(), mHighlights->GetColumn());
        OnDayPicked(cell);
        break;
    }
    }
}

// Up was let go. Each direction moves the squares and their frames together.
bool cFECalendar::OnUpReleased(int pad) {
    mCells->OnUpReleased();
    mHighlights->OnUpReleased();
    return true;
}

// Moves up a week.
bool cFECalendar::OnUp(int pad) {
    mCells->OnUp();
    mHighlights->OnUp();
    return true;
}

// Down was let go.
bool cFECalendar::OnDownReleased(int pad) {
    mCells->OnDownReleased();
    mHighlights->OnDownReleased();
    return true;
}

// Moves down a week.
bool cFECalendar::OnDown(int pad) {
    mCells->OnDown();
    mHighlights->OnDown();
    return true;
}

// Left was let go.
bool cFECalendar::OnLeftReleased(int pad) {
    mCells->OnLeftReleased();
    mHighlights->OnLeftReleased();
    return true;
}

// Moves back a day.
bool cFECalendar::OnLeft(int pad) {
    mCells->OnLeft();
    mHighlights->OnLeft();
    return true;
}

// Right was let go.
bool cFECalendar::OnRightReleased(int pad) {
    mCells->OnRightReleased();
    mHighlights->OnRightReleased();
    return true;
}

// Moves on a day.
bool cFECalendar::OnRight(int pad) {
    mCells->OnRight();
    mHighlights->OnRight();
    return true;
}

// The button for the month before was let go.
bool cFECalendar::OnPreviousReleased(int pad) {
    mMonths->OnPreviousReleased();
    return true;
}

// Shows the month before.
bool cFECalendar::OnPrevious(int pad) {
    mMonths->OnPrevious(true);
    return true;
}

// The button for the next month was let go.
bool cFECalendar::OnNextReleased(int pad) {
    mMonths->OnNextReleased();
    return true;
}

// Shows the next month.
bool cFECalendar::OnNext(int pad) {
    mMonths->OnNext(true);
    return true;
}
