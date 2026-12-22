#include "common/frontend/screens/fecntrlselect.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "unk/audio.h"

int CheckControllerAvailable(int slot, int checkMode);
extern "C" int fn_8007DA34(const cDatabaseTableManager* manager, int user);
void fn_8007DA8C(cDatabaseTableManager* database, int slot, int row);

// The places are read from the layout when the screen is set up.
cFECntrlSelect::cFECntrlSelect(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEControllerSelect(name, visible, enabled, x, y, width, height, layer), mUnk13C(0),
      mUnk140(0), mRightX(0), mRightY(0), mLeftX(0), mLeftY(0), mRightLabelX(0), mRightLabelY(0),
      mLeftLabelX(0), mLeftLabelY(0) {
    for (int i = 0; i < 4; ++i) {
        mControllers[i].mIsPluggedIn = 0;
        mControllers[i].mIsLocked = 0;
        mControllers[i].mSide = -1;
        mControllers[i].mX = 0;
        mControllers[i].mY = 0;
        mControllers[i].mLabelX = 0;
        mControllers[i].mLabelY = 0;
    }
}

// Opens or closes a side and shows or hides its picture.
void cFECntrlSelect::ShowSide(int side, bool isOpen) {
    SetSideOpen(side, isOpen);
    if (side == TEAM_HOME)
        Get("RIGHTSIDE", true)->SetVisible(isOpen);
    else if (side == TEAM_AWAY)
        Get("LEFTSIDE", true)->SetVisible(isOpen);
}

// The controller of a side has to stay there, or may leave again.
void cFECntrlSelect::LockSide(int side, int isLocked) {
    for (int i = 0; i < 4; ++i) {
        if (mControllers[i].mSide == side) {
            mControllers[i].mIsLocked = isLocked;
            return;
        }
    }
}

// Looks for the controller of a side.
int cFECntrlSelect::FindController(int side) {
    for (int i = 0; i < 4; ++i) {
        if (mControllers[i].mSide == side)
            return i;
    }
    return -1;
}

// The side a controller has picked.
int cFECntrlSelect::GetSide(int pad) {
    return mControllers[pad].mSide;
}

// Whether a side is open and has no controller yet.
bool cFECntrlSelect::IsSideFree(int side) {
    if (IsSideOpen(side)) {
        for (int i = 0; i < 4; ++i) {
            if (mControllers[i].mSide == side)
                return false;
        }
        return true;
    }
    return false;
}

// Reads from the layout where everything goes, hides it all, and puts the controllers where they
// were.
void cFECntrlSelect::Init() {
    cFEMenuScreen::Init();
    mRightX = Get("RIGHTMARKER", true)->mX;
    mRightY = Get("RIGHTMARKER", true)->mY;
    mLeftX = Get("LEFTMARKER", true)->mX;
    mLeftY = Get("LEFTMARKER", true)->mY;
    mRightLabelX = Get("HIDDENRIGHTP", true)->mX;
    mRightLabelY = Get("HIDDENRIGHTP", true)->mY;
    mLeftLabelX = Get("HIDDENLEFTP", true)->mX;
    mLeftLabelY = Get("HIDDENLEFTP", true)->mY;
    Get("LEFTARROW", true)->SetVisible(false);
    Get("RIGHTARROW", true)->SetVisible(false);
    for (int i = 0; i < 4; ++i) {
        char name[20];
        sprintf(name, "CONTROLLER%d", i + 1);
        mControllers[i].mX = Get(name, true)->mX;
        mControllers[i].mY = Get(name, true)->mY;
        Get(name, true)->SetVisible(false);
        sprintf(name, "P%d", i + 1);
        mControllers[i].mLabelX = Get(name, true)->mX;
        mControllers[i].mLabelY = Get(name, true)->mY;
        Get(name, true)->SetVisible(false);
        sprintf(name, "ARROWS%d", i + 1);
        Get(name, true)->SetVisible(false);
    }
    if (cFESettings::Get()->mStampFlags & 0x1)
        SetUp(0);
    else
        SetUp(lbl_806192E0->mGames[0]);
}

// Without a game, the controller that opened the menu takes the home side, or the visitors' when
// that one is closed. When it is gone, the first one that is there does.
void cFECntrlSelect::SetUp(cBackend* game) {
    char name[20];
    if (!game) {
        int pad = cFESettings::Get()->mData.mController;
        int side = IsSideOpen(TEAM_HOME) ? TEAM_HOME : TEAM_AWAY;
        cFEElement* place;
        cFEElement* labelPlace;
        cFEElement* otherPlace;
        cFEElement* otherLabelPlace;
        if (side == TEAM_HOME) {
            place = Get("RIGHTMARKER", true);
            labelPlace = Get("HIDDENRIGHTP", true);
            otherPlace = Get("LEFTMARKER", true);
            otherLabelPlace = Get("HIDDENLEFTP", true);
        } else {
            place = Get("LEFTMARKER", true);
            labelPlace = Get("HIDDENLEFTP", true);
            otherPlace = Get("RIGHTMARKER", true);
            otherLabelPlace = Get("HIDDENRIGHTP", true);
        }
        if (!CheckControllerAvailable(pad, 0)) {
            pad = -1;
            for (int i = 0; i < 4; ++i) {
                if (CheckControllerAvailable(i, 0)) {
                    pad = i;
                    break;
                }
            }
        }
        if (pad > -1) {
            sprintf(name, "CONTROLLER%d", pad + 1);
            Get(name, true)->SetPosition(place);
            sprintf(name, "P%d", pad + 1);
            Get(name, true)->SetPosition(labelPlace);
            SetSide(pad, side);
        }
    } else {
        const int* controllers;
        int pad;
        if (cFESettings::Get()->mStampFlags & 0x4) {
            controllers = game->mSettings->mControllerSlots;
            pad = controllers[TEAM_HOME];
        } else {
            controllers = game->mSettings->mControllerSlots;
            pad = controllers[TEAM_HOME];
        }
        if (pad != -1) {
            sprintf(name, "CONTROLLER%d", pad + 1);
            Get(name, true)->SetPosition(Get("RIGHTMARKER", true));
            sprintf(name, "P%d", pad + 1);
            Get(name, true)->SetPosition(Get("HIDDENRIGHTP", true));
            SetSide(pad, TEAM_HOME);
        }
        pad = controllers[TEAM_AWAY];
        if (pad != -1) {
            sprintf(name, "CONTROLLER%d", pad + 1);
            Get(name, true)->SetPosition(Get("LEFTMARKER", true));
            sprintf(name, "P%d", pad + 1);
            Get(name, true)->SetPosition(Get("HIDDENLEFTP", true));
            SetSide(pad, TEAM_AWAY);
        }
    }
}

// The controller goes one place to the left: from the home side to the middle, or from there to the
// visitors when nobody is there.
bool cFECntrlSelect::OnLeft(int pad) {
    if (mControllers[pad].mIsPluggedIn && !mControllers[pad].mIsLocked) {
        char name[20];
        sprintf(name, "CONTROLLER%d", pad + 1);
        cFEElement* picture = Get(name, true);
        sprintf(name, "P%d", pad + 1);
        cFEElement* label = Get(name, true);
        switch (GetSide(pad)) {
        case TEAM_HOME:
            FrontendAudio::Get()->Play(155);
            picture->MoveTo(mControllers[pad].mX, mControllers[pad].mY, cFEManager::sFrameCount,
                            cFEManager::sFrameCount + 12);
            label->MoveTo(mControllers[pad].mLabelX, mControllers[pad].mLabelY,
                          cFEManager::sFrameCount, cFEManager::sFrameCount + 12);
            SetSide(pad, -1);
            break;
        case TEAM_AWAY:
            break;
        case -1:
            if (IsSideFree(TEAM_AWAY)) {
                FrontendAudio::Get()->Play(155);
                picture->MoveTo(mLeftX, mLeftY, cFEManager::sFrameCount,
                                cFEManager::sFrameCount + 12);
                label->MoveTo(mLeftLabelX, mLeftLabelY, cFEManager::sFrameCount,
                              cFEManager::sFrameCount + 12);
                SetSide(pad, TEAM_AWAY);
            }
            break;
        }
    }
    return false;
}

// Nothing to stop.
bool cFECntrlSelect::OnLeftReleased(int pad) {
    return false;
}

// The same to the right: from the visitors to the middle, or from there to the home side.
bool cFECntrlSelect::OnRight(int pad) {
    if (mControllers[pad].mIsPluggedIn && !mControllers[pad].mIsLocked) {
        char name[20];
        sprintf(name, "CONTROLLER%d", pad + 1);
        cFEElement* picture = Get(name, true);
        sprintf(name, "P%d", pad + 1);
        cFEElement* label = Get(name, true);
        switch (GetSide(pad)) {
        case TEAM_AWAY:
            FrontendAudio::Get()->Play(156);
            picture->MoveTo(mControllers[pad].mX, mControllers[pad].mY, cFEManager::sFrameCount,
                            cFEManager::sFrameCount + 12);
            label->MoveTo(mControllers[pad].mLabelX, mControllers[pad].mLabelY,
                          cFEManager::sFrameCount, cFEManager::sFrameCount + 12);
            SetSide(pad, -1);
            break;
        case TEAM_HOME:
            break;
        case -1:
            if (IsSideFree(TEAM_HOME)) {
                FrontendAudio::Get()->Play(156);
                picture->MoveTo(mRightX, mRightY, cFEManager::sFrameCount,
                                cFEManager::sFrameCount + 12);
                label->MoveTo(mRightLabelX, mRightLabelY, cFEManager::sFrameCount,
                              cFEManager::sFrameCount + 12);
                SetSide(pad, TEAM_HOME);
            }
            break;
        }
    }
    return false;
}

// Nothing to stop.
bool cFECntrlSelect::OnRightReleased(int pad) {
    return false;
}

// Shows the controllers that are there, each with arrows to where it can go. One that was pulled
// out goes back to the middle, and nobody uses it any more.
void cFECntrlSelect::Update() {
    cFEMenuScreen::Update();
    Get("LEFTARROW", true)->SetVisible(false);
    Get("RIGHTARROW", true)->SetVisible(false);
    for (int i = 0; i < 4; ++i) {
        char pictureName[20];
        char labelName[20];
        char arrowsName[20];
        sprintf(pictureName, "CONTROLLER%d", i + 1);
        sprintf(labelName, "P%d", i + 1);
        cFEElement* picture = Get(pictureName, true);
        cFEElement* label = Get(labelName, true);
        sprintf(arrowsName, "ARROWS%d", i + 1);
        cFEElement* arrows = Get(arrowsName, true);
        arrows->SetVisible(false);
        if (CheckControllerAvailable(i, 0)) {
            mControllers[i].mIsPluggedIn = 1;
            picture->SetVisible(true);
            label->SetVisible(true);
            switch (GetSide(i)) {
            case -1:
                arrows->SetVisible(true);
                if (IsSideFree(TEAM_HOME))
                    arrows->AsGroup()->Get("RIGHT", true)->SetVisible(true);
                else
                    arrows->AsGroup()->Get("RIGHT", true)->SetVisible(false);
                if (IsSideFree(TEAM_AWAY) && !mControllers[i].mIsLocked)
                    arrows->AsGroup()->Get("LEFT", true)->SetVisible(true);
                else
                    arrows->AsGroup()->Get("LEFT", true)->SetVisible(false);
                break;
            case TEAM_HOME:
                if (!mControllers[i].mIsLocked)
                    Get("RIGHTARROW", true)->SetVisible(true);
                break;
            case TEAM_AWAY:
                if (!mControllers[i].mIsLocked)
                    Get("LEFTARROW", true)->SetVisible(true);
                break;
            }
        } else {
            mControllers[i].mIsPluggedIn = 0;
            mControllers[i].mIsLocked = 0;
            picture->SetVisible(false);
            label->SetVisible(false);
            picture->SetX(mControllers[i].mX);
            picture->SetY(mControllers[i].mY);
            label->SetX(mControllers[i].mLabelX);
            label->SetY(mControllers[i].mLabelY);
            SetSide(i, -1);
            if (fn_8007DA34(lbl_8061930C, i) != -1)
                fn_8007DA8C(lbl_8061930C, i, -1);
        }
    }
}
