#include "common/frontend/screens/fefticker.h"

// Counts as entered at once: there is nothing to wait for.
void cFEFTicker::OnEnter() {
    cFEMenuScreen::OnEnter();
    MarkEntered();
}
