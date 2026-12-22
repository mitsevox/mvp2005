#include "common/frontend/screens/fechampions.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEChampions::cFEChampions(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mSeriesSpin = 0;
    mSeriesList = 0;
    mTeamNames = 0;
    mLogo = 0;
}

// Shows the winner of the series in another round.
void cFEChampions::Unk230(int value, int value2) {
    ShowSeries(value, lbl_8061930C->ReadLookupIntByKey(0, value2));
}

// Stops loading pictures.
void cFEChampions::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
}

// Goes on, except from the champion of a tournament.
bool cFEChampions::OnAccept(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_AWARDS_OFF_MENU ||
        !cFESettings::Get()->IsTournament())
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the screen; that only works when the awards were opened from the menu.
bool cFEChampions::OnBack(int pad) {
    if (cFESettings::Get()->mStamp == FE_STAMP_AWARDS_OFF_MENU)
        cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Turns the series back.
bool cFEChampions::OnPrevious(int pad) {
    mSeriesSpin->OnPrevious(true);
    return true;
}

// Stops turning the series back.
bool cFEChampions::OnPreviousReleased(int pad) {
    mSeriesSpin->OnPreviousReleased();
    return true;
}

// Turns the series on.
bool cFEChampions::OnNext(int pad) {
    mSeriesSpin->OnNext(true);
    return true;
}

// Stops turning the series on.
bool cFEChampions::OnNextReleased(int pad) {
    mSeriesSpin->OnNextReleased();
    return true;
}
