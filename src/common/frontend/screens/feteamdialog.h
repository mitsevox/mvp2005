// feteamdialog.h: TEAMDIALOG, one of the menu screens. The factory (0x800BCF98) builds
// cFETeamDialog for that name.
#ifndef FETEAMDIALOG_H
#define FETEAMDIALOG_H

#include "common/database/picklist.h"
#include "common/frontend/fescreen.h"

// A box in which one controller goes through the clubs.
class cFETeamDialog : public cFEMenuScreen {
public:
    cFETeamDialog(const char* name, bool visible, bool enabled, int x, int y, int width,
                  int height, int layer);

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnBeforeEnterAnim();

    // Gives the box to a controller.
    virtual int SetPad(int pad);
    // The hash of the short name of the club.
    virtual unsigned int GetTeamHash();
    virtual unsigned int GetTeam() { return mTeams.Get(); }
    virtual void UnusedDialogHook();

private:
    void ShowTeam();

    cTeamList<40> mTeams;
    int mPad;
};

#endif
