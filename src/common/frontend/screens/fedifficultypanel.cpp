#include "common/frontend/screens/fedifficultypanel.h"

#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/audio/audio.h"

#include <stdlib.h>

// Starts closed.
cFEDifficultyPanel::cFEDifficultyPanel(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEPanel(name, visible, enabled, x, y, width, height, layer)
{
    mList = 0;
    mUnk158 = 0;
    mLogo = 0;
    mTeamLogo = 0;
    mIsOpen = 0;
}

// Nothing of its own to take down.
cFEDifficultyPanel::~cFEDifficultyPanel()
{
}

// Finds the list of the side in the layout and starts it at the second difficulty.
void cFEDifficultyPanel::Attach(cFEScreen* screen, int isHome, unsigned int team)
{
    cFEPanel::Attach(screen, isHome, team);
    if (isHome) {
        mList = screen->GetPath("HOMETEAM/HOMEDIFFICULTY")->AsGridGroup();
        mTeamLogo =
            screen->GetPath("HOMETEAM/HOMELOGOS/SG/GR1/ANIMHOMELOGO/HOMELOGO")->AsShapeList();
    } else {
        mList = screen->GetPath("AWAYTEAM/AWAYDIFFICULTY")->AsGridGroup();
        mTeamLogo =
            screen->GetPath("AWAYTEAM/AWAYLOGOS/SG/GR1/ANIMAWAYLOGO/AWAYLOGO")->AsShapeList();
    }
    if (mList->FindPath("MAINLOGO"))
        mLogo = mList->GetPath("MAINLOGO")->AsShapeList();
    else
        mLogo = 0;
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING
        || cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED)
        mList->GetPath("STAT")->AsText()->SetTextId(15535);
    else
        mList->GetPath("STAT")->AsText()->SetTextId(15531);
    mList->AsGridGroup()->SetRow(1);
    mList->SetVisible(false);
}

// Goes away for the panel before.
void cFEDifficultyPanel::CloseBack()
{
    mIsOpen = 0;
    mList->SetVisible(false);
}

// Goes away for the panel after.
void cFEDifficultyPanel::CloseForward()
{
    mIsOpen = 0;
    mList->SetVisible(false);
}

// Shows the list with the logo of the club that was chosen.
void cFEDifficultyPanel::Open()
{
    mIsOpen = 1;
    mList->SetVisible(true);
    if (mLogo)
        mLogo->SelectTeam(mTeamLogo->GetTeam(), false);
}

// Nothing here depends on the profile.
void cFEDifficultyPanel::Refresh()
{
}

// A side without a controller has no difficulty to pick, except in the minigames. The list goes by
// the controller that the side had before this one.
void cFEDifficultyPanel::SetController(int pad)
{
    if (mList && mIsOpen && !cFESettings::Get()->IsMiniGame()) {
        if (mController == -1) {
            mList->SetEnabled(false);
            mList->GetPath("STAT")->AsText()->SetText("");
        } else {
            mList->SetEnabled(true);
            ShowDescription();
        }
    }
    mController = pad;
}

// The game takes the difficulty for the side.
void cFEDifficultyPanel::Confirm()
{
    int difficulty;
    switch (mList->AsGridGroup()->GetRow()) {
    case 0:
        difficulty = 0;
        break;
    case 1:
        difficulty = 1;
        break;
    case 2:
        difficulty = 2;
        break;
    case 3:
        difficulty = 3;
        break;
    default:
        difficulty = 0;
        break;
    }
    cGameSettings* settings = gGameStore->mGames[0]->mSettings;
    if (mIsHome)
        settings->SetDifficulty(TEAM_HOME, difficulty);
    else
        settings->SetDifficulty(TEAM_AWAY, difficulty);
}

// The game never had the choice.
void cFEDifficultyPanel::Cancel()
{
}

// The list moves up.
bool cFEDifficultyPanel::OnUp(int pad)
{
    mList->OnUp();
    ShowDescription();
    return true;
}

// The list stops.
bool cFEDifficultyPanel::OnUpReleased(int pad)
{
    mList->OnUpReleased();
    ShowDescription();
    return true;
}

// The list moves down.
bool cFEDifficultyPanel::OnDown(int pad)
{
    mList->OnDown();
    ShowDescription();
    return true;
}

// The list stops.
bool cFEDifficultyPanel::OnDownReleased(int pad)
{
    mList->OnDownReleased();
    ShowDescription();
    return true;
}

// The panel has no arrows.
void cFEDifficultyPanel::OnSpin(cFESpinGroup* spin, bool next)
{
}

// Nothing here changes with the other parts of the screen.
void cFEDifficultyPanel::OnBeginFrame()
{
}

// The two pitching minigames have texts of their own. The last two rows have their texts the
// other way round.
void cFEDifficultyPanel::ShowDescription()
{
    int text = 0;
    int row = mList->GetRow();
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING
        || cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED) {
        switch (row) {
        case 0:
            text = 15534;
            break;
        case 1:
            text = 15535;
            break;
        case 2:
            text = 15537;
            break;
        case 3:
            text = 15536;
            break;
        }
    } else {
        switch (row) {
        case 0:
            text = 15530;
            break;
        case 1:
            text = 15531;
            break;
        case 2:
            text = 15533;
            break;
        case 3:
            text = 15532;
            break;
        }
    }
    if (text)
        mList->GetPath("STAT")->AsText()->SetTextId(text);
}

// The sign that the side is ready takes the place of the list.
void cFEDifficultyPanel::SetReady()
{
    mIsReady = 1;
    mList->SetVisible(false);
}

// The list is back.
void cFEDifficultyPanel::ClearReady()
{
    mIsReady = 0;
    mList->SetVisible(true);
}

// The pointer has already moved the list.
bool cFEDifficultyPanel::OnPointer(cFEElement* element, int row, int column, int value)
{
    if (element == mList) {
        ShowDescription();
        FrontendAudio::Get()->Play(153);
    }
    return true;
}

// Picks one at random.
void cFEDifficultyPanel::OnNavBar(int command, int pad)
{
    if (command == 0) {
        FrontendAudio::Get()->Play(163);
        mList->SetRow(GetRandomRow(4));
        ShowDescription();
    }
}

// One of the first four whatever the count, by the standard random numbers and not the menus' own.
int cFEDifficultyPanel::GetRandomRow(int count)
{
    int number = rand() % 65535;
    return number & 3;
}
