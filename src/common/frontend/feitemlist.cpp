// feitemlist.cpp: the entries a list element steps through. See feitemlist.h.
#include "common/frontend/feitemlist.h"

#include "common/database/databasetablemanager.h"
#include "common/database/leagues.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"

// A list starts empty, on the majors, with the teams outside the league tables let in.
cFEItemList::cFEItemList(bool wraps)
{
    mWraps = wraps;
    mHasTeams = false;
    mExtraTeams = true;
    mUnkBit3 = false;
    mIndex = 0;
    mCount = 0;
    mLeague = 0;
    mFollowsOrganization = 0;
    for (int league = 0; league < 4; ++league)
        mLastValues[league] = 0;
}

// A place outside the list becomes its nearest end.
void cFEItemList::SetIndex(int index)
{
    if (index > mCount - 1)
        mIndex = mCount - 1;
    else if (index < 0)
        mIndex = 0;
    else
        mIndex = index;
}

// Past the end, a list that wraps starts over and any other stays on its last entry.
bool cFEItemList::Next()
{
    if (++mIndex >= mCount) {
        int index = mCount - 1;
        if (mWraps)
            index = 0;
        mIndex = index;
    }
    return true;
}

// Before the start, a list that wraps goes to its end and any other stays on its first entry.
bool cFEItemList::Previous()
{
    if (--mIndex < 0)
        mIndex = mWraps ? mCount - 1 : 0;
    return true;
}

// Takes the entries out from the last one down.
void cFEItemList::Clear()
{
    while (GetCount() > 0)
        Remove(GetCount() - 1);
}

// Shows the team that showed in this league before, or the one of the same club.
void cFEItemList::SetLeague(int league, bool byTable)
{
    if (mLeague != league) {
        mLastValues[mLeague] = GetValue();
        int value = GetValue();
        mLeague = league;
        AddTeams(byTable);
        if (mFollowsOrganization == 0) {
            if (mLastValues[mLeague] || mUnkBit3)
                SelectValue(mLastValues[mLeague]);
            else
                SetIndex(0);
        } else if (mFollowsOrganization == 1) {
            if (mUnkBit3 && value == 0) {
                SelectValue(0);
            } else {
                cDatabaseTableManager* database = gDatabase;
                if (!database->ReadPayloadValueByKey(ORG_IS_FRANCHISE, database->GetOrganization(value))) {
                    SetIndex(0);
                } else {
                    int field = GetLevelTeamField(mLeague);
                    int row = gDatabase->GetOrganization(value);
                    int club = gDatabase->ReadPayloadIntByKey(field, row);
                    SelectValue(club);
                }
            }
        }
    }
}

// The teams of its league come in first when the list has those of another.
void cFEItemList::SelectTeam(unsigned int key, bool byTable)
{
    int league = 0;
    if (key)
        league = GetTeamLeague(cFESettings::FindTeam(key));
    if (league != mLeague)
        SetLeague(league, byTable);
    SelectValue(key);
}
