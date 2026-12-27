#include "common/frontend/screens/festartinglineup.h"

#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ondemandmanager.h"

// Gives each side its panel, and finds the buttons and the colours of the clubs in the layout.
void cFEStartingLineup::Init()
{
    cFESettings::Get()->mData.SetShowsGameStats(1);
    mCanSwitchSides = 1;
    mAwayPanels.Add(&mAwayLineup);
    mHomePanels.Add(&mHomeLineup);
    cOnDemandManager::Get()->SetFileLimit(9);
    cFETwoTeamScreen::Init();
    cFEGroup* away = Get("AWAYSIDE", true)->AsGroup();
    cFEGroup* home = Get("HOMESIDE", true)->AsGroup();
    mAwayDone = away->Get("DONE", true)->AsGroup();
    mHomeDone = home->Get("DONE", true)->AsGroup();
    mAwayBar = away->GetPath("LOWERBARART/TEAMBAR")->AsShapeList();
    mAwayGradient = away->GetPath("LOWERBARART/TEAMGRAD")->AsShapeList();
    mHomeBar = home->GetPath("LOWERBARART/TEAMBAR")->AsShapeList();
    mHomeGradient = home->GetPath("LOWERBARART/TEAMGRAD")->AsShapeList();
}

// A side without a user has nothing to do. The bar with the details of a player starts on the
// fielding page for both.
void cFEStartingLineup::OnEnter()
{
    cFETwoTeamScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(PANEL_COMMAND_BACK);
    navBar->Add(2, 15341, 1);
    navBar->Add(0, 15340, 0);
    navBar->Add(3, 6703, PANEL_COMMAND_PLAYER_INFO);
    mAwayPanels.GoToFirst();
    mHomePanels.GoToFirst();
    if (mAwayPanels.GetController() == -1) {
        mAwayPanels.Enable(false);
        mAwayDone->SetVisible(false);
        mAwayDone->SetHighlighted(false);
    } else if (mHomePanels.GetController() == -1) {
        mHomePanels.Enable(false);
        mHomeDone->SetVisible(false);
        mHomeDone->SetHighlighted(false);
    }
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_RIGHT, 9311);
    mPlayerInfoBar->SetPage(cFEPlayerInfoBar::SIDE_LEFT, 9311);
    unsigned int away = gGameStore->mGames[0]->mGame.mState->mTeams[TEAM_AWAY].GetTeamID();
    unsigned int home = gGameStore->mGames[0]->mGame.mState->mTeams[TEAM_HOME].GetTeamID();
    mAwayBar->SelectTeam(away, false);
    mAwayGradient->SelectTeam(away, false);
    mHomeBar->SelectTeam(home, false);
    mHomeGradient->SelectTeam(home, false);
}

// The buttons of the bar are for the list, and go when every user is on "Done".
void cFEStartingLineup::Update()
{
    cFETwoTeamScreen::Update();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    cGameSettings* settings = gGameStore->mGames[0]->mSettings;
    int away = settings->GetController(TEAM_AWAY);
    int home = settings->GetController(TEAM_HOME);
    if (away != -1 && home != -1) {
        if (mAwayDone->mHighlighted && mHomeDone->mHighlighted) {
            navBar->Remove(2);
            navBar->Remove(3);
            navBar->Add(0, 6669, 0);
        } else {
            navBar->Add(2, 15341, 1);
            navBar->Add(0, 15340, 0);
            navBar->Add(3, 6703, PANEL_COMMAND_PLAYER_INFO);
        }
    } else if (away != -1 && mAwayDone->mHighlighted && mAwayDone->IsEnabled()
               || home != -1 && mHomeDone->mHighlighted && mHomeDone->IsEnabled()) {
        navBar->Remove(2);
        navBar->Remove(3);
        navBar->Add(0, 6669, 0);
    } else {
        navBar->Add(2, 15341, 1);
        navBar->Add(0, 15340, 0);
        navBar->Add(3, 6703, PANEL_COMMAND_PLAYER_INFO);
    }
}

// Stops the pictures that are still on their way.
void cFEStartingLineup::OnExit()
{
    cOnDemandManager::Get()->CancelLoads();
    cFETwoTeamScreen::OnExit();
    cFESettings::Get()->mData.SetShowsGameStats(0);
}

// A game that is simulated in front of the user goes on with these batting orders.
void cFEStartingLineup::OnConfirm()
{
    if (cFESettings::Get()->IsFranchise() == 1 || cFESettings::Get()->IsManagerMode() == 1)
        cSeason::Get()->ShowSimulatedGame();
}

// The first button on "Done" is the one that goes on. A warning takes the button for the details.
void cFEStartingLineup::OnNavBar(int command, int pad)
{
    if (HasPanel(pad)) {
        if (IsOnDone(pad) && command != PANEL_COMMAND_BACK) {
            if (command == 0)
                cFETwoTeamScreen::OnNavBar(PANEL_COMMAND_FORWARD, pad);
        } else if (!IsWarningShown(pad) || command != PANEL_COMMAND_PLAYER_INFO) {
            cFETwoTeamScreen::OnNavBar(command, pad);
        }
    }
}

// By the side the controller has.
bool cFEStartingLineup::IsOnDone(int pad)
{
    if (mAwayDone->mHighlighted && pad == mAwayPanels.GetController())
        return true;
    if (mHomeDone->mHighlighted && pad == mHomePanels.GetController())
        return true;
    return false;
}

// The same for the warning.
bool cFEStartingLineup::IsWarningShown(int pad)
{
    if (pad == mAwayPanels.GetController() && mAwayLineup.IsWarningShown())
        return true;
    if (pad == mHomePanels.GetController() && mHomeLineup.IsWarningShown())
        return true;
    return false;
}
