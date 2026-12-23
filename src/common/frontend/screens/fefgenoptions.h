// fefgenoptions.h: FGENOPTIONS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFGenOptions for that name.
#ifndef FEFGENOPTIONS_H
#define FEFGENOPTIONS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The franchise's menu of options.
class cFEFGenOptions : public cFEMenuScreen {
public:
    cFEFGenOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

private:
    cFEGridGroup* mCell;
};

#endif
