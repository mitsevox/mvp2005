#include "common/database/leagues.h"
#include "common/frontend/screens/feplayerstats.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/audio/audio.h"

// Starts with nothing looked up or chosen.
cFEPlayerStats::cFEPlayerStats(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mBatPitchStats = 0;
    mPlayerInfoBar = 0;
    mNavBar = 0;
    mUnk1DC = 0;
    mUnk1E0 = -1;
    mUnk1E4 = 0;
}

// Looks up the bar with the player's details.
void cFEPlayerStats::Init() {
    cFEMenuScreen::Init();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Has nothing of its own to put away.
void cFEPlayerStats::OnExit() {
    cFEMenuScreen::OnExit();
}

// Says which statistics of the player are shown and for which time.
void cFEPlayerStats::UpdateTitle() {
    unsigned short text[100];
    Unk80505288(text, mUnk164, mStatsPage);
    Get("STATSSTATE", true)->AsText()->SetText(text);
}

// Runs the command that was picked on the navigation bar.
void cFEPlayerStats::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoBack();
        break;
    case 1:
        SortBySelected();
        break;
    case 2:
        Unk80504F14();
        break;
    case 3:
        ShowNextStats();
        break;
    }
}

// Moves left in the table, unless the player information bar is up.
bool cFEPlayerStats::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go: the table stops scrolling.
bool cFEPlayerStats::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Moves right in the table, unless the player information bar is up.
bool cFEPlayerStats::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go: the table stops scrolling.
bool cFEPlayerStats::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Moves up in the list of players.
bool cFEPlayerStats::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEPlayerStats::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the list of players.
bool cFEPlayerStats::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEPlayerStats::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Turns the team back.
bool cFEPlayerStats::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the team back.
bool cFEPlayerStats::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the team on.
bool cFEPlayerStats::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the team on.
bool cFEPlayerStats::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Turns the league back.
bool cFEPlayerStats::OnPrevious2(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEPlayerStats::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEPlayerStats::OnNext2(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEPlayerStats::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}

// The pointer picks a player and opens the player's card. The first row holds the headings.
bool cFEPlayerStats::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mCell && column > 0) {
        mCell->SetRow(column);
        OnNavBar(2, GetId());
    }
    return false;
}

// Another team or another league was chosen: lists its players.
void cFEPlayerStats::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin) {
        OnTeamChanged();
    } else if (spin == mLeagueSpin) {
        OnLeagueChanged();
    }
}

// Another player was selected: shows the panel.
void cFEPlayerStats::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPlayer();
}

// Leaves the screen.
void cFEPlayerStats::GoBack() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Sorts the players by the selected column.
void cFEPlayerStats::SortBySelected() {
    SortByColumn(Get("CELL", true)->AsGridGroup()->GetColumn());
    FrontendAudio::Get()->Play(163);
}

// Shows the next set of statistics.
void cFEPlayerStats::ShowNextStats() {
    FrontendAudio::Get()->Play(163);
    mStatsPage++;
    Unk80504D88();
    UpdateTitle();
    UpdateList(0);
}

// Which of the three periods a page of the statistics is for: the pages go through them twice, once
// for batters and once for pitchers.
int cFEPlayerStats::GetStatsPeriod(int page) {
    switch (page) {
    case 0:
    case 3:
        return 2;
    case 1:
    case 4:
        return 0;
    case 2:
    case 5:
        return 1;
    }
    return 2;
}

// The number of a statistic, from the row it has in its list.
int cFEPlayerStats::Unk8050544C(int kind, int row) {
    return GetLevelStatSet(kind, Unk80505400(kind, row));
}
