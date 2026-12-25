// feuserprofselect.h: USERPROFSELECT, one of the menu screens. The factory (0x800BCF98) builds
// cFEUserProfSelect for that name.
#ifndef FEUSERPROFSELECT_H
#define FEUSERPROFSELECT_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The choice of the user profile to edit, to save or to play with.
class cFEUserProfSelect : public cFEMenuScreen {
public:
    cFEUserProfSelect(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);
    virtual ~cFEUserProfSelect() {}

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    int GetSelectedProfile();
    void ShowProfiles();

private:
    enum { COMMAND_ACCEPT, COMMAND_BACK };
    // What a profile is chosen for.
    enum { FOR_USE, FOR_EDIT, FOR_SAVE };

    cFEGridGroup* mProfiles;
    cFEGroup* mInfo;
    int mPurpose;
};

#endif
