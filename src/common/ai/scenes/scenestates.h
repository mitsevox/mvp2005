// scenestates.h: the steps a scene goes through while a game or a practice mode is played. Each
// step is a state of the scene's registry (cStateRegistry): it is told when it becomes current, on
// every update, and when it is left. This header's name is ours: the binary does not name it.
#ifndef SCENESTATES_H
#define SCENESTATES_H

#include "common/animation/animactor.h"
#include "unk/stateregistry.h"

class cTPScene;

// The debug menu's "Fast Forward CPU vs CPU" mode: the computer plays both sides at speed.
enum eFastForwardGranularity {
    kFastForwardToEndOfGame,
    kFastForwardToEndOfInning,
    kFastForwardToEndOfPlay
};
extern int gFastForward;            // the mode is on
extern int gFastForwardInning;      // it stops at this inning
extern float gFastForwardTime;      // the scene time it runs to
extern int gFastForwardGranularity; // how often the scene is shown, an eFastForwardGranularity

// The states' numbers in the registry. The names are ours, from what each state does and the game
// event it raises (gameevent.h).
enum eSceneState {
    kStateInitial = 0,
    kStateStartOfGame = 1,
    kStateHalfInningIntro = 2,
    kStateSetUpPlay = 3,
    kStateStartOfPlay = 4,
    kStatePitch = 5,
    kStateLivePlay = 6,
    kStateEndOfPlay = 7,
    kStateCleanUpPlay = 8,
    kStateEndOfHalfInning = 9,
    kStateStartOfHalfInning = 10,
    kStateEndOfGame = 11,

    kStatePracticeStart = 12,
    kStatePracticeSetUpPlay = 13,
    kStatePracticeStartOfPlay = 14,
    kStatePracticeLivePlay = 15,
    kStatePracticeEndOfPlay = 16,
    kStatePracticeOver = 17
};

// A registry state that works on a scene.
class cSceneState : public cRegistryState {
public:
    cSceneState(int id, cTPScene* scene) : cRegistryState(id), mScene(scene) {}

protected:
    cTPScene* mScene; // 0x18
};

// The frontend object that is told about the scene's events and draws the screens over the game
// (constructor 0x800AB1CC). In progress: only the calls the scene states and the scripts make are
// declared. The class name is ours.
class cOverlayManager : public cAnimClient {
public:
    cOverlayManager(cTPScene** scenes, int count);
    // Whether a game or a practice has made its overlays.
    static bool Exists();
    virtual ~cOverlayManager();
    virtual void ClientSlot5();
    virtual void Update();

    // Whether it is the object that shows a game's screens, not a practice's.
    virtual int Slot17();
    virtual void Slot18();
    virtual void Slot19();
    virtual void Slot20();
    virtual void Slot21();
    virtual void Slot22();
    // Shows one of the overlays the scripts can ask for, by its place in their list.
    virtual void ShowOverlay(int overlay);
    // Records how the game or practice ended and marks it finished.
    virtual void Finish(int result);
    // Whether the practice mode has reached its end.
    virtual int IsPracticeOver();

    char mPad24[0xC];           // 0x24 layout unknown
    int mUnk30;                 // 0x30 in a two-player mini-game, the screen whose player won
    char mPad34[0x414];         // 0x34 layout unknown
};

// The screens of a game of baseball, and of the ballpark preview.
class cGameScreens : public cOverlayManager {
public:
    cGameScreens(cTPScene** scenes, int count);
};

// The screens of the home run showdown.
class cHomeRunShowdownScreens : public cOverlayManager {
public:
    cHomeRunShowdownScreens(cTPScene** scenes, int count);
};

// The screens of batting practice and of the batting minigame.
class cBattingScreens : public cOverlayManager {
public:
    cBattingScreens(cTPScene** scenes, int count);
};

// The screens of the pitching minigame.
class cPitchingMinigameScreens : public cOverlayManager {
public:
    cPitchingMinigameScreens(cTPScene** scenes, int count);

private:
    char mPad448[0xAB0];
};

extern cOverlayManager* lbl_80619D10;

inline bool cOverlayManager::Exists()
{
    return lbl_80619D10 != 0;
}

// Tells every screen of the frontend object whether it is shown.
extern "C" void fn_800AB9A8(cOverlayManager* screens, int shown);

// The two kinds of scene, by mode: give the scene its states, and start it over from the first one.
void AddPracticeStates(cTPScene* scene);
void ResetPracticeStates(cTPScene* scene);
void AddGameStates(cTPScene* scene);
void ResetGameStates(cTPScene* scene);

#endif
