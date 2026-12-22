#include "common/frontend/screens/fefplayorsimmulti.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"

// Starts with nothing looked up or chosen.
cFEFPlayOrSimMulti::cFEFPlayOrSimMulti(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGameCount = 0;
    mUnk138 = 0;
    mUnk13C = -1;
    mUnk1AC = 0;
    mUnk1B0 = 0;
    mUnk1B4 = -1;
    mUnk1B8 = 0;
    mUnk1BC = 0;
    mGameGrid = 0;
    mSimProg = 0;
    mNavBar = 0;
}

// Shows a user whose team has no game that day: hides the teams, the scores and the choice between
// playing and simulating, and writes the reason instead.
void cFEFPlayOrSimMulti::ShowNoGame(int row) {
    mGameGrid->GetCell(row, 0)
        ->AsGroup()
        ->GetPath("CELL/X0Y0/PLAY")
        ->AsTextButton()
        ->SetVisible(false);
    mGameGrid->GetCell(row, 0)
        ->AsGroup()
        ->GetPath("CELL/X1Y0/SIM")
        ->AsTextButton()
        ->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/VS")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/TIME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SCORE")->AsText()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SCORE")->AsText()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetVisible(true);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetTextId(20293);
    mGameGrid->GetCell(row, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
}

// The answer to the question that comes when games before the selected one are still open: with no,
// one of the settings that OnNavBar changed is put back; with yes, those games are done first.
void cFEFPlayOrSimMulti::OnSkipAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPlayOrSimMulti* screen = (cFEFPlayOrSimMulti*)owner;
    int column = screen->Get("GAMEGRID", true)
                     ->AsGridGroup()
                     ->GetSelectedCell()
                     ->Get("CELL", true)
                     ->AsGridGroup()
                     ->GetColumn();
    switch (choice) {
    case 0:
        cFESettings::Get()->mData.SetUnk600(screen->mUnk1D0);
        break;
    case 1:
        screen->mUnk13C = screen->mUnk148 - screen->mUnk144;
        if (!column)
            screen->SetUnk1AC(2);
        else
            screen->SetUnk1AC(4);
        break;
    }
}

// The message was closed: the navigation bar shows this screen's buttons again.
void cFEFPlayOrSimMulti::OnPopupClosed(cFEFPlayOrSimMulti* screen, int unused) {
    screen->mNavBar->Restore();
}

// Offers what can be done with the selected game: play or simulate it, see its result, or nothing.
// Once no game is left to play, going on is offered beside the result.
void cFEFPlayOrSimMulti::UpdateNavBar() {
    int game = mGameGrid->GetRow();
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    mNavBar->Add(0, 16, 2);
    if (mGames[game].mState == 1) {
        mNavBar->Add(0, 16, 2);
        mNavBar->Remove(3);
    } else if (mGames[game].mState == 2) {
        mNavBar->Remove(0);
        mNavBar->Add(3, 10199, 3);
    } else if (mGames[game].mState == -1) {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
    }
    if (AreAllGamesDone()) {
        mNavBar->Remove(1);
        mNavBar->Remove(4);
        mNavBar->AddAccept(1);
    }
}

// Whether no game is left to play.
bool cFEFPlayOrSimMulti::AreAllGamesDone() {
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mState == 1)
            return false;
    }
    return true;
}

// The selection in the list of games is lit only while the screen has the controller.
void cFEFPlayOrSimMulti::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mGameGrid->SetHighlighted(true);
    else
        mGameGrid->SetHighlighted(false);
}

// The first game that is still to be played, or -1.
int cFEFPlayOrSimMulti::FindGameToPlay() {
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mState == 1)
            return i;
    }
    return -1;
}

// The simulation is over: the screen goes on with its next step.
void cFEFPlayOrSimMulti::OnSimulationDone(int finished, int unused) {
    if (finished)
        ((cFEFPlayOrSimMulti*)cFEManager::Get()->FindScreen("FPLAYORSIMMULTI"))->SetUnk1AC(6);
}

// Forgets the games of the day.
void cFEFPlayOrSimMulti::ClearGames() {
    for (int i = 0; i < 8; i++) {
        mGames[i].mUnk0 = -1;
        mGames[i].mUnk4 = -1;
        mGames[i].mState = 0;
    }
    mGameCount = 0;
}

// Shows the games of the day. Three fit on the screen, so with no more the scroll bar goes.
void cFEFPlayOrSimMulti::ShowGames() {
    Unk8047A46C();
    mGameGrid->SetSelection(0, 0);
    mGameGrid->SetRowCount(mGameCount, false);
    mGameGrid->SetHighlighted(true);
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mUnk0 != -1)
            Unk8047ABBC(mGameGrid->GetCell(i, 0)->AsGroup(), mGames[i].mUnk0, mGames[i].mUnk4);
    }
    if (mGameCount <= 3)
        mGameGrid->Get("VSCROLL", true)->AsGroup()->SetVisible(false);
}

// Shows a team's name and logo in its half of a game.
void cFEFPlayOrSimMulti::ShowTeam(cFEGroup* group, int team, int game, int side) {
    char name[32];
    unsigned int key = lbl_8061930C->GetPairedRowTag(game, team, side);
    lbl_8061930C->ReadLookupTextByKey(2, key, name);
    group->Get("TEAM", true)->AsTextList()->SetText(name);
    group->Get("LARGELOGOS", true)->AsShapeList()->SelectTeam(key, false);
}

// Takes the value that the popup of the screen hands back.
void cFEFPlayOrSimMulti::SetUnk1AC(int value) {
    mUnk1AC = value;
}

// Left moves between play and simulate for the selected game.
bool cFEFPlayOrSimMulti::OnLeft(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go.
bool cFEFPlayOrSimMulti::OnLeftReleased(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Right moves between play and simulate for the selected game.
bool cFEFPlayOrSimMulti::OnRight(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go.
bool cFEFPlayOrSimMulti::OnRightReleased(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Remembers which game is selected.
void cFEFPlayOrSimMulti::Unk238() {
    mUnk1B8 = mGameGrid->GetRow();
}

// The pointer plays the selected game when it is over that game's buttons.
bool cFEFPlayOrSimMulti::OnPointer(cFEElement* element, int row, int column, int value) {
    int game = mGameGrid->GetRow();
    if (element != mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()) {
        Unk8047B15C();
        return false;
    }
    if (mGames[game].mState == 1 && mUnk1B8 == game) {
        OnNavBar(2, 0);
        Unk8047B15C();
    }
    return true;
}

// Moves up in the list of games and lights the choice of the game there.
bool cFEFPlayOrSimMulti::OnUp(int pad) {
    if (mGameGrid->GetRow() > 0) {
        mGameGrid->OnUp();
        Unk8047B15C();
    }
    return true;
}

// Up was let go: the list of games stops scrolling.
bool cFEFPlayOrSimMulti::OnUpReleased(int pad) {
    if (mGameGrid->GetRow() > 0) {
        mGameGrid->OnUpReleased();
        Unk8047B15C();
    }
    return true;
}

// Moves down in the list of games and lights the choice of the game there.
bool cFEFPlayOrSimMulti::OnDown(int pad) {
    if (mGameGrid->GetRow() < mGameCount - 1) {
        mGameGrid->OnDown();
        Unk8047B15C();
    }
    return true;
}

// Down was let go: the list of games stops scrolling.
bool cFEFPlayOrSimMulti::OnDownReleased(int pad) {
    if (mGameGrid->GetRow() < mGameCount - 1) {
        mGameGrid->OnDownReleased();
        Unk8047B15C();
    }
    return true;
}
