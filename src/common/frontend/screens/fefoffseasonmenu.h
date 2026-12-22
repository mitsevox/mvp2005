// fefoffseasonmenu.h: FOFFSEASONMENU, one of the menu screens. The factory (0x800BCF98) builds
// cFEFOffSeasonMenu for that name.
#ifndef FEFOFFSEASONMENU_H
#define FEFOFFSEASONMENU_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPopup;

// The franchise's menu between two seasons. In progress.
class cFEFOffSeasonMenu : public cFEMenuScreen {
public:
    cFEFOffSeasonMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    void Unk80473440();
    void Unk80473560();
    static void OnSimulationDone(cFEFOffSeasonMenu* screen, int unused);
    static void OnSimulateAnswer(int choice, cFEMenuScreen* owner);
    static void OnNextPhaseAnswer(int choice, cFEMenuScreen* owner);

private:
    cFEGridGroup* mCell;
    cFEPopup* mPopup;
    cFEScreen* mAutoComplete;
};

#endif
