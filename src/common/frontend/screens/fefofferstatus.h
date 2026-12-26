// fefofferstatus.h: FOFFERSTATUS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFOfferStatus for that name.
#ifndef FEFOFFERSTATUS_H
#define FEFOFFERSTATUS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFETbPlayerInfo;

// The contract offers that the user has made to players, and what became of them.
class cFEFOfferStatus : public cFEMenuScreen {
public:
    cFEFOfferStatus(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEFOfferStatus() {}

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    // Lists the offers.
    void ShowOffers();
    // Shows the selected player at the top of the screen.
    void ShowPlayer();
    void UpdateNavBar();

private:
    // The commands of the navigation bar.
    enum {
        COMMAND_BACK,
        COMMAND_SHOW_PLAYER,
        COMMAND_HIDE_PLAYER,
        COMMAND_WITHDRAW,
        COMMAND_OFFER
    };

    cFETbPlayerInfo* mTbPlayerInfo;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    cFEGridGroup* mCell;
    char mPad144[0x12c]; // Not read yet.
};

#endif
