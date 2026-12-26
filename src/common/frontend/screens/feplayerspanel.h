// feplayerspanel.h: the panel on which a side of a minigame picks its player, HRDPLAYSELECT. It has
// no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FEPLAYERSPANEL_H
#define FEPLAYERSPANEL_H

#include "common/database/picklist.h"
#include "common/frontend/fepanel.h"

class cFEShapeList;
class cFETextList;

// A list of a club's players, the best first, for the home run and pitcher showdowns, the duel and
// the minigames of spring training: pitchers by their strikeouts of the year, everyone else by
// their home runs. In the batting game of a franchise the row over the list switches between the
// points earned against right-handed and against left-handed pitchers.
class cFEPlayersPanel : public cFEPanel {
public:
    cFEPlayersPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Update();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    virtual void Attach(cFEScreen* screen, int isHome, unsigned int team);
    virtual void CloseBack();
    virtual void CloseForward();
    virtual void Open();

private:
    void ShowPlayer();
    void FillList();
    void ShowPoints(cPickList<int>* players);
    void ListPlayers(cPickList<int>* players);

    cFEGridGroup* mList;
    cFEShapeList* mTeamLogo;
    cFETextList* mLeague;
    unsigned int mPlayer; // the one that shows
    int mRow; // the selected one, kept while the panel is closed
    int mSide; // 1 for the home side
    int mIsAgainstRight; // the points of the batting game are those against right-handers
    cFEGroup* mInfo;
};

#endif
