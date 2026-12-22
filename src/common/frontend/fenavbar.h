// fenavbar.h: the bar at the bottom of a menu screen that says what each button does. The factory
// builds it for "NAVBAR" (0x800BCF98), which gives the class its name; the rest is ours
// (evidence.tsv).
#ifndef FENAVBAR_H
#define FENAVBAR_H

#include "common/frontend/fescreen.h"

// Shows up to four buttons, 0 to 3, each with a line of text. A button either does what it does on
// the screen anyway, or calls the screen's OnNavBar with a command. In progress.
class cFENavBar : public cFEMenuScreen {
public:
    cFENavBar(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
              int layer);

    // The bar works for this screen from now on, and starts out empty.
    bool Attach(cFEMenuScreen* screen); // 0x80124FA8
    bool Remove(int button);            // 0x80125084

    bool AddAccept();                                              // 0x801250D8
    bool AddBack();                                                // 0x80125100
    bool AddAccept(int command);                                   // 0x80125128
    bool AddBack(int command);                                     // 0x80125154
    bool Add(int button, int textId);                              // 0x80125180
    bool Add(int button, int textId, int command);                 // 0x801251CC
    bool Add(int button, const unsigned short* text);              // 0x80125220
    bool Add(int button, const unsigned short* text, int command); // 0x80125268

    // Goes back to the screen and the buttons that the bar had before.
    void Restore(); // 0x80125BC0

private:
    cFEMenuScreen* mScreen;
    char mPad138[4]; // Not read by the code matched so far.
    cFEElement* mButtonGroups[4];
    int mButtons[4]; // The button each place shows, -1 when the place is free.
    int mCommands[4][2];
    char mPad17C[0x74]; // Not read yet.
};

// Offers the user profile that is in use on a bar, with its name, or the choice of one.
void AddProfileButton(cFENavBar* navBar, int command); // 0x800E25E0

#endif
