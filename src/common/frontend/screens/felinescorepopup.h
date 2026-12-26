// felinescorepopup.h: LINESCOREPOPUP, the score of a game that was played. The factory builds it for
// that name (0x800BCF98), which gives the class its name.
#ifndef FELINESCOREPOPUP_H
#define FELINESCOREPOPUP_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEGroup;

// Opens in front of a screen with the score of one game by innings, and hands back to it.
class cFELineScorePopup : public cFEMenuScreen {
public:
    // Called when the popup closes, with the screen it was in front of.
    typedef void (*CloseFunction)(cFEMenuScreen* owner);

    cFELineScorePopup(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Init();
    virtual void OnNavBar(int command, int pad);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    void Open(cFEMenuScreen* owner, unsigned int game, int array, CloseFunction onClose);
    void Close();

private:
    cFEGridGroup* mScore;
    cFEGroup* mAway; // 0x138 found, but not used here
    cFEGroup* mHome;
    CloseFunction mOnClose; // 0 while the popup is closed
    cFEMenuScreen* mOwner;
};

#endif
