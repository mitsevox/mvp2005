// femgroundsum.h: MGROUNDSUM, the points of a round of a minigame.
#ifndef FEMGROUNDSUM_H
#define FEMGROUNDSUM_H

#include "common/frontend/fescreen.h"

// What the round that is over has brought in, for either of the two minigames.
class cFEMGRoundSum : public cFEMenuScreen {
public:
    cFEMGRoundSum(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEMGRoundSum() {}

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);

private:
    void KeepTotal();
    void ShowBatting();
    void ShowPitching();
    void ShowRound(int round, cFEGroup* group);
    bool IsPadAllowed(int pad);

    int mSceneType;
    cFEGridGroup* mList; // only the pitching minigame has it
};

#endif
