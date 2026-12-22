// fetutorials.h: TUTORIALS, one of the menu screens. The factory (0x800BCF98) builds cFETutorials
// for that name.
#ifndef FETUTORIALS_H
#define FETUTORIALS_H

#include "common/frontend/fescreen.h"

// The menu of tutorials. In progress.
class cFETutorials : public cFEMenuScreen {
public:
    cFETutorials(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);
};

#endif
