// feigpauseinfo.h: IGPAUSEINFO, what is shown beside a pause menu. The factory builds it for
// that name (0x800BCF98), which gives the class its name.
#ifndef FEIGPAUSEINFO_H
#define FEIGPAUSEINFO_H

#include "common/ai/scenes/scene.h"
#include "common/frontend/fescreen.h"

// Shows how the game stands, with a layout for each kind of game: the inning and the bases with
// the pitcher and the batter, or the scores of a minigame.
class cFEIGPauseInfo : public cFEMenuScreen {
public:
    cFEIGPauseInfo(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEIGPauseInfo() {}

    virtual void OnEnter();
    virtual void OnExit();

private:
    const char* GetLayoutName(int sceneType);
    void ShowGame(cFEGroup* group);
    void ShowShowdown(cFEGroup* group);
    void ShowBatting(cFEGroup* group);
    void ShowPitching(cFEGroup* group);

    int mIsGameOver;
};

#endif
