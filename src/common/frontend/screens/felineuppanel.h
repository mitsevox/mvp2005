// felineuppanel.h: the panel on which a side of STARTINGLINEUP sets its batting order. It has no
// name in the game's data; ours is recorded in evidence.tsv.
#ifndef FELINEUPPANEL_H
#define FELINEUPPANEL_H

#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/fepanel.h"

class cFENavBar;
class cFEShape;

// The batting order with the players who can come in under it, and the ratings of the selected one.
// Two players trade places, a warning can come up in front, and the button "Done" is over the list.
// In progress.
class cFELineupPanel : public cFEPanel {
public:
    cFELineupPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
        : cFEPanel(name, visible, enabled, x, y, width, height, layer), mFace(0), mList(0),
          mInfo(0), mVsLefties(0), mVsRighties(0), mDone(0), mWarning(0), mGameTeam(0),
          mOtherPitcher(0), mOtherPitcherHand(0), mLineupType(0), mPicked(-1), mPlayerCount(0),
          mNavBar(0) {}
    virtual ~cFELineupPanel() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool OnRightClick(cFEElement* element, int row, int column, int value);

    virtual void Open();
    virtual void OnPlayerInfoShown();
    virtual void OnPlayerInfoHidden();
    virtual int GetPlayerCount();
    virtual unsigned int GetPlayer();
    virtual unsigned int SelectNextPlayer();
    virtual unsigned int SelectPreviousPlayer();

    bool IsWarningShown();

private:
    enum {
        NUM_BATTERS = 9,
        MAX_PLAYERS = 25
    };

    // A row between the batting order and the bench has no player.
    unsigned int GetPlayerAt(int row) {
        return row >= NUM_BATTERS ? mPlayers[row - 1] : mPlayers[row];
    }

    int GetRowOf(int place) {
        if (place >= NUM_BATTERS)
            place++;
        return place;
    }

    void ShowPlayer();
    void FillList(int isNew);
    // Not when hurt or sent out of the game.
    bool MayPlay(int rosterIndex);
    // The warning keeps the user out of the list.
    void ShowWarning(int textId);
    void HideWarning();

    cFEShape* mFace;
    cFEGridGroup* mList;
    cFEGroup* mInfo;
    cFEGroup* mVsLefties; // the ratings of the selected player against the two kinds of pitchers
    cFEGroup* mVsRighties;
    cFEGroup* mDone;
    cFEGroup* mWarning;
    cInGameTeam* mGameTeam;
    unsigned int mOtherPitcher;
    int mOtherPitcherHand;
    int mLineupType;
    int mPicked; // the first of two players to trade places, or -1
    int mPlayerCount;
    cFENavBar* mNavBar;
    unsigned int mPlayers[MAX_PLAYERS];
    int mPositions[MAX_PLAYERS];
};

#endif
