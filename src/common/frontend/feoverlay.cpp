#include "common/frontend/feoverlay.h"

#include "common/frontend/felayout.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/screens/fefticker.h"
#include "common/audio/audio.h"

// The SPORTSTRAX screen, which names the song that plays; 0 when the layout has none.
cFEScreen* fn_80142410();

// Has a sound for opening and one for leaving until its owner says otherwise.
cFEOverlay::cFEOverlay(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
    mDisabledCount = 0;
    mWasMoviePaused = 0;
    mWasTickerStopped = 0;
    mHasOpenSound = 1;
    mHasCloseSound = 1;
    mOwner = 0;
}

// The screens under it are not its own.
cFEOverlay::~cFEOverlay() {}

// Nothing to set up beyond what every screen needs.
void cFEOverlay::Init()
{
    cFEMenuScreen::Init();
}

// Comes up over the other screens.
void cFEOverlay::Open()
{
    if (HasOpenSound())
        FrontendAudio::Get()->Play(157);
    SetClosed(false);
}

// Goes away without a sound.
void cFEOverlay::Close()
{
    SetClosed(true);
}

// Opening takes every enabled screen from the player and stops the ticker and the movie. Closing
// brings back what opening changed; a ticker or a movie that stood still before stays that way.
void cFEOverlay::SetClosed(bool closed)
{
    if (closed) {
        for (int i = 0; i < mDisabledCount; ++i)
            mDisabledScreens[i]->SetEnabled(true);
        mDisabledCount = 0;
        cFEFTicker* ticker = (cFEFTicker*)cFEManager::Get()->FindScreen("FTICKER");
        if (ticker) {
            if (mWasTickerStopped)
                mWasTickerStopped = 0;
            else
                ticker->SetStopped(0);
        }
        if (mWasMoviePaused)
            mWasMoviePaused = 0;
        else
            cFEMoviePlayer::Get()->Pause(0, 0);
        SetEnabled(false);
        SetVisible(false);
    } else {
        cFELayout* layout = cFEManager::Get()->GetLayout();
        cFEScreen* screen = 0;
        int count = layout->GetNumScreens();
        mDisabledCount = 0;
        for (int i = 0; i < count; ++i) {
            screen = layout->GetScreenAt(i);
            if (screen != this && screen->IsEnabled()
                && (cFEManager::Get()->GetInGame() || screen != fn_80142410())) {
                mDisabledScreens[mDisabledCount] = screen;
                ++mDisabledCount;
                screen->SetEnabled(false);
            }
        }
        cFEFTicker* ticker = (cFEFTicker*)cFEManager::Get()->FindScreen("FTICKER");
        if (ticker) {
            if (ticker->IsStopped()) {
                mWasTickerStopped = 1;
            } else {
                mWasTickerStopped = 0;
                ticker->SetStopped(1);
            }
        }
        if (cFEMoviePlayer::Get()->IsPaused())
            mWasMoviePaused = 1;
        else
            cFEMoviePlayer::Get()->Pause(1, 1);
        SetEnabled(true);
        SetVisible(true);
    }
}
