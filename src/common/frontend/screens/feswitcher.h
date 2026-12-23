// feswitcher.h: SWITCHER, a screen that only leads to the next one. The factory (0x800BCF98) builds it
// for that name, which gives the class its name.
#ifndef FESWITCHER_H
#define FESWITCHER_H

#include "common/frontend/femanager.h"
#include "common/frontend/fescreen.h"

// Shows nothing, and goes on as soon as it opens.
class cFESwitcher : public cFEMenuScreen {
public:
    cFESwitcher(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer)
        : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}
    virtual ~cFESwitcher() {}

    // Goes on to the state that the transition "ADVANCE" leads to.
    virtual void OnEnter()
    {
        cFEScreen::OnEnter();
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
};

#endif
