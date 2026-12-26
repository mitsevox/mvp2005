#include "common/frontend/feoneteamscreen.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/teamrecords.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/fecontrollerselect.h"
#include "common/frontend/screens/feuserprofpopup.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"

// The screens built on this one add the panels.
cFEOneTeamScreen::cFEOneTeamScreen(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEPanelScreen(name, visible, enabled, x, y, width, height, layer)
{
}

// Closes the home side and gives the panels the controller that the game has for its one user, who
// bats in the batting mini game and pitches in the others. They start with the user's own team.
void cFEOneTeamScreen::Init()
{
    cFEPanelScreen::Init();
    mControllerSelect->ShowSide(TEAM_HOME, false);
    if (mPlayerInfoBar)
        mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, false, true, true, false);
    cGameSettings* settings = gGameStore->mGames[0]->mSettings;
    int controller = settings->GetController(
        cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING ? TEAM_AWAY : TEAM_HOME);
    mPanels.SetController(controller);
    mPlayerInfoBar->SetController(controller);
    settings->SetController(TEAM_AWAY, controller);
    settings->SetController(TEAM_HOME, -1);
    unsigned int team;
    if (cFESettings::Get()->IsFranchise() == 1)
        team = GetAffiliate(gDatabase->GetLabelRowWord(0), 0);
    else
        team = cFESettings::GetDefaultTeamKey();
    mPanels.Attach(this, 0, team);
    if (mProfilePopup) {
        mProfilePopup->SetPanels(&mPanels, &mOtherPanels);
        mProfilePopup->SetShowsAt(false);
    }
    mOtherPanels.ForEach(&cFEScreen::Init);
    mPanels.ForEach(&cFEScreen::Init);
}

// A mode that starts over takes the profiles from all controllers but the user's, who gets the one
// that is loaded.
void cFEOneTeamScreen::OnEnter()
{
    cFEPanelScreen::OnEnter();
    if (!cFESettings::Get()->IsFranchise()
        && cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
        cDatabaseTableManager* database = gDatabase;
        for (int i = 0; i < 4; ++i)
            database->SetControllerProfile(i, -1);
        database->SetControllerProfile(mPanels.GetController(), database->GetSelectedStoredRow());
    }
    ShowProfile(1);
    mPanels.ForEach(&cFEScreen::OnEnter);
}

// Leaves the panels.
void cFEOneTeamScreen::OnExit()
{
    cFEPanelScreen::OnExit();
    mPanels.ForEach(&cFEScreen::OnExit);
}

// Keeps the panels up to date. A user whose controller was pulled out loses the profile and starts
// at the first panel again.
void cFEOneTeamScreen::Update()
{
    cFEPanelScreen::Update();
    UpdateControllers();
    if (!CheckControllerAvailable(mPanels.GetController(), 0) && mPanels.GetController() != -1) {
        mPanels.GoTo(0);
        ClearProfile();
    }
    mPanels.Update();
}

// The panel hears of it.
void cFEOneTeamScreen::OnBeginFrame()
{
    mPanels.GetCurrent()->OnBeginFrame();
}

// The same here.
void cFEOneTeamScreen::OnEndFrame()
{
    mPanels.GetCurrent()->OnEndFrame();
}

// Whether it is the user's controller.
int cFEOneTeamScreen::HasPanel(int pad)
{
    return pad == mPanels.GetController();
}

// There is only the user, so the controller does not matter.
cFEPanel* cFEOneTeamScreen::GetPanel(int pad)
{
    return mPanels.GetCurrent();
}

// Goes on or back through the panels, and leaves the screen from the last or the first one. The
// button that goes back also works for other controllers while the user has none.
void cFEOneTeamScreen::OnNavBar(int command, int pad)
{
    bool isUser = mPanels.GetController() == pad;

    if (mPanels.IsExtraOpen() && isUser) {
        if (HasPanel(pad))
            GetPanel(pad)->OnNavBar(command, pad);
    } else if (isUser || command == PANEL_COMMAND_BACK) {
        switch (command) {
        case PANEL_COMMAND_FORWARD:
            if (isUser && mPanels.IsAtLast()) {
                mPanels.Confirm();
                OnConfirm();
                StoreControllers();
                cFEScreenName name;
                name = "ADVANCE";
                cFEManager::Get()->GoToScreen(name.mText, this);
            } else {
                FrontendAudio::Get()->Play(157);
                if (isUser)
                    mPanels.GoForward();
            }
            break;
        case PANEL_COMMAND_BACK:
            if (isUser && mPanels.IsAtFirst() || mPanels.GetController() == -1) {
                mPanels.Cancel();
                OnCancel();
                cFEScreenName name;
                name = "BACK";
                cFEManager::Get()->GoToScreen(name.mText, this);
            } else {
                FrontendAudio::Get()->Play(160);
                if (isUser)
                    mPanels.GoBack();
            }
            break;
        case PANEL_COMMAND_LEFT:
            if (isUser)
                ShowProfile(0);
            break;
        case PANEL_COMMAND_PROFILE:
            FrontendAudio::Get()->Play(163);
            if (isUser && !mPanels.IsExtraOpen()) {
                if (mControllerSelect)
                    mControllerSelect->LockSide(TEAM_AWAY, 1);
                mPanels.OpenExtra(0, this);
            }
            break;
        default:
            if (HasPanel(pad))
                GetPanel(pad)->OnNavBar(command, pad);
            break;
        }
    }
}

// The panel hears of it.
void cFEOneTeamScreen::OnSpin(cFESpinGroup* spin, bool next)
{
    mPanels.GetCurrent()->OnSpin(spin, next);
}

// The same here.
void cFEOneTeamScreen::OnGridMove(cFEGridGroup* grid)
{
    mPanels.GetCurrent()->OnGridMove(grid);
}

// The same here.
bool cFEOneTeamScreen::OnClick(cFEElement* element)
{
    return mPanels.GetCurrent()->OnClick(element);
}

// The pointer does nothing.
bool cFEOneTeamScreen::OnPointer(cFEElement* element, int row, int column, int value)
{
    return false;
}

// The same here.
bool cFEOneTeamScreen::OnRightClick(cFEElement* element, int row, int column, int value)
{
    return false;
}

// Gives the user the controller that the bar has on the side of the visitors now, and shows the
// profile that belongs to it.
void cFEOneTeamScreen::UpdateControllers()
{
    if (mControllerSelect && !AreControllersStored()) {
        int controller = mControllerSelect->FindController(TEAM_AWAY);
        if (mPanels.GetController() != -1 && controller == -1)
            OnNavBar(PANEL_COMMAND_LEFT, mPanels.GetController());
        if (mPanels.GetController() != controller) {
            mPanels.SetController(controller);
            mPlayerInfoBar->SetController(controller);
            ShowProfile(0);
        }
    }
}

// The user is done with the profile: the controller may move again.
void cFEOneTeamScreen::OnExtraClosed(int id, int isHome, bool confirmed)
{
    if (id == 0 && mControllerSelect) {
        mControllerSelect->LockSide(TEAM_AWAY, 0);
        if (confirmed)
            ShowProfile(1);
    }
}

// The user plays without one.
void cFEOneTeamScreen::ClearProfile()
{
    gDatabase->SetControllerProfile(mPanels.GetController(), -1);
    ShowProfile(0);
}

// Shows the name, or a text when there is no profile, and a mark when it was not saved.
void cFEOneTeamScreen::ShowProfile(int usesTeam)
{
    cFEText* name = GetPath("AWAYTEAM/USERNAME")->AsText();
    cFEElement* mark = FindPath("AWAYTEAM/PROFDIRTY");
    int profile = gDatabase->GetControllerProfile(mPanels.GetController());
    if (profile != -1) {
        unsigned short text[12];
        gDatabase->CopyRowLabel(profile, text, 0);
        name->SetText(text);
        if (mark) {
            if (gDatabase->IsStoredRowDirty(profile)) {
                if (!mark->IsVisible())
                    mark->SetVisible(true);
            } else
                mark->SetVisible(false);
        }
        if (usesTeam && !cFESettings::Get()->IsFranchise()) {
            unsigned int team = gDatabase->GetRowWord(profile, 0);
            mPanels.GetCurrent()->SetTeam(team);
            mPanels.GetCurrent()->Open();
        }
    } else {
        name->SetTextId(3004);
        if (mark)
            mark->SetVisible(false);
    }
}
