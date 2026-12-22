#include "common/frontend/screens/fepopupright.h"

// Starts hidden, whatever the layout says.
cFEPopupRight::cFEPopupRight(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEPopup(name, false, enabled, x, y, width, height, layer) {}

// Has nothing of its own to free.
cFEPopupRight::~cFEPopupRight() {}

// Has nothing of its own to find in the layout.
void cFEPopupRight::Init() {
    cFEPopup::Init();
}

// Has nothing of its own to do.
void cFEPopupRight::OnEnter() {
    cFEPopup::OnEnter();
}

// Looks like any popup.
void cFEPopupRight::Draw() {
    cFEPopup::Draw();
}

// Has nothing of its own to do.
void cFEPopupRight::Update() {
    cFEPopup::Update();
}

// Does nothing with the button: the popup has to be answered.
bool cFEPopupRight::OnBack(int pad) {
    return false;
}

// Goes away once the popup is done, else comes up.
void cFEPopupRight::Unk2C8(bool isDone) {
    if (isDone) {
        SetEnabled(false);
        SetVisible(false);
    } else {
        SetEnabled(true);
        SetVisible(true);
    }
}
