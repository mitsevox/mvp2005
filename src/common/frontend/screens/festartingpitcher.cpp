#include "common/frontend/screens/festartingpitcher.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/ondemandmanager.h"

// The lineups that the clubs of a game start with, by who pitches for the other club.
void fn_80078E10(const cDatabaseTableManager* manager, unsigned int away, unsigned int home,
                 int unk3, int* awayLineup, int* homeLineup);

// Nothing was changed that has to be put back.
void cFEStartingPitcher::OnCancel()
{
}

// Gives each side its panel, and finds the colours of the clubs in the layout.
void cFEStartingPitcher::Init()
{
    cFESettings::Get()->mData.SetUnk648(1);
    mCanSwitchSides = 1;
    mAwayPanels.Add(&mAwayPitcher);
    mHomePanels.Add(&mHomePitcher);
    cOnDemandManager::Get()->SetFileLimit(9);
    cFETwoTeamScreen::Init();
    mAwayBar = Get("AWAYSIDE", true)->AsGroup()->GetPath("LOWERART/TEAMBAR")->AsShapeList();
    mAwayGradient = Get("AWAYSIDE", true)->AsGroup()->GetPath("LOWERART/TEAMGRAD")->AsShapeList();
    mHomeBar = Get("HOMESIDE", true)->AsGroup()->GetPath("LOWERART/TEAMBAR")->AsShapeList();
    mHomeGradient = Get("HOMESIDE", true)->AsGroup()->GetPath("LOWERART/TEAMGRAD")->AsShapeList();
}

// Sets the clubs up again after a game, and shows their colours. In a season the rotation can be
// changed from here. A side without a user is ready at once.
void cFEStartingPitcher::OnEnter()
{
    cFETwoTeamScreen::OnEnter();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int away = lbl_806192E0->mGames[0]->mGame.mState->mTeams[TEAM_AWAY].GetTeamID();
    unsigned int home = lbl_806192E0->mGames[0]->mGame.mState->mTeams[TEAM_HOME].GetTeamID();
    if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
        int setting = lbl_806192E0->mGames[0]->mSettings->mUnk2C;
        int awayLineup = 0;
        int homeLineup = 0;
        fn_80078E10(manager, away, home, setting, &awayLineup, &homeLineup);
        cTeamSetup homeSetup(home, homeLineup, REST_NOBODY, 0);
        cTeamSetup awaySetup(away, awayLineup, REST_NOBODY, 0);
        lbl_806192E0->mGames[0]->mGame.mState->Setup(&homeSetup, &awaySetup, 0, 0, 0.0f);
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(PANEL_COMMAND_BACK);
    navBar->AddAccept(PANEL_COMMAND_FORWARD);
    navBar->Add(3, 6703, PANEL_COMMAND_PLAYER_INFO);
    if (cFESettings::Get()->IsFranchise() && !lbl_806192E0->mGames[0]->IsSeasonAllStarGame())
        navBar->Add(2, 19855, 0);
    mAwayPanels.GoToFirst();
    mHomePanels.GoToFirst();
    if (mAwayPanels.GetController() == -1)
        mAwayPanels.Enable(false);
    else if (mHomePanels.GetController() == -1)
        mHomePanels.Enable(false);
    cFEGroup* awaySide = Get("AWAYSIDE", true)->AsGroup();
    cFEGroup* homeSide = Get("HOMESIDE", true)->AsGroup();
    cFEShapeList* awayCap = awaySide->GetPath("LOWERART/CAPLARGE")->AsShapeList();
    cFEShapeList* homeCap = homeSide->GetPath("LOWERART/CAPLARGE")->AsShapeList();
    awayCap->AsShapeList()->SelectTeam(away, false);
    homeCap->AsShapeList()->SelectTeam(home, false);
    mAwayBar->SelectTeam(away, false);
    mAwayGradient->SelectTeam(away, false);
    mHomeBar->SelectTeam(home, false);
    mHomeGradient->SelectTeam(home, false);
}

// Stops the pictures that are still on their way.
void cFEStartingPitcher::OnExit()
{
    cOnDemandManager::Get()->CancelLoads();
    cFETwoTeamScreen::OnExit();
    cFESettings::Get()->mData.SetUnk648(0);
}

// Opens the rotation, or does what every two-team screen does.
void cFEStartingPitcher::OnNavBar(int command, int pad)
{
    if (HasPanel(pad)) {
        if (command == 0) {
            cFEScreenName name;
            name = "ROTATION";
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else {
            cFETwoTeamScreen::OnNavBar(command, pad);
        }
    }
}
