// feteamselect.h: TEAMSELECT, where both sides pick their clubs for a game. The factory builds it
// for that name (0x800BCF98), which gives the class its name.
#ifndef FETEAMSELECT_H
#define FETEAMSELECT_H

#include "common/database/databaseemailkinds.h"
#include "common/frontend/screens/fedifficultypanel.h"
#include "common/frontend/screens/fejerseypanel.h"
#include "common/frontend/screens/feteampanel.h"
#include "common/frontend/screens/fetwoteamscreen.h"

class cBackend;

// Each side goes through its club, its jersey and how hard the game is. The manager mode has only
// the club, a franchise the club and the jersey.
class cFETeamSelect : public cFETwoTeamScreen {
public:
    cFETeamSelect(const char* name, bool visible, bool enabled, int x, int y, int width,
                  int height, int layer);
    virtual ~cFETeamSelect();

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnNavBar(int command, int pad);

    virtual void OnConfirm();

private:
    // Picks the stadium, the time of the day and the weather of the game.
    void PlaceGame(cBackend* game);
    static void OnNoControllerAnswer(int choice, cFEMenuScreen* owner);

    cFETeamPanel mAwayTeam;
    cFETeamPanel mHomeTeam;
    cFEJerseyPanel mAwayJersey;
    cFEJerseyPanel mHomeJersey;
    cFEDifficultyPanel mAwayDifficulty;
    cFEDifficultyPanel mHomeDifficulty;
    DatabaseTeamRatings mRatings;
    int mCanChangeTeams;
};

#endif
