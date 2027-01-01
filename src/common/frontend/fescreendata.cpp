// fescreendata.cpp: the choices the menus pass from screen to screen.
#include "common/frontend/fesettings.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"

// Every choice at its default. mController is the one member that SetToDefaults leaves alone.
cFEScreenData::cFEScreenData()
{
    SetToDefaults();
    mController = -1;
}

// Called when a game mode is picked, so that a mode starts with no choices left from another.
void cFEScreenData::SetToDefaults()
{
    ResetCalendarMonth();
    ResetRightBarPage();
    ResetPlayoffSeries();
    ResetTicker();
    mContractPlayer = 0;
    mUnk038 = 0;
    mEmail.Clear();
    mEmailRow = -1;
    mEmailFolder = 0;
    mEmailPlace = 0;
    mDeletesEmail = 0;
    mIsInboxRead = 0;
    mInboxReadDay = 0;
    mUnk06C = 0;
    mEmailPlayer = 0;
    mPlayerInfoPage = 0;
    mUnk078 = 0;
    mLeagueNewsTopic = 0;
    mLeagueNewsTeam = 0;
    mLeadersAreBatters = 1;
    mLeadersStat = 0;
    ClearDatabaseLinkRow(&mLinkRow);
    mOfferedTeam = 0;
    mIsFired = 0;
    mPickList.Clear();
    mUnk4C0 = 0;
    mCardAction = 6;
    mCardSections = 0;
    mUnk4CC = 0;
    mCardFileName = 0;
    mSaveAction = 6;
    mSaveSections = 0;
    mSaveFileName = 0;
    mUnk4E0 = 0;
    mUnk4E4 = 0;
    mUnk4E8 = 0;
    mUnk4EC = 0;
    mUnk4F0 = 0;
    mEditedPlayer = 0;
    mUnk4F8 = -1;
    mUnk4FC = 0;
    mUnk500 = 0;
    mBudgetTeam = 0;
    mBudgetSortColumn = 3;
    mBudgetSortDescending = 0;
    mWasSeasonEndShown = 0;
    mWasPlayoffsStartShown = 0;
    mWasPlayoffsEndShown = 0;
    mWasSpringTrainingEndShown = 0;
    mUnk520 = 162;
    mUnk524 = 0;
    mUnk528 = 0;
    mUnk52C = 0;
    mUnk530 = 0;
    mUnk534 = 0;
    mUnk538 = 0;
    mUnk53C = 0;
    mUnk540 = 0;
    mUnk544 = 0;
    mUnk548 = 0;
    mUnk54C = 0;
    mUnk550 = 0;
    mUnk554 = 0;
    mUnk558 = 0;
    mUnk55C = 0;
    mUnk560 = 0;
    mUnk564 = 0;
    mUnk574 = 10;
    mUnk578 = 0;
    mUnk57C = 5;
    mFantasyDraftMode = 0;
    mFantasyDraftOrder = 0;
    mStaffDraftMode = 0;
    mStaffDraftOrder = 0;
    mUnk590 = 0;
    mUnk594 = 0;
    SetValueList(0, 0);
    mTeamLevel = 0;
    mUnk604 = 0;
    mUnk608 = -1;
    mUnk60C = 0;
    mUnk610 = -1;
    mReturnsToProfiles = 0;
    mProfilesPad = 5;
    mMoundVisit = MOUND_VISIT_NO_EFFECT;
    mPlayerToReplace = 0;
    mIsStealOrdered = 0;
    mStealBatter = 0;
    mSimText = 0;
    mFreeAgentRound = 1;
    mOffseasonStep = 0;
    mIsRetirement = 0;
    mGamesToPlay = 0;
    mDay = 0;
    mDecisionDay = 0;
    mShowsGameStats = 0;
    mStadiumUpgrade = 6;
    mPromotionGame = -1;
    mPromotionSecondGame = -1;
    mUnk658 = 24;
    mPitcherHand = 0;
    mContractStaff = 0;
    mContractPosition = 0;
    mIsContractFromStaff = 0;
    mExpiredLevel = 4;
    mPayrollLevel = 4;
}

// The calendar starts with the first month. A date before every season stands for none.
void cFEScreenData::ResetCalendarMonth()
{
    mCalendarMonth = 1;
    mCalendarSquare = 0;
    mCalendarMonthIndex = 0;
    mDate.day = 1;
    mDate.month = 1;
    mDate.year = 1000;
}

// Remembers the month the calendar shows, the square that is lit up in it and the place of the
// month in the list, for when the screen comes back. The date is not touched.
void cFEScreenData::SetCalendarMonth(int month, int square, int monthIndex)
{
    mCalendarMonth = month;
    mCalendarSquare = square;
    mCalendarMonthIndex = monthIndex;
}

// Tells where the calendar was left.
void cFEScreenData::GetCalendarMonth(int* month, int* square, int* monthIndex)
{
    *month = mCalendarMonth;
    *square = mCalendarSquare;
    *monthIndex = mCalendarMonthIndex;
}

// Goes back to the first series of the first round of the playoffs.
void cFEScreenData::ResetPlayoffSeries()
{
    mPlayoffRound = 0;
    mPlayoffPlace = 0;
    mPlayoffLeague = 0;
}

// Remembers the series that is lit up in the playoff tree: its round, its place in the round and
// the league.
void cFEScreenData::SetPlayoffSeries(int round, int place, int league)
{
    mPlayoffRound = round;
    mPlayoffPlace = place;
    mPlayoffLeague = league;
}

// Tells which series of the playoffs was lit up.
void cFEScreenData::GetPlayoffSeries(int* round, int* place, int* league)
{
    *round = mPlayoffRound;
    *place = mPlayoffPlace;
    *league = mPlayoffLeague;
}

// Chooses the level, majors to A, whose club in the user's organization the screens show.
void cFEScreenData::SetTeamLevel(int level)
{
    mTeamLevel = level;
}

// Finds the club of the user's organization that plays at the chosen level.
int cFEScreenData::GetLevelTeam()
{
    return GetAffiliate(gDatabase->GetLabelRowWord(0), mTeamLevel);
}

// The bar at the right of the franchise screens starts on its first page.
void cFEScreenData::ResetRightBarPage()
{
    mRightBarPage = 0;
}

// The inbox counts as unread again only when there is a message of a later day than the last one
// that was there when the user left it.
void cFEScreenData::SetInboxRead(int isRead, int day)
{
    if (isRead == 0) {
        if (day > mInboxReadDay)
            mIsInboxRead = 0;
    } else {
        mIsInboxRead = isRead;
        mInboxReadDay = day;
    }
}

// Chooses the page of the player info bar that DEPTHCHART opens for the player of an email.
void cFEScreenData::SetPlayerInfoPage(int page)
{
    mPlayerInfoPage = page;
}

// Tells which page to open the bar on; 0 when no email has chosen one.
int cFEScreenData::GetPlayerInfoPage()
{
    return mPlayerInfoPage;
}

// Chooses the topic and the team that the league news opens on.
void cFEScreenData::SetLeagueNews(int topic, int team)
{
    mLeagueNewsTopic = topic;
    mLeagueNewsTeam = team;
}

// Tells what the league news opens on.
void cFEScreenData::GetLeagueNews(int* topic, int* team)
{
    *topic = mLeagueNewsTopic;
    *team = mLeagueNewsTeam;
}

// Chooses whether the screen of the leaders shows batters or pitchers, and in which statistic.
void cFEScreenData::SetLeagueLeaders(int areBatters, int stat)
{
    mLeadersAreBatters = areBatters;
    mLeadersStat = stat;
}

// Tells what the screen of the leaders opens on.
void cFEScreenData::GetLeagueLeaders(int* areBatters, int* stat)
{
    *areBatters = mLeadersAreBatters;
    *stat = mLeadersStat;
}

// The line of FTICKER starts from the beginning again.
void cFEScreenData::ResetTicker()
{
    mTickerX = 0;
    mTickerTopic = 0;
}

// Keeps a copy, so the screen that built the row can go away.
void cFEScreenData::SetLinkRow(const DatabaseLinkRow* row)
{
    mLinkRow = *row;
}

// Gives the kept row itself, so a screen can go on changing it.
DatabaseLinkRow* cFEScreenData::GetLinkRow()
{
    return &mLinkRow;
}

// values may be 0 when count is 0.
void cFEScreenData::SetValueList(const int* values, int count)
{
    for (int index = 0; index < 25; ++index) {
        if (index < count)
            mValueList[index] = values[index];
        else
            mValueList[index] = 0;
    }
    mValueListCount = count;
}

// Takes the day from the season's calendar.
void cFEScreenData::SetDayToCurrent()
{
    mDay = cSeason::Get()->GetCurrentDay();
}

// Read by the screens that show one day of the season.
int cFEScreenData::GetDay() const
{
    return mDay;
}

// Remembers the current day as the one the menu of the franchise was last shown on. The menu plays
// its change of date when the day to show is later.
void cFEScreenData::SetDecisionDayToCurrent()
{
    mDecisionDay = cSeason::Get()->GetCurrentDay();
}

// Tells on which day the menu of the franchise was last shown.
int cFEScreenData::GetDecisionDay() const
{
    return mDecisionDay;
}
