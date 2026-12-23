// fefemailrequest.h: FEMAILREQUEST, one of the menu screens. The factory (0x800BCF98) builds
// cFEFEmailRequest for that name.
#ifndef FEFEMAILREQUEST_H
#define FEFEMAILREQUEST_H

#include "common/database/playerlists.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;

// A row of the list: a question that a kind of email answers.
struct cRequestRow {
    int mSlot;
    int mKind;
};

// What the user can ask the club's own people for: reports on the next opponents and on one of the
// user's own players. The answer comes as an email.
class cFEFEmailRequest : public cFEMenuScreen {
public:
    cFEFEmailRequest(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEFEmailRequest() {}

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);

    // Shows the player that the selected request is about.
    void ShowSelectedRequest();
    void ShowSelectedPlayer();
    void SetRow(int row, int kind, int slot);
    void ListRequests();
    void ShowDay(int day, int row);
    void ShowPlayerList(bool isShown);

private:
    // What the buttons of the navigation bar do.
    enum eCommand {
        COMMAND_BACK,
        COMMAND_ASK,
        COMMAND_PICK_PLAYER,
        COMMAND_CLOSE_PLAYERS,
        COMMAND_READ
    };
    enum { MAX_REQUESTS = 10 };

    cFENavBar* mNavBar;
    cFEGridGroup* mCell;
    cFEGridGroup* mCellGrid; // the players of a team, over the requests
    cFEGroup* mPlayer;       // and the panel they are on
    unsigned int mAskedPlayer;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cRequestRow mRows[MAX_REQUESTS];
    cPlayerList<40> mPlayers;
};

#endif
