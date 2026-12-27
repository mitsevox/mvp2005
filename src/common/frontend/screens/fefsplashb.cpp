#include "common/frontend/screens/fefsplashb.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFSplashB::cFEFSplashB(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
}

// Has nothing of its own to find in the layout.
void cFEFSplashB::Init() {
    cFEMenuScreen::Init();
}

// Shows the arrangement of the mode: a dynasty or the owner mode.
void cFEFSplashB::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(1, 6668);
    navBar->Add(0, 6669);
    if (cFESettings::Get()->IsDynasty()) {
        cFEGroup* group = Get("DYNASTY", true)->AsGroup();
        group->GetPath("RIGHTBAR/RIGHTBARBOTTOM/TODAYSGAME/GAMETODAY/OPPLOGO")
            ->AsShapeList()
            ->SelectTeam(cFESettings::GetTeamKey(18), false);
        group->SetVisible(true);
        Get("OWNERMODE", true)->SetVisible(false);
    } else {
        Get("DYNASTY", true)->SetVisible(false);
        Get("OWNERMODE", true)->SetVisible(true);
    }
    mUnk134 = FindAnim("DYNASTYKA");
}

// Starts the animation of the title again once it is over.
void cFEFSplashB::Update() {
    cFEMenuScreen::Update();
    if (mUnk134 && !mUnk134->mPlaying)
        mUnk134->Start();
}

// Has nothing of its own to put away.
void cFEFSplashB::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFSplashB::OnExited() {}

// Nothing to do.
void cFEFSplashB::OnBeginFrame() {}

// Nothing to do.
void cFEFSplashB::OnEndFrame() {}

// Goes on to the next screen.
bool cFEFSplashB::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the first screen of a dynasty or of the owner mode, or to the one the splash was
// opened for.
bool cFEFSplashB::OnAccept(int pad) {
    cFEScreenName name;
    if (cFESettings::Get()->IsDynasty()) {
        name = "ADVANCE";
    } else if (cFESettings::Get()->IsOwner()) {
        name = "ADVANCE_OM";
    } else {
        GetNextScreen(name.mText);
    }
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Always false, as for any screen.
bool cFEFSplashB::OnClick(cFEElement* element) {
    return false;
}

// There is no fixed next screen.
void cFEFSplashB::GetNextScreen(char* name) {
    strncpy(name, "", 16);
}
