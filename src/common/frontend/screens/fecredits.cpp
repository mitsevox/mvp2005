#include "common/frontend/screens/fecredits.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "unk/audio.h"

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
