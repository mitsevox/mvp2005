// fefnewload.h: FNEWLOAD, one of the menu screens. The factory (0x800BCF98) builds cFEFNewLoad for
// that name.
#ifndef FEFNEWLOAD_H
#define FEFNEWLOAD_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The choice between a new franchise and a saved one, in franchise or owner mode. In progress.
class cFEFNewLoad : public cFEMenuScreen {
public:
    cFEFNewLoad(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void Unk238();
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mCell;
};

#endif
