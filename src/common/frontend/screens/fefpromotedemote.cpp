#include "common/frontend/screens/fefpromotedemote.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"
#include "unk/audio.h"

// Starts with nothing looked up or chosen.
cFEFPromoteDemote::cFEFPromoteDemote(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mNavBar = 0;
    mPlayerInfoBar = 0;
    mLeftGrid = 0;
    mRightGrid = 0;
    mLeftInfo = 0;
    mRightInfo = 0;
    mPromotionSpin = 0;
    mActiveGrid = 0;
    mUnk154 = -1;
    mUnk158 = -1;
    mUnk15C = 0;
    mUnk160 = 0;
    mUnk254 = 0;
    mUnk258 = 0;
    mUnk25C = 0;
    mUnk260 = 1;
}

// Makes room for nine pictures of players.
void cFEFPromoteDemote::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading pictures.
void cFEFPromoteDemote::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Keeps both lists on the column of the names and the player information bar on the selected
// players.
void cFEFPromoteDemote::Update() {
    cFEMenuScreen::Update();
    if (mLeftGrid->GetColumn() != 1) {
        mLeftGrid->SetColumn(1);
        if (mActiveGrid != mLeftGrid)
            mLeftGrid->SetHighlighted(false);
    }
    if (mRightGrid->GetColumn() != 1) {
        mRightGrid->SetColumn(1);
        if (mActiveGrid != mRightGrid)
            mRightGrid->SetHighlighted(false);
    }
    if (mPlayerInfoBar->GetPlayer2() &&
        mPlayerInfoBar->GetPlayer2() != mUnk1C8[mRightGrid->GetRow()])
        mPlayerInfoBar->SetPlayer2(mUnk1C8[mRightGrid->GetRow()]);
    if (mPlayerInfoBar->GetPlayer1() &&
        mPlayerInfoBar->GetPlayer1() != mUnk164[mLeftGrid->GetRow()])
        mPlayerInfoBar->SetPlayer1(mUnk164[mLeftGrid->GetRow()]);
    Unk80486650();
}

// Picks the selected player to change places with one of the other club.
bool cFEFPromoteDemote::OnAccept(int pad) {
    if (IsPlayerInfoShown())
        return false;
    int row = mActiveGrid->GetRow();
    if (mActiveGrid == mLeftGrid) {
        PickFromLeft(row);
    } else if (mActiveGrid == mRightGrid) {
        PickFromRight(row);
    }
    ShowSelectedPlayer();
    return true;
}

// Goes back to the depth chart when that opened the screen.
bool cFEFPromoteDemote::OnBack(int pad) {
    cFEScreenName name;
    if (cFESettings::Get()->mData.mUnk590)
        name = "DEPTHCHART";
    else
        name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Another pair of levels or another organization was chosen: shows its two rosters.
void cFEFPromoteDemote::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mPromotionSpin) {
        if (!next) {
            if (mUnk250 - 1 >= 0)
                mUnk250--;
            else
                mUnk250 = 5;
        } else if (mUnk250 + 1 <= 5) {
            mUnk250++;
        } else {
            mUnk250 = 0;
        }
    } else if (spin == mOrganizationSpin) {
        mUnk254 = fn_80075948(lbl_8061930C, cFESettings::GetTeamKey(mTeamLogos->GetIndex()));
    }
    Unk80486800();
    Unk80486D7C();
    ShowSelectedPlayer();
}

// The pointer picks a player.
bool cFEFPromoteDemote::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mLeftGrid) {
        if ((mUnk154 == -1 && mUnk158 == -1) || mUnk154 == column || mUnk154 != -1)
            PickFromLeft(column);
        SetActiveGrid(mLeftGrid);
    } else if (element == mRightGrid) {
        if (mUnk154 == -1)
            PickFromRight(column);
        SetActiveGrid(mRightGrid);
    }
    ShowSelectedPlayer();
    return false;
}

// Moves up in the list that is in use and shows the player there.
bool cFEFPromoteDemote::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFPromoteDemote::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFEFPromoteDemote::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFPromoteDemote::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the list on the left.
bool cFEFPromoteDemote::OnLeft(int pad) {
    if (mActiveGrid != mLeftGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mLeftGrid);
    return false;
}

// Goes over to the list on the right.
bool cFEFPromoteDemote::OnRight(int pad) {
    if (mActiveGrid != mRightGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mRightGrid);
    return false;
}

// Turns the pair of teams back.
bool cFEFPromoteDemote::OnPrevious(int pad) {
    mPromotionSpin->OnPrevious(true);
    return false;
}

// Stops turning the pair of teams back.
bool cFEFPromoteDemote::OnPreviousReleased(int pad) {
    mPromotionSpin->OnPreviousReleased();
    return false;
}

// Turns the pair of teams on.
bool cFEFPromoteDemote::OnNext(int pad) {
    mPromotionSpin->OnNext(true);
    return false;
}

// Stops turning the pair of teams on.
bool cFEFPromoteDemote::OnNextReleased(int pad) {
    mPromotionSpin->OnNextReleased();
    return false;
}

// Turns the organization back.
bool cFEFPromoteDemote::OnPrevious2(int pad) {
    mOrganizationSpin->OnPrevious(true);
    return false;
}

// Stops turning the organization back.
bool cFEFPromoteDemote::OnPrevious2Released(int pad) {
    mOrganizationSpin->OnPreviousReleased();
    return false;
}

// Turns the organization on.
bool cFEFPromoteDemote::OnNext2(int pad) {
    mOrganizationSpin->OnNext(true);
    return false;
}

// Stops turning the organization on.
bool cFEFPromoteDemote::OnNext2Released(int pad) {
    mOrganizationSpin->OnNextReleased();
    return false;
}

// Picks a player from the left roster or puts the player back. With a player picked on both sides
// the two change places. While the other roster has room the player can also be moved there alone.
void cFEFPromoteDemote::PickFromLeft(int row) {
    if (mUnk164[0] && mUnk164[row]) {
        FrontendAudio::Get()->Play(163);
        if (mUnk154 == -1) {
            if (mUnk158 == -1) {
                mUnk154 = row;
                mLeftGrid->SetCellSelected(row, 1, true);
                if (lbl_8061930C->GetIndexedRowWordCount(mUnk25C) < 25)
                    AskMoveRight();
                else
                    Unk80488A14();
            } else {
                mUnk154 = row;
                Unk804881F4();
            }
        } else if (row == mUnk154) {
            mLeftGrid->SetCellSelected(row, 1, false);
            mUnk154 = -1;
        } else {
            mLeftGrid->SetCellSelected(mUnk154, 1, false);
            mUnk154 = row;
            mLeftGrid->SetCellSelected(row, 1, true);
            Unk80488A14();
        }
    }
}

// The same for the right roster.
void cFEFPromoteDemote::PickFromRight(int row) {
    if (mUnk1C8[0] && mUnk1C8[row]) {
        FrontendAudio::Get()->Play(163);
        if (mUnk158 == -1) {
            if (mUnk154 == -1) {
                mUnk158 = row;
                mRightGrid->SetCellSelected(row, 1, true);
                if (lbl_8061930C->GetIndexedRowWordCount(mUnk258) < 25)
                    AskMoveLeft();
                else
                    Unk80488B74();
            } else {
                mUnk158 = row;
                Unk804881F4();
            }
        } else if (row == mUnk158) {
            mRightGrid->SetCellSelected(row, 1, false);
            mUnk158 = -1;
        } else {
            mRightGrid->SetCellSelected(mUnk158, 1, false);
            mUnk158 = row;
            mRightGrid->SetCellSelected(row, 1, true);
            Unk80488B74();
        }
    }
}

// Goes to one of the two lists and, when the player information bar is open, to its side.
void cFEFPromoteDemote::SetActiveGrid(cFEGridGroup* grid) {
    mLeftGrid->SetHighlighted(false);
    mRightGrid->SetHighlighted(false);
    mActiveGrid = grid;
    grid->SetHighlighted(true);
    if (grid == mLeftGrid) {
        mPlayerInfoBar->SelectSide(0, false);
    } else if (grid == mRightGrid) {
        mPlayerInfoBar->SelectSide(1, false);
    }
    Unk80486650();
}

// Whether the player information bar is open for the list that is used now.
bool cFEFPromoteDemote::IsActivePlayerShown() {
    if (mActiveGrid == mLeftGrid && mPlayerInfoBar->GetPlayer1() != 0)
        return true;
    if (mActiveGrid == mRightGrid && mPlayerInfoBar->GetPlayer2() != 0)
        return true;
    return false;
}

// Whether the player information bar is open for one of the two lists.
int cFEFPromoteDemote::IsPlayerInfoShown() {
    int isShown = 0;
    if (mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2())
        isShown = 1;
    return isShown;
}

// The answer to the question whether to move the players: with no the last pick is taken back.
void cFEFPromoteDemote::OnMoveAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPromoteDemote* screen = (cFEFPromoteDemote*)owner;
    screen->mLeftGrid->SetEnabled(true);
    screen->mRightGrid->SetEnabled(true);
    if (!choice) {
        screen->Unk80487D44(screen->mUnk154, screen->mUnk158);
    } else if (screen->mActiveGrid == screen->mLeftGrid) {
        screen->mUnk154 = -1;
    } else {
        screen->mUnk158 = -1;
    }
}

// Asks whether to move the picked player of the left club to the other level of the organization.
void cFEFPromoteDemote::AskMoveRight() {
    unsigned short text[500];
    unsigned short name[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    int level = fn_80078A38(lbl_8061930C, mUnk25C);
    int levelText = level == 0   ? 16311
                    : level == 1 ? 15330
                    : level == 2 ? 15331
                                 : 23066;
    FormatPlayerName(name, mUnk164[mUnk154], 0);
    USTR_sprintf(text, lbl_8061977C->GetText(20250), name, lbl_8061977C->GetText(levelText));
    popup->Set(this, Unk8048884C, 0, text, 2, -1, 1, lbl_8061977C->GetText(1001),
               lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    popup->Open();
}

// Asks whether to move the picked player of the right club to the other level of the organization.
void cFEFPromoteDemote::AskMoveLeft() {
    unsigned short text[500];
    unsigned short name[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    int level = fn_80078A38(lbl_8061930C, mUnk258);
    int levelText = level == 0   ? 16311
                    : level == 1 ? 15330
                    : level == 2 ? 15331
                                 : 23066;
    FormatPlayerName(name, mUnk1C8[mUnk158], 0);
    USTR_sprintf(text, lbl_8061977C->GetText(20251), name, lbl_8061977C->GetText(levelText));
    popup->Set(this, Unk80488930, 0, text, 2, -1, 1, lbl_8061977C->GetText(1001),
               lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    popup->Open();
}

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::Unk80488CD4(int choice, int screen) {}

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::Unk80488CD8(int choice, int screen) {}
