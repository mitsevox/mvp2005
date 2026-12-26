// fefretirement.h: FRETIREMENT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFRetirement for that name.
#ifndef FEFRETIREMENT_H
#define FEFRETIREMENT_H

#include "common/database/picklist.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEBatPitchStats;
class cFEGridGroup;

// The players who retire at the end of the season.
class cFEFRetirement : public cFEMenuScreen {
public:
    cFEFRetirement(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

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
    virtual void OnEndFrame();
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

private:
    enum eCommand { COMMAND_BACK, COMMAND_SORT, COMMAND_PLAYER_INFO, COMMAND_ADVANCE };
    enum {
        COLUMN_POSITION,
        COLUMN_NAME,
        COLUMN_OVERALL,
        COLUMN_TEAM,
        COLUMN_LEVEL,
        COLUMN_REASON
    };
    // Why a player retires, as the texts of the last column are numbered. The game makes it up from
    // the player's age, injury and rating.
    enum { REASON_NO_FUTURE, REASON_AGE, REASON_INJURY, REASON_OTHER };
    enum { MAX_ROWS = 300 };

    static void ListRetired(const cPickList<int>* from, cPickList<int>* retired);

    cFEGridGroup* mCell;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEBatPitchStats* mBatPitchStats;
    bool mSortDescending; // how the next sort goes
    int mSortColumn;
    cPlayerList<3250> mPlayers;
};

#endif
