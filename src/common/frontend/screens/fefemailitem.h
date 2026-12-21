// fefemailitem.h: FEMAILITEM, one of the menu screens. The factory (0x800BCF98) builds
// cFEFEmailItem for that name.
#ifndef FEFEMAILITEM_H
#define FEFEMAILITEM_H

#include "common/frontend/fescreen.h"

// One message of the franchise's inbox, with or without a picture. In progress.
class cFEFEmailItem : public cFEMenuScreen {
public:
    cFEFEmailItem(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEFEmailItem() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnNavBar(int command, int pad);

private:
    char mPad134[0x4]; // Not read yet.
    cFEScreen* mUnk138;
    cFEGroup* mWithoutPicture;
    char mPad140[0x1c]; // Not read yet.
};

#endif
