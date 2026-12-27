#include "common/frontend/screens/feftermination.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fecareer.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"

#include <string.h>

// Has no state of its own.
cFEFTermination::cFEFTermination(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFTermination::Init() {
    cFEMenuScreen::Init();
}

// Shows the logo of the club that lets the manager go, and finds out whether another club offers a
// job.
void cFEFTermination::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    int team = cFESettings::FindTeam(gDatabase->GetLabelRowWord(0));
    Get("HOMELOGOS", true)->AsShapeList()->SetIndex(team);
    int offer;
    mHasOffer = GetJobOffer(&offer);
    if (mHasOffer)
        cFESettings::Get()->mData.mOfferedTeam = offer;
}

// Has nothing of its own to do each frame.
void cFEFTermination::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFTermination::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFTermination::OnExited() {}

// Nothing to do.
void cFEFTermination::OnBeginFrame() {}

// Nothing to do.
void cFEFTermination::OnEndFrame() {}

// Goes on to the offer, or tells first that there is none.
bool cFEFTermination::OnAccept(int pad) {
    if (mHasOffer) {
        cFEManager::Get()->GoToNextScreen(this);
    } else {
        mPopup->Set(this, OnPopupClosed, MayNotLeave, 14543, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
        mPopup->Open();
    }
    return true;
}

// The popup was closed: goes on to the next screen.
void cFEFTermination::OnPopupClosed(int choice, cFEMenuScreen* screen) {
    cFEManager::Get()->GoToNextScreen(screen);
}

// The message about the job has to be closed with its button.
bool cFEFTermination::MayNotLeave() {
    return false;
}

// Always false, as for any screen.
bool cFEFTermination::OnClick(cFEElement* element) {
    return false;
}

// Goes on to the offer of another team, or to the screen that says there is none.
void cFEFTermination::GetNextScreen(char* name) {
    strncpy(name, mHasOffer ? "JOBOFFER" : "NOJOBOFFER", 16);
}
