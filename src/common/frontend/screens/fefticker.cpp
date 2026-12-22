#include "common/frontend/screens/fefticker.h"

#include "common/frontend/fesettings.h"

// Counts as entered at once: there is nothing to wait for.
void cFEFTicker::OnEnter() {
    cFEMenuScreen::OnEnter();
    MarkEntered();
}

// Remembers what the ticker was showing, so that it goes on from there on the next screen.
void cFEFTicker::OnExited() {
    cFESettings::Get()->mData.mUnk024 = mTopic;
    cFESettings::Get()->mData.mUnk020 = mUnk10E4;
}

// Changes between the two topics that take turns.
void cFEFTicker::Unk230(int value, int value2) {
    switch (mTopic) {
    case 2:
        SetTopic(3);
        break;
    case 3:
        SetTopic(2);
        break;
    }
}
