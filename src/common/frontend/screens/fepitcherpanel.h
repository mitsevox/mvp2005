// fepitcherpanel.h: the panel on which a side of STARTINGPITCHER picks the pitcher who starts. It
// has no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FEPITCHERPANEL_H
#define FEPITCHERPANEL_H

#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/fepanel.h"

class cFEShape;

// A list of the club's pitchers who may play, with the ratings of the selected one under it.
class cFEPitcherPanel : public cFEPanel {
public:
    cFEPitcherPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer)
        : cFEPanel(name, visible, enabled, x, y, width, height, layer), mFace(0), mList(0),
          mInfo(0), mGameTeam(0), mPitcherCount(0) {}
    virtual ~cFEPitcherPanel() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnRightClick(cFEElement* element, int row, int column, int value);

    virtual void Open();
    virtual void Confirm();
    virtual void OnPlayerInfoShown();
    virtual void OnPlayerInfoHidden();
    virtual int GetPlayerCount();
    virtual unsigned int GetPlayer();
    virtual unsigned int SelectNextPlayer();
    virtual unsigned int SelectPreviousPlayer();

private:
    enum { MAX_PITCHERS = 15 };

    void ShowPitcher();
    // Writes the pitchers into the list, the starters first.
    void FillList();
    // Not when hurt or sent out of the game.
    bool MayPlay(int rosterIndex);

    cFEShape* mFace;
    cFEGridGroup* mList;
    cFEGroup* mInfo;
    cInGameTeam* mGameTeam;
    int mPitcherCount;
    unsigned int mPitchers[MAX_PITCHERS];
    int mRoles[MAX_PITCHERS]; // the texts for what each pitcher does on the staff
};

#endif
