#include "common/frontend/screens/fefpromotedemote.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/ondemandmanager.h"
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
        mUnk254 = lbl_8061930C->GetOrganization(cFESettings::GetTeamKey(mTeamLogos->GetIndex()));
    }
    Unk80486800();
    Unk80486D7C();
    ShowSelectedPlayer();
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
                if (lbl_8061930C->CountTeamPlayers(mUnk25C) < MAX_ROSTER_PLAYERS)
                    Unk8048856C();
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
                if (lbl_8061930C->CountTeamPlayers(mUnk258) < MAX_ROSTER_PLAYERS)
                    Unk804886DC();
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

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::Unk80488CD4(int choice, int screen) {}

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::Unk80488CD8(int choice, int screen) {}
