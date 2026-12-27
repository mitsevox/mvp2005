#include "common/frontend/screens/feingamereplay.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/screens/fecontrollermenu.h"
#include "gc/exception/gameloop.h"

// The parts are found when the screen comes up.
cFEIngameReplay::cFEIngameReplay(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mBarWidth(1.0f),
      mBarRight(0), mIsPreview(0), mFrames(0), mUnk154(0), mShowButton(0), mBar(0), mReplay(0),
      mMoveButtons(0), mControls(0) {
    mButtons[BUTTON_PAUSE] = 0;
    mButtons[BUTTON_PLAY] = 0;
    mButtons[BUTTON_FORWARD] = 0;
    mButtons[BUTTON_FASTFORWARD] = 0;
    mButtons[BUTTON_REWIND] = 0;
    mButtons[BUTTON_FASTREWIND] = 0;
    mButtons[BUTTON_HIDE] = 0;
    mButtons[BUTTON_MOVETARGET] = 0;
    mButtons[BUTTON_ROTATECAMERA] = 0;
    mButtons[BUTTON_ZOOMOUT] = 0;
    mButtons[BUTTON_ZOOMIN] = 0;
    mButtons[BUTTON_EXIT] = 0;
    mButtons[BUTTON_CAMERA] = 0;
    mButtons[BUTTON_BAR] = 0;
}

// The start button leaves the replay. A preview asks first.
bool cFEIngameReplay::OnButton4(int pad) {
    if ((cFESettings::Get()->mData.mController == pad || mIsPreview) && !mIsLeaving) {
        if (mIsPreview) {
            SetReplayActive(0);
            SetSharing(1);
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            popup->Set(this, OnQuitAnswer, 0, 14611, 2, -1, 1, 1001, 1000, 0, 0, 0, false);
            popup->Open();
        } else {
            cFEScreenName name;
            name = "START";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
    return true;
}

// Hides the controls, or brings them back.
bool cFEIngameReplay::OnButton2(int pad) {
    if (cFESettings::Get()->mData.mController == pad || mIsPreview)
        ShowControls(!mControls->IsVisible());
    return true;
}

// There is no next screen.
void cFEIngameReplay::GetNextScreen(char* name) {
    name[0] = 0;
}

// Finds the parts of the layout, fills in the names of the cameras and starts the replay.
void cFEIngameReplay::OnEnter() {
    mControls = Get("CONTROLS", true)->AsGroup();
    mButtons[BUTTON_PAUSE] = mControls->Get("PAUSE", true);
    mButtons[BUTTON_PLAY] = mControls->Get("PLAY", true);
    mButtons[BUTTON_FORWARD] = mControls->Get("FORWARD", true);
    mButtons[BUTTON_FASTFORWARD] = mControls->Get("FASTFORWARD", true);
    mButtons[BUTTON_REWIND] = mControls->Get("REWIND", true);
    mButtons[BUTTON_FASTREWIND] = mControls->Get("FASTREWIND", true);
    mButtons[BUTTON_HIDE] = mControls->Get("HIDE", true);
    mButtons[BUTTON_MOVETARGET] = mControls->Get("MOVETARGET", true);
    mButtons[BUTTON_ROTATECAMERA] = mControls->Get("ROTATECAMERA", true);
    mButtons[BUTTON_ZOOMOUT] = mControls->Get("ZOOMOUT", true);
    mButtons[BUTTON_ZOOMIN] = mControls->Get("ZOOMIN", true);
    mButtons[BUTTON_EXIT] = mControls->Get("EXIT", true);
    mButtons[BUTTON_CAMERA] = mControls->Get("CAMERA", true);
    mButtons[BUTTON_BAR] = mControls->Get("BAR", true);
    Get("GC", true)->SetVisible(true);
    mReplay = GetSceneAt(0)->mReplay;
    mCameraName = Get("CAMERANAME", true)->AsTextList();
    mMoveButtons = Get("MOVEBTNS", true)->AsGroup();
    mNoFreeCamera = Get("HIDEFREECAM", false)->AsGroup();
    mControls->SetVisible(true);
    Get("SHOWCONTROLS", true)->AsGroup()->SetVisible(false);
    mBar = mControls->Get("TIMEMETER", true)->AsGroup()->Get("BAR", true)->AsShape();
    mBarLeft = mBar->mX;
    mBarRight = mBarLeft + mBar->mWidth;
    mBarWidth = mBar->mWidth;
    mBarScale = 1.0f / mBarWidth;
    SetOwnId(cFESettings::Get()->mData.mController);
    int cameraNames[NUM_CAMERAS] = {23471, 23472, 23473, 23474, 23475, 23476, 23477,
                                    23478, 23479, 23480, 23481, 23482, 23483, 23484};
    mCameraName->Clear();
    for (int i = 0; i < NUM_CAMERAS; ++i)
        mCameraName->Add(cameraNames[i], 0);
    ShowCamera();
    UseRadialControllerDeadZone();
    mPointed = 0;
    mReplay->SetActive(1);
    if (mReplay->IsQuick()) {
        mReplay->StartHighlight();
        ShowControls(false);
    }
    gFirstGameLoop->mPaused = false;
    EnableControllerRumble();
    mClicked = 0;
    mIsLeaving = 0;
    mFrames = 0;
    mUnk154 = 0;
    if (GetSceneType() == kSceneTypePreviewStadium) {
        mIsPreview = 1;
        Get("PREVIEW", true)->SetVisible(true);
    } else {
        mIsPreview = 0;
        Get("PREVIEW", true)->SetVisible(false);
    }
}

// Ends the replay and pauses the game again.
void cFEIngameReplay::OnExit() {
    if (mIsPreview)
        SetSharing(0);
    cFEMenuScreen::OnExit();
    gFirstGameLoop->mPaused = true;
    DisableControllerRumble();
    mReplay->SetActive(0);
    UsePerAxisControllerDeadZone();
    mButtons[BUTTON_PAUSE] = 0;
    mButtons[BUTTON_PLAY] = 0;
    mButtons[BUTTON_FORWARD] = 0;
    mButtons[BUTTON_FASTFORWARD] = 0;
    mButtons[BUTTON_REWIND] = 0;
    mButtons[BUTTON_FASTREWIND] = 0;
    mButtons[BUTTON_HIDE] = 0;
    mButtons[BUTTON_MOVETARGET] = 0;
    mButtons[BUTTON_ROTATECAMERA] = 0;
    mButtons[BUTTON_ZOOMOUT] = 0;
    mButtons[BUTTON_ZOOMIN] = 0;
    mButtons[BUTTON_EXIT] = 0;
    mButtons[BUTTON_CAMERA] = 0;
    mButtons[BUTTON_BAR] = 0;
}

// Counts the frames.
void cFEIngameReplay::Update() {
    ++mFrames;
}

// Shows the name of the camera. The buttons that move the camera work for the free one, 0.
void cFEIngameReplay::ShowCamera() {
    int camera = mReplay->GetCamera();
    mCameraName->SetIndex(camera);
    mPointed = 0;
    if (camera == 0) {
        mMoveButtons->SetEnabled(true);
        mNoFreeCamera->SetVisible(false);
    } else {
        mMoveButtons->SetEnabled(false);
        if (mControls->IsVisible())
            mNoFreeCamera->SetVisible(true);
        else
            mNoFreeCamera->SetVisible(false);
    }
}

// Called at the start of every frame.
void cFEIngameReplay::OnBeginFrame() {
    ShowCamera();
}

// What the pointer picked. The fixed cameras can only play, stop and wind.
bool cFEIngameReplay::OnClick(cFEElement* element) {
    bool isUsed = false;
    if (mControls->IsVisible()) {
        if (element == mControls) {
            mClicked = 1;
        } else if (element->GetElementType() == FEELEMENT_BUTTON) {
            if (mReplay->GetCamera() == 0 || element == mButtons[BUTTON_PLAY] ||
                element == mButtons[BUTTON_PAUSE] || element == mButtons[BUTTON_FORWARD] ||
                element == mButtons[BUTTON_FASTFORWARD] || element == mButtons[BUTTON_REWIND] ||
                element == mButtons[BUTTON_FASTREWIND])
                isUsed = true;
            if (element == mButtons[BUTTON_HIDE]) {
                ShowControls(false);
                isUsed = true;
            } else if (element == mButtons[BUTTON_EXIT]) {
                isUsed = true;
                OnButton4(cFESettings::Get()->mData.mController);
            }
        } else if (element == mButtons[BUTTON_BAR] || element == mButtons[BUTTON_CAMERA]) {
            isUsed = true;
        }
    } else if (element->GetElementType() == FEELEMENT_TEXT_BUTTON &&
               element->AsTextButton() == mShowButton) {
        ShowControls(true);
        mClicked = 1;
    }
    if (isUsed)
        mPointed = element;
    return false;
}

// The pointer does nothing once the replay is being left.
bool cFEIngameReplay::CheckPointer(cFEScreen* screen) {
    if (mIsLeaving)
        return false;
    return cFEMenuScreen::CheckPointer(screen);
}

// Shows a button pressed, or let go.
void cFEIngameReplay::PressButton(int button, bool isPressed) {
    mButtons[button]->AsButton()->SetPressed(isPressed);
}

// Shows the play button while the replay stands still, and the pause button while it runs.
void cFEIngameReplay::ShowPaused(bool isPaused) {
    mButtons[BUTTON_PAUSE]->SetVisible(!isPaused);
    mButtons[BUTTON_PLAY]->SetVisible(isPaused);
}

// Shows how far the replay is.
void cFEIngameReplay::SetTime(float time) {
    SetMeterBarValue(mBar, mBarWidth, time);
    cFEManager::sDrawOnce = 1;
}

// Hides everything but the line that says how to bring it back, or shows it.
void cFEIngameReplay::ShowControls(bool isShown) {
    mControls->SetVisible(isShown);
    Get("SHOWCONTROLS", true)->SetVisible(!isShown);
    mNoFreeCamera->SetVisible(isShown);
    if (isShown) {
        mReplay->StopAutoPlay();
        ShowCamera();
    }
    if (mIsPreview)
        Get("PREVIEW", true)->SetVisible(isShown);
}

// The answer to whether to leave the preview: 1 is yes.
void cFEIngameReplay::OnQuitAnswer(int choice, cFEMenuScreen* owner) {
    SetReplayActive(1);
    if (choice == 1) {
        cFEScreenName name;
        name = "FORCEQUIT";
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}
