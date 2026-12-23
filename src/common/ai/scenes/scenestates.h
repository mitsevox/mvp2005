// scenestates.h: the steps a scene goes through while a game or a practice mode is played. Each
// step is a state of the scene's registry (cStateRegistry): it is told when it becomes current, on
// every update, and when it is left. This header's name is ours: the binary does not name it.
#ifndef SCENESTATES_H
#define SCENESTATES_H

#include "common/animation/animactor.h"
#include "common/frontend/ingame/overlaymanager.h"
#include "common/stateregistry.h"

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

// The two kinds of scene, by mode: give the scene its states, and start it over from the first one.
void AddPracticeStates(cTPScene* scene);
void ResetPracticeStates(cTPScene* scene);
void AddGameStates(cTPScene* scene);
void ResetGameStates(cTPScene* scene);

#endif
