// feuserprofpopup.h: USERPROFPOPUP, where the users of a two-team screen pick their profiles. The
// factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEUSERPROFPOPUP_H
#define FEUSERPROFPOPUP_H

#include "common/frontend/fepopup.h"
#include "common/frontend/screens/fepanelstack.h"
#include "common/frontend/screens/feprofilepanel.h"

// It only holds the two panels: the screen with the teams opens them in front of its own.
class cFEUserProfPopup : public cFEOverlay {
public:
    cFEUserProfPopup(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEUserProfPopup() {}

    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    // Puts the panels with the profiles in front of the panels of both sides.
    void SetPanels(cFEPanelStack* away, cFEPanelStack* home);
    // Whether the panels show their "at".
    void SetShowsAt(bool showsAt);

private:
    cFEProfilePanel mAwayProfiles;
    cFEProfilePanel mHomeProfiles;
    int mHasPanels;
    int mTakesPointer; // set along with it
};

#endif
