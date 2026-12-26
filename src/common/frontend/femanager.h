// femanager.h: cFEManager, which runs the front end: it moves from state to state, opens the
// layout each state names and passes the pads' buttons to its screens. The class name and
// mScreenFactory are EA's ("cFEManager::Init() before mScreenFactory.Init"); the path and the other
// names are ours (evidence.tsv).
#ifndef FEMANAGER_H
#define FEMANAGER_H

#include "common/animation/animactor.h"
#include "common/frontend/fedemo.h"
#include "common/frontend/fescreenfactory.h"
#include "gamelib/gamelib.h"

class cFEHelpLayout;
class cFELayout;
class cFEMenuScreen;
class cFEScreen;
class cFEState;

class cFEManager : public cAnimClient {
public:
    cFEManager();
    virtual ~cFEManager();

    virtual void ClientSlot5();
    virtual void Update();
    // Deletes the one manager.
    virtual void Destroy();
    // Loads what a part of the game (eFEGameState) needs and opens its first layout.
    virtual void Init(int gameState);
    // Lets go of everything Init loaded.
    virtual void Purge();

    // The one manager, created on first use.
    static cFEManager* Get()
    {
        if (!sManager)
            sManager = new (0) cFEManager;
        return sManager;
    }

    // Finishes what Init leaves out the first time the menus come up.
    void PostInit(int gameState);

    // Whether the menus are the ones of a game that is being played.
    bool IsInGame() const { return mInGame == 1; }
    int GetInGame() const { return mInGame; }
    void SetInGame(int inGame) { mInGame = inGame; }
    // Has the front end drawn in every frame, over a game as well.
    void SetKeepDrawing(int keepDrawing) { mKeepDrawing = keepDrawing; }
    float GetPixelWidth() const { return mPixelWidth; }
    float GetPixelHeight() const { return mPixelHeight; }
    // Whether the game being played is a demonstration.
    bool IsDemo() const { return mIsDemo; }
    // The size that the screens are laid out in.
    int GetScreenWidth() const { return 640; }
    int GetScreenHeight() const { return 480; }

    cFEScreenFactory* GetScreenFactory() { return &mScreenFactory; }
    cMemHeap* GetScreenHeap() const { return mScreenFactory.GetHeap(); }

    // Has the front end show a mode of the game without starting it.
    void SetSubGameMode(int mode)
    {
        mSubGameModeSet = 1;
        mSubGameMode = mode;
    }

    // What plays the game while nobody does.
    cFEDemo* GetDemo() { return &mDemo; }
    // The screens that are up.
    cFELayout* GetLayout() { return mLayout; }

    bool GetUnkC0() const { return mUnkC0; }
    void SetUnkC0(bool value) { mUnkC0 = value; }

    // The layout that is up, as one with a help line.
    cFEHelpLayout* GetHelpLayout() { return (cFEHelpLayout*)mLayout; }

    // The screen of the current layout with this name; 0 when it has none.
    cFEScreen* FindScreen(const char* name);
    cFEScreen* GetScreen(const char* name);

    // Leaves for the screen that the screen itself names.
    void GoToNextScreen(cFEMenuScreen* screen);
    // Leaves for the state that a control leads to. An empty name takes the one that belongs to the
    // button pressed. Does nothing while a change of state is already under way.
    void GoToScreen(const char* name, cFEMenuScreen* screen);
    // Leaves the game for the menus.
    void ForceQuit();

    // Whether a pad's button is down, by its number in the table of buttons.
    bool IsButton(int pad, int button);

    static cFEManager* sManager;
    static int sFrameCount; // frames of the front end since it was last set up
    static int sDrawOnce;   // draw the next frame whatever the game shows

private:
    // Adds the finished game to the records of the users who played it.
    void RecordResult();
    // The state a part of the game starts with.
    cFEState* GetFirstState(int gameState);
    // Gives the users the points they earned in the finished game. False when there are none.
    bool AwardPoints();

    void ChangeState();
    void LeaveGameState(int gameState);
    void EnterGameState(int gameState);
    void OpenLayout(const char* name);
    void CheckButtons();
    // Hands the game about to be played what the menus chose.
    void PrepareGame();

    void RestoreSubGameMode();
    // Sets the mini game that belongs to a game mode.
    void SetMiniGame(int gameMode);

    cFEDemo mDemo;                   // 0x24
    cFEScreenFactory mScreenFactory; // 0x38
    cFELayout* mLayout;              // 0xA0 the screens that are up
    cFEState* mState;                // 0xA4
    cFEState* mPreviousState;        // 0xA8
    int mTransition;                 // 0xAC the way that was taken from one to the other
    int mStateChanged;               // 0xB0 mState is new and its layout is not open yet
    int mInMenus;                    // 0xB4

    bool mInGame;                    // 0xB8 a game is on, or being loaded, rather than the front end
    bool mIsDemo;                    // 0xBC the game being played is a demonstration
    bool mUnkC0;                     // 0xC0 set when the front end's screens change outside a game
    float mPixelWidth;               // 0xC4 one pixel, with the screen 640 by 480
    float mPixelHeight;              // 0xC8
    int mKeepDrawing;                // 0xCC
    int mSubGameModeSet;             // 0xD0
    int mSubGameMode;                // 0xD4
};

// The menus go on by themselves every four seconds, and questions answer themselves, for testing.
// The screen at 0x80441E98, which is not written yet, sets it.
extern int gFEAutoAdvance;

// Whether a list that is filled with the teams looks for the textures of its pictures: 0 for yes, 1
// for no, and 2, which every new layout sets, to leave it as it is.
extern int gTeamPictureSearch;
inline void SetTeamPictureSearch(int value)
{
    gTeamPictureSearch = value;
}

#endif
