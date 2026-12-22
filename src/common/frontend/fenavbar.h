// fenavbar.h: the bar at the bottom of a menu screen that says what each button does. The factory
// builds it for "NAVBAR" (0x800BCF98), which gives the class its name; the rest is ours
// (evidence.tsv).
#ifndef FENAVBAR_H
#define FENAVBAR_H

#include "common/frontend/fescreen.h"

class cFEShape;

// Shows up to four buttons. Each has a place on the bar and a line of text, and either does what it
// does on the screen anyway or calls the screen's OnNavBar with a command.
class cFENavBar : public cFEMenuScreen {
public:
    cFENavBar(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
              int layer);
    virtual ~cFENavBar();

    virtual void Init();
    virtual void OnEnter();
    virtual void SetEnabled(bool enabled);
    virtual bool CheckPointer(cFEScreen* screen);

    // The buttons of the controller press those of the bar.
    virtual bool OnBack(int pad) { return Press(1, pad); }
    virtual bool OnButton2(int pad) { return Press(2, pad); }
    virtual bool OnButton3(int pad) { return Press(3, pad); }
    virtual bool OnButton4(int pad) { return Press(4, pad); }
    virtual bool OnAccept(int pad) { return Press(0, pad); }

    // The bar works for this screen from now on, and starts out empty.
    bool Attach(cFEMenuScreen* screen);
    bool Remove(int button);

    bool AddAccept();
    bool AddBack();
    bool AddAccept(int command);
    bool AddBack(int command);
    bool Add(int button, int textId);
    bool Add(int button, int textId, int command);
    bool Add(int button, const unsigned short* text);
    bool Add(int button, const unsigned short* text, int command);
    // The same at a place that is not the button's own.
    bool AddAt(int place, int button, int textId);
    bool AddAt(int place, int button, const unsigned short* text);
    bool AddAt(int place, int button, int textId, int command);
    bool AddAt(int place, int button, const unsigned short* text, int command);

    // Calls the screen when the button has a command, and says whether it had.
    bool Press(int button, int pad);
    // Moves the outer buttons to the inner places when those are free.
    void CloseGaps();
    // Moves the button at a place this far from where the layout has it.
    void MoveButton(int place, int distance);

    // Keeps the screen and the buttons that the bar has now, for Restore.
    void Save();
    // Goes back to the screen and the buttons that the bar had before.
    void Restore();

    // The mark that says the user profile has changes that are not saved.
    void ShowProfileMark(bool visible);
    // Makes room for the mark next to the second button's text.
    void PlaceProfileMark();

private:
    // The command of a button, if it has one.
    struct Command {
        int mUsed;
        int mCommand;
    };

    int GetPlace(int button);
    bool RemoveAt(int place);
    void Move(int to, int from);
    void MoveProfileMark();

    cFEMenuScreen* mScreen;
    cFEShape* mGreyScreen; // laid over the bar while it is off, on the layouts that have one
    cFEElement* mButtonGroups[4];
    int mButtons[4]; // the button each place shows, -1 when the place is free
    Command mCommands[4];
    int mButtonX[4]; // where the layout has the places
    int mButtonY[4];

    // What Save kept.
    cFEMenuScreen* mSavedScreen;
    int mSavedVisible[4];
    int mSavedButtons[4];
    const unsigned short* mSavedTexts[4];
    Command mSavedCommands[4];
};

// Offers the user profile that is in use on a bar, with its name, or the choice of one.
void AddProfileButton(cFENavBar* navBar, int command); // 0x800E25E0

#endif
