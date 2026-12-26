// feminiplaysel.h: MINIPLAYSEL, where the user picks a club and a player for a minigame of spring
// training. The factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEMINIPLAYSEL_H
#define FEMINIPLAYSEL_H

#include "common/database/databaseemailkinds.h"
#include "common/database/picklist.h"
#include "common/frontend/feoneteamscreen.h"
#include "common/frontend/screens/fedifficultypanel.h"
#include "common/frontend/screens/fejerseypanel.h"
#include "common/frontend/screens/feplayerspanel.h"
#include "common/frontend/screens/feteampanel.h"

// The user goes through the club, the player, the jersey and how hard the game is. The bar at the
// bottom shows the player that the list is on, so whatever can move the list brings it up to date.
class cFEMiniPlaySel : public cFEOneTeamScreen {
public:
    cFEMiniPlaySel(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEMiniPlaySel();

    virtual void Init();
    virtual void OnEnter();
    virtual void Update();
    virtual void OnNavBar(int command, int pad);
    virtual void OnExtraClosed(int id, int isHome, bool confirmed);
    virtual void OnConfirm();
    virtual void StoreControllers();
    virtual void OnExit();

    // The list may have moved, so after each of these the bar shows its player again.
    virtual bool OnUp(int pad) {
        bool used = cFEOneTeamScreen::OnUp(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnUpReleased(int pad) {
        bool used = cFEOneTeamScreen::OnUpReleased(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnDown(int pad) {
        bool used = cFEOneTeamScreen::OnDown(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnDownReleased(int pad) {
        bool used = cFEOneTeamScreen::OnDownReleased(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnLeft(int pad) {
        bool used = cFEOneTeamScreen::OnLeft(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnLeftReleased(int pad) {
        bool used = cFEOneTeamScreen::OnLeftReleased(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnRight(int pad) {
        bool used = cFEOneTeamScreen::OnRight(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnRightReleased(int pad) {
        bool used = cFEOneTeamScreen::OnRightReleased(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnPrevious(int pad) {
        bool used = cFEOneTeamScreen::OnPrevious(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnPreviousReleased(int pad) {
        bool used = cFEOneTeamScreen::OnPreviousReleased(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnNext(int pad) {
        bool used = cFEOneTeamScreen::OnNext(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnNextReleased(int pad) {
        bool used = cFEOneTeamScreen::OnNextReleased(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnPrevious2(int pad) {
        bool used = cFEOneTeamScreen::OnPrevious2(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnPrevious2Released(int pad) {
        bool used = cFEOneTeamScreen::OnPrevious2Released(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnNext2(int pad) {
        bool used = cFEOneTeamScreen::OnNext2(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnNext2Released(int pad) {
        bool used = cFEOneTeamScreen::OnNext2Released(pad);
        ShowPlayer();
        return used;
    }
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column) {
        bool used = cFEOneTeamScreen::OnPointer(element, cell, row, column);
        ShowPlayer();
        return used;
    }
    // The pointer lets go of a cell, which does nothing here.
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column) { return true; }

private:
    void ShowPlayer();
    void AskToGoOn();
    static void OnGoOnAnswer(int choice, cFEMenuScreen* owner);

    cFETeamPanel mTeam;
    cFEPlayersPanel mPlayers;
    cFEJerseyPanel mJersey;
    cFEDifficultyPanel mDifficulty; // not in a franchise
    cPlayerList<40> mPlayerList;    // the players of the list, in its order
    DatabaseTeamRatings mRatings;
};

#endif
