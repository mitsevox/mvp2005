#include "common/frontend/screens/fecredits.h"

// Sets where in the entry the credits stand.
void cFECredits::SetUnk15C(int value) {
    mUnk15C = value;
}

// Takes the button and does nothing with it.
bool cFECredits::OnButton2(int pad) {
    return true;
}
