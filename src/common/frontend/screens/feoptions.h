// feoptions.h: OPTIONS, one of the menu screens. The factory (0x800BCF98) builds cFEOptions for
// that name.
#ifndef FEOPTIONS_H
#define FEOPTIONS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The options menu. In progress.
class cFEOptions : public cFEMenuScreen {
public:
    cFEOptions(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFEOptions();

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mCell;
};

#endif
