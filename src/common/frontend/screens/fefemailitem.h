// fefemailitem.h: FEMAILITEM, one of the menu screens. The factory (0x800BCF98) builds
// cFEFEmailItem for that name.
#ifndef FEFEMAILITEM_H
#define FEFEMAILITEM_H

#include "common/database/databasecompactrow.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFENavBar;

// One message of the franchise's inbox, with or without a picture.
class cFEFEmailItem : public cFEMenuScreen {
public:
    cFEFEmailItem(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEFEmailItem() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnNavBar(int command, int pad);

    unsigned int GetTeamKey(int row);
    static void OnDeleteAnswer(int choice, cFEMenuScreen* owner);
    void AskDelete();
    void PrepareScreen(const DatabaseCompactRow& email);
    void ShowActionButton(const DatabaseCompactRow& email);
    void TellJoinedOrganization(unsigned int player);
    void TellOffTradeBlock(unsigned int team, unsigned int player);
    void TellSuspensionOver();
    void TellRecovered();
    void TellLevelChanged(unsigned int player, int oldLevel, int level);
    void TellWithoutTeam(unsigned int player);
    void TellLeftOrganization(unsigned int player);
    // Nothing has to be done once a message is closed.
    static void OnMessageClosed(int choice, cFEMenuScreen* owner) {}

private:
    // What the buttons of the navigation bar do.
    enum eCommand { COMMAND_BACK, COMMAND_INFO, COMMAND_ACTION, COMMAND_DELETE };

    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    unsigned int mPlayer; // the player the message is about, or 0
    int mRow;             // its row in the inbox, or -1
    DatabaseCompactRow mEmail;
};

#endif
