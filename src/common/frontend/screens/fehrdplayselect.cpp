#include "common/frontend/screens/fehrdplayselect.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fecontrollerselect.h"

void fn_8055AC44(DatabaseTeamRatings* ratings, int level);
// Gives the user of a controller a profile; -1 takes it away.
extern "C" void fn_8007DA8C(cDatabaseTableManager* manager, int controller, int row);

// Gives each side its four panels.
cFEHrdPlaySelect::cFEHrdPlaySelect(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFETwoTeamScreen(name, visible, enabled, x, y, width, height, layer),
      mAwayTeam(name, visible, enabled, x, y, width, height, layer),
      mHomeTeam(name, visible, enabled, x, y, width, height, layer),
      mAwayPlayers(name, visible, enabled, x, y, width, height, layer),
      mHomePlayers(name, visible, enabled, x, y, width, height, layer),
      mAwayJersey(name, visible, enabled, x, y, width, height, layer),
      mHomeJersey(name, visible, enabled, x, y, width, height, layer),
      mAwayDifficulty(name, visible, enabled, x, y, width, height, layer),
      mHomeDifficulty(name, visible, enabled, x, y, width, height, layer)
{
    mAwayPanels.Add(&mAwayTeam);
    mHomePanels.Add(&mHomeTeam);
    mAwayPanels.Add(&mAwayPlayers);
    mHomePanels.Add(&mHomePlayers);
    mAwayPanels.Add(&mAwayJersey);
    mHomePanels.Add(&mHomeJersey);
    mAwayPanels.Add(&mAwayDifficulty);
    mHomePanels.Add(&mHomeDifficulty);
    cOnDemandManager::Get()->SetFileLimit(9);
}

// The panels go with the screen.
cFEHrdPlaySelect::~cFEHrdPlaySelect()
{
}

// Rates the clubs of the majors. The first user starts on the home side, alone.
void cFEHrdPlaySelect::Init()
{
    fn_8055AC44(&mRatings, 0);
    cFETwoTeamScreen::Init();
    mAwayPanels.SetController(-1);
    mHomePanels.SetController(0);
}

// A new game starts without profiles but for the user's own. The title is the one of the minigame,
// and the derby shows how many swings there are.
void cFEHrdPlaySelect::OnEnter()
{
    cFETwoTeamScreen::OnEnter();
    if (!cFESettings::Get()->IsFranchise()
        && cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
        cDatabaseTableManager* manager = lbl_8061930C;
        for (int i = 0; i < 4; ++i)
            fn_8007DA8C(manager, i, -1);
        fn_8007DA8C(manager, mHomePanels.GetController(), manager->GetSelectedStoredRow());
    }
    cFEMoviePlayer::Get()->Pause(1, 1);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept(PANEL_COMMAND_FORWARD);
    navBar->AddBack(PANEL_COMMAND_BACK);
    navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
    cFEGroup* titleGroup = Get("TITLE", true)->AsGroup();
    cFEText* title = titleGroup->Get("TITLE", true)->AsText();
    cFEShape* underscore = titleGroup->Get("UNDERSCORE", true)->AsShape();
    cFEGroup* homeRuns = Get("HRS", true)->AsGroup();
    homeRuns->SetVisible(false);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_PITCHERSHOWDOWN) {
        title->SetTextId(705);
    } else if (cFESettings::Get()->GetStamp() == FE_STAMP_HOMERUNSHOWDOWN) {
        title->SetTextId(704);
        homeRuns->SetVisible(true);
        navBar->Add(2, 15525, 0);
    } else {
        title->SetTextId(706);
    }
    PlaceTitle(title, underscore);
    if (cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_SET_TO_DEFAULTS) {
        ShowProfile(TEAM_AWAY, 1);
        ShowProfile(TEAM_HOME, 1);
    }
    mAwayPanels.GoToFirst();
    mHomePanels.GoToFirst();
}

// The bar offers to go on only while no jersey is locked. A profile is for a side with a user, and
// nothing works without one.
void cFEHrdPlaySelect::Update()
{
    cFETwoTeamScreen::Update();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    if ((mAwayPanels.GetController() == 5 || mAwayPanels.GetController() == -1)
        && (mHomePanels.GetController() == 5 || mHomePanels.GetController() == -1)) {
        navBar->Remove(0);
        navBar->Remove(2);
        navBar->Remove(3);
    } else {
        navBar->AddBack(PANEL_COMMAND_BACK);
        if (mAwayPanels.GetCurrent() == &mAwayJersey || mHomePanels.GetCurrent() == &mHomeJersey) {
            if (mAwayPanels.GetCurrent()->IsAllowed() && mHomePanels.GetCurrent()->IsAllowed())
                navBar->AddAccept(PANEL_COMMAND_FORWARD);
        } else {
            navBar->AddAccept(PANEL_COMMAND_FORWARD);
        }
        if (!(cFESettings::Get()->mStampFlags & FE_STAMP_FLAG_DISALLOW_TEAM_CHANGE)
            && !cFESettings::Get()->IsFranchise()) {
            cFEScreen* popup = cFEManager::Get()->FindScreen("USERPROFPOPUP");
            if (popup->Get("HOMETEAM", true)->IsVisible()
                    && (mAwayPanels.GetController() == 5 || mAwayPanels.GetController() == -1)
                || popup->Get("AWAYTEAM", true)->IsVisible()
                    && (mHomePanels.GetController() == 5 || mHomePanels.GetController() == -1)) {
                navBar->Remove(2);
                navBar->Remove(3);
            } else {
                navBar->Add(2, 15525, 0);
                navBar->Add(3, 15342, PANEL_COMMAND_PROFILE);
            }
        }
    }
    ShowProfile(TEAM_HOME, 0);
    ShowProfile(TEAM_AWAY, 0);
}

// The game takes the controllers of the two sides at once.
void cFEHrdPlaySelect::StoreControllers()
{
    cFEControllerSelect* select =
        (cFEControllerSelect*)cFEManager::Get()->GetScreen("CNTRLSELECT");
    if (select) {
        cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
        settings->SetController(TEAM_AWAY, select->FindController(TEAM_AWAY));
        settings->SetController(TEAM_HOME, select->FindController(TEAM_HOME));
        OnControllersStored();
    }
}

// Stops the pictures that are still on their way.
void cFEHrdPlaySelect::OnExit()
{
    cFETwoTeamScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}
