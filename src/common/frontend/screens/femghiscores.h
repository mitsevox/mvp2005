// femghiscores.h: MGHISCORES, the best points of the minigames.
#ifndef FEMGHISCORES_H
#define FEMGHISCORES_H

#include "common/frontend/fescreen.h"

class cFETextList;

// The eight best results of the minigame that was played, one list for each difficulty.
class cFEMGHiScores : public cFEMenuScreen {
public:
    cFEMGHiScores(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void OnEnter();
    virtual void Init();
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);

private:
    void ShowScores();
    bool IsPadAllowed(int pad);

    enum { NUM_SCORES = 8 };

    cFEGroup* mDifficulty;
    cFESpinGroup* mSkillLevel;
    cFETextList* mSkills;
};

#endif
