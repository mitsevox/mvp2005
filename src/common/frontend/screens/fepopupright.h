// fepopupright.h: POPUPRIGHT, one of the menu screens. The factory (0x800BCF98) builds
// cFEPopupRight for that name.
#ifndef FEPOPUPRIGHT_H
#define FEPOPUPRIGHT_H

#include "common/frontend/fepopup.h"

// The popup at the right of the screen, which starts hidden and cannot be left with the back
// button.
class cFEPopupRight : public cFEPopup {
public:
    cFEPopupRight(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEPopupRight();

    virtual void Init();
    virtual void OnEnter();
    virtual void Draw();
    virtual void Update();
    virtual bool OnBack(int pad);
    virtual void SetClosed(bool closed);
};

#endif
