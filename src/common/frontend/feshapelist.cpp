// feshapelist.cpp: a picture that shows one of several textures. See feshape.h.
#include "common/frontend/feshape.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"

#include <stdio.h>
#include <string.h>

// How a list of teams looks for its pictures: 0 at once, 1 whenever it draws, 2 as it did before.
extern int lbl_8061AC54;

// The league a team of the menus plays in, its number in the names of its pictures, and the team at a
// place of the table.
extern "C" int fn_800E1990(int team);
extern "C" int fn_800E1AC8(int team);
extern "C" int fn_800E1ADC(int place);

// A list starts without pictures.
cFEShapeList::cFEShapeList(const char* name, int depth, bool visible, bool enabled, int x, int y,
                           int width, int height, bool wraps, bool flipX, bool flipY, bool flag8,
                           bool flag9, float alpha, float angle)
    : cFEShape(name, depth, visible, enabled, x, y, width, height, "", "", false, 0, false, flipX,
               flipY, flag8, flag9, alpha, angle),
      cFEItemList(wraps)
{
    mFind = true;
    mType = FEELEMENT_SHAPE_LIST;
    cFEElement::SetAlpha(alpha);
}

// An empty list draws nothing.
void cFEShapeList::Draw()
{
    if (GetCount() > 0 && mVisible)
        cFEShape::Draw();
}

// Shows the next picture of the list.
bool cFEShapeList::Next()
{
    if (!mEnabled)
        return false;
    cFEItemList::Next();
    cFEShape::SetTexture(mTextures[GetIndex()], mFind);
    return true;
}

// Shows the picture before it.
bool cFEShapeList::Previous()
{
    if (!mEnabled)
        return false;
    cFEItemList::Previous();
    cFEShape::SetTexture(mTextures[GetIndex()], mFind);
    return true;
}

// Shows the picture at a place of the list.
void cFEShapeList::SetIndex(int index)
{
    cFEItemList::SetIndex(index);
    cFEShape::SetTexture(mTextures[GetIndex()], mFind);
}

// A new picture goes to the end of the list, and shows at once if that is the place that shows.
void cFEShapeList::Add(const char* texture, int value, bool find)
{
    int index = GetCount();
    strcpy(mTextures[index], texture);
    mValues[index] = value;
    mFind = find;
    if (index == GetIndex())
        cFEShape::SetTexture(mTextures[GetIndex()], mFind);
    SetCount(index + 1);
}

// The pictures after it move down by one. The one that shows stays until the list moves.
void cFEShapeList::Remove(int index)
{
    SetCount(GetCount() - 1);
    for (int i = index; i < GetCount(); ++i) {
        strcpy(mTextures[i], mTextures[i + 1]);
        mValues[i] = mValues[i + 1];
    }
}

// The picture that shows follows at once.
void cFEShapeList::SetFind(bool find)
{
    mFind = find;
    cFEShape::SetTexture(mTextures[GetIndex()], mFind);
}

// Does nothing when no picture has the value.
void cFEShapeList::RemoveValue(int value)
{
    int index = FindValue(value);
    if (index != -1)
        Remove(index);
}

// Shows the picture with the value, if there is one.
void cFEShapeList::SelectValue(int value)
{
    int index = FindValue(value);
    if (index != -1)
        SetIndex(index);
}

// The picture with this value, or -1.
int cFEShapeList::FindValue(int value)
{
    for (int i = 0; i < GetCount(); ++i) {
        if (mValues[i] == value)
            return i;
    }
    return -1;
}

// The value is what the picture stands for, such as a team.
void cFEShapeList::SetValueAt(int index, int value)
{
    mValues[index] = value;
}

// What a picture stands for, such as a team.
int cFEShapeList::GetValueAt(int index)
{
    return mValues[index];
}

// The pictures of the teams share their first letter, which the list has from its first texture.
void cFEShapeList::AddTeam(int team)
{
    char texture[16];
    char letter = GetTextureAt(0)[0];
    unsigned int key = cFESettings::GetTeamKey(team);
    sprintf(texture, "%c%03d", letter, fn_800E1AC8(team));
    Add(texture, key, true);
}

// The same for a team given by its key.
void cFEShapeList::AddTeamByKey(unsigned int key)
{
    char texture[16];
    char letter = GetTextureAt(0)[0];
    sprintf(texture, "%c%03d", letter, fn_800E1AC8(cFESettings::FindTeam(key)));
    Add(texture, key, true);
}

// The all-star teams are in the list on the same terms as in a text list.
void cFEShapeList::AddTeams(bool byTable)
{
    switch (lbl_8061AC54) {
    case 0:
        SetFind(true);
        break;
    case 1:
        SetFind(false);
        break;
    case 2:
        break;
    }
    char letter = GetTextureAt(0)[0];
    Clear();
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
                if (row == -1 || !database->GetRowTailFlag(row, team == ALL_STARS_AWAY ? 0 : 1))
                    continue;
            }
        }
        if (fn_800E1990(team) == GetLeague()) {
            char texture[16];
            unsigned int key = cFESettings::GetTeamKey(team);
            sprintf(texture, "%c%03d", letter, fn_800E1AC8(team));
            Add(texture, key, mFind);
        }
    }
}
