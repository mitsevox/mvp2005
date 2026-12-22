// feitemlist.cpp: the entries a list element steps through. See feitemlist.h.
#include "common/frontend/feitemlist.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fesettings.h"

// The league a team of the menus plays in, and the field with a club's team in a league.
extern "C" int fn_800E1990(int team);
extern "C" int fn_80083FC0(int league);

cFEItemList::cFEItemList(bool wraps)
{
    mWraps = wraps;
    mUnkBit1 = false;
    mExtraTeams = true;
    mUnkBit3 = false;
    mIndex = 0;
    mCount = 0;
    mLeague = 0;
    mUnk20 = 0;
    for (int league = 0; league < 4; ++league)
        mLastValues[league] = 0;
}

void cFEItemList::SetIndex(int index)
{
    if (index > mCount - 1)
        mIndex = mCount - 1;
    else if (index < 0)
        mIndex = 0;
    else
        mIndex = index;
}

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

bool cFEItemList::Previous()
{
    if (--mIndex < 0)
        mIndex = mWraps ? mCount - 1 : 0;
    return true;
}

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
        if (mUnk20 == 0) {
            if (mLastValues[mLeague] || mUnkBit3)
                SelectValue(mLastValues[mLeague]);
            else
                SetIndex(0);
        } else if (mUnk20 == 1) {
            if (mUnkBit3 && value == 0) {
                SelectValue(0);
            } else {
                cDatabaseTableManager* database = lbl_8061930C;
                if (!database->ReadPayloadValueByKey(14, fn_80075948(database, value))) {
                    SetIndex(0);
                } else {
                    int field = fn_80083FC0(mLeague);
                    int row = fn_80075948(lbl_8061930C, value);
                    int club = lbl_8061930C->ReadPayloadIntByKey(field, row);
                    SelectValue(club);
                }
            }
        }
    }
}

void cFEItemList::SelectTeam(unsigned int key, bool byTable)
{
    int league = 0;
    if (key)
        league = fn_800E1990(cFESettings::FindTeam(key));
    if (league != mLeague)
        SetLeague(league, byTable);
    SelectValue(key);
}
