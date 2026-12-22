#include "common/frontend/screens/feawards.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"

// Lists every award once; no winner is known yet.
cFEAwards::cFEAwards(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = -1;
    mMenu = 0;
    mAwardSpin = 0;
    mCategorySpin = 0;
    mAwardNames = 0;
    mCategoryList = 0;
    mAwardPicture = 0;
    mRecord = 0;
    mPlayerInfoBar = 0;
    mAwardCount = 0;
    for (int i = 0; i < AWARD_ROW_COUNT; i++) {
        bool found = false;
        int award = gAwardRows[i].mAward;
        for (int j = 0; j < mAwardCount; j++) {
            if (mAwards[j] == award) {
                found = true;
                break;
            }
        }
        if (!found) {
            mAwards[mAwardCount] = award;
            mAwardCount++;
        }
    }
    for (int row = 0; row < AWARD_ROW_COUNT; row++)
        mWinners[row] = 0;
}

// Stops loading pictures.
void cFEAwards::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
}

// Another award or another kind of award was chosen: shows its winners.
void cFEAwards::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mAwardSpin) {
        UpdateAwards();
        ShowWinner();
    } else if (spin == mCategorySpin) {
        ShowWinner();
    }
}

// Moves left in the menu.
bool cFEAwards::OnLeft(int pad) {
    mMenu->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFEAwards::OnLeftReleased(int pad) {
    mMenu->OnLeftReleased();
    return true;
}

// Moves right in the menu.
bool cFEAwards::OnRight(int pad) {
    mMenu->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFEAwards::OnRightReleased(int pad) {
    mMenu->OnRightReleased();
    return true;
}

// Moves up in the menu.
bool cFEAwards::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEAwards::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEAwards::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEAwards::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Goes on. When the awards were opened from the menu that needs an award to be shown.
bool cFEAwards::OnAccept(int pad) {
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU) {
        if (mUnk134 > -1)
            cFEManager::Get()->GoToNextScreen(this);
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// Leaves the screen; that only works when the awards were opened from the menu.
bool cFEAwards::OnBack(int pad) {
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU)
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Looks up who won an award, unless that was done before.
void cFEAwards::FindWinnerOnce(int award, int unused) {
    if (!mWinners[award])
        mWinners[award] = FindWinner(award);
}

// Gives the logos and the bar of the screen the team of the winner.
void cFEAwards::SetTeam(int team) {
    mTeamLogo->SelectTeam(team, false);
    mBigTeamLogo->SelectTeam(team, false);
    mTeamBar->SelectTeam(team, false);
}
