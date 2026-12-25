// feuserprofiles.h: USERPROFILES, one of the menu screens. The factory (0x800BCF98) builds
// cFEUserProfiles for that name.
#ifndef FEUSERPROFILES_H
#define FEUSERPROFILES_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;

// Creates, loads, saves and deletes user profiles.
class cFEUserProfiles : public cFEMenuScreen {
public:
    cFEUserProfiles(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEUserProfiles();

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    void OpenReplace();
    void CloseReplace(bool picked);

private:
    enum { COMMAND_ACCEPT, COMMAND_BACK };

    cFEGridGroup* mActions;
    int mSlot;
    cFEShapeList* mGradient;
    cFEGridGroup* mCell;
    cFEGroup* mReplace;
};

#endif
