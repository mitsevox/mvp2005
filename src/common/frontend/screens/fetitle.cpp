#include "common/frontend/screens/fetitle.h"

#include "common/audio/audio.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fepopup.h"
#include "common/main/processorclock.h"
#include "common/render/native_render_api.h"
#include "eagl/rendercontext.h"
#include "realcore/realsystem/inittmr.h"
#include "gc/platformruntime.h"

#include <stdlib.h>

// Whether to offer progressive scan: the cable can show it, and it was on the last time or B was held
// down when the console started (gc/platformmemory.cpp).
extern int gProgressiveMode;

int gLegalStart;

// Has shown and asked nothing yet.
cFETitle::cFETitle(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFESaveBase(name, visible, enabled, x, y, width, height, layer, true) {
    mStep = STEP_ASK_MODE;
    mLegalFrame = 0;
    mIsFilmOver = 0;
    mSkipsFilms = 0;
    mAskEndFrame = 0;
    mChangeEndFrame = 0;
    mShowEndFrame = 0;
    mWasAsked = 0;
    mHasChangedMode = 0;
}

// Has nothing of its own to give back.
cFETitle::~cFETitle() {}

// Begins with the first step, or with the legal text when the films are skipped.
void cFETitle::OnEnter() {
    cFEManager::Get()->SetUnusedMenuFlag(false);
    mSkipsFilms = 0;
    Get("LOADING", true)->SetVisible(false);
    mLegalFrame = cFEManager::sFrameCount;
    if (mSkipsFilms) {
        mStep = STEP_LEGAL;
    } else {
        mStep = STEP_NONE;
        NextStep();
    }
    Get("LEGAL", true)->SetVisible(false);
}

// The start button ends the last two films.
bool cFETitle::OnButton4(int pad) {
    switch (mStep) {
    case STEP_PLAYER_FILM:
    case STEP_GAME_FILM:
        cFEMoviePlayer::Get()->mOnFinished = 0;
        cFEMoviePlayer::Get()->Play(FE_MOVIE_NONE, 1);
        mIsFilmOver = 1;
        FrontendAudio::Get()->Play(157);
        NextStep();
        break;
    }
    return false;
}

// Takes the button and does nothing with it.
bool cFETitle::OnAccept(int pad) {
    return true;
}

// A click does what the start button does.
bool cFETitle::OnClick(cFEElement* element) {
    return OnButton4(-1);
}

// The first answer turns progressive scan on, the second off.
void cFETitle::OnModeAnswer(int choice, cFEMenuScreen* owner) {
    cFETitle* title = (cFETitle*)owner;
    if (choice == 0)
        gRenderManager->SetProgressiveScan();
    else if (choice == 1)
        gRenderManager->SetInterlacedScan();
    title->mWasAsked = 1;
    title->mHasChangedMode = 1;
    title->NextStep();
}

// The message about the mode was closed.
void cFETitle::OnModeShown(int choice, cFEMenuScreen* owner) {
    ((cFETitle*)owner)->NextStep();
}

// Begins the next step. One that is not needed gives way to the one after it.
void cFETitle::NextStep() {
    switch (++mStep) {
    case STEP_NONE:
        break;
    case STEP_ASK_MODE: {
        int wasOn = (OSGetResetCode() & 0x80000000) && OSGetProgressiveMode();
        int isWanted = gProgressiveMode;
        int hasCable = VIGetDTVStatus() != 0;
        if (hasCable && isWanted && !wasOn) {
            mAskEndFrame = cFEManager::sFrameCount + 600;
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            popup->Set(this, OnModeAnswer, MayNotLeave, 20351, 2, -1, 1, 1000, 1001, 0, 0, 0, 0);
            popup->Open();
        } else {
            NextStep();
        }
        break;
    }
    case STEP_CHANGE_MODE:
        if (mHasChangedMode)
            mChangeEndFrame = cFEManager::sFrameCount + 120;
        else
            mChangeEndFrame = cFEManager::sFrameCount;
        break;
    case STEP_READY:
        NextStep();
        break;
    case STEP_SHOW_MODE:
        if (mWasAsked) {
            mShowEndFrame = cFEManager::sFrameCount + 600;
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
            int text = OSGetProgressiveMode() ? 20352 : 20353;
            popup->Set(this, OnModeShown, MayNotLeave, text, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
            popup->Open();
        } else {
            NextStep();
        }
        break;
    case STEP_PUBLISHER_FILM:
        mIsFilmOver = 0;
        cFEMoviePlayer::Get()->mOnFinished = OnFilmOver;
        cFEMoviePlayer::Get()->Play(FE_MOVIE_PUBLISHER, 0);
        break;
    case STEP_PLAYER_FILM: {
        int count = NUM_FE_CAMEO_MOVIES;
        int movie = FE_MOVIE_FIRST_CAMEO + abs((int)GetProcessorClock()) % count;
        mIsFilmOver = 0;
        cFEMoviePlayer::Get()->mOnFinished = OnFilmOver;
        cFEMoviePlayer::Get()->Play(movie, 0);
        break;
    }
    case STEP_GAME_FILM:
        mIsFilmOver = 0;
        cFEMoviePlayer::Get()->mOnFinished = OnFilmOver;
        cFEMoviePlayer::Get()->Play(FE_MOVIE_GAME, 0);
        break;
    case STEP_LEGAL:
        mIsFilmOver = 0;
        EAGL::RenderContextExtension::SetScreenClearOptimization(false);
        SetVisible(true);
        mLegalFrame = cFEManager::sFrameCount;
        gLegalStart = TIMER_gettick();
        Get("LEGAL", true)->SetVisible(true);
        break;
    }
}

// Goes on when the time of a step is over or its film has ended. The question answers itself, and
// the legal text gives way to the start screen, which shows it too.
void cFETitle::Update() {
    switch (mStep) {
    case STEP_NONE:
        break;
    case STEP_ASK_MODE:
        if (cFEManager::sFrameCount > mAskEndFrame)
            ((cFEPopup*)cFEManager::Get()->GetScreen("POPUP"))->ChooseSelected();
        break;
    case STEP_CHANGE_MODE:
        if (cFEManager::sFrameCount > mChangeEndFrame) {
            gRenderManager->ShowScreen();
            NextStep();
        }
        break;
    case STEP_READY:
        break;
    case STEP_SHOW_MODE:
        if (cFEManager::sFrameCount > mShowEndFrame) {
            ((cFEPopup*)cFEManager::Get()->GetScreen("POPUP"))->Close();
            NextStep();
        }
        break;
    case STEP_PUBLISHER_FILM:
    case STEP_PLAYER_FILM:
    case STEP_GAME_FILM:
        if (mIsFilmOver)
            NextStep();
        break;
    case STEP_LEGAL:
        if (mSkipsFilms || cFEManager::sFrameCount > mLegalFrame + 12) {
            mLegalFrame = cFEManager::sFrameCount;
            cFEScreenName name;
            name = "ADVANCE";
            cFEManager::Get()->GoToScreen(name, this);
        }
        break;
    }
}

// A film has come to its end.
void cFETitle::OnFilmOver() {
    ((cFETitle*)cFEManager::Get()->FindScreen("TITLE"))->mIsFilmOver = 1;
}
