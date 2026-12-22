// ferostermanage.h: ROSTERMANAGE, one of the menu screens. The factory (0x800BCF98) builds
// cFERosterManage for that name.
#ifndef FEROSTERMANAGE_H
#define FEROSTERMANAGE_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The menu for the rosters: load, save, delete and reset them. In progress.
class cFERosterManage : public cFEMenuScreen {
public:
    cFERosterManage(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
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

    // Loads, saves, deletes or resets the rosters, as the selected entry says.
    bool RunSelected();
    static void OnResetAnswer(int choice, cFEMenuScreen* owner);
    static void OnAutoRosterAnswer(int choice, cFEMenuScreen* owner);
    // Nothing has to be done once the message is closed.
    static void OnResetClosed(int choice, cFEMenuScreen* owner) {}
    // The message about the rosters has to be answered.
    static bool MayNotLeave() { return false; }

private:
    cFEGridGroup* mCell;
    char mUnk138[100];
    int mUnk19C;
};

#endif
