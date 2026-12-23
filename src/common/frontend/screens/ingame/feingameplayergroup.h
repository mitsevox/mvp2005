// feingameplayergroup.h: PLAYERGRP, the card of the batter who comes up.
#ifndef FEINGAMEPLAYERGROUP_H
#define FEINGAMEPLAYERGROUP_H

#include "common/frontend/fescreen.h"

class cFEShape;
class cInGameTeam;
class cPlayer;

// The batter with his face. When he comes up for the first time the card has his season or his
// ratings, and later in the game what he has done in it.
class cFEPlayerGrp : public cFEMenuScreen {
public:
    cFEPlayerGrp(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();

private:
    // What the line about this game counts, in the order in which it names them.
    enum eGameStat {
        GAMESTAT_SINGLES,
        GAMESTAT_DOUBLES,
        GAMESTAT_TRIPLES,
        GAMESTAT_HOME_RUNS,
        GAMESTAT_RUNS_BATTED_IN,
        GAMESTAT_STEALS,
        GAMESTAT_WALKS,
        GAMESTAT_SACRIFICE_FLIES,
        GAMESTAT_SACRIFICE_BUNTS,
        GAMESTAT_STRIKEOUTS,
        GAMESTAT_HIT_BY_PITCH,
        NUM_GAMESTATS
    };

    void LoadFace(cPlayer* player, cFEShape* shape);
    void ShowSeason(cPlayer* player);
    static void AppendCount(unsigned short* text, int count, int textId, int isNext);
    int GetGameStat(cInGameTeam* team, int row, int stat);
    void ShowGame(cPlayer* player, cInGameTeam* team);
    void ShowRatings(cPlayer* player, cInGameTeam* opponent, cInGameTeam* team);

    cFEShape* mFace;      // 0x134 the picture of the batter
    cFEScreenAnim* mAnim; // 0x138 the screen moves on when it is over, but nothing sets it
    int mUnk13C;          // 0x13C 1 from the start, not read by these functions
};

#endif
