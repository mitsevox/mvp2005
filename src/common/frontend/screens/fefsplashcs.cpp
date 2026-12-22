#include "common/frontend/screens/fefsplashcs.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"

#include <string.h>

// Undoes the choice of a mode when the screens of a new season are left.
extern "C" void fn_800E4B70(void);

// How well a team is liked in its town, from 0 to 1.
extern "C" float fn_80551A80(unsigned int team, int);

// Works the first of the two figures out anew; the second function reads it.
extern "C" void fn_80552054(unsigned int team);

// Starts with nothing looked up or chosen.
cFEFSplashCs::cFEFSplashCs(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mPopup = 0;
}

// Has nothing of its own to find in the layout.
void cFEFSplashCs::Init() {
    cFEMenuScreen::Init();
}

// The first screen of an owner's season: works out how well the team is liked and starts the books.
void cFEFSplashCs::OnEnter() {
    cFEMenuScreen::OnEnter();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(1, 6668);
    navBar->Add(0, 6669);
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    int team = lbl_8061930C->ReadPayloadIntByKey(0, organization);
    fn_80552054(team);
    fn_80551A80(team, 1);
    lbl_8061930C->GetOwnerFinances()->StartSeason();
}

// Starts the animation of the title again once it is over.
void cFEFSplashCs::Update() {
    cFEMenuScreen::Update();
    if (mUnk134 && !mUnk134->mPlaying)
        mUnk134->Start();
}

// Has nothing of its own to put away.
void cFEFSplashCs::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFSplashCs::OnExited() {}

// Nothing to do.
void cFEFSplashCs::Unk238() {}

// Nothing to do.
void cFEFSplashCs::Unk240() {}

// Asks first whether to leave when a season is about to be given up, else goes on.
bool cFEFSplashCs::OnBack(int pad) {
    if (cFESettings::Get()->mData.mUnk588 || cFESettings::Get()->mData.mUnk580) {
        mPopup->Set(this, OnLeaveAnswer, 0, 23722, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        mPopup->Open();
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// The answer to the question OnBack asked.
void cFEFSplashCs::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    if (choice) {
        fn_800E4B70();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}

// Goes on to the next screen.
bool cFEFSplashCs::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Always false, as for any screen.
bool cFEFSplashCs::Unk248(cFEElement* element) {
    return false;
}

// There is no fixed next screen.
void cFEFSplashCs::GetNextScreen(char* name) {
    strncpy(name, "", 16);
}
