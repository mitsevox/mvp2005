#include "common/frontend/screens/feplayerspanel.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/audio/audio.h"

// Starts without the parts of the layout, on the first player.
cFEPlayersPanel::cFEPlayersPanel(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEPanel(name, visible, enabled, x, y, width, height, layer)
{
    mList = 0;
    mTeamLogo = 0;
    mLeague = 0;
    mUnk160 = 0;
    mRow = 1;
    mUnk16C = 1;
    mInfo = 0;
}

// Finds the list of the side in the layout.
void cFEPlayersPanel::Attach(cFEScreen* screen, int isHome, unsigned int team)
{
    cFEPanel::Attach(screen, isHome, team);
    if (isHome) {
        mList = screen->GetPath("HOMETEAM/HOMEPLAYERS")->AsGridGroup();
        mTeamLogo =
            screen->GetPath("HOMETEAM/HOMELOGOS/SG/GR1/ANIMHOMELOGO/HOMELOGO")->AsShapeList();
        mInfo = screen->GetPath("HOMETEAM/HOMEPLAYERINFO")->AsGroup();
        mLeague = screen->GetPath("HOMETEAM/LEAGUESG/LEAGUE")->AsTextList();
        mSide = 1;
    } else {
        mList = screen->GetPath("AWAYTEAM/AWAYPLAYERS")->AsGridGroup();
        mTeamLogo =
            screen->GetPath("AWAYTEAM/AWAYLOGOS/SG/GR1/ANIMAWAYLOGO/AWAYLOGO")->AsShapeList();
        mInfo = screen->GetPath("AWAYTEAM/AWAYPLAYERINFO")->AsGroup();
        mLeague = screen->GetPath("AWAYTEAM/LEAGUESG/LEAGUE")->AsTextList();
        mSide = 0;
    }
    mRow = 1;
}

// The club can change now, so the list starts over.
void cFEPlayersPanel::CloseBack()
{
    mList->SetVisible(false);
    mInfo->SetVisible(false);
    mRow = 1;
}

// Keeps the row, and which of the two numbers the list is by.
void cFEPlayersPanel::CloseForward()
{
    int byLevel = 1;
    mRow = mList->GetRow();
    mList->SetVisible(false);
    mInfo->SetVisible(false);
    if (mList->Get("TOPBAR", true)->AsGroup()->Get("HR", true)->AsText()->GetTextId() == 6554)
        byLevel = 0;
    cFESettings::Get()->mData.SetUnk65C(byLevel);
}

// Shows the players of the club that was chosen.
void cFEPlayersPanel::Open()
{
    mList->SetVisible(true);
    FillList();
    mList->SetRow(mRow);
    ShowPlayer();
    if (!cFESettings::Get()->IsMiniGame())
        mInfo->SetVisible(true);
    Update();
}

// The list moves up.
bool cFEPlayersPanel::OnUp(int pad)
{
    mList->OnUp();
    ShowPlayer();
    return true;
}

// The list stops.
bool cFEPlayersPanel::OnUpReleased(int pad)
{
    mList->OnUpReleased();
    ShowPlayer();
    return true;
}

// The list moves down.
bool cFEPlayersPanel::OnDown(int pad)
{
    mList->OnDown();
    ShowPlayer();
    return true;
}

// The list stops.
bool cFEPlayersPanel::OnDownReleased(int pad)
{
    mList->OnDownReleased();
    ShowPlayer();
    return true;
}

// The pointer has already moved the list.
bool cFEPlayersPanel::OnPointer(cFEElement* element, int row, int column, int value)
{
    if (element == mList)
        ShowPlayer();
    return true;
}

// Picks a player at random. The first row is not one.
void cFEPlayersPanel::OnNavBar(int command, int pad)
{
    int count = mList->GetRowCount();
    if (command == 0) {
        FrontendAudio::Get()->Play(163);
        int row = GetRandom(count - 1) + 1;
        mList->SetRow(row);
        ShowPlayer();
    }
}

// The arrows over the list stop.
bool cFEPlayersPanel::OnPrevious2Released(int pad)
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING)
        mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// The same on the other side.
bool cFEPlayersPanel::OnNext2Released(int pad)
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING)
        mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->OnNextReleased();
    return true;
}

// In a minigame the home run title over the list is only for a franchise, and the strikeouts title
// never shows. The arrows are for a franchise that bats too, on a side that has a user.
void cFEPlayersPanel::Update()
{
    cFEPanel::Update();
    if (cFESettings::Get()->IsMiniGame()) {
        mList->GetPath("TOPBAR/HR")->AsText()->SetVisible(cFESettings::Get()->IsFranchise());
        mList->GetPath("TOPBAR/STRIKEOUTS")->AsText()->SetVisible(false);
        if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING && mController != -1
            && mController != 5)
            mList->GetPath("TOPBAR/UNIQUEHRSG")
                ->AsSpinGroup()
                ->SetVisible(cFESettings::Get()->IsFranchise());
        else
            mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->SetVisible(false);
    }
}
