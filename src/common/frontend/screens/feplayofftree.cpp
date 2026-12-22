#include "common/frontend/screens/feplayofftree.h"

#include "common/frontend/ondemandmanager.h"
#include "common/frontend/fespingroup.h"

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
