#include "common/frontend/screens/fefsimperinning.h"

#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// Finds the options and remembers whether the boost for the visiting team was on.
void cFEFsimperinning::Init() {
    cFEMenuScreen::Init();
    cFEPictureLoader::Get()->SetSlotCount(9);
    mOptions = Get("OPTIONS", false)->AsGroup();
    mUnk164 = lbl_806192E0->mGames[0]->mGame.mState->mRatingBoost[0];
}

// Stops loading pictures.
void cFEFsimperinning::OnExit() {
    cFEPictureLoader::Get()->CancelLoads();
}

// Turns the speed back, down to the slowest, or moves left among the moments to step in.
bool cFEFsimperinning::OnLeft(int pad) {
    switch (mUnk134) {
    case 0:
        if (GetPath("SIMSPEED/SG/SIMSPEED")->AsTextList()->GetTextId() != 15515)
            GetPath("SIMSPEED/SG")->AsSpinGroup()->OnPrevious(true);
        break;
    case 1:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnLeft();
        break;
    }
    return true;
}

// Left was let go: the row in use stops turning.
bool cFEFsimperinning::OnLeftReleased(int pad) {
    switch (mUnk134) {
    case 0:
        GetPath("SIMSPEED/SG")->AsSpinGroup()->OnPreviousReleased();
        break;
    case 1:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnLeftReleased();
        break;
    }
    return true;
}

// Turns the speed on, up to the fastest, or moves right among the moments to step in.
bool cFEFsimperinning::OnRight(int pad) {
    switch (mUnk134) {
    case 0:
        if (GetPath("SIMSPEED/SG/SIMSPEED")->AsTextList()->GetTextId() != 15517)
            GetPath("SIMSPEED/SG")->AsSpinGroup()->OnNext(true);
        break;
    case 1:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnRight();
        break;
    }
    return true;
}

// Right was let go: the row in use stops turning.
bool cFEFsimperinning::OnRightReleased(int pad) {
    switch (mUnk134) {
    case 0:
        GetPath("SIMSPEED/SG")->AsSpinGroup()->OnNextReleased();
        break;
    case 1:
        mOptions->Get("INTERVENEOPTION", false)->AsGridGroup()->OnRightReleased();
        break;
    }
    return true;
}

// Offers the two buttons of the options while they are in use, and nothing else.
void cFEFsimperinning::UpdateNavBar() {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Remove(0);
    navBar->Remove(1);
    navBar->Remove(3);
    switch (mUnk134) {
    case 0:
    case 1:
        navBar->AddAccept(0);
        navBar->Add(2, 16327, 2);
        break;
    }
}
