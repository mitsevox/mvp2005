#include "common/frontend/screens/feplayofftree.h"

#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/feplayoffs.h"

// Shows the trophy of a league and the games of its playoffs.
void cFEPlayoffTree::ShowLeague(int year, int round, int league) {
    Get("TROPHY", true)->SetVisible(false);
    int award = GetPlayoffTrophy(league);
    cOnDemandManager::Get()->LoadAward(Get("TROPHY", true)->AsShape(), award);
    mLeagueList->SelectValue(league);
    Unk8050B220(year, round, league);
}

// Stops loading pictures.
void cFEPlayoffTree::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Turns the league back.
bool cFEPlayoffTree::OnPrevious(int pad) {
    mLeagueSpin->OnPrevious(true);
    return true;
}

// Stops turning the league back.
bool cFEPlayoffTree::OnPreviousReleased(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return true;
}

// Turns the league on.
bool cFEPlayoffTree::OnNext(int pad) {
    mLeagueSpin->OnNext(true);
    return true;
}

// Stops turning the league on.
bool cFEPlayoffTree::OnNextReleased(int pad) {
    mLeagueSpin->OnNextReleased();
    return true;
}
