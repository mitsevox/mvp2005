#include "common/frontend/screens/fefsimperatbat.h"

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescroll.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ondemandmanager.h"
#include "common/audio/audio.h"

// Puts away the pictures and the noise of the crowd.
void cFEFsimperatbat::OnExit() {
    cFESettings::Get()->mData.mUnk648 = 0;
    cOnDemandManager::Get()->CancelLoads();
    FrontendAudio::Get()->StopCrowd();
}

// Remembers the side of the bar with the players that is in use.
void cFEFsimperatbat::Unk238() {
    mInfoSide = mPlayerInfoBar->GetSelectedSide();
}

// Only makes the sound when the bar has just gone to its other side.
bool cFEFsimperatbat::OnLeft(int pad) {
    if (mPlayerInfoBar->GetPlayer1() && mPlayerInfoBar->mVisible
        && mPlayerInfoBar->GetSelectedSide() != mInfoSide) {
        FrontendAudio::Get()->Play(155);
        return true;
    }
    return false;
}

// Only makes the sound when the bar has just gone to its other side.
bool cFEFsimperatbat::OnRight(int pad) {
    if (mPlayerInfoBar->GetPlayer1() && mPlayerInfoBar->mVisible
        && mPlayerInfoBar->GetSelectedSide() != mInfoSide) {
        FrontendAudio::Get()->Play(156);
        return true;
    }
    return false;
}

// Moves down in the text of what has happened.
bool cFEFsimperatbat::OnNext(int pad) {
    mPlayScroll->OnDown();
    Unk80492E94();
    return true;
}

// Stops moving down.
bool cFEFsimperatbat::OnNextReleased(int pad) {
    mPlayScroll->OnDownReleased();
    return true;
}

// Moves up in the text of what has happened.
bool cFEFsimperatbat::OnPrevious(int pad) {
    mPlayScroll->OnUp();
    Unk80492E94();
    return true;
}

// Stops moving up.
bool cFEFsimperatbat::OnPreviousReleased(int pad) {
    mPlayScroll->OnUpReleased();
    return true;
}

// Has the crowd cheer when mUnk184 and mUnk140 are both set or both clear, and sigh when not.
void cFEFsimperatbat::CheerPlay() {
    if ((!mUnk184 && !mUnk140) || (mUnk184 == 1 && mUnk140))
        FrontendAudio::Get()->PlayCrowdReaction(0, mUnk180, 0);
    else
        FrontendAudio::Get()->PlayCrowdReaction(2, mUnk180, 0);
}

// Nothing is left of what it did.
void cFEFsimperatbat::Unk804983A8() {}

// Nothing is left of what it did.
void cFEFsimperatbat::Unk80498580() {}

// The popup was closed: the screen changes to its mode 1.
void cFEFsimperatbat::OnPopupClosed(int choice, cFEMenuScreen* owner) {
    cFEFsimperatbat* screen = (cFEFsimperatbat*)owner;
    screen->Unk804920B8(1);
}

// Nothing has to be done once the message is closed.
void cFEFsimperatbat::OnMessageClosed(int choice, cFEMenuScreen* owner) {}
