// fehrdplayselect.h: HRDPLAYSELECT, where both sides pick a club and a player for a minigame. The
// factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEHRDPLAYSELECT_H
#define FEHRDPLAYSELECT_H

#include "common/database/databaseemailkinds.h"
#include "common/frontend/screens/fedifficultypanel.h"
#include "common/frontend/screens/fejerseypanel.h"
#include "common/frontend/screens/feplayerspanel.h"
#include "common/frontend/screens/feteampanel.h"
#include "common/frontend/screens/fetwoteamscreen.h"

// Each side goes through its club, its player, the jersey and how hard the game is.
class cFEHrdPlaySelect : public cFETwoTeamScreen {
public:
    cFEHrdPlaySelect(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEHrdPlaySelect();

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();

    virtual void OnConfirm();
    virtual void StoreControllers();

private:
    unsigned int FindPitcher(unsigned int team, cDatabaseTableManager* database,
                             unsigned int batter, cPickList<int>* players);

    cFETeamPanel mAwayTeam;
    cFETeamPanel mHomeTeam;
    cFEPlayersPanel mAwayPlayers;
    cFEPlayersPanel mHomePlayers;
    cFEJerseyPanel mAwayJersey;
    cFEJerseyPanel mHomeJersey;
    cFEDifficultyPanel mAwayDifficulty;
    cFEDifficultyPanel mHomeDifficulty;
    DatabaseTeamRatings mRatings;
};

#endif
