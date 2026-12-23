// feplayerinfobar.h: the bar with the details of one or two players that many menu screens show at
// the bottom. The factory builds it for "PLAYERINFOBAR" (0x800BCF98), which gives the class its
// name; the rest is ours (evidence.tsv).
#ifndef FEPLAYERINFOBAR_H
#define FEPLAYERINFOBAR_H

#include "common/frontend/fescreen.h"

class cBackend;

// Shows one or two players side by side. One of the sides is selected; the buttons of a screen that
// hands them on to the bar work on that side. In progress.
class cFEPlayerInfoBar : public cFEMenuScreen {
public:
    enum {
        NO_SIDE = 5,
        PAD_ANY = -1,
        PAD_OWNER = -99 // the controller that the front end's settings name
    };

    cFEPlayerInfoBar(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    // Selects a side. Without the second value nothing happens when that changes no light.
    virtual void SelectSide(int side, bool always);
    virtual int GetSelectedSide();
    // The players on the two sides, 0 for none.
    virtual unsigned int GetPlayer1();
    virtual unsigned int GetPlayer2();
    virtual void ShowArrows(int side, bool visible);
    virtual void ShowHappiness(int side, bool visible);
    virtual void Unk2D0(int value);
    virtual void Unk2D8(void* value, int side);

    // Opens the bar with a player on each side, 0 for none.
    void ShowPlayers(unsigned int player1, unsigned int player2, int unk1, int unk2,
                     void (*unk3)(), int unused, int showArrows, int showPages, int showHappiness,
                     int unk4);
    // Opens the bar with players of a running game, each with the club he plays for. Without a
    // player the side is NO_SIDE.
    void ShowGamePlayers(cBackend* game, int side1, int player1, int side2, int player2, int unk1,
                         int unk2, void (*unk3)(), int unused, int showArrows, int showPages,
                         int unused2, int unk4, int hideFade);
    // Change one side and leave the rest as it is.
    void SetPlayer1(unsigned int player) {
        ShowPlayers(player, mPlayer2, mUnk134, mUnk16C, mUnk170, 0, mShowArrows, mShowPages,
                    mShowHappiness, mUnk14C);
    }
    void SetPlayer2(unsigned int player) {
        ShowPlayers(mPlayer1, player, mUnk134, mUnk16C, mUnk170, 0, mShowArrows, mShowPages,
                    mShowHappiness, mUnk14C);
    }

    // The controller of the user whose player it shows.
    void SetController(int pad) { mController = pad; }
    // Turns to the page with this title, for the pitchers and for the others. 0 is the left side.
    void SetPage(int side, int title);

private:
    int mUnk134;
    int mShowArrows;
    int mShowPages; // the arrows that turn the pages of a side
    char mPad140[0x8]; // Not read yet.
    int mShowHappiness;
    int mUnk14C;
    char mPad150[0x14]; // Not read yet.
    unsigned int mPlayer1;
    unsigned int mPlayer2;
    int mUnk16C;
    void (*mUnk170)();
    char mPad174[0x24]; // Not read yet.
    int mController; // 0x198 of the user it belongs to
};

#endif
