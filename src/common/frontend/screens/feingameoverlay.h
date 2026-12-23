// feingameoverlay.h: INGAMEOVERLAY, the screen over a game of baseball. In progress: the
// members that the game's event handler reads. The names are ours (evidence.tsv).
#ifndef FEINGAMEOVERLAY_H
#define FEINGAMEOVERLAY_H

#include "common/frontend/fescreen.h"

class cGameEvent;
class cTPScene;

// Which side of the picture the parts beside the batter are laid out for, so that the batter does
// not stand in front of the score.
extern int gBattingHudLeftHanded;

// The messages about a play. Home runs, the triple play and the strikeout show in the large box,
// with the name and logo of a team. The ground rule double has a box of its own, and the others
// share the small one.
enum eFEGameMessage {
    FE_MESSAGE_STOLEN_BASE = 1,
    FE_MESSAGE_HOME_RUN = 2,
    FE_MESSAGE_GRAND_SLAM = 3,
    FE_MESSAGE_GROUND_RULE_DOUBLE = 4,
    FE_MESSAGE_DOUBLE_PLAY = 5,
    FE_MESSAGE_TRIPLE_PLAY = 6,
    FE_MESSAGE_FOUL = 7,
    FE_MESSAGE_STRIKEOUT = 10,
    FE_MESSAGE_WALK = 11,
    FE_MESSAGE_HIT_BY_PITCH = 12,
    FE_MESSAGE_INFIELD_FLY = 13,
    FE_MESSAGE_OUT = 14
};

class cFEIngameOverlay : public cFEMenuScreen {
public:
    cFEIngameOverlay(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    // The pitches the pitcher can throw, while they are picked from.
    virtual void Unk2A0();
    virtual void SetPitchTypesShown(cTPScene* scene, bool shown);
    // The batter's last pitches.
    virtual void SetPitchHistoryShown(cTPScene* scene, bool shown);
    // The meter of a throw to the plate, and how well it was timed.
    virtual void SetPitcherMeterShown(cTPScene* scene, bool shown);
    virtual void ShowPitchTiming(cTPScene* scene, int early, int late);
    // The frame around the small view, the hole in it, and the start of a replay there.
    virtual void SetReplayViewShown(bool shown);
    virtual void GetReplayView(float* left, float* top, float* right, float* bottom);
    virtual void OnReplayStarted();

    // Shows a change of players, or goes on to the screen that an event leads to.
    void OnEvent(int event, cGameEvent* payload);
    // Writes the score, the inning and the count.
    void UpdateGameStatus();
    // Shows one of eFEGameMessage for two seconds. The team is a side or an eTeamRole.
    void ShowMessage(int message, int team);
    // Takes the message away.
    void HideMessage();
    // Shows or hides the box with the score.
    void SetGameStatusShown(bool shown);
    // Shows or hides the buttons for a batter who charges the mound.
    void SetChargeMoundShown(bool shown);
    // Shows or hides the meter of a manager's argument with the umpire.
    void SetArgumentMeterShown(bool shown);
    // Shows that meter when it is hidden, and hides it when it shows.
    void ToggleArgumentMeter();
    // The batter's name next to the plate, once for each batter.
    void SetBatterNameShown(bool shown, cTPScene* scene);

    // Whether one of the two message boxes shows.
    bool IsMessageShown() const
    {
        bool shown = false;
        if (mLargeMessageShown || mSmallMessageShown)
            shown = true;
        return shown;
    }
    cFEGroup* GetNextFielder() const { return mNextFielder; }
    cFEGroup* GetRelay() const { return mRelay; }

    char mPad134[0x74];         // 0x134 layout unknown
    cFEElement* mSmallView;     // 0x1A8 "PIP"
    char mPad1AC[0x20];         // 0x1AC layout unknown
    cFEGroup* mThrowMeter;      // 0x1CC "THROWMETER"
    cFEGroup* mCutoffThrow;     // 0x1D0 "CUTOFFTHROW"
    char mPad1D4[0x70];         // 0x1D4 layout unknown
    cFEGroup* mNextFielder;     // 0x244 "NEXTFIELDER"
    cFEGroup* mRelay;           // 0x248 "RELAY"
    char mPad24C[0x10];         // 0x24C layout unknown
    int mLargeMessageShown;     // 0x25C
    int mSmallMessageShown;     // 0x260
    char mPad264[0xC];          // 0x264 layout unknown
};

#endif
