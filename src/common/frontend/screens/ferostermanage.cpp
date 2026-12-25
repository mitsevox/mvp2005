#include "common/frontend/screens/ferostermanage.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/feutil.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFERosterManage::cFERosterManage(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeam = 0;
}

// Has nothing of its own to find in the layout.
void cFERosterManage::Init() {
    cFEMenuScreen::Init();
}

// Fills the league up with new players first. The menu is the one for all the rosters, or the one
// that is reached from the season's own menu.
void cFERosterManage::OnEnter() {
    cFEMenuScreen::OnEnter();
    cPlayerGenerator* generator = new ((cMemHeap*)0x100) cPlayerGenerator;
    for (unsigned int players = lbl_8061930C->CountAuxiliaryTableRows(); players < cPlayerDraft::kMaxPlayers; players++)
        generator->Generate(0, 1);
    delete generator;
    mTeam = 0;
    cFEGroup* mainMenu = Get("ROSTERMAIN", true)->AsGroup();
    cFEGroup* subMenu = Get("ROSTERSUB", true)->AsGroup();
    if (cFESettings::Get()->mStamp == FE_STAMP_ROSTERS) {
        mainMenu->SetVisible(false);
        subMenu->SetVisible(true);
        mCell = subMenu->Get("CELL2", true)->AsGridGroup();
    } else {
        mainMenu->SetVisible(true);
        subMenu->SetVisible(false);
        mCell = mainMenu->Get("CELL", true)->AsGridGroup();
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
    navBar->AddBack();
    if (cFESettings::Get()->mStamp == FE_STAMP_PLAY_MOVIE)
        cFEMoviePlayer::Get()->Play(FE_MOVIE_LAST, 1);
}

// Runs the selected entry of the menu.
bool cFERosterManage::OnAccept(int pad) {
    RunSelected();
    return true;
}

// Leaves only with rosters that keep the rules, and after a question. The smaller menu does
// neither.
bool cFERosterManage::OnBack(int pad) {
    if (Get("ROSTERMAIN", true)->IsVisible()) {
        mTeam = 0;
        int problem = 0;
        if (!cSeason::Get()->CheckAllRosters(&mTeam, &problem)) {
            AskToFixRoster(mTeam, problem);
        } else {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            popup->Set(this, OnLeaveAnswer, MayNotLeave, 14671, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
            popup->Open();
        }
    } else {
        SetNextScreen("BACK");
        SetUnk130(0);
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// Moves up in the menu.
bool cFERosterManage::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFERosterManage::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFERosterManage::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFERosterManage::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// A pick with the pointer runs the entry.
bool cFERosterManage::OnPointer(cFEElement* element, int cell, int row, int column) {
    return RunSelected();
}

// Goes to the screen that saves, loads or deletes the rosters, or asks before it puts back the
// original ones. The entry's own name is the name of the next screen.
bool cFERosterManage::RunSelected() {
    const char* entry = mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
    const unsigned short* fileName = lbl_8061977C->GetText(1551);
    if (!strcmp(entry, "SAVEROSTERS")) {
        cFESettings::Get()->mData.SetUnk4C4(cFECardAccess::ACTION_SAVE, SECTION_ROSTERS, 0,
                                            fileName);
    } else if (!strcmp(entry, "LOADROSTERS")) {
        cFESettings::Get()->mData.SetUnk4C4(cFECardAccess::ACTION_LOAD, SECTION_ROSTERS, 0,
                                            fileName);
    } else if (!strcmp(entry, "DELETEROSTERS")) {
        cFESettings::Get()->mData.SetUnk4C4(cFECardAccess::ACTION_DELETE, SECTION_ROSTERS, 0,
                                            fileName);
    } else if (!strcmp(entry, "RESETROSTERS")) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->Set(this, OnResetAnswer, MayNotLeave, 14177, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        popup->Open();
        return false;
    }
    SetNextScreen(entry);
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// The answer to the question whether to put the original rosters back: with yes they come back and
// a message says so.
void cFERosterManage::OnResetAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        lbl_8061930C->LoadRosters();
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
        popup->SkipSound();
        popup->Set(owner, OnResetClosed, MayNotLeave, 14178, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        popup->Open();
        break;
    }
}

// The answer to the question whether to leave.
void cFERosterManage::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    cFERosterManage* screen = (cFERosterManage*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        screen->SetNextScreen("BACK");
        screen->SetUnk130(1);
        cFEManager::Get()->GoToNextScreen(screen);
        break;
    }
}

// Goes to the screen that was asked for.
void cFERosterManage::GetNextScreen(char* name) {
    name[0] = 0;
    strcpy(name, mNextScreen);
}

// The selection in the menu is lit only while the screen has the controller.
void cFERosterManage::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}

// Says what is wrong with a team's roster and asks whether the computer should set it right.
void cFERosterManage::AskToFixRoster(unsigned int team, int problem) {
    unsigned short text[1000];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    FormatRosterProblem(team, problem, text);
    AppendText(text, lbl_8061977C->GetText(17617));
    popup->Set(this, OnAutoRosterAnswer, 0, text, 2, -1, 1, lbl_8061977C->GetText(1001),
               lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    popup->Open();
}

// The answer to the question whether to let the computer set the roster.
void cFERosterManage::OnAutoRosterAnswer(int choice, cFEMenuScreen* owner) {
    cFERosterManage* screen = (cFERosterManage*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        if (!lbl_8061930C->GetOrganization(screen->mTeam))
            RebuildTeam(screen->mTeam);
        else
            FixRosters(screen->mTeam);
        screen->OnBack(0);
        break;
    }
}
