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
    ResetUnk000();
    ResetUnk010();
    ResetUnk014();
    ResetUnk020();
    mContractPlayer = 0;
    mUnk038 = 0;
    mEmail.Clear();
    mEmailRow = -1;
    mEmailFolder = 0;
    mEmailPlace = 0;
    mDeletesEmail = 0;
    mUnk064 = 0;
    mUnk068 = 0;
    mUnk06C = 0;
    mUnk070 = 0;
    mUnk074 = 0;
    mUnk078 = 0;
    mUnk07C = 0;
    mUnk080 = 0;
    mUnk084 = 1;
    mUnk088 = 0;
    ClearDatabaseLinkRow(&mLinkRow);
    mOfferedTeam = 0;
    mIsFired = 0;
    mPickList.Clear();
    mUnk4C0 = 0;
    mUnk4C4 = 6;
    mUnk4C8 = 0;
    mUnk4CC = 0;
    mUnk4D0 = 0;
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
    SetUnk59C(0, 0);
    mUnk600 = 0;
    mUnk604 = 0;
    mUnk608 = -1;
    mUnk60C = 0;
    mUnk610 = -1;
    mUnk614 = 0;
    mUnk618 = 5;
    mMoundVisit = MOUND_VISIT_NO_EFFECT;
    mPlayerToReplace = 0;
    mIsStealOrdered = 0;
    mStealBatter = 0;
    mSimText = 0;
    mFreeAgentRound = 1;
    mOffseasonStep = 0;
    mIsRetirement = 0;
    mUnk63C = 0;
    mDay = 0;
    mUnk644 = 0;
    mShowsGameStats = 0;
    mStadiumUpgrade = 6;
    mPromotionGame = -1;
    mPromotionSecondGame = -1;
    mUnk658 = 24;
    mUnk65C = 0;
    mContractStaff = 0;
    mContractPosition = 0;
    mIsContractFromStaff = 0;
    mExpiredLevel = 4;
    mPayrollLevel = 4;
}

// A date before every season stands for none.
void cFEScreenData::ResetUnk000()
{
    mUnk000 = 1;
    mUnk004 = 0;
    mUnk008 = 0;
    mDate.day = 1;
    mDate.month = 1;
    mDate.year = 1000;
}

// Stores three values that travel together; the date is not touched.
void cFEScreenData::SetUnk000(int a, int b, int c)
{
    mUnk000 = a;
    mUnk004 = b;
    mUnk008 = c;
}

// Reads the three values that SetUnk000 stores.
void cFEScreenData::GetUnk000(int* a, int* b, int* c)
{
    *a = mUnk000;
    *b = mUnk004;
    *c = mUnk008;
}

// Clears the second group of three values.
void cFEScreenData::ResetUnk014()
{
    mUnk014 = 0;
    mUnk018 = 0;
    mUnk01C = 0;
}

// Stores the second group of three values.
void cFEScreenData::SetUnk014(int a, int b, int c)
{
    mUnk014 = a;
    mUnk018 = b;
    mUnk01C = c;
}

// Reads the second group of three values.
void cFEScreenData::GetUnk014(int* a, int* b, int* c)
{
    *a = mUnk014;
    *b = mUnk018;
    *c = mUnk01C;
}

// Stores the number that the round of the playoffs is looked up with (cFERoundIs).
void cFEScreenData::SetUnk600(int value)
{
    mUnk600 = value;
}

// Looks the number up in the database's first label row.
int cFEScreenData::GetUnk600Payload()
{
    return GetAffiliate(lbl_8061930C->GetLabelRowWord(0), mUnk600);
}

// Clears the value beside the date.
void cFEScreenData::ResetUnk010()
{
    mUnk010 = 0;
}

// A zero value needs a higher key than the one kept, and does not change the key.
void cFEScreenData::SetUnk064(int value, int key)
{
    if (value == 0) {
        if (key > mUnk068)
            mUnk064 = 0;
    } else {
        mUnk064 = value;
        mUnk068 = key;
    }
}

// Stores one value that screens hand on.
void cFEScreenData::SetUnk074(int value)
{
    mUnk074 = value;
}

// Reads the value that SetUnk074 stores; 0 when no screen has set it.
int cFEScreenData::GetUnk074()
{
    return mUnk074;
}

// Stores a pair of values that screens hand on.
void cFEScreenData::SetUnk07C(int a, int b)
{
    mUnk07C = a;
    mUnk080 = b;
}

// Reads the pair that SetUnk07C stores.
void cFEScreenData::GetUnk07C(int* a, int* b)
{
    *a = mUnk07C;
    *b = mUnk080;
}

// Stores another pair, which starts out as 1 and 0.
void cFEScreenData::SetUnk084(int a, int b)
{
    mUnk084 = a;
    mUnk088 = b;
}

// Reads the pair that SetUnk084 stores.
void cFEScreenData::GetUnk084(int* a, int* b)
{
    *a = mUnk084;
    *b = mUnk088;
}

// Clears a pair of values, which has no function to set it here.
void cFEScreenData::ResetUnk020()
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
void cFEScreenData::SetUnk59C(const int* values, int count)
{
    for (int index = 0; index < 25; ++index) {
        if (index < count)
            mUnk59C[index] = values[index];
        else
            mUnk59C[index] = 0;
    }
    mUnk598Count = count;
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

// Remembers the season's current day a second time, apart from the day to show.
void cFEScreenData::SetUnk644ToCurrent()
{
    mUnk644 = cSeason::Get()->GetCurrentDay();
}

// Reads the day that SetUnk644ToCurrent remembered.
int cFEScreenData::GetUnk644() const
{
    return mUnk644;
}
