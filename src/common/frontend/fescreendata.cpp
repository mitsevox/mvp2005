// fescreendata.cpp: the choices the menus pass from screen to screen.
#include "common/frontend/fesettings.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"

extern "C" void ClearDatabaseLinkRow(DatabaseLinkRow* row);
// Reads the payload value a team keeps under one of its keys.
extern "C" int fn_8057CF60(int index, unsigned int team);

cFEScreenData::cFEScreenData()
{
    SetToDefaults();
    mUnk568 = -1;
}

void cFEScreenData::SetToDefaults()
{
    ResetUnk000();
    ResetUnk010();
    ResetUnk014();
    ResetUnk020();
    mUnk028 = 0;
    mUnk038 = 0;
    mCompactRow.Clear();
    mUnk054 = -1;
    mUnk058 = 0;
    mUnk05C = 0;
    mUnk060 = 0;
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
    mUnk0B8 = 0;
    mUnk0BC = 0;
    mPickList.Clear();
    mUnk4C0 = 0;
    mUnk4C4 = 6;
    mUnk4C8 = 0;
    mUnk4CC = 0;
    mUnk4D0 = 0;
    mUnk4D4 = 6;
    mUnk4D8 = 0;
    mUnk4DC = 0;
    mUnk4E0 = 0;
    mUnk4E4 = 0;
    mUnk4E8 = 0;
    mUnk4EC = 0;
    mUnk4F0 = 0;
    mUnk4F4 = 0;
    mUnk4F8 = -1;
    mUnk4FC = 0;
    mUnk500 = 0;
    mUnk504 = 0;
    mUnk508 = 3;
    mUnk50C = 0;
    mUnk510 = 0;
    mUnk514 = 0;
    mUnk518 = 0;
    mUnk51C = 0;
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
    mUnk580 = 0;
    mUnk584 = 0;
    mUnk588 = 0;
    mUnk58C = 0;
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
    mUnk61C = 0;
    mUnk620 = 0;
    mUnk624 = 0;
    mUnk628 = 0;
    mUnk62C = 0;
    mUnk630 = 1;
    mUnk634 = 0;
    mUnk638 = 0;
    mUnk63C = 0;
    mDay = 0;
    mUnk644 = 0;
    mUnk648 = 0;
    mUnk64C = 6;
    mUnk650 = -1;
    mUnk654 = -1;
    mUnk658 = 24;
    mUnk65C = 0;
    mUnk02C = 0;
    mUnk030 = 0;
    mUnk034 = 0;
    mUnk664 = 4;
    mUnk668 = 4;
}

// A date before every season stands for none.
void cFEScreenData::ResetUnk000()
{
    mUnk000 = 1;
    mUnk004 = 0;
    mUnk008 = 0;
    mDate.mDay = 1;
    mDate.mMonth = 1;
    mDate.mYear = 1000;
}

void cFEScreenData::SetUnk000(int a, int b, int c)
{
    mUnk000 = a;
    mUnk004 = b;
    mUnk008 = c;
}

void cFEScreenData::GetUnk000(int* a, int* b, int* c)
{
    *a = mUnk000;
    *b = mUnk004;
    *c = mUnk008;
}

void cFEScreenData::ResetUnk014()
{
    mUnk014 = 0;
    mUnk018 = 0;
    mUnk01C = 0;
}

void cFEScreenData::SetUnk014(int a, int b, int c)
{
    mUnk014 = a;
    mUnk018 = b;
    mUnk01C = c;
}

void cFEScreenData::GetUnk014(int* a, int* b, int* c)
{
    *a = mUnk014;
    *b = mUnk018;
    *c = mUnk01C;
}

void cFEScreenData::SetUnk600(int value)
{
    mUnk600 = value;
}

int cFEScreenData::GetUnk600Payload()
{
    return fn_8057CF60(lbl_8061930C->GetLabelRowWord(0), mUnk600);
}

void cFEScreenData::ResetUnk010()
{
    mUnk010 = 0;
}

void cFEScreenData::SetUnk064(int value, int key)
{
    if (value == 0) {
        if (key > mUnk068)
            mUnk064 = value;
    } else {
        mUnk064 = value;
        mUnk068 = key;
    }
}

void cFEScreenData::SetUnk074(int value)
{
    mUnk074 = value;
}

int cFEScreenData::GetUnk074()
{
    return mUnk074;
}

void cFEScreenData::SetUnk07C(int a, int b)
{
    mUnk07C = a;
    mUnk080 = b;
}

void cFEScreenData::GetUnk07C(int* a, int* b)
{
    *a = mUnk07C;
    *b = mUnk080;
}

void cFEScreenData::SetUnk084(int a, int b)
{
    mUnk084 = a;
    mUnk088 = b;
}

void cFEScreenData::GetUnk084(int* a, int* b)
{
    *a = mUnk084;
    *b = mUnk088;
}

void cFEScreenData::ResetUnk020()
{
    mUnk020 = 0;
    mUnk024 = 0;
}

void cFEScreenData::SetLinkRow(const DatabaseLinkRow* row)
{
    mLinkRow = *row;
}

DatabaseLinkRow* cFEScreenData::GetLinkRow()
{
    return &mLinkRow;
}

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

void cFEScreenData::SetDayToCurrent()
{
    mDay = cSeason::Get()->GetCurrentDay();
}

int cFEScreenData::GetDay() const
{
    return mDay;
}

void cFEScreenData::SetUnk644ToCurrent()
{
    mUnk644 = cSeason::Get()->GetCurrentDay();
}

int cFEScreenData::GetUnk644() const
{
    return mUnk644;
}
