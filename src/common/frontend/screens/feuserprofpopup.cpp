#include "common/frontend/screens/feuserprofpopup.h"

#include "common/frontend/fesettings.h"

// The two panels wait for the panels of a screen.
cFEUserProfPopup::cFEUserProfPopup(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEOverlay(name, visible, enabled, x, y, width, height, layer),
      mAwayProfiles(name, visible, enabled, x, y, width, height, layer),
      mHomeProfiles(name, visible, enabled, x, y, width, height, layer)
{
    mHasPanels = 0;
    mTakesPointer = 0;
}

// Only once: the screens share the popup.
void cFEUserProfPopup::SetPanels(cFEPanelStack* away, cFEPanelStack* home)
{
    if (!mHasPanels) {
        mHasPanels = 1;
        mTakesPointer = 1;
        mAwayProfiles.Attach(this, 0, cFESettings::GetTeamKey(0));
        mHomeProfiles.Attach(this, 1, cFESettings::GetTeamKey(0));
        away->AddExtra(0, &mAwayProfiles);
        home->AddExtra(0, &mHomeProfiles);
    }
}

// The same for both panels.
void cFEUserProfPopup::SetShowsAt(bool showsAt)
{
    if (mHasPanels) {
        mAwayProfiles.SetShowsAt(showsAt);
        mHomeProfiles.SetShowsAt(showsAt);
    }
}

// Both panels hear of the pointer. The GameCube has none.
bool cFEUserProfPopup::OnPointer(cFEElement* element, int row, int column, int value)
{
    if (mTakesPointer == 1) {
        mAwayProfiles.OnPointer(element, row, column, value);
        mHomeProfiles.OnPointer(element, row, column, value);
        return true;
    }
    return false;
}
