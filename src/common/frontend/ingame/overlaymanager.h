// overlaymanager.h: the screens over a game. The object that holds them is told what happens in
// the scenes and hands it to the event handlers of the mode that is played. EA's name is known
// from one of the modes, overlaymanagerpmg.cpp; the other names are ours (evidence.tsv).
#ifndef OVERLAYMANAGER_H
#define OVERLAYMANAGER_H

#include "common/ai/general/gameevent.h"
#include "common/animation/animactor.h"

class cOverlayManagerBMG;
class cOverlayManagerGame;
class cOverlayManagerPMG;
class cFEEventHandler;
class cFEEventHandlerGame;
class cFEPitchDisplay;
class cTPScene;
class cBattingScores;
class cShowdownScore;

// The things a script can show over the game, in the order of EA's list of their names.
enum eOverlay {
    OVERLAY_NONE,
    OVERLAY_BATTER_INTRO,
    OVERLAY_STARTING_PITCHER,
    OVERLAY_RELIEF_PITCHER,
    OVERLAY_HOME_BULLPEN,
    OVERLAY_AWAY_BULLPEN,
    OVERLAY_ON_DECK_BATTER,
    OVERLAY_GAME_STATUS,
    OVERLAY_TEAMS_MATCHUP,
    OVERLAY_STANDINGS,
    OVERLAY_AWAY_BATTING_LINEUP,
    OVERLAY_HOME_BATTING_LINEUP,
    OVERLAY_DEFENSIVE_ALIGNMENT_INTRO,
    OVERLAY_DUE_UP,
    OVERLAY_AUTO_REPLAY_ENTER,
    OVERLAY_AUTO_REPLAY_EXIT,
    OVERLAY_CHARGE_MOUND,
    OVERLAY_TOGGLE_MANAGER_ARGUMENT_METER,
    OVERLAY_MOUND_VISIT_POSITIVE,
    OVERLAY_MOUND_VISIT_NO_EFFECT,
    OVERLAY_MOUND_VISIT_NEGATIVE,
    NUM_OVERLAYS
};

// The event handlers of one scene. There is room for one.
class cFEEventHandlerList {
public:
    cFEEventHandlerList();

    void Add(cFEEventHandler* handler);
    void Delete(int index);
    cFEEventHandler* Get(int index);

    enum { MAX_HANDLERS = 1 };

    cFEEventHandler* mHandlers[MAX_HANDLERS]; // 0x0
    int mCount;                               // 0x4
    cTPScene* mScene;                         // 0x8
};

class cOverlayManager : public cAnimClient {
public:
    // Stands for no event where a game event's code is kept.
    enum { NO_EVENT = 0xC7 };

    cOverlayManager(cTPScene** scenes, int count);
    // Whether a game or a practice has made its overlays.
    static bool Exists();
    // Deletes the one manager.
    static void Destroy();
    virtual ~cOverlayManager();
    virtual void UpdateFrame();

    // Which mode's overlays they are.
    virtual int IsGame() { return 0; }
    virtual int IsHRD() { return 0; }
    virtual int IsBMG() { return 0; }
    virtual int IsPMG() { return 0; }

    // Does nothing: the work of a frame is in UpdateFrame.
    virtual void Update() {}
    // Runs once, when the scenes are made.
    virtual void Init();
    // Runs before each game.
    virtual void Reset();
    // Shows an eOverlay.
    virtual void ShowOverlay(int overlay) { mOverlay = overlay; }
    // The last eOverlay that was shown.
    int GetOverlay() const { return mOverlay; }
    // Records how the game or practice ended and marks it finished.
    virtual void Finish(int result);
    // Whether the practice mode has reached its end.
    virtual int IsFinished() { return mFinished; }

    // Whether the player of this scene won a two-player mini-game.
    bool IsWinner(cTPScene* scene) { return GetResult() == FindScene(scene); }
    // What Finish was told.
    int GetResult() { return mResult; }
    // Whether the screen over the game is up.
    int IsScreenOpen() const { return mScreenOpen; }

    // The front end loads the screens of a game.
    void OnScreensLoading();
    // The screen over the game has come up, or goes away.
    void OnScreenOpened();
    void OnScreenClosed();

    // The overlays as those of one mode, or 0 when they are another's.
    cOverlayManagerGame* AsGame();
    cOverlayManagerBMG* AsBMG();
    cOverlayManagerPMG* AsPMG();

    // Tells the handlers of a scene about an event. Returns 1 once one of them has dealt with it.
    int OnEvent(cTPScene* scene, int event, void* payload, int value);
    // Shows one of eFEHandlerView in every scene.
    void Show(int view);
    // Shows or hides one part of the first scene's screen.
    void ShowPart(int part, bool shown, void* data);

    // What the handlers of a scene keep, or 0 when none of them does.
    cShowdownScore* GetShowdownScore(cTPScene* scene);
    cShowdownScore* GetShowdownScore(int scene);
    cFEPitchDisplay* GetPitchDisplay(cTPScene* scene);
    cFEPitchDisplay* GetPitchDisplay(int scene);
    cBattingScores* GetBattingScores(cTPScene* scene);
    cBattingScores* GetBattingScores(int scene);

    static cOverlayManager* sManager;

protected:
    void AddHandler(int scene, cFEEventHandler* handler);
    void DeleteHandlers();
    cFEEventHandler* GetHandler(int scene, int index);
    int GetHandlerCount(int scene);
    cTPScene* GetScene(int index);
    int FindScene(cTPScene* scene);

    // An event that comes before the screen is up is kept, and handed out again every frame until
    // a handler takes it.
    void KeepEvent(cTPScene* scene, int event, const void* payload, int value);
    void ForgetEvent();
    // Whether an event waits.
    bool HasKeptEvent() const { return mKeptEvent != NO_EVENT; }
    int GetPayloadSize(int event);

    int mSceneCount;                // 0x24
    int mFinished;                  // 0x28
    int mScreenOpen;                // 0x2C
    int mResult;                    // 0x30 in a two-player mini-game, the screen whose player won
    int mKeptEvent;                 // 0x34 NO_EVENT for none
    int mKeptValue;                 // 0x38
    cTPScene* mKeptScene;           // 0x3C
    char mKeptPayload[0x400];       // 0x40
    cFEEventHandlerList* mHandlers; // 0x440 one list for each scene
    int mOverlay;                   // 0x444 the last eOverlay a script asked for
};

// The screens of a game of baseball, and of the ballpark preview.
class cOverlayManagerGame : public cOverlayManager {
public:
    cOverlayManagerGame(cTPScene** scenes, int count);
    virtual ~cOverlayManagerGame() {}
    virtual int IsGame() { return 1; }
    virtual void ShowOverlay(int overlay);

    // Shows or hides the batter's last pitches.
    void SetPitchHistoryShown(int unused, bool shown);
    // Whether replays are shown in the small view, and where on the screen that is.
    void SetReplayViewShown(bool shown);
    void GetReplayView(float* left, float* top, float* right, float* bottom);
    int IsScreenOpen();
    void OnReplayStarted();
    int HidesPlayInsets();

private:
    cFEEventHandlerGame* GetGameHandler();
};

// The screens of the home run showdown.
class cOverlayManagerHRD : public cOverlayManager {
public:
    cOverlayManagerHRD(cTPScene** scenes, int count);
    virtual ~cOverlayManagerHRD() {}
    virtual int IsHRD() { return 1; }
};

inline bool cOverlayManager::Exists()
{
    return sManager != 0;
}

#endif
