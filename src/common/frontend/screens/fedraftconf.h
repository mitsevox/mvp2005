// fedraftconf.h: DRAFTCONF, one of the menu screens. The factory (0x800BCF98) builds cFEDraftConf
// for that name.
#ifndef FEDRAFTCONF_H
#define FEDRAFTCONF_H

#include "common/frontend/fescreen.h"

// The confirmation after a draft. Every button goes on to the next screen.
class cFEDraftConf : public cFEMenuScreen {
public:
    cFEDraftConf(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
};

#endif
