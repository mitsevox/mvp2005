// feeventhandler.h: what the overlays over a game do with the game's events. Each kind of game has
// a handler of its own. EA's name is known from one of them, feeventhandlerbmg2.cpp; the class and
// the other names are ours (evidence.tsv).
#ifndef FEEVENTHANDLER_H
#define FEEVENTHANDLER_H

#include "common/ai/general/gameevent.h"

class cFEEventHandlerBMG2;
class cFEEventHandlerGame;
class cFEEventHandlerPMG;
class cTPScene;

// What a handler did with an event, or with something it was asked to show.
enum eFEHandlerResult {
    FEHANDLER_DONE,
    FEHANDLER_NOT_MINE,
    FEHANDLER_NOT_READY // its screen is not up yet: ask again later
};

// The other things that a handler can be, for GetInterface.
enum eFEHandlerInterface {
    FEHANDLER_EVENT_HANDLER,
    FEHANDLER_PITCH_DISPLAY,
    FEHANDLER_SHOWDOWN_SCORE,
    FEHANDLER_BATTING_SCORE
};

// What the scene asks the overlays to show.
enum eFEHandlerView {
    FEHANDLER_VIEW_RESULT,
    FEHANDLER_VIEW_GAME_OVER,
    FEHANDLER_VIEW_GAME_STATUS, // the score, unless something else has the player's attention
    FEHANDLER_VIEW_NO_FIELDERS, // the marks that tell the fielders apart go away
    FEHANDLER_VIEW_SCRIPT       // a script is about to play
};

// The parts of the screen that ShowPart knows.
enum eFEHandlerPart {
    FEHANDLER_PART_NEXT_FIELDER, // the mark over the fielder a button changes to
    FEHANDLER_PART_RELAY,
    FEHANDLER_PART_CUTOFF_THROW,
    FEHANDLER_PART_THROW_METER,
    FEHANDLER_PART_SMALL_VIEW,
    FEHANDLER_PART_CHARGE_MOUND, // the buttons for a batter who charges the mound
    FEHANDLER_PART_ARGUMENT      // the meter of a manager's argument with the umpire
};

class cFEEventHandler {
public:
    cFEEventHandler(int index, cTPScene* scene);
    virtual ~cFEEventHandler() {}

    // The handler as one of the other things it is, or 0 when it is not that.
    virtual void* GetInterface(int id);

    // Which mode's events it deals with.
    virtual int IsGame() { return 0; }
    virtual int IsHRD() { return 0; }
    virtual int IsPMG() { return 0; }
    virtual int IsBMG2() { return 0; }

    // Runs once, when the scene is made.
    virtual void Init() {}
    // Runs before each game.
    virtual void Reset() = 0;
    // Runs once a frame.
    virtual void Update() {}
    // The front end loads the screens of a game.
    virtual void OnScreensLoading() {}
    // The screen over the game has come up.
    virtual void OnScreenOpened() {}
    // The screen goes away.
    virtual void OnScreenClosed() {}

    // An event of the scene. Returns an eFEHandlerResult, as the next two do.
    virtual int OnEvent(int event, cGameEvent* payload, int value) = 0;
    // Shows one of eFEHandlerView.
    virtual int Show(int view) = 0;
    // Shows or hides one part of the screen.
    virtual int ShowPart(int part, bool shown, void* data) { return FEHANDLER_NOT_MINE; }

    // The handler as what it is, or 0 when it is another kind.
    cFEEventHandlerGame* AsGame();
    cFEEventHandlerPMG* AsPMG();
    cFEEventHandlerBMG2* AsBMG2();

protected:
    int mIndex;       // 0x0 which of the scenes it belongs to
    cTPScene* mScene; // 0x4
};

#endif
