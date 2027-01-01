// fequickmenu.h: QUICKMENULEFT and QUICKMENURIGHT, the small menu that a player opens over a running
// game. The two layouts are for the two sides that the batter can stand on.
#ifndef FEQUICKMENU_H
#define FEQUICKMENU_H

#include "common/frontend/screens/fequickmenupages.h"

class cFEPlayerInfoBar;
class cFESpinGroup;
class cFETextList;

// The menu: one page at a time, with the lineups, the bullpens and the dugouts of both clubs, and
// for the club in the field where the fielders stand.
class cFEQuickMenu : public cFEMenuScreen {
public:
    // What the buttons of the menu do.
    enum { COMMAND_ACCEPT, COMMAND_BACK };

    cFEQuickMenu(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEQuickMenu();

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    // The controller that opened the menu.
    int GetPad();
    // The club that it plays.
    int GetSide() const { return mSide; }
    cQuickCommand* GetCommand(int command) const { return mCommands[command]; }
    cQuickDiamond* GetDiamond() { return &mDiamond; }

private:
    // The pages, and the entries of the list that turns them.
    enum ePage {
        PAGE_OWN_LINEUP,
        PAGE_OTHER_LINEUP,
        PAGE_OWN_BULLPEN,
        PAGE_OTHER_BULLPEN,
        PAGE_OWN_DUGOUT,
        PAGE_OTHER_DUGOUT,
        PAGE_OUTFIELD,
        PAGE_OUTFIELD_DEPTH,
        PAGE_INFIELD,
        PAGE_INFIELD_OVERRIDE,
        NUM_PAGES
    };

    bool IsAtBat();
    void AddPage(cFETextList* list, int page);
    void ShowPage();
    void ShowSelectedPlayer();

    cQuickOwnLineupPage mOwnLineup;              // 0x134
    cQuickOtherLineupPage mOtherLineup;          // 0x148
    cQuickBullpenPage mOwnBullpen;               // 0x15C
    cQuickOtherBullpenPage mOtherBullpen;        // 0x190
    cQuickDugoutPage mOwnDugout;                 // 0x1A0
    cQuickOtherDugoutPage mOtherDugout;          // 0x1D4
    cQuickOutfieldPage mOutfield;                // 0x1E4
    cQuickOutfieldDepthPage mOutfieldDepth;      // 0x1FC
    cQuickInfieldPage mInfield;                  // 0x214
    cQuickInfieldOverridePage mInfieldOverride;  // 0x22C
    cQuickMenuPage* mPages[NUM_PAGES];           // 0x244 0 for one that the layout does not have
    int mPage;                                   // 0x26C an ePage, NUM_PAGES before the first
    cQuickDiamond mDiamond;                      // 0x270
    cFESpinGroup* mSpin;                         // 0x2A8 turns the pages
    int mSide;                                   // 0x2AC a TeamSide
    int mUnk2B0;                                 // 0x2B0 not used
    cFEPlayerInfoBar* mInfoBar;                  // 0x2B4
    cQuickCommand* mCommands[NUM_QUICKCOMMANDS]; // 0x2B8
};

// Set to -1 in every frame in which the play can be stopped, and never read.
extern int gUnusedQuickMenuWord;

#endif
