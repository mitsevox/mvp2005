#include "common/frontend/screens/feigrosterpopt.h"

#include "common/ai/scenes/scene.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fepausemenu.h"
#include "common/script/scriptmanager.h"

// The text id of what a player has.
int fn_800E6058(int injury);

// The menu is found when the screen comes up.
cFEIGRosterPOpt::cFEIGRosterPOpt(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMenu(0), mNavBar(0),
      mPopup(0), mIsLineupInvalid(0), mNextScreen("") {}

// Turns on what can be done now. When a player has to be replaced, says so.
void cFEIGRosterPOpt::OnEnter() {
    cFEMenuScreen::OnEnter();
    AttachNavBar();
    mMenu = Get("MENUOPTIONS", true)->AsGridGroup();
    SetOwnId(cFESettings::Get()->mData.mController);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_ROSTER_INVALID) {
        ShowProblem();
        mIsLineupInvalid = 1;
    }
    EnableChoices();
    ShowBallpark(Get("DETAILS", true)->AsGroup());
}

// Nothing of its own to do.
void cFEIGRosterPOpt::OnExit() {
    cFEMenuScreen::OnExit();
}

// The buttons at the bottom. When a player has to be replaced, there is no way back, and the menu
// belongs to the club that he plays for.
void cFEIGRosterPOpt::AttachNavBar() {
    cTPScene* scene = GetSceneAt(0);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    if (!mIsLineupInvalid)
        mNavBar->Add(1, 6667, 0);
    mNavBar->AddAt(1, 4, 14536, 1);
    mNavBar->Add(0, 6669, 2);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_ROSTER_INVALID) {
        cFESettings::Get()->mData.mController = 0;
        if (scene->mUnk700->GetLineupProblem(TEAM_HOME, 0)) {
            cFEScreenData* data = &cFESettings::Get()->mData;
            data->mController = scene->GetControllerSlot(TEAM_HOME);
        } else if (scene->mUnk700->GetLineupProblem(TEAM_AWAY, 0)) {
            cFEScreenData* data = &cFESettings::Get()->mData;
            data->mController = scene->GetControllerSlot(TEAM_AWAY);
        }
    }
    int controller = cFESettings::Get()->mData.mController;
    mNavBar->SetOwnId(controller);
    SetOwnId(controller);
}

// Moves the selection.
bool cFEIGRosterPOpt::OnUp(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEIGRosterPOpt::OnUpReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterPOpt::OnDown(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEIGRosterPOpt::OnDownReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnDownReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterPOpt::OnRight(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRight();
    return true;
}

// The selection stops.
bool cFEIGRosterPOpt::OnRightReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnRightReleased();
    return true;
}

// Moves the selection.
bool cFEIGRosterPOpt::OnLeft(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeft();
    return true;
}

// The selection stops.
bool cFEIGRosterPOpt::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mData.mController == pad)
        mMenu->OnLeftReleased();
    return true;
}

// Turns on what the rules and the bench allow.
void cFEIGRosterPOpt::EnableChoices() {
    cTPScene* scene = GetSceneAt(0);
    cFEGridGroup* menu = mMenu;
    int side = cFEPauseMenu::GetPausedSide();
    if (scene->mScriptManager->IsNewPitcher() ||
        scene->mBackend->mGame.GetState()->mState.GetFieldingSide() != side ||
        !scene->mUnk700->CanVisitMound())
        menu->AsGridGroup()->SetCellEnabled(CHOICE_MOUND_VISIT, 0, false);
    bool canReplacePitcher = CanReplacePitcher(scene, side);
    bool hasHitters = HasHittersLeft(scene, side);
    bool canDoubleSwitch = CanDoubleSwitch(scene, side);
    menu->SetCellEnabled(CHOICE_PITCHER, 0, canReplacePitcher);
    menu->SetCellEnabled(CHOICE_FIELDERS, 0, hasHitters);
    menu->SetCellEnabled(CHOICE_DOUBLE_SWITCH, 0, canDoubleSwitch);
}

// The pointer picks a row.
bool cFEIGRosterPOpt::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mMenu) {
        Pick(column);
        return true;
    }
    return false;
}

// The row is named for its screen.
void cFEIGRosterPOpt::GetNextScreen(char* name) {
    strncpy(name, mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}

// Back to the manager's menu, back to the game, or on to the row that is selected.
void cFEIGRosterPOpt::OnNavBar(int command, int pad) {
    const char* next = 0;
    switch (command) {
    case 0:
        next = "BACK";
        break;
    case 1: {
        if (mIsLineupInvalid && !IsLineupValid()) {
            ShowProblem();
            return;
        }
        next = "START";
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
        break;
    }
    case 2:
        if (cFESettings::Get()->mData.mController == pad) {
            Pick(mMenu->GetRow());
            return;
        }
        break;
    }
    if (cFESettings::Get()->mData.mController == pad) {
        cFEScreenName name;
        name = next;
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Goes to the screen of a row. The visit to the mound goes back to the game.
void cFEIGRosterPOpt::Pick(int row) {
    if (row == CHOICE_MOUND_VISIT) {
        GetSceneAt(0)->mUnk700->VisitMound(0);
        cReturnFromPauseMenuEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    cFEManager::Get()->GoToNextScreen(this);
}

// Goes to the screen where the player can be replaced.
void cFEIGRosterPOpt::OnMessageRead(int choice, cFEMenuScreen* owner) {
    cFEIGRosterPOpt* menu = (cFEIGRosterPOpt*)owner;
    menu->CloseMessage();
    cFEScreenName name;
    name = menu->mNextScreen;
    cFEManager::Get()->GoToScreen(name.mText, menu);
}

// The message cannot be left without reading it.
bool cFEIGRosterPOpt::MayLeaveMessage() {
    return false;
}

// Shows a message in place of the menu. The next screen comes once it was read.
void cFEIGRosterPOpt::ShowMessage(const unsigned short* text, const char* nextScreen) {
    mNextScreen = nextScreen;
    if (mPopup)
        CloseMessage();
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    SetEnabled(false);
    mNavBar->SetEnabled(false);
    mPopup->Set(this, OnMessageRead, MayLeaveMessage, text, 1, -1, 1, lbl_8061977C->GetText(8161),
                0, 0, 0, 0, false);
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    mPopup->SetOwnId(cFESettings::Get()->mData.mController);
    mPopup->Open();
}

// Takes the message away and brings the menu back.
void cFEIGRosterPOpt::CloseMessage() {
    mPopup->SetEnabled(false);
    mPopup->SetVisible(false);
    mPopup = 0;
    SetEnabled(true);
    mNavBar->SetEnabled(true);
}

// The player the umpire has thrown out.
void cFEIGRosterPOpt::FormatEjection(unsigned short* text, int isBatting) {
    int side;
    if (isBatting)
        side = cFESettings::Get()->mData.mBattingLineupSide;
    else
        side = cFESettings::Get()->mData.mFieldingLineupSide;
    cInGameTeam* team = GetSceneAt(0)->mBackend->mGame.GetState()->GetTeam(side);
    int playerID;
    for (int position = 0; position <= 9; ++position) {
        playerID = team->GetPlayerAtPosition((PlayerPosition)position);
        if (team->GetPlayerStatus(team->FindRosterIndex(playerID, 1)) == ROSTER_EJECTED) {
            cEjectionAudioEvent event(GetSceneAt(0)->FindPlayer(playerID));
            RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
            break;
        }
    }
    unsigned short name[100];
    FormatPlayerName(name, playerID, 0);
    USTR_substitute(text, lbl_8061977C->GetText(16714), name);
}

// The player who is hurt, and what he has.
void cFEIGRosterPOpt::FormatInjury(unsigned short* text, int isBatting) {
    int side;
    if (isBatting)
        side = cFESettings::Get()->mData.mBattingLineupSide;
    else
        side = cFESettings::Get()->mData.mFieldingLineupSide;
    cInGameTeam* team = GetSceneAt(0)->mBackend->mGame.GetState()->GetTeam(side);
    int playerID;
    for (int position = 0; position <= 9; ++position) {
        playerID = team->GetPlayerAtPosition((PlayerPosition)position);
        if (team->GetPlayerStatus(team->FindRosterIndex(playerID, 1)) == ROSTER_INJURED) {
            cInjuryAudioEvent event(GetSceneAt(0)->FindPlayer(playerID));
            RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
            break;
        }
    }
    unsigned short name[100];
    FormatPlayerName(name, playerID, 0);
    int rosterIndex = team->FindRosterIndex(playerID, 1);
    int injury = team->mPlayers.mPlayerRatings.ReadInt(PLAYER_INJURY, rosterIndex);
    USTR_substitute2(text, lbl_8061977C->GetText(14701), name,
                     lbl_8061977C->GetText(fn_800E6058(injury)));
}

// Selects the row that puts the lineup right and says what is wrong: a batter who has to pitch, or a
// pitcher or a fielder who is hurt or thrown out.
void cFEIGRosterPOpt::ShowProblem() {
    cTPScene* scene = GetSceneAt(0);
    int side = cFESettings::Get()->mData.mFieldingLineupSide;
    int controller = lbl_806192E0->mGames[0]->mSettings->GetController(side);
    cFESettings::Get()->mData.mController = controller;
    SetOwnId(controller);
    int problem = scene->mUnk700->GetLineupProblem(side, 0);
    cFEGridGroup* menu = mMenu;
    switch (problem) {
    case LINEUP_OK:
        break;
    case LINEUP_HITTER_PITCHING:
        menu->SetCellEnabled(CHOICE_PITCHER, 0, true);
        menu->SetSelection(CHOICE_PITCHER, 0);
        ShowMessage(lbl_8061977C->GetText(14241), "PITCHERSUB");
        break;
    case LINEUP_FIELDER_INJURED: {
        menu->SetCellEnabled(CHOICE_FIELDERS, 0, true);
        menu->SetSelection(CHOICE_FIELDERS, 0);
        unsigned short text[500];
        text[0] = 0;
        FormatInjury(text, 0);
        ShowMessage(text, "DEFENSIVESUB");
        break;
    }
    case LINEUP_PITCHER_INJURED: {
        menu->SetCellEnabled(CHOICE_PITCHER, 0, true);
        menu->SetSelection(CHOICE_PITCHER, 0);
        unsigned short text[500];
        text[0] = 0;
        FormatInjury(text, 0);
        ShowMessage(text, "PITCHERSUB");
        break;
    }
    case LINEUP_PITCHER_EJECTED: {
        menu->SetCellEnabled(CHOICE_PITCHER, 0, true);
        menu->SetSelection(CHOICE_PITCHER, 0);
        unsigned short text[500];
        text[0] = 0;
        FormatEjection(text, 0);
        ShowMessage(text, "PITCHERSUB");
        break;
    }
    case LINEUP_FIELDER_EJECTED: {
        menu->SetCellEnabled(CHOICE_FIELDERS, 0, true);
        menu->SetSelection(CHOICE_FIELDERS, 0);
        unsigned short text[500];
        text[0] = 0;
        FormatEjection(text, 0);
        ShowMessage(text, "DEFENSIVESUB");
        break;
    }
    }
}

// Whether nobody has to be replaced any more.
bool cFEIGRosterPOpt::IsLineupValid() {
    return GetSceneAt(0)->mUnk700->GetLineupProblem(cFEPauseMenu::GetPausedSide(), 0) == LINEUP_OK;
}
