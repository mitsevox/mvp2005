// feminigamehud.h: What the screens over the three minigames for one or two players are built on
// (INGAMEHRD, INGAMEBMG and INGAMEPMG). It has no name in the game's data; ours is recorded in
// evidence.tsv.
#ifndef FEMINIGAMEHUD_H
#define FEMINIGAMEHUD_H

#include "common/frontend/fescreen.h"

// The screen that is seen while a minigame is played: the score, the meters and the messages.
// Once a round or the game is over it shows that for two seconds and goes on to the summary.
class cFEMiniGameHud : public cFEMenuScreen {
public:
    cFEMiniGameHud(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEMiniGameHud();

    virtual void OnEnter();
    virtual void OnExit();
    virtual void Update();
    virtual bool OnButton4(int pad);

    // The game is over: shows its message, plays its sound and stops the scenes.
    virtual void OnGameOver();
    // Whether the game can be paused now.
    virtual bool CanPause();
    // The message has been there long enough.
    virtual void GoToRoundSummary() {}
    virtual void GoToGameSummary() {}
    // Whether each player has a scene of their own.
    virtual bool IsSplitScreen() { return false; }
    // The screen is about to hand over to a summary.
    virtual void OnLeave() = 0;

    // An event that the handler of the minigame passes on.
    void OnEvent(int event, cGameEvent* payload);
    // The round is over: the same as OnGameOver, but the game goes on.
    void OnRoundPassed();

protected:
    // The summaries come up.
    void ShowRoundSummary();
    void ShowGameSummary();

private:
    bool IsPlaying(int pad);

    int mMessageEnd; // the frame at which the screen goes on, 0 while the game is played
};

#endif
