#include "common/frontend/screens/febackimage.h"

#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/ondemandmanager.h"

#include <string.h>

// How many frames of the menus pass between two animations.
enum { WAIT_FRAMES = 360 };

// The picture that was shown last.
char gBackImageName[16] = "";

// Starts with nothing looked up or chosen.
cFEBackImage::cFEBackImage(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mShape1 = 0;
    mShape2 = 0;
    mHasNewPicture = false;
    mKeepsPicture = 0;
    mPlaysFirst = 0;
    mNextFrame = 0;
    mOffFrame = 0;
    mFirstAnim = 0;
    mSecondAnim = 0;
    mMultiFade = 0;
    mState = STATE_FADING_IN;
}

// Names the picture to fade to.
void cFEBackImage::SetPicture(const char* name) {
    strcpy(mPictureName, name);
    mHasNewPicture = true;
}

// Finds the pictures and the animations of the layout and fades to the picture that another screen
// named, or to the one for the kind of game that is on.
void cFEBackImage::OnEnter() {
    cFEMenuScreen::OnEnter();
    SetState(STATE_FADING_IN);
    float fadeSpeed = 0.1f;
    cFEScreenAnim* anim = FindAnim("OVERRIDE");
    if (anim) {
        fadeSpeed = 0.0f;
        anim->Start();
    }
    mFirstAnim = FindAnim("EXTRA1");
    if (mFirstAnim) {
        cFEElement* list = Find("MULTIFADE", true);
        if (list)
            mMultiFade = list->AsShapeList();
        mSecondAnim = FindAnim("EXTRA2");
    }
    mShape1 = Get("SHAPE1", true)->AsShape();
    mShape2 = Get("SHAPE2", true)->AsShape();
    mShape1->SetAbsolute(true);
    mShape2->SetAbsolute(true);
    cOnDemandManager::Get()->SetFileLimit(9);
    if (!mKeepsPicture) {
        // The pictures of the layout, the first that fits is shown.
        struct cChoice {
            cFEElement* mPicture;
            bool mFits;
        };
        cFESettings* settings = cFESettings::Get();
        cChoice choices[] = {
            {Find("BATTINGMG", true), settings->mStamp == FE_STAMP_MINIGAME_BATTING},
            {Find("PITCHINGMG", true), settings->mStamp == FE_STAMP_MINIGAME_PITCHING},
            {Find("SPRINGTRAIN", true), settings->IsFranchise() && cSeason::Get() &&
                                            cSeason::Get()->IsSpringTraining()},
            {Find("OWNERMODE", true), settings->IsOwner()},
            {Find("DYNASTY", true), settings->IsDynasty() || settings->IsOwner()},
            {Find("HRS", true), settings->IsHomeRunDerby()},
            {Find("PRS", true), settings->IsPitcherShowdown()},
            {Find("BPD", true), settings->IsBatterPitcherDuel()},
            {Find("MVPO", true), settings->IsNetworkGame()},
            {Find("GENERIC", true), true},
        };
        int count = sizeof(choices) / sizeof(choices[0]);
        for (int i = 0; i < count; i++) {
            if (choices[i].mPicture)
                choices[i].mPicture->AsShape()->SetVisible(false);
        }
        strcpy(gBackImageName, "17be");
        for (int i = 0; i < count; i++) {
            if (choices[i].mFits && choices[i].mPicture) {
                strcpy(gBackImageName, choices[i].mPicture->AsShape()->GetTexture());
                break;
            }
        }
    }
    if (mHasNewPicture)
        ShowPicture(fadeSpeed);
    else
        cFEPictureFader::Get()->ShowBackground(mShape1, mShape2, gBackImageName, fadeSpeed, true);
}

// Fades from the picture that is up to the named one.
void cFEBackImage::ShowPicture(float fadeSpeed) {
    strcpy(gBackImageName, mPictureName);
    cFEPictureFader::Get()->ShowBackground(mShape1, mShape2, mPictureName, fadeSpeed, true);
}

// While the picture is off its time stands still.
void cFEBackImage::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (!enabled) {
        mOffFrame = cFEManager::sFrameCount;
    } else if (mOffFrame) {
        mNextFrame += cFEManager::sFrameCount - mOffFrame;
        mOffFrame = 0;
    }
}

// Starts the first animation once the picture is up, and then waits and plays in turn.
void cFEBackImage::Update() {
    if (mEnabled) {
        cFEMenuScreen::Update();
        switch (mState) {
        case STATE_FADING_IN:
            if (mShape1->GetAlpha() >= 1.0f) {
                if (mFirstAnim)
                    SetState(STATE_WAITING);
                else
                    SetState(STATE_STILL);
            }
            break;
        case STATE_PLAYING:
            if ((mPlaysFirst && !mFirstAnim->mPlaying) ||
                (!mPlaysFirst && !mSecondAnim->mPlaying))
                SetState(STATE_WAITING);
            break;
        case STATE_WAITING:
            if (mNextFrame < cFEManager::sFrameCount)
                SetState(STATE_PLAYING);
            break;
        }
    }
}

// Goes on to a state: to play goes to the next picture first, to wait sets the time and the turn.
void cFEBackImage::SetState(int state) {
    mState = state;
    switch (state) {
    case STATE_FADING_IN:
        break;
    case STATE_PLAYING:
        if (mMultiFade) {
            cFEPictureFader::Get()->Stop();
            int index = (mMultiFade->GetIndex() + 1) % mMultiFade->GetCount();
            mMultiFade->SetIndex(index);
            SetPicture(mMultiFade->GetTextureAt(index));
            ShowPicture(0.0f);
        }
        if (mPlaysFirst)
            mFirstAnim->Start();
        else
            mSecondAnim->Start();
        break;
    case STATE_WAITING:
        mNextFrame = cFEManager::sFrameCount + WAIT_FRAMES;
        mPlaysFirst = mSecondAnim ? mPlaysFirst ^ 1 : 1;
        break;
    }
}

// Stops the fading and the loading of pictures.
void cFEBackImage::OnExit() {
    cFEPictureFader::Get()->Stop();
    cOnDemandManager::Get()->CancelLoads();
}
