// femggamesum.h: MGGAMESUM, the points of a whole minigame.
#ifndef FEMGGAMESUM_H
#define FEMGGAMESUM_H

#include "common/frontend/fescreen.h"

// What the whole game has brought in, for either of the two minigames.
class cFEMGGameSum : public cFEMenuScreen {
public:
    cFEMGGameSum(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEMGGameSum() {}

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);

private:
    void ShowBatting();
    void ShowPitching();
    bool IsPadAllowed(int pad);

    cFEGridGroup* mList;
};

#endif
