// feindcareerstats.h: INDCAREERSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFEIndCareerStats for that name.
#ifndef FEINDCAREERSTATS_H
#define FEINDCAREERSTATS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;

// The career of one player, season by season, with the total at the end.
class cFEIndCareerStats : public cFEMenuScreen {
public:
    // The commands of the buttons.
    enum eCommand {
        COMMAND_BACK,
        COMMAND_SORT_COLUMN, // no button has it
        COMMAND_SHOW_INFO    // opens and closes the player information bar
    };

    cFEIndCareerStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);
    virtual ~cFEIndCareerStats() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    void SortByColumn(int column);
    void Leave();
    void SortBySelected();
    void TogglePlayerInfo();
    // Fills the table.
    void UpdateList(int unused);
    // The player information bar was closed: nothing to do.
    static void OnPlayerInfoClosed() {}

private:
    cFEGridGroup* mCell;
    char mPad138[0x8]; // Not read yet.
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    char mPad148[0x8]; // Not read yet.
    int mPlayer;
    int mUnk154;
    int mUnk158;
};

#endif
