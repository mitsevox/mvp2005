// femanager.h: cFEManager, which runs the front end: it moves from state to state, opens the
// screen each state names and passes the pads' buttons to it. The class name is EA's
// ("cFEManager::Init"); the path and the other names are ours (evidence.tsv).
#ifndef FEMANAGER_H
#define FEMANAGER_H

#include "common/animation/animactor.h"
#include "gamelib/gamelib.h"

class cFEMenuScreen;
class cFEScreen;

class cFEManager : public cAnimClient {
public:
    // What the menus are loaded for.
    enum {
        kStageBoot = 0,      // the screens shown while the program starts
        kStageMainMenu = 1,
        kStageAfterGame = 2,
        kStageGame = 3       // the menus of a game that is being played
    };

    cFEManager();
    virtual ~cFEManager();

    // Deletes the one manager.
    virtual void Unk800B66CC();
    // Loads the menus for one stage of the program and opens their first screen.
    virtual void Init(int stage);
    // Lets go of everything Init loaded.
    virtual void Shutdown();

    // The one manager, created on first use.
    static cFEManager* Get()
    {
        if (!sManager)
            sManager = new (0) cFEManager;
        return sManager;
    }

    // Whether the menus are the ones of a game that is being played.
    bool IsInGame() const { return mInGame == 1; }
    int GetInGame() const { return mInGame; }
    void SetInGame(int inGame) { mInGame = inGame; }

    cMemHeap* GetScreenHeap() const { return mScreenHeap; }

    // Has the front end show a mode of the game without starting it.
    void SetSubGameMode(int mode)
    {
        mSubGameModeSet = 1;
        mSubGameMode = mode;
    }

    // The screen of the current layout with this name; 0 when it has none.
    cFEScreen* FindScreen(const char* name);
    cFEScreen* GetScreen(const char* name);

    // Leaves for the screen that the screen itself names.
    void GoToNextScreen(cFEMenuScreen* screen);
    // Leaves for the named screen. An empty name takes the one that belongs to the button pressed.
    // Does nothing while a change of screen is already under way.
    void GoToScreen(const char* name, cFEMenuScreen* screen);

private:
    static cFEManager* sManager;

    char mPad24[0x14];
    cMemHeap* mScreenHeap; // 0x38 "FE Memory", what the open screens are built in
    char mPad3C[0x7C];
    int mInGame;         // 0xB8 a game is on, or being loaded, rather than the front end
    char mPadBC[0x14];
    int mSubGameModeSet; // 0xD0
    int mSubGameMode;    // 0xD4
};

#endif
