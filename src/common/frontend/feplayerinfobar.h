// feplayerinfobar.h: the two bars with the details of a player, and of a person of the staff, that
// many menu screens show at the bottom. The factory builds them for "PLAYERINFOBAR" and
// "STAFFINFOBAR" (0x800BCF98), which gives the classes their names; the rest is ours
// (evidence.tsv).
#ifndef FEPLAYERINFOBAR_H
#define FEPLAYERINFOBAR_H

#include "common/frontend/fescreen.h"

// Shows one or two players side by side. One of the sides is selected; the buttons of a screen that
// hands them on to the bar work on that side. In progress.
class cFEPlayerInfoBar : public cFEMenuScreen {
public:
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
    void ShowPlayers(unsigned int player1, unsigned int player2, int unk1, int unk2, int unk3,
                     int unused, int showArrows, int showPages, int showHappiness, int unk4);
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
    int mUnk170;
    char mPad174[0x24]; // Not read yet.
    int mController; // 0x198 of the user it belongs to
};

// The same for one or two people of the staff. In progress.
class cFEStaffInfoBar : public cFEMenuScreen {
public:
    cFEStaffInfoBar(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void SelectSide(int side, bool always);
    virtual int GetSelectedSide();
    // The people on the two sides, 0 for none.
    virtual unsigned int GetStaff1();
    virtual unsigned int GetStaff2();
    // Empty: people of the staff have no arrows.
    virtual void ShowArrows(int side, bool visible);
    virtual void Unk2C8(int value);
    virtual void Unk2D0(void* value, int side);

private:
    char mPad134[0x6C]; // Not read yet.
};

#endif
