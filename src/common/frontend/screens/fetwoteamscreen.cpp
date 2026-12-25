#include "common/frontend/screens/fetwoteamscreen.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/fecontrollerselect.h"
#include "common/frontend/screens/feuserprofpopup.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"

// The names of the screens that come after a screen and before it.
static const char* sScreenAfter = "ADVANCE";
static const char* sScreenBefore = "BACK";

// Starts without the signs that a side is ready.
cFETwoTeamScreen::cFETwoTeamScreen(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEPanelScreen(name, visible, enabled, x, y, width, height, layer)
{
    mAwayReady = 0;
    mHomeReady = 0;
    mCanSwitchSides = 0;
}

// Finds the parts of the layout and gives the panels of each side the club that side had last.
void cFETwoTeamScreen::Init()
{
    cFEPanelScreen::Init();
    cFEElement* ready = Find("AWAYREADY", true);
    if (ready) {
        mAwayReady = ready->AsGroup();
        mHomeReady = Get("HOMEREADY", true)->AsGroup();
        mAwayReady->SetLayer(mAwayReady->mLayer + 1);
        mHomeReady->SetLayer(mAwayReady->mLayer + 1);
        mAwayReady->SetVisible(false);
        mHomeReady->SetVisible(false);
    }
    if (mPlayerInfoBar) {
        mPlayerInfoBar->SetPanel(mAwayPanels.GetCurrent(), cFEPlayerInfoBar::SIDE_LEFT);
        mPlayerInfoBar->SetPanel(mHomePanels.GetCurrent(), cFEPlayerInfoBar::SIDE_RIGHT);
        mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, true, true, false);
    }
    cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
    mOldAway = settings->GetController(TEAM_AWAY);
    mOldHome = settings->GetController(TEAM_HOME);
    mAwayPanels.SetController(mOldAway);
    mHomePanels.SetController(mOldHome);

    unsigned int home = 0;
    unsigned int away = 0;
    cBackend* game = lbl_806192E0->mGames[0];
    cBackend* otherGame = lbl_806192E0->mGames[1];
    if (cFESettings::Get()->IsPlayNow() == 1 || cFESettings::Get()->IsExhibition() == 1
        || cFESettings::Get()->IsScenario() == 1 || cFESettings::Get()->IsManagerMode() == 1
        || cFESettings::Get()->IsFranchise() == 1) {
        home = game->mGame.mState->GetTeam(TEAM_HOME)->GetTeamID();
        away = game->mGame.mState->GetTeam(TEAM_AWAY)->GetTeamID();
    } else if (cFESettings::Get()->IsHomeRunDerby() == 1) {
        home = otherGame->mGame.mState->GetTeam(TEAM_AWAY)->GetTeamID();
        away = game->mGame.mState->GetTeam(TEAM_AWAY)->GetTeamID();
    } else if (cFESettings::Get()->IsPitcherShowdown() == 1) {
        home = otherGame->mGame.mState->GetTeam(TEAM_HOME)->GetTeamID();
        away = game->mGame.mState->GetTeam(TEAM_HOME)->GetTeamID();
    } else if (cFESettings::Get()->IsBatterPitcherDuel() == 1) {
        home = otherGame->mGame.mState->GetTeam(TEAM_HOME)->GetTeamID();
        away = game->mGame.mState->GetTeam(TEAM_AWAY)->GetTeamID();
    }
    if (!home)
        home = cFESettings::GetDefaultHomeTeamKey();
    if (!away)
        away = cFESettings::GetDefaultAwayTeamKey();
    mAwayPanels.Attach(this, 0, away);
    mHomePanels.Attach(this, 1, home);
    if (mProfilePopup)
        mProfilePopup->SetPanels(&mAwayPanels, &mHomePanels);
    mHomePanels.ForEach(&cFEScreen::Init);
    mAwayPanels.ForEach(&cFEScreen::Init);
}

// Opens the panels of both sides.
void cFETwoTeamScreen::OnEnter()
{
    cFEPanelScreen::OnEnter();
    mHomePanels.ForEach(&cFEScreen::OnEnter);
    mAwayPanels.ForEach(&cFEScreen::OnEnter);
}

// Leaves the panels of both sides.
void cFETwoTeamScreen::OnExit()
{
    cFEPanelScreen::OnExit();
    mHomePanels.ForEach(&cFEScreen::OnExit);
    mAwayPanels.ForEach(&cFEScreen::OnExit);
}

// The panel of the user, or the user without an opponent goes over to the other side.
bool cFETwoTeamScreen::OnLeft(int pad)
{
    if (HasPanel(pad)) {
        if (mCanSwitchSides && mAwayPanels.GetController() == -1)
            SwitchSides();
        else
            return GetPanel(pad)->OnLeft(pad);
    }
    return false;
}

// The same to the right, where the home side is.
bool cFETwoTeamScreen::OnRight(int pad)
{
    if (HasPanel(pad)) {
        if (mCanSwitchSides && mHomePanels.GetController() == -1)
            SwitchSides();
        else
            return GetPanel(pad)->OnRight(pad);
    }
    return false;
}

// Only the panels of the side the controller is on now can be used.
void cFETwoTeamScreen::SwitchSides()
{
    if (mCanSwitchSides) {
        FrontendAudio::Get()->Play(155);
        if (!HasSwitched()) {
            ClearReady(TEAM_AWAY);
            ClearReady(TEAM_HOME);
        }
        int away = mAwayPanels.GetController();
        mAwayPanels.SetController(mHomePanels.GetController());
        mHomePanels.SetController(away);
        if (mAwayPanels.GetController() == -1) {
            mHomePanels.Enable(true);
            mAwayPanels.Enable(false);
        } else {
            mHomePanels.Enable(false);
            mAwayPanels.Enable(true);
        }
    }
}

// Forgets what was chosen and goes back to the screen before.
void cFETwoTeamScreen::GoBack()
{
    mHomePanels.Cancel();
    mAwayPanels.Cancel();
    OnCancel();
    cFEScreenName name;
    name = sScreenBefore;
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Keeps the panels up to date. Where the user cannot switch sides, a side whose controller was
// pulled out is not ready any more, loses its profile and starts at its first panel again.
void cFETwoTeamScreen::Update()
{
    cFEPanelScreen::Update();
    if (!mCanSwitchSides) {
        UpdateControllers();
        if (!CheckControllerAvailable(mHomePanels.GetController(), 0)) {
            ClearReady(TEAM_HOME);
            if (mHomePanels.GetController() != -1) {
                mHomePanels.GoTo(0);
                ClearProfile(TEAM_HOME);
            }
        }
        if (!CheckControllerAvailable(mAwayPanels.GetController(), 0)) {
            ClearReady(TEAM_AWAY);
            if (mAwayPanels.GetController() != -1) {
                mAwayPanels.GoTo(0);
                ClearProfile(TEAM_AWAY);
            }
        }
    }
    mHomePanels.Update();
    mAwayPanels.Update();
}

// The panels of both sides hear of it.
void cFETwoTeamScreen::Unk238()
{
    mHomePanels.GetCurrent()->Unk238();
    mAwayPanels.GetCurrent()->Unk238();
}

// The same here.
void cFETwoTeamScreen::Unk240()
{
    mHomePanels.GetCurrent()->Unk240();
    mAwayPanels.GetCurrent()->Unk240();
}

// Whether the controller has a side.
int cFETwoTeamScreen::HasPanel(int pad)
{
    if (pad == mHomePanels.GetController() || pad == mAwayPanels.GetController())
        return true;
    return false;
}

// Whether the user is on the side that had no controller when the screen came up.
bool cFETwoTeamScreen::HasSwitched()
{
    if (mCanSwitchSides) {
        cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
        int home = settings->GetController(TEAM_HOME);
        int away = settings->GetController(TEAM_AWAY);
        if (home == -1 && mHomePanels.GetController() != -1
            || away == -1 && mAwayPanels.GetController() != -1)
            return true;
    }
    return false;
}

// Any controller but that of the home side gets the panels of the visitors.
cFEPanel* cFETwoTeamScreen::GetPanel(int pad)
{
    return GetPanels(pad)->GetCurrent();
}

// The same for all the panels of the side.
cFEPanelStack* cFETwoTeamScreen::GetPanels(int pad)
{
    if (mHomePanels.GetController() == pad)
        return &mHomePanels;
    return &mAwayPanels;
}

// Goes on, goes back or starts the game, by the button and how far both sides are.
void cFETwoTeamScreen::OnNavBar(int command, int pad)
{
    bool isAwayReady = IsReady(TEAM_AWAY);
    bool isHomeReady = IsReady(TEAM_HOME);
    bool isAwayAtLast = !isAwayReady && mAwayPanels.IsAtLast();
    bool isHomeAtLast = !isHomeReady && mHomePanels.IsAtLast();
    bool isAway = mAwayPanels.GetController() == pad;
    bool isHome = mHomePanels.GetController() == pad;
    bool hasSwitched = HasSwitched();

    if (mAwayPanels.IsExtraOpen() && isAway || mHomePanels.IsExtraOpen() && isHome) {
        if (HasPanel(pad))
            GetPanel(pad)->OnNavBar(command, pad);
    } else if (isAway || isHome || command == PANEL_COMMAND_BACK) {
        switch (command) {
        case PANEL_COMMAND_FORWARD:
            if (isAwayAtLast && isHomeReady && isAway || isHomeAtLast && isAwayReady && isHome
                || isAwayAtLast && !hasSwitched && mHomePanels.GetController() == -1 && isAway
                || isHomeAtLast && !hasSwitched && mAwayPanels.GetController() == -1 && isHome) {
                if (mControllerSelect) {
                    if (!cFESettings::Get()->IsFranchise())
                        lbl_806192E0->mGames[0]->Reset();
                    if (cFESettings::Get()->IsScenario())
                        lbl_806192E0->mGames[0]->mConditions->mShortGame = 1;
                    if (!lbl_806192E0->mGames[0]->IsUnderWay()) {
                        int away = mControllerSelect->FindController(TEAM_AWAY);
                        int home = mControllerSelect->FindController(TEAM_HOME);
                        bool isHomeComputer = home == -1 || home == 5;
                        bool isAwayComputer = away == -1 || away == 5;
                        if (isHomeComputer == isAwayComputer)
                            lbl_806192E0->mGames[0]->mConditions->mShortGame = 1;
                    }
                    if (!lbl_806192E0->mGames[0]->mConditions->mShortGame
                        && lbl_806192E0->mGames[0]->IsUnderWay() && HaveSidesChanged()) {
                        AskToStart();
                        break;
                    }
                }
                mHomePanels.Confirm();
                mAwayPanels.Confirm();
                OnConfirm();
                StoreControllers();
                cFEScreenName name;
                name = sScreenAfter;
                cFEManager::Get()->GoToScreen(name.mText, this);
            } else {
                FrontendAudio::Get()->Play(157);
                if (isHomeAtLast && isHome) {
                    GetPanel(pad)->Confirm();
                    SetReady(TEAM_HOME);
                    if (hasSwitched)
                        SwitchSides();
                } else if (isAwayAtLast && isAway) {
                    GetPanel(pad)->Confirm();
                    SetReady(TEAM_AWAY);
                    if (hasSwitched)
                        SwitchSides();
                }
                if (!isHomeAtLast && isHome)
                    mHomePanels.GoForward();
                else if (!isAwayAtLast && isAway)
                    mAwayPanels.GoForward();
            }
            break;
        case PANEL_COMMAND_BACK: {
            bool isAwayAtFirst = !isAwayReady && mAwayPanels.IsAtFirst();
            bool isHomeAtFirst = !isHomeReady && mHomePanels.IsAtFirst();
            if (isAwayAtFirst && isHomeAtFirst || isHomeAtFirst && isHome
                || isAwayAtFirst && isAway || !isHome && !isAway) {
                GoBack();
            } else {
                FrontendAudio::Get()->Play(160);
                if (isAwayReady && isAway)
                    ClearReady(TEAM_AWAY);
                else if (isHomeReady && isHome)
                    ClearReady(TEAM_HOME);
                else if (isAway)
                    mAwayPanels.GoBack();
                else if (isHome)
                    mHomePanels.GoBack();
            }
            break;
        }
        case PANEL_COMMAND_LEFT:
            if (isAwayReady && isHome) {
                ClearReady(TEAM_AWAY);
                ClearProfile(TEAM_AWAY);
            } else if (isHomeReady && isAway) {
                ClearReady(TEAM_HOME);
                ClearProfile(TEAM_HOME);
            }
            break;
        case PANEL_COMMAND_PROFILE:
            FrontendAudio::Get()->Play(163);
            if (isAway) {
                if (!mAwayPanels.IsExtraOpen() && !IsReady(TEAM_AWAY)) {
                    if (mControllerSelect)
                        mControllerSelect->LockSide(TEAM_AWAY, 1);
                    mAwayPanels.OpenExtra(0, this);
                }
            } else {
                if (!mHomePanels.IsExtraOpen() && !IsReady(TEAM_HOME)) {
                    if (mControllerSelect)
                        mControllerSelect->LockSide(TEAM_HOME, 1);
                    mHomePanels.OpenExtra(0, this);
                }
            }
            break;
        case PANEL_COMMAND_PLAYER_INFO:
            FrontendAudio::Get()->Play(157);
            if (isAway) {
                if (IsPlayerInfoShown(TEAM_AWAY))
                    HidePlayerInfo(TEAM_AWAY);
                else
                    ShowPlayerInfo(TEAM_AWAY);
            } else if (isHome) {
                if (IsPlayerInfoShown(TEAM_HOME))
                    HidePlayerInfo(TEAM_HOME);
                else
                    ShowPlayerInfo(TEAM_HOME);
            }
            break;
        default:
            if (HasPanel(pad))
                GetPanel(pad)->OnNavBar(command, pad);
            break;
        }
    }
}

// The panels of both sides hear of it.
void cFETwoTeamScreen::OnSpin(cFESpinGroup* spin, bool next)
{
    mHomePanels.GetCurrent()->OnSpin(spin, next);
    mAwayPanels.GetCurrent()->OnSpin(spin, next);
}

// The same here.
void cFETwoTeamScreen::OnGridMove(cFEGridGroup* grid)
{
    mHomePanels.GetCurrent()->OnGridMove(grid);
    mAwayPanels.GetCurrent()->OnGridMove(grid);
}

// The same here.
bool cFETwoTeamScreen::Unk248(cFEElement* element)
{
    mHomePanels.GetCurrent()->Unk248(element);
    return mAwayPanels.GetCurrent()->Unk248(element);
}

// The pointer does nothing.
bool cFETwoTeamScreen::OnPointer(cFEElement* element, int row, int column, int value)
{
    return false;
}

// The same here.
bool cFETwoTeamScreen::Unk258(cFEElement* element, int row, int column, int value)
{
    return false;
}

// Takes the sign away and shows the panel of the side again.
void cFETwoTeamScreen::ClearReady(int side)
{
    if (side == TEAM_AWAY) {
        if (mAwayReady && mAwayReady->IsVisible()) {
            mAwayReady->SetVisible(false);
            mAwayPanels.GetCurrent()->ClearReady();
            mAwayPanels.Enable(true);
        }
    } else if (mHomeReady && mHomeReady->IsVisible()) {
        mHomeReady->SetVisible(false);
        mHomePanels.GetCurrent()->ClearReady();
        mHomePanels.Enable(true);
    }
}

// Shows the sign in the place of the panel of the side.
void cFETwoTeamScreen::SetReady(int side)
{
    if (side == TEAM_AWAY) {
        if (mAwayReady && !mAwayReady->IsVisible()) {
            mAwayReady->SetVisible(true);
            mAwayPanels.GetCurrent()->SetReady();
            mAwayPanels.Enable(false);
        }
    } else if (mHomeReady && !mHomeReady->IsVisible()) {
        mHomeReady->SetVisible(true);
        mHomePanels.GetCurrent()->SetReady();
        mHomePanels.Enable(false);
    }
}

// By the sign.
bool cFETwoTeamScreen::IsReady(int side)
{
    if (side == TEAM_AWAY) {
        if (mAwayReady)
            return mAwayReady->IsVisible();
    } else if (side == TEAM_HOME) {
        if (mHomeReady)
            return mHomeReady->IsVisible();
    }
    return false;
}

// The bar goes on showing the player of the other side.
void cFETwoTeamScreen::HidePlayerInfo(int side)
{
    if (side == TEAM_AWAY) {
        mAwayPanels.GetCurrent()->OnPlayerInfoHidden();
        mPlayerInfoBar->SetPlayer1(0);
    } else {
        mHomePanels.GetCurrent()->OnPlayerInfoHidden();
        mPlayerInfoBar->SetPlayer2(0);
    }
}

// Shows the player the panel of the side has selected.
void cFETwoTeamScreen::ShowPlayerInfo(int side)
{
    if (side == TEAM_AWAY) {
        if (mAwayPanels.IsEnabled()) {
            cFEPanel* panel = mAwayPanels.GetCurrent();
            panel->OnPlayerInfoShown();
            mPlayerInfoBar->SetPlayer1(panel->GetPlayer());
            mPlayerInfoBar->SelectSide(0, false);
            mPlayerInfoBar->ShowArrows(0, panel->GetPlayerCount() > 1);
        }
    } else {
        if (mHomePanels.IsEnabled()) {
            cFEPanel* panel = mHomePanels.GetCurrent();
            panel->OnPlayerInfoShown();
            mPlayerInfoBar->SetPlayer2(panel->GetPlayer());
            mPlayerInfoBar->SelectSide(1, false);
            mPlayerInfoBar->ShowArrows(1, panel->GetPlayerCount() > 1);
        }
    }
}

// By the player on that side of the bar.
bool cFETwoTeamScreen::IsPlayerInfoShown(int side)
{
    if (mPlayerInfoBar) {
        if (side == TEAM_AWAY)
            return mPlayerInfoBar->GetPlayer1() != 0;
        else
            return mPlayerInfoBar->GetPlayer2() != 0;
    }
    return false;
}

// Gives the sides the controllers that the bar has for them now. When one went away, the sign and
// the profile of the other side are cleared.
void cFETwoTeamScreen::UpdateControllers()
{
    if (mControllerSelect && !AreControllersStored()) {
        int controller = mControllerSelect->FindController(TEAM_HOME);
        if (mHomePanels.GetController() != -1 && controller == -1)
            OnNavBar(PANEL_COMMAND_LEFT, mHomePanels.GetController());
        mHomePanels.SetController(controller);
        controller = mControllerSelect->FindController(TEAM_AWAY);
        if (mAwayPanels.GetController() != -1 && controller == -1)
            OnNavBar(PANEL_COMMAND_LEFT, mAwayPanels.GetController());
        mAwayPanels.SetController(controller);
    }
}

// Closes the side on the bar with the controllers.
void cFETwoTeamScreen::LockController(int side)
{
    mControllerSelect->SetSideOpen(side == TEAM_AWAY, false);
}

// The user is done with the profile: the controller may move again.
void cFETwoTeamScreen::OnExtraClosed(int id, int isHome, bool confirmed)
{
    if (id == 0 && mControllerSelect) {
        if (isHome) {
            mControllerSelect->LockSide(TEAM_HOME, 0);
            if (confirmed)
                ShowProfile(TEAM_HOME, 1);
        } else {
            mControllerSelect->LockSide(TEAM_AWAY, 0);
            if (confirmed)
                ShowProfile(TEAM_AWAY, 1);
        }
    }
}

// The controller plays without one.
void cFETwoTeamScreen::ClearProfile(int side)
{
    if (side == TEAM_AWAY)
        lbl_8061930C->SetControllerProfile(mAwayPanels.GetController(), -1);
    else
        lbl_8061930C->SetControllerProfile(mHomePanels.GetController(), -1);
}

// Shows the name, or a text when there is no profile, and a mark when it was not saved.
void cFETwoTeamScreen::ShowProfile(int side, int usesTeam)
{
    cFEText* name;
    cFEElement* mark;
    int profile;
    if (side == TEAM_HOME) {
        name = GetPath("HOMETEAM/USERNAME")->AsText();
        mark = FindPath("HOMETEAM/PROFDIRTY");
        profile = lbl_8061930C->GetControllerProfile(mHomePanels.GetController());
    } else {
        name = GetPath("AWAYTEAM/USERNAME")->AsText();
        mark = FindPath("AWAYTEAM/PROFDIRTY");
        profile = lbl_8061930C->GetControllerProfile(mAwayPanels.GetController());
    }
    if (profile != -1) {
        unsigned short text[12];
        lbl_8061930C->CopyRowLabel(profile, text, 0);
        name->SetText(text);
        if (mark) {
            if (lbl_8061930C->IsStoredRowDirty(profile)) {
                if (!mark->IsVisible())
                    mark->SetVisible(true);
            } else
                mark->SetVisible(false);
        }
        if (usesTeam && !cFESettings::Get()->IsFranchise()) {
            unsigned int team = lbl_8061930C->GetRowWord(profile, 0);
            if (side == TEAM_HOME && mHomePanels.IsAtFirst()) {
                mHomePanels.GetCurrent()->SetTeam(team);
                mHomePanels.GetCurrent()->Open();
            } else if (side == TEAM_AWAY && mAwayPanels.IsAtFirst()) {
                mAwayPanels.GetCurrent()->SetTeam(team);
                mAwayPanels.GetCurrent()->Open();
            }
        }
    } else {
        name->SetTextId(3004);
        if (mark)
            mark->SetVisible(false);
    }
}

// The popup offers to start the game all the same.
void cFETwoTeamScreen::AskToStart()
{
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnStartAnswer, 0, 23772, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
    popup->Open();
}

// Starts it as a game that does not count.
void cFETwoTeamScreen::OnStartAnswer(int choice, cFEMenuScreen* owner)
{
    cFETwoTeamScreen* screen = (cFETwoTeamScreen*)owner;
    switch (choice) {
    case 0:
        break;
    case 1: {
        screen->mHomePanels.Confirm();
        screen->mAwayPanels.Confirm();
        screen->OnConfirm();
        screen->StoreControllers();
        lbl_806192E0->mGames[0]->mConditions->mShortGame = 1;
        cFEScreenName name;
        name = sScreenAfter;
        cFEManager::Get()->GoToScreen(name.mText, screen);
        break;
    }
    }
}

// Whether a side is played by a user now and was not before, or the other way round.
bool cFETwoTeamScreen::HaveSidesChanged()
{
    int away = mControllerSelect->FindController(TEAM_AWAY);
    int home = mControllerSelect->FindController(TEAM_HOME);
    bool wasHomeComputer = mOldHome == -1 || mOldHome == 5;
    bool wasAwayComputer = mOldAway == -1 || mOldAway == 5;
    bool isHomeComputer = home == -1 || home == 5;
    bool isAwayComputer = away == -1 || away == 5;
    return wasHomeComputer != isHomeComputer || wasAwayComputer != isAwayComputer;
}
