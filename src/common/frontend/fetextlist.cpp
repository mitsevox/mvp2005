// fetextlist.cpp: a line of text that steps through several entries. See fetext.h.
#include "common/frontend/fetext.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The league a team of the menus plays in, and the team at a place of the table.
extern "C" int fn_800E1990(int team);
extern "C" int fn_800E1ADC(int place);
// The names of a team in the language file, the name of its stadium, and that of a stadium.
extern "C" int fn_800E18F8(int team);
extern "C" int fn_800E1930(int team);
extern "C" int fn_800E1968(int team);
extern "C" int fn_800E197C(int team);
extern "C" int fn_800E18B0(int team);
extern "C" int fn_800E1B68(int stadium);
// The team at home in a stadium, and whether the stadium has none.
extern "C" int fn_80076104(int stadium, int unk1, int unk2);
extern "C" int fn_80075EF4(int stadium);
// The prize that unlocks a stadium, or -1, and whether it is given to everyone.
extern "C" int fn_8013BBF0(int stadium);
extern "C" int fn_80141710(int prize);
// Writes an amount of money and returns the text.
extern "C" unsigned short* fn_800DF254(unsigned short* text, float amount, int unk1, int unk2);

// A list starts without entries and is not a range of numbers.
cFETextList::cFETextList(const char* name, int depth, bool visible, bool enabled, int x, int y,
                         int width, int height, int offsetX, int offsetY, int font, int alignment,
                         const cFloatColor& color, const cFloatColor& pressedColor,
                         const cFloatColor& highlightedColor, const cFloatColor& disabledColor,
                         const cFloatColor& selectedColor, bool wraps, int lineSpacing,
                         bool startsOver, bool upperCase, bool flag8, bool flag9)
    : cFETextButton(name, depth, visible, enabled, x, y, width, height, offsetX, offsetY, font,
                    3004, alignment, wraps, lineSpacing, color, pressedColor, highlightedColor,
                    disabledColor, selectedColor, false, upperCase, flag8, flag9),
      cFEItemList(startsOver), mTeamTextKind(FETEAMTEXT_UNKNOWN), mIsNumber(false),
      mFirstNumber(0.0f), mLastNumber(0.0f), mStep(1.0f), mNumber(0.0f)
{
    mType = FEELEMENT_TEXT_LIST;
}

// An amount of money is written as the game does it, and any other number with the list's format.
void cFETextList::Refresh()
{
    char text[100];
    unsigned short money[100];
    if (mIsNumber) {
        if (strcmp(mFormat, "$") == 0) {
            fn_800DF254(money, mNumber, 0, 3);
            cFEText::SetText(money);
        } else {
            sprintf(text, mFormat, mNumber);
            cFEText::SetText(text);
        }
    } else if (GetCount() > 0) {
        SetTextId(mTextIds[GetIndex()]);
    }
}

// A range of numbers moves on by its step. At its end it stops or starts over.
bool cFETextList::Next()
{
    if (!mEnabled)
        return false;
    if (mIsNumber) {
        float number = mNumber + mStep;
        if (number > mLastNumber) {
            if (Wraps())
                number = mFirstNumber;
            else
                number = mLastNumber;
        }
        SetNumber(number);
    } else {
        cFEItemList::Next();
    }
    Refresh();
    return true;
}

// The other way round from Next.
bool cFETextList::Previous()
{
    if (!mEnabled)
        return false;
    if (mIsNumber) {
        float number = mNumber - mStep;
        if (number < mFirstNumber) {
            if (Wraps())
                number = mLastNumber;
            else
                number = mFirstNumber;
        }
        SetNumber(number);
    } else {
        cFEItemList::Previous();
    }
    Refresh();
    return true;
}

// The entries from the given place on move up by one.
void cFETextList::Insert(int index, int textId, int value)
{
    for (int i = GetCount() - 1; i >= index; --i) {
        mTextIds[i + 1] = mTextIds[i];
        mValues[i + 1] = mValues[i];
    }
    mTextIds[index] = textId;
    mValues[index] = value;
    SetCount(GetCount() + 1);
}

// A new entry goes to the end of the list.
void cFETextList::Add(int textId, int value)
{
    mTextIds[GetCount()] = textId;
    mValues[GetCount()] = value;
    SetCount(GetCount() + 1);
    Refresh();
}

// The entries after it move down by one.
void cFETextList::Remove(int index)
{
    SetCount(GetCount() - 1);
    for (int i = index; i < GetCount(); ++i) {
        mTextIds[i] = mTextIds[i + 1];
        mValues[i] = mValues[i + 1];
    }
    Refresh();
}

// Does nothing when no entry has the value.
void cFETextList::RemoveValue(int value)
{
    int index = FindValue(value);
    if (index != -1)
        Remove(index);
}

// Shows the entry at a place of the list.
void cFETextList::SetIndex(int index)
{
    cFEItemList::SetIndex(index);
    Refresh();
}

// Shows the entry with the value, if there is one.
void cFETextList::SelectValue(int value)
{
    int index = FindValue(value);
    if (index != -1)
        SetIndex(index);
}

// Stops on the last entry when none is the number.
void cFETextList::SelectNumber(int number)
{
    for (int i = 0; i < GetCount(); ++i) {
        SetIndex(i);
        if (GetNumberAt(GetIndex()) == number) {
            Refresh();
            return;
        }
    }
}

// The number that the text of an entry says.
int cFETextList::GetNumberAt(int index)
{
    char text[100];
    USTR_strcpyW(text, lbl_8061977C->GetText(mTextIds[index]));
    return atoi(text);
}

// The value is what the entry stands for, such as a team.
void cFETextList::SetValueAt(int index, int value)
{
    mValues[index] = value;
}

// What an entry stands for, such as a team.
int cFETextList::GetValueAt(int index)
{
    return mValues[index];
}

// What an entry says in the language file.
const unsigned short* cFETextList::GetTextAt(int index)
{
    return lbl_8061977C->GetText(mTextIds[index]);
}

// The list was made with a text of some team: which of the team texts it is says what kind of name
// the list is for.
int cFETextList::GetTeamTextKind()
{
    if (mTeamTextKind == FETEAMTEXT_UNKNOWN) {
        int textId = GetTextId();
        int team = 0;
        while (true) {
            if (team >= 124)
                break;
            int text0 = fn_800E18F8(team);
            int text1 = fn_800E1930(team);
            int text2 = fn_800E1968(team);
            int text3 = fn_800E18B0(team);
            int text4 = fn_800E197C(team);
            if (textId == text0) {
                mTeamTextKind = FETEAMTEXT_0;
                break;
            } else if (textId == text1) {
                mTeamTextKind = FETEAMTEXT_1;
                break;
            } else if (textId == text2) {
                mTeamTextKind = FETEAMTEXT_2;
                break;
            } else if (textId == text3) {
                mTeamTextKind = FETEAMTEXT_STADIUM;
                break;
            } else if (textId == text4) {
                mTeamTextKind = FETEAMTEXT_4;
                break;
            }
            ++team;
        }
    }
    return mTeamTextKind;
}

// The line of the language file with a team's name of the given kind.
int cFETextList::GetTeamText(int kind, int team)
{
    switch (kind) {
    case FETEAMTEXT_0:
        return fn_800E18F8(team);
    case FETEAMTEXT_1:
        return fn_800E1930(team);
    case FETEAMTEXT_STADIUM:
        return fn_800E18B0(team);
    case FETEAMTEXT_4:
        return fn_800E197C(team);
    case FETEAMTEXT_2:
    default:
        return fn_800E1968(team);
    }
}

// The entry is named the way the list names its teams.
void cFETextList::AddTeam(int team)
{
    int kind = GetTeamTextKind();
    unsigned int key = cFESettings::GetTeamKey(team);
    int textId = GetTeamText(kind, team);
    Add(textId, key);
}

// The same for a team given by its key, which is what the entries have as their values.
void cFETextList::AddTeamByKey(unsigned int key)
{
    int kind = GetTeamTextKind();
    int team = cFESettings::FindTeam(key);
    int textId = GetTeamText(kind, team);
    Add(textId, key);
}

// An all-star team is in the list during a game it plays in. Outside a game the selected row of
// the database decides.
void cFETextList::AddTeams(bool byTable)
{
    Clear();
    int kind = GetTeamTextKind();
    if (GetTeamTextKind() == FETEAMTEXT_STADIUM && HasExtraTeams()) {
        SetExtraTeams(false);
        Clear();
    }
    if (kind == FETEAMTEXT_UNKNOWN)
        return;
    for (int i = 0; i < 124; ++i) {
        int team = 0;
        switch (byTable) {
        case false:
            team = i;
            break;
        case true:
            team = fn_800E1ADC(i);
            break;
        }
        if (!HasExtraTeams()) {
            if (team == 30 || team == 31 || team == ALL_STARS_AWAY || team == ALL_STARS_HOME)
                continue;
        } else if (team == ALL_STARS_AWAY || team == ALL_STARS_HOME) {
            if (cFEManager::Get()->GetInGame()) {
                unsigned int away;
                unsigned int home;
                if (cFESettings::Get()->IsHomeRunDerby() || cFESettings::Get()->IsPitcherShowdown()
                    || cFESettings::Get()->IsBatterPitcherDuel()) {
                    home = lbl_806192E0->mGames[1]->mGame.mState->mTeams[0].mRecord.mKey;
                    away = lbl_806192E0->mGames[0]->mGame.mState->mTeams[0].mRecord.mKey;
                } else {
                    away = lbl_806192E0->mGames[0]->mGame.mState->mTeams[0].mRecord.mKey;
                    home = lbl_806192E0->mGames[0]->mGame.mState->mTeams[1].mRecord.mKey;
                }
                if (cFESettings::FindTeam(away) != team && cFESettings::FindTeam(home) != team)
                    continue;
            } else {
                cDatabaseTableManager* database = lbl_8061930C;
                int row = database->GetSelectedStoredRow();
                if (row == -1 || !database->GetRowTailFlag(row, team == ALL_STARS_HOME))
                    continue;
            }
        }
        if (fn_800E1990(team) == GetLeague()) {
            int textId = GetTeamText(kind, team);
            unsigned int key = cFESettings::GetTeamKey(team);
            Add(textId, key);
        }
    }
}

// hideLocked puts another text in place of the name of a stadium that is still locked.
void cFETextList::AddStadiums(bool byTeam, bool withExtras, bool hideLocked)
{
    Clear();
    for (int stadium = 0; stadium < 56; ++stadium) {
        int row = fn_8013BBF0(stadium);
        if (row != -1) {
            if (!withExtras)
                continue;
            if (hideLocked) {
                cDatabaseTableManager* database = lbl_8061930C;
                int profile = database->GetSelectedStoredRow();
                if (!fn_80141710(row)
                    && (profile == -1 || !database->GetRowSecondaryFlag(profile, row))) {
                    int textId = 20256;
                    switch (stadium) {
                    case 30:
                        textId = 20256;
                        break;
                    case 33:
                        textId = 20257;
                        break;
                    case 35:
                        textId = 20258;
                        break;
                    case 36:
                        textId = 20259;
                        break;
                    case 40:
                        textId = 20260;
                        break;
                    case 42:
                        textId = 20261;
                        break;
                    case 43:
                        textId = 20262;
                        break;
                    case 44:
                        textId = 20263;
                        break;
                    case 39:
                        textId = 22303;
                        break;
                    case 37:
                        textId = 22306;
                        break;
                    case 45:
                        textId = 22300;
                        break;
                    case 41:
                        textId = 22301;
                        break;
                    case 32:
                        textId = 22302;
                        break;
                    case 38:
                        textId = 22307;
                        break;
                    case 34:
                        textId = 22304;
                        break;
                    case 31:
                        textId = 23152;
                        break;
                    }
                    Add(textId, stadium);
                    continue;
                }
            }
        }
        int textId;
        if (!byTeam || fn_80075EF4(stadium))
            textId = fn_800E1B68(stadium);
        else
            textId = fn_800E1930(fn_80076104(stadium, 0, 0));
        Add(textId, stadium);
    }
}

// The number shown is the first one to start with.
void cFETextList::SetRange(const char* format, float first, float last, float step)
{
    mIsNumber = true;
    mFirstNumber = first;
    mLastNumber = last;
    mStep = step;
    mNumber = first;
    strcpy(mFormat, format);
    SetCount(GetCount() + (int)((last - first) / step) + 1);
    Refresh();
}

// Shows a number of the range.
void cFETextList::SetNumber(float number)
{
    mNumber = number;
    Refresh();
}

// Which entry shows.
int cFETextList::GetIndex()
{
    return cFEItemList::GetIndex();
}

// The entry with this text, or -1.
int cFETextList::Find(int textId)
{
    for (int i = 0; i < GetCount(); ++i) {
        if (mTextIds[i] == textId)
            return i;
    }
    return -1;
}

// The entry with this value, or -1.
int cFETextList::FindValue(int value)
{
    for (int i = 0; i < GetCount(); ++i) {
        if (mValues[i] == value)
            return i;
    }
    return -1;
}
