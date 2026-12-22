// fefoptions.h: FOPTIONS, one of the menu screens. The factory (0x800BCF98) builds cFEFOptions for
// that name.
#ifndef FEFOPTIONS_H
#define FEFOPTIONS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The franchise menu for transactions and for rosters. The stamp decides which of its two lists it
// shows. In progress.
class cFEFOptions : public cFEMenuScreen {
public:
    cFEFOptions(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    void AskAutoRosters();
    static void OnAutoRostersAnswer(int choice, cFEMenuScreen* owner);
    void AskAutoSelect();
    static void Unk80474BB8(int choice, cFEMenuScreen* owner);

private:
    cFEGridGroup* mCell;
};

#endif
