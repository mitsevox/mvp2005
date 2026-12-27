#include "common/frontend/screens/feftopbar.h"

#include "common/database/databasetablemanager.h"
#include "common/database/teamrecords.h"
#include "common/frontend/felayout.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"

// Starts with nothing looked up or chosen.
cFEFTopBar::cFEFTopBar(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mHasLeague = true;
    mLeagueSpin = 0;
    mLeagueList = 0;
}

// Finds the team's name and logo and the league in the layout.
void cFEFTopBar::Init() {
    cFEMenuScreen::Init();
    mTeamName = Get("TEAMNAME", true)->AsTextList();
    mTeamNameShadow = Get("TEAMNAMESHD", true)->AsTextList();
    mTeamLogo = Get("TEAMLOGO", true)->AsShapeList();
    mLeagueSpin = Get("LEAGUESG", true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->Get("LEAGUE", true)->AsTextList();
    mLeagueSpin->SetVisible(mHasLeague);
}

// Shows the team, or hides the bar outside a franchise.
void cFEFTopBar::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (!cFESettings::Get()->IsFranchise()) {
        SetVisible(false);
        SetEnabled(false);
    } else {
        ShowTeam();
    }
}

// The league can only be changed while the bar is on the screen.
void cFEFTopBar::SetVisible(bool visible) {
    cFEMenuScreen::SetVisible(visible);
    LockLeague(!visible);
}

// Another league was chosen: tells the other screens.
void cFEFTopBar::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mLeagueSpin)
        OnLeagueChanged();
}

// Turns back the league, when there is one to choose.
bool cFEFTopBar::OnPrevious2(int pad) {
    if (mHasLeague) {
        mLeagueSpin->OnPrevious(true);
        return true;
    }
    return false;
}

// Stops turning back the league.
bool cFEFTopBar::OnPrevious2Released(int pad) {
    if (mHasLeague) {
        mLeagueSpin->OnPreviousReleased();
        return true;
    }
    return false;
}

// Turns on the league, when there is one to choose.
bool cFEFTopBar::OnNext2(int pad) {
    if (mHasLeague) {
        mLeagueSpin->OnNext(true);
        return true;
    }
    return false;
}

// Stops turning on the league.
bool cFEFTopBar::OnNext2Released(int pad) {
    if (mHasLeague) {
        mLeagueSpin->OnNextReleased();
        return true;
    }
    return false;
}

// Hides the league and stops the buttons from changing it, or brings it back.
void cFEFTopBar::LockLeague(bool locked) {
    mLeagueSpin->SetVisible(!locked);
    mHasLeague = !locked;
}

// Hides the team and the league, which can then not be changed either.
void cFEFTopBar::HideTeam() {
    mTeamName->SetVisible(false);
    mTeamNameShadow->SetVisible(false);
    mTeamLogo->SetVisible(false);
    Get("FC2", true)->SetVisible(false);
    LockLeague(true);
}

// Shows the user's team, while the bar is on the screen.
void cFEFTopBar::ShowTeam() {
    if (mVisible)
        SetTeam(cFESettings::Get()->mData.GetLevelTeam());
}

// Gives both texts and the logo the team, and the list of leagues the league of it.
void cFEFTopBar::SetTeam(int team) {
    mTeamName->SelectTeam(team, false);
    mTeamNameShadow->SelectTeam(team, false);
    mTeamLogo->SelectTeam(team, false);
    mLeagueList->SetIndex(mTeamName->GetLeague());
}

// Tells every screen that is up which level was chosen and which club the user has there.
void cFEFTopBar::OnLeagueChanged() {
    int level = mLeagueList->GetIndex();
    int team = GetAffiliate(gDatabase->GetLabelRowWord(0), level);
    cFESettings::Get()->mData.SetTeamLevel(level);
    cFELayout* layout = cFEManager::Get()->GetLayout();
    for (int i = 0; i < layout->GetNumScreens(); ++i)
        layout->GetScreenAt(i)->OnTopBarChange(level, team);
    ShowTeam();
}
