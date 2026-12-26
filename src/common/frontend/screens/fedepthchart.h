// fedepthchart.h: DEPTHCHART, one of the menu screens. The factory (0x800BCF98) builds
// cFEDepthchart for that name.
#ifndef FEDEPTHCHART_H
#define FEDEPTHCHART_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPlayerInfoBar;

// The depth chart of a team: who plays each position first, second and third. From a position it
// goes on to all of its players and from one of them to what can be done with that player.
class cFEDepthchart : public cFEMenuScreen {
public:
    // The positions as they lie on the picture of the field, row by row.
    enum ePlace {
        PLACE_LEFT_FIELD,
        PLACE_CENTER_FIELD,
        PLACE_RIGHT_FIELD,
        PLACE_SHORTSTOP,
        PLACE_SECOND_BASE,
        PLACE_THIRD_BASE,
        PLACE_STARTER,
        PLACE_FIRST_BASE,
        PLACE_CATCHER,
        PLACE_RELIEVER,
        NUM_PLACES
    };

    // What the user is choosing.
    enum eState { STATE_POSITIONS = -1, STATE_PLAYERS, STATE_OPTIONS };

    // The rows of the options for a player that can be taken away. The names of the buttons are in
    // the layout.
    enum eOption {
        OPTION_TRADE_1, // off after the trade deadline
        OPTION_TRADE_2,
        OPTION_MOVE_1, // these two only while roster moves are allowed
        OPTION_MOVE_2
    };

    enum eStep {
        STEP_UPDATE, // fills the list of players again
        STEP_ON,
        STEP_BACK
    };

    cFEDepthchart(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual void OnTopBarChange(int value, int value2);
    virtual bool OnClick(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    void SelectPosition(int position);
    void SetTeam(int team);
    void UpdatePositions();
    void DoStep(int step, bool playSound);
    void ShowPlayers(cFEGridGroup* grid, int place, int count, bool isPosition);
    int GetPositionOfRow(int row);

private:
    static const int sPlacesAbove[NUM_PLACES];
    static const int sPlacesBelow[NUM_PLACES];
    static const int sPlaceTitles[NUM_PLACES];

    unsigned int mTeam;            // 0x134
    int mPositionMeterWidth;       // 0x138 the meter of a rating when it is full, beside a position
    int mPlayerMeterWidth;         // 0x13C and in the list of players
    int mPosition;                 // 0x140 the selected ePlace
    int mLitPosition;              // 0x144 the one that is lit
    cFEGroup* mGroups[NUM_PLACES]; // 0x148
    cFEGridGroup* mGrids[NUM_PLACES]; // 0x170 the best players of each position
    int mIsEmpty[NUM_PLACES];         // 0x198 whether nobody plays there
    cFEGroup* mLeftOverlay;           // 0x1C0 the players and the options
    cFEPlayerInfoBar* mPlayerInfoBar; // 0x1C4
    cFEElement* mBackArt;             // 0x1C8 the art behind the list of players
    int mState;                       // 0x1CC an eState
    bool mIsFromEmail;                // 0x1D0 an email opened the screen
};

#endif
