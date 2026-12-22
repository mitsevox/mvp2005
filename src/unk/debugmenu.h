// debugmenu.h: the programmers' menu that can be opened during a game. Names are ours
// (evidence.tsv).
#ifndef DEBUGMENU_H
#define DEBUGMENU_H

#include "common/animation/animactor.h"
#include "eagl/singledraw.h"

class cMenuPage;

// A list of pages and the page that is open, with the menus below it. In progress.
class cMenuPages {
public:
    cMenuPages() : mCurrentPage(0), mPageCount(0), mMenuCount(0), mUnk200(0), mInitialized(0) {}
    virtual ~cMenuPages();

private:
    cMenuPage* mPages[93];
    int mCurrentPage;       // 0x174
    int mPageCount;         // 0x178
    cMenuPages* mMenus[32]; // 0x17C
    int mMenuCount;         // 0x1FC
    int mUnk200;
    char mPad204[0xC];
    EAGL::DrawGouraud mDraw; // 0x210
    int mInitialized;        // 0x2D8 whether mDraw is ready
};

// The same, owning its pages and what is on them: it deletes them with itself.
class cOwningMenuPages : public cMenuPages {
public:
    cOwningMenuPages() {}
    virtual ~cOwningMenuPages();
};

// The menu's pages for a game.
class cDebugMenu : public cOwningMenuPages {
public:
    cDebugMenu() { AddPages(); }
    virtual ~cDebugMenu() {}

    void AddPages();
};

// Draws a debug menu over the game and passes the buttons to it. In progress.
class cDebugMenuDisplay : public cAnimClient {
public:
    cDebugMenuDisplay(cMenuPages* menu, int unk308);
    virtual ~cDebugMenuDisplay();
    virtual void ClientSlot5();
    virtual void Update();

private:
    char mPad24[0x2E8];
};

extern cDebugMenuDisplay* lbl_8061B998;
extern cDebugMenu* lbl_8061B99C;

// The front end's own debug menu.
extern cMenuPages* lbl_8061B9A0;

// The two controls that open a debug menu when they are held together.
extern int lbl_80620424;
extern int lbl_80620428;

inline void SetDebugMenuControls(int first, int second)
{
    lbl_80620424 = first;
    lbl_80620428 = second;
}

#endif
