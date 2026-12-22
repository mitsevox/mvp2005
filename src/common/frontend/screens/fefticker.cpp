#include "common/frontend/screens/fefticker.h"

// Counts as entered at once: there is nothing to wait for.
void cFEFTicker::OnEnter() {
    cFEMenuScreen::OnEnter();
    MarkEntered();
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
