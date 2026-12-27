#include "common/frontend/ingame/overlaymanager.h"

#include "common/script/scriptrecord.h"
#include "common/ai/general/emotionmixer.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/debug/debugpages.h"
#include "common/deleteandclear.h"
#include "common/frontend/ingame/feeventhandler.h"
#include "realcore/realmem.h"

// The one manager, while a game is on.
cOverlayManager* cOverlayManager::sManager = 0;

// The list starts empty.
cFEEventHandlerList::cFEEventHandlerList() : mCount(0), mScene(0) {
    for (int i = 0; i < MAX_HANDLERS; ++i)
        mHandlers[i] = 0;
}

// Adds a handler as long as there is room.
void cFEEventHandlerList::Add(cFEEventHandler* handler) {
    if (mCount < MAX_HANDLERS) {
        mHandlers[mCount] = handler;
        ++mCount;
    }
}

// Deletes a handler and closes the gap it leaves.
void cFEEventHandlerList::Delete(int index) {
    if (index < mCount && index >= 0) {
        delete mHandlers[index];
        for (int i = index; i < mCount - 1; ++i)
            mHandlers[i] = mHandlers[i + 1];
        mHandlers[mCount - 1] = 0;
        --mCount;
    }
}

// The handler in a place, 0 past the last one.
cFEEventHandler* cFEEventHandlerList::Get(int index) {
    if (index < mCount)
        return mHandlers[index];
    return 0;
}

// Makes a list of handlers for each scene. The modes fill them.
cOverlayManager::cOverlayManager(cTPScene** scenes, int count)
    : cAnimClient(0), mSceneCount(0), mFinished(0), mScreenOpen(0), mResult(0), mHandlers(0),
      mOverlay(0) {
    sManager = this;
    mSceneCount = count;
    mHandlers = new ((cMemHeap*)0x400) cFEEventHandlerList[count];
    for (int i = 0; i < count; ++i)
        mHandlers[i].mScene = scenes[i];
    ForgetEvent();
}

// Runs when the scene is deleted.
void cOverlayManager::Destroy() {
    DELETE_AND_CLEAR(sManager);
}

// The handlers go with their manager.
cOverlayManager::~cOverlayManager() {
    DeleteHandlers();
    if (mHandlers) {
        delete[] mHandlers;
        mHandlers = 0;
    }
}

// Every handler starts up.
void cOverlayManager::Init() {
    for (int scene = 0; scene < mSceneCount; ++scene) {
        for (int i = 0; i < GetHandlerCount(scene); ++i)
            GetHandler(scene, i)->Init();
    }
}

// A new game: nobody has won and no event waits.
void cOverlayManager::Reset() {
    mFinished = 0;
    mResult = 0;
    ForgetEvent();
    for (int scene = 0; scene < mSceneCount; ++scene) {
        for (int i = 0; i < GetHandlerCount(scene); ++i)
            GetHandler(scene, i)->Reset();
    }
}

// No handler of this build does anything here.
void cOverlayManager::OnScreensLoading() {
    for (int scene = 0; scene < mSceneCount; ++scene) {
        for (int i = 0; i < GetHandlerCount(scene); ++i)
            GetHandler(scene, i)->OnScreensLoading();
    }
}

// The manager as that of a game, or 0.
cOverlayManagerGame* cOverlayManager::AsGame() {
    if (IsGame())
        return (cOverlayManagerGame*)this;
    return 0;
}

// The manager as that of the batting minigame or of batting practice, or 0.
cOverlayManagerBMG* cOverlayManager::AsBMG() {
    if (IsBMG())
        return (cOverlayManagerBMG*)this;
    return 0;
}

// The manager as that of the pitching minigame, or 0.
cOverlayManagerPMG* cOverlayManager::AsPMG() {
    if (IsPMG())
        return (cOverlayManagerPMG*)this;
    return 0;
}

// The handlers look up the elements of the screen, and from now on they are updated.
void cOverlayManager::OnScreenOpened() {
    mScreenOpen = 1;
    for (int scene = 0; scene < mSceneCount; ++scene) {
        int count = GetHandlerCount(scene);
        for (int i = 0; i < count; ++i)
            GetHandler(scene, i)->OnScreenOpened();
    }
}

// The handlers let go of the screen.
void cOverlayManager::OnScreenClosed() {
    mScreenOpen = 0;
    for (int scene = 0; scene < mSceneCount; ++scene) {
        int count = GetHandlerCount(scene);
        for (int i = 0; i < count; ++i)
            GetHandler(scene, i)->OnScreenClosed();
    }
}

// Gives a scene one more handler.
void cOverlayManager::AddHandler(int scene, cFEEventHandler* handler) {
    mHandlers[scene].Add(handler);
}

// Deletes the handlers of all scenes.
void cOverlayManager::DeleteHandlers() {
    int sceneCount = mSceneCount;
    for (int scene = 0; scene < sceneCount; ++scene) {
        int count = GetHandlerCount(scene);
        for (int i = 0; i < count; ++i)
            mHandlers[scene].Delete(i);
    }
}

// One of a scene's handlers, 0 for a scene that is not there.
cFEEventHandler* cOverlayManager::GetHandler(int scene, int index) {
    if (scene < mSceneCount)
        return mHandlers[scene].Get(index);
    return 0;
}

// How many handlers a scene has.
int cOverlayManager::GetHandlerCount(int scene) {
    if (scene < mSceneCount)
        return mHandlers[scene].mCount;
    return 0;
}

// A demonstration does not end the game it plays: it goes on until the menus stop it.
void cOverlayManager::Finish(int result) {
    mFinished = 1;
    mResult = result;
    cBackend* backend = gGameStore->mGames[0];
    if (backend->mSettings->mIsDemo == 1)
        backend->ClearGameOver();
    else
        backend->mGameOver = 1;
}

// The first handler that deals with the event ends it. While the game is fast forwarded nothing is
// shown.
int cOverlayManager::OnEvent(cTPScene* scene, int event, void* payload, int value) {
    if (!gFastForward) {
        int sceneIndex = FindScene(scene);
        int count = GetHandlerCount(sceneIndex);
        for (int i = 0; i < count; ++i) {
            int result = GetHandler(sceneIndex, i)->OnEvent(event, (cGameEvent*)payload, value);
            if (result == FEHANDLER_DONE)
                return 1;
            if (result == FEHANDLER_NOT_READY)
                KeepEvent(scene, event, payload, value);
        }
    }
    return 0;
}

// The end of the game is the first handler's alone.
void cOverlayManager::Show(int view) {
    if (view == FEHANDLER_VIEW_GAME_OVER) {
        GetHandler(0, 0)->Show(FEHANDLER_VIEW_GAME_OVER);
    } else {
        for (int scene = 0; scene < mSceneCount; ++scene) {
            int count = GetHandlerCount(scene);
            for (int i = 0; i < count; ++i) {
                int result = GetHandler(scene, i)->Show(view);
                if (result == FEHANDLER_NOT_READY)
                    continue;
                if (result == FEHANDLER_DONE)
                    break;
            }
        }
    }
}

// Asks the handlers one by one until one of them has the part.
void cOverlayManager::ShowPart(int part, bool shown, void* data) {
    int count = GetHandlerCount(0);
    for (int i = 0; i < count; ++i) {
        int result = GetHandler(0, i)->ShowPart(part, shown, data);
        if (result == FEHANDLER_NOT_READY)
            continue;
        if (result == FEHANDLER_DONE)
            break;
    }
}

// Copies the event, because what it points to is gone by the next frame.
void cOverlayManager::KeepEvent(cTPScene* scene, int event, const void* payload, int value) {
    if (payload) {
        int size = GetPayloadSize(event);
        MEM_copy(mKeptPayload, payload, size);
    } else {
        MEM_fill(mKeptPayload, 0, sizeof(mKeptPayload));
    }
    mKeptEvent = event;
    mKeptValue = value;
    mKeptScene = scene;
}

// How many bytes an event's payload has. Only the events that a handler may put off are listed.
int cOverlayManager::GetPayloadSize(int event) {
    switch (event) {
    case BALLEVENT_OVER_WALL:
        return sizeof(cOverWallEvent);
    case TEAMEVENT_PLAYER_SUBSTITUTION:
        return sizeof(cPlayerSubstitutionEvent);
    case BALLEVENT_BALL:
        return sizeof(cBallEvent);
    case BALLEVENT_STRIKEOUT:
        return sizeof(cStrikeoutEvent);
    case TEAMEVENT_ROSTER_INVALID:
        return sizeof(cRosterInvalidEvent);
    case UMPIREEVENT_WALK:
        return sizeof(cWalkEvent);
    case BALLEVENT_PITCH_RADAR:
        return sizeof(cPitchRadarEvent);
    case TEAMEVENT_PLAYER_DOUBLESWITCH:
        return sizeof(cDoubleSwitchEvent);
    case UMPIREEVENT_RUNNEROUT:
        return sizeof(cRunnerOutEvent);
    default:
        return 0;
    }
}

// The scene in a place, 0 for one that is not there.
cTPScene* cOverlayManager::GetScene(int index) {
    if (index < mSceneCount)
        return mHandlers[index].mScene;
    return 0;
}

// The place of a scene; the first one when it is not among them.
int cOverlayManager::FindScene(cTPScene* scene) {
    for (int i = 0; i < mSceneCount; ++i) {
        if (scene == mHandlers[i].mScene)
            return i;
    }
    return 0;
}

// Runs once a frame. Nothing happens until the screen is up.
void cOverlayManager::UpdateFrame() {
    if (mScreenOpen) {
        if (HasKeptEvent()) {
            if (OnEvent(mKeptScene, mKeptEvent, mKeptPayload, mKeptValue))
                ForgetEvent();
        }
        for (int scene = 0; scene < mSceneCount; ++scene) {
            int count = GetHandlerCount(scene);
            for (int i = 0; i < count; ++i)
                GetHandler(scene, i)->Update();
        }
    }
}

// No event waits.
void cOverlayManager::ForgetEvent() {
    mKeptEvent = NO_EVENT;
    mKeptValue = 0;
    mKeptScene = 0;
    MEM_fill(mKeptPayload, 0, sizeof(mKeptPayload));
}

// The score of the player who bats in a scene of the home run showdown.
cShowdownScore* cOverlayManager::GetShowdownScore(cTPScene* scene) {
    return GetShowdownScore(FindScene(scene));
}

// The same by the scene's place.
cShowdownScore* cOverlayManager::GetShowdownScore(int scene) {
    int count = GetHandlerCount(scene);
    for (int i = 0; i < count; ++i) {
        void* score = GetHandler(scene, i)->GetInterface(FEHANDLER_SHOWDOWN_SCORE);
        if (score)
            return (cShowdownScore*)score;
    }
    return 0;
}

// Where a scene shows the pitch that is chosen.
cFEPitchDisplay* cOverlayManager::GetPitchDisplay(cTPScene* scene) {
    return GetPitchDisplay(FindScene(scene));
}

// The same by the scene's place.
cFEPitchDisplay* cOverlayManager::GetPitchDisplay(int scene) {
    int count = GetHandlerCount(scene);
    for (int i = 0; i < count; ++i) {
        void* display = GetHandler(scene, i)->GetInterface(FEHANDLER_PITCH_DISPLAY);
        if (display)
            return (cFEPitchDisplay*)display;
    }
    return 0;
}

// The points of the batter in a scene of the batting minigame.
cBattingScores* cOverlayManager::GetBattingScores(cTPScene* scene) {
    return GetBattingScores(FindScene(scene));
}

// The same by the scene's place.
cBattingScores* cOverlayManager::GetBattingScores(int scene) {
    int count = GetHandlerCount(scene);
    for (int i = 0; i < count; ++i) {
        void* scores = GetHandler(scene, i)->GetInterface(FEHANDLER_BATTING_SCORE);
        if (scores)
            return (cBattingScores*)scores;
    }
    return 0;
}
