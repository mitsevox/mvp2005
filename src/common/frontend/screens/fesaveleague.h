// fesaveleague.h: SAVELEAGUE, the menu to save a dynasty or an owner's club. The factory builds
// it for that name (0x800BCF98), which gives the class its name.
#ifndef FESAVELEAGUE_H
#define FESAVELEAGUE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPopup;

// Saves the season, deletes its file, quits to the main menu or retires. The settings say what is
// done with the file, which data it holds and what it is called.
class cFESaveLeague : public cFEMenuScreen {
public:
    cFESaveLeague(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFESaveLeague();

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void GetNextScreen(char* name);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

private:
    // For the pop-up box: the back button does nothing on a question.
    static bool IgnoreBack() { return false; }
    void Pick();
    void AskToQuit();
    static void OnQuit(int choice, cFEMenuScreen* owner);
    void AskToRetire();
    static void OnRetire(int choice, cFEMenuScreen* owner);

    cFEGridGroup* mMenu;
    cFEPopup* mPopup;
    int mUnk13C;   // not set
    int mAction;   // what is done with the file, one of cFECardAccess's
    int mSections; // which parts of the database it holds
    const unsigned short* mFileName;
};

#endif
