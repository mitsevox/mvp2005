// feeventhandlergame.h: the events of a game of baseball. The names are ours (evidence.tsv), after
// EA's feeventhandlerbmg2.cpp.
#ifndef FEEVENTHANDLERGAME_H
#define FEEVENTHANDLERGAME_H

#include "common/frontend/ingame/feeventhandler.h"
#include "common/frontend/ingame/fepitchdisplay.h"

class cFEElement;
class cFEIngamePlayerGroup;

class cFEEventHandlerGame : public cFEEventHandler, public cFEPitchDisplay {
public:
    cFEEventHandlerGame(int index, cTPScene* scene) : cFEEventHandler(index, scene)
    {
        Reset();
        OnScreenClosed();
    }
    virtual ~cFEEventHandlerGame() {}

    virtual void* GetInterface(int id);
    virtual int IsGame() { return 1; }
    virtual void Reset();
    virtual void Update() {}
    virtual void OnScreenOpened();
    virtual void OnScreenClosed();
    virtual int OnEvent(int event, cGameEvent* payload, int value);
    virtual int Show(int view);
    virtual int ShowPart(int part, bool shown, void* data);

    virtual void Unk10() {}
    virtual void SetPitchTypesShown(bool shown);
    virtual void SetPitcherMeterShown(bool shown);
    virtual void ShowPitchTiming(int early, int late);
    virtual void SetPitchColors(int unused, int unused2, const cFloatColor* outer,
                                const cFloatColor* inner);

    // Shows or hides the batter's last pitches.
    void SetPitchHistoryShown(bool shown);
    // Whether replays are shown in the small view, and where on the screen that is.
    void SetReplayViewShown(bool shown);
    void GetReplayView(float* left, float* top, float* right, float* bottom);
    void OnReplayStarted();
    int Unk800B08B0();

    bool IsScreenOpen() const { return mScreen != 0; }

private:
    // Shows one of the messages about a play. Those with a team name it: a side or an eTeamRole.
    void ShowMessage(int message, int team);
    void HideMessage();
    void PlaceElement(cFEElement* element, const COORD2* point);

    cFEIngamePlayerGroup* mScreen; // 0x10 the screen over the game while it is up
    int mPitchInfoEnd;             // 0x14 the frame at which the pitch's name and speed go
    int mPitchInfoFade;            // 0x18 how many frames they take to come
    int mPitchInfoStart;           // 0x1C
    int mPitchInfoShown;           // 0x20
    int mOuts;                     // 0x24 how many this play has made
};

#endif
