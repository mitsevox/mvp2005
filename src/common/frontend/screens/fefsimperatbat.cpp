#include "common/frontend/screens/fefsimperatbat.h"

#include "common/frontend/fepictureloader.h"
#include "common/frontend/fesettings.h"
#include "unk/audio.h"

// Puts away the pictures and the noise of the crowd.
void cFEFsimperatbat::OnExit() {
    cFESettings::Get()->mData.mUnk648 = 0;
    cFEPictureLoader::Get()->CancelLoads();
    FrontendAudio::Get()->StopCrowd();
}

// Has the crowd react to the play: one way when the home team is on the right side of it, another
// way when not.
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

// The message was closed: the screen shows the batters and pitchers again.
void cFEFsimperatbat::OnPopupClosed(int choice, cFEMenuScreen* owner) {
    cFEFsimperatbat* screen = (cFEFsimperatbat*)owner;
    screen->Unk804920B8(1);
}

// Nothing has to be done once the message is closed.
void cFEFsimperatbat::OnMessageClosed(int choice, cFEMenuScreen* owner) {}
