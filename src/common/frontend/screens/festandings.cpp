#include "common/frontend/screens/festandings.h"

#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/feftopbar.h"

// How many teams each table of the standings has, and the place of its first one among the teams of
// the league.
int gStandingsNumTeams[5] = { 6, 6, 6, 6, 6 };
int gStandingsFirstTeams[5] = { 0, 6, 0, 6, 12 };

// Starts with nothing looked up or chosen.
cFEStandings::cFEStandings(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeamSpin = 0;
    mTeamList = 0;
    mCell = 0;
    mFranchiseGroup = 0;
    mUnk14C = 0;
    mUnk150 = 1;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
}

// Shows the standings. The stamp FE_STAMP_STANDINGS_FRANCHISE has a table that the teams can be
// turned through; every other stamp has the one that stays as it is.
void cFEStandings::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings* settings = cFESettings::Get();
    mTeamSpin = Get("TEAMSG", true)->AsSpinGroup();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    if (settings->mStamp == FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mNavBar->AddAccept(1);
    else
        mNavBar->AddBack(0);
    mNavBar->CloseGaps();
    if (settings->mStamp == FE_STAMP_STANDINGS_FRANCHISE) {
        mFranchiseGroup = Get("FRANCHISE", true)->AsGroup();
        mCell = mFranchiseGroup->Get("CELL", true)->AsGridGroup();
        Get("FRANSTATIC", true)->SetVisible(false);
        mTeamList = mFranchiseGroup->Get("TEAMNAMETL", true)->AsTextList();
    } else {
        mFranchiseGroup = Get("FRANSTATIC", true)->AsGroup();
        mCell = mFranchiseGroup->Get("CELL", true)->AsGridGroup();
        Get("FRANCHISE", true)->SetVisible(false);
        mTeamList = mFranchiseGroup->Get("TEAMNAMETL", true)->AsTextList();
        mTeamSpin->SetEnabled(false);
    }
    mFranchiseGroup->SetVisible(true);
    ((cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR"))
        ->SetVisible(cSeason::Get()->IsSpringTraining() == 0);
    Unk8051095C();
    UpdateStandings();
}

// Another group of teams was chosen: lists its standings.
void cFEStandings::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin)
        UpdateStandings();
}

// Nothing to do.
void cFEStandings::OnGridMove(cFEGridGroup* grid) {}

// Another league was chosen: shows its table from the first column on.
void cFEStandings::Unk230(int value, int value2) {
    mCell->SetColumn(mCell->GetFirstColumn());
    Unk8051095C();
    UpdateStandings();
}

// Moves left in the table; the franchise's table that only shows (STANDINGS_FRANCHISE_STATIC) has
// nothing to select.
bool cFEStandings::OnLeft(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnLeft();
    return true;
}

// Left was let go: the table stops turning.
bool cFEStandings::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnLeftReleased();
    return true;
}

// Moves right in the table.
bool cFEStandings::OnRight(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnRight();
    return true;
}

// Right was let go: the table stops turning.
bool cFEStandings::OnRightReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnRightReleased();
    return true;
}

// Moves up in the table.
bool cFEStandings::OnUp(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnUp();
    return true;
}

// Up was let go: the table stops scrolling.
bool cFEStandings::OnUpReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnUpReleased();
    return true;
}

// Moves down in the table.
bool cFEStandings::OnDown(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnDown();
    return true;
}

// Down was let go: the table stops scrolling.
bool cFEStandings::OnDownReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnDownReleased();
    return true;
}

// Turns the group of teams back.
bool cFEStandings::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the group of teams back.
bool cFEStandings::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the group of teams on.
bool cFEStandings::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the group of teams on.
bool cFEStandings::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}
