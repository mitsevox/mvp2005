#include "common/frontend/screens/fecredits.h"

#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/audio/audio.h"

// Where on the screen the film behind the credits is.
extern float lbl_806221E8;
extern float lbl_806221EC;
extern float lbl_806221F0;
extern float lbl_806221F4;

// Sets where in the entry the credits stand.
void cFECredits::SetUnk15C(int value) {
    mUnk15C = value;
}

// Goes on to the next page of the credits; the last one is followed by the first.
void cFECredits::NextPage() {
    if (mPage + 1 >= mPages->mPageCount) {
        mPage = 0;
        mUnk15C = 0;
    } else {
        mPage++;
        mUnk15C = 0;
    }
}

// Stops the film behind the credits and leaves the screen.
bool cFECredits::OnBack(int pad) {
    cFEMoviePlayer::Get()->mOnFinished = 0;
    cFEMoviePlayer::Get()->Play(-1, 1);
    cFEMoviePlayer::Get()->ResetWindow();
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Turns the page by hand, which then stays for three seconds.
bool cFECredits::OnAccept(int pad) {
    if (mCanSkip) {
        Unk804EBCB4();
        FrontendAudio::Get()->Play(163);
        mNextFrame = cFEManager::sFrameCount + 180;
    }
    return true;
}

// Takes the button and does nothing with it.
bool cFECredits::OnButton2(int pad) {
    return true;
}

// Stops the pages and lets them go on again.
bool cFECredits::OnButton3(int pad) {
    if (mCanSkip) {
        if (mStopped) {
            mNavBar->Add(3, 14841);
            mStopped = 0;
        } else {
            mNavBar->Add(3, 14494);
            mStopped = 1;
        }
        FrontendAudio::Get()->Play(163);
    }
    return true;
}

// Plays the film behind the credits, and again each time it is over.
void cFECredits::PlayFilm() {
    cFEMoviePlayer::Get()->Play(-1, 1);
    cFEMoviePlayer::Get()->mOnFinished = PlayFilm;
    cFEMoviePlayer::Get()->Play(8, 0);
    cFEMoviePlayer::Get()->SetWindow(lbl_806221E8, lbl_806221EC, lbl_806221F0, lbl_806221F4);
}
