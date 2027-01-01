// feingameoverlay.h: INGAMEOVERLAY, the screen over a game of baseball. The factory (0x800BCF98)
// builds cFEIngameOverlay for that name; the other names are ours (evidence.tsv).
#ifndef FEINGAMEOVERLAY_H
#define FEINGAMEOVERLAY_H

#include "common/frontend/fescreen.h"
#include "gc/exception/floatcolor.h"

class cDoubleSwitchEvent;
class cFEPopup;
class cFEShape;
class cFEShapeList;
class cFEText;
class cFETextButton;
class cFETextList;
class cGameEvent;
class cPlayerSubstitutionEvent;
class cTPScene;

// Which side of the picture the parts beside the batter are laid out for, so that the batter does
// not stand in front of the score.
extern int gBattingHudLeftHanded;

// Whether the quick menu is up. The play waits for it.
extern bool gIsQuickMenuUp;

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
    FE_MESSAGE_UNUSED_8 = 8, // these two would show in the small box
    FE_MESSAGE_UNUSED_9 = 9,
    FE_MESSAGE_STRIKEOUT = 10,
    FE_MESSAGE_WALK = 11,
    FE_MESSAGE_HIT_BY_PITCH = 12,
    FE_MESSAGE_INFIELD_FLY = 13,
    FE_MESSAGE_OUT = 14,
    NUM_FE_MESSAGES
};

// What the players see over the play: the score with the count, the pitches to pick from with what
// each is worth, the meter of the throw, the last pitches the batter has seen, and messages about
// what happened. Most of it is on a second screen, which there is once for each side of the plate.
class cFEIngameOverlay : public cFEMenuScreen {
public:
    cFEIngameOverlay(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEIngameOverlay();

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void Update();
    virtual bool OnButton4(int pad);
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);

    // Does nothing.
    virtual void UnusedOverlayHook1();
    // The pitches the pitcher can throw, while they are picked from.
    virtual void SetPitchTypesShown(cTPScene* scene, bool shown);
    // The batter's last pitches.
    virtual void SetPitchHistoryShown(cTPScene* scene, bool shown);
    // The meter of a throw to the plate, and how well it was timed.
    virtual void SetPitcherMeterShown(cTPScene* scene, int shown);
    virtual void ShowPitchTiming(cTPScene* scene, int early, int late);
    // The frame around the small view, the hole in it, and the start of a replay there.
    virtual void SetReplayViewShown(bool shown);
    virtual void GetReplayView(float* left, float* top, float* right, float* bottom);
    virtual void OnReplayStarted();
    // Does nothing.
    virtual void UnusedOverlayHook2() {}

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
    cFEShape* GetNextFielder() const { return mNextFielder; }
    cFEShape* GetRelay() const { return mRelay; }

private:
    // The places a pitch can have on the screen: the four sides of a diamond, as the buttons of the
    // controller are, and the shoulder button.
    enum ePitchPlace {
        PITCH_PLACE_BOTTOM,
        PITCH_PLACE_RIGHT,
        PITCH_PLACE_LEFT,
        PITCH_PLACE_TOP,
        PITCH_PLACE_SHOULDER,
        NUM_PITCH_PLACES
    };

    // What a player can be so good at that an icon says so.
    enum eAttribute {
        ATTRIBUTE_SPEED,
        ATTRIBUTE_FIELDING,
        ATTRIBUTE_POWER,
        ATTRIBUTE_THROWING,
        NUM_ATTRIBUTES
    };

    // The box with the score is there twice: one leaves room for the views of the runners.
    enum { STATUS_WITH_RUNNERS, STATUS_NO_RUNNERS, NUM_STATUS_BOXES };

    // The table of the last pitches has so many rows.
    enum { MAX_SHOWN_PITCHES = 8 };

    // The result of a plate appearance that is not over, after those of PlayResult.
    enum { RESULT_AT_BAT = 18 };

    // The list with the names of the results has so many entries.
    enum { NUM_RESULT_TEXTS = 18 };

    void ShowFielderAttributes();
    bool ShowAttribute(int attribute, cFEShapeList* icon, float rating);
    void ShowSubstitution(cPlayerSubstitutionEvent* event);
    void ShowDoubleSwitch(cDoubleSwitchEvent* event);
    static bool MayLeaveChange();
    static void OnChangeSeen(int choice, cFEMenuScreen* owner);
    cFEGroup* GetPitchGroup(int place);
    cFEShapeList* GetPitchName(int place);
    cFEShape* GetPitchBar(int place);
    static cFloatColor GetResultColor(int result);
    void ShowPitchTypeNames(cTPScene* scene);
    cFEScreenAnim* FindPitchesAnim(bool newBatter);

public:
    // The parts that are on the second screen.
    struct cParts {
        cFEElement* mPitches;        // 0x00 group
        cFEElement* mPitchesAtLeft;  // 0x04 group, only for where the pitches go
        cFEElement* mPitchesAtRight; // 0x08 group, the same for the other camera
        cFEElement* mPitchDiamond;   // 0x0C shape list, a picture for each number of pitches
        cFEElement* mBottom;         // 0x10 group, one for each pitch
        cFEElement* mRight;          // 0x14 group
        cFEElement* mLeft;           // 0x18 group
        cFEElement* mTop;            // 0x1C group
        cFEElement* mShoulder;       // 0x20 group
        cFEElement* mLeftShoulder;   // 0x24 group, there only with runners on base
        cFEElement* mBottomName;     // 0x28 shape list
        cFEElement* mRightName;      // 0x2C shape list
        cFEElement* mLeftName;       // 0x30 shape list
        cFEElement* mTopName;        // 0x34 shape list
        cFEElement* mShoulderName;   // 0x38 shape list
        cFEElement* mBottomBar;      // 0x3C shape
        cFEElement* mRightBar;       // 0x40 shape
        cFEElement* mLeftBar;        // 0x44 shape
        cFEElement* mTopBar;         // 0x48 shape
        cFEElement* mShoulderBar;    // 0x4C shape
        cFEElement* mStamina;        // 0x50 text, percent
        cFEElement* mStatus;         // 0x54 group, the two boxes with the score
        cFEElement* mStatusRunners;  // 0x58 group, the one for when runners are on base
        cFEElement* mStatusNoRunners; // 0x5C group
        cFEElement* mSmallView;      // 0x60 group
        cFEElement* mPitchHistory;   // 0x64 group
        cFEElement* mAtBatNumber;    // 0x68 text
        cFEElement* mAtBatResult;    // 0x6C text list
        cFEElement* mStrikeColor;    // 0x70 shape, for the colors of the pitches
        cFEElement* mBallColor;      // 0x74 shape
        cFEElement* mContactColor;   // 0x78 shape
        cFEElement* mReplayView;     // 0x7C group
        cFEElement* mBatterName;     // 0x80 group
    };

    cFEPopup* mPopup;          // 0x134 tells of a change of players
    int mSelectsControllers;   // 0x138 a pad that plays no side has asked for the menu
    int mEvent;                // 0x13C the event that leads to the next screen, or NO_EVENT
    float mPitchBarWidth;      // 0x140 of the full bar
    float mArgumentBarWidth;   // 0x144 of the full bar
    cParts mParts;             // 0x148
    cFEGroup* mThrowMeter;     // 0x1CC "THROWMETER"
    cFEGroup* mCutoffThrow;    // 0x1D0 "CUTOFFTHROW"
    cFEGroup* mMeterLeft;      // 0x1D4 the meter of the throw to the plate, on either side of the
    cFEGroup* mMeterRight;     // 0x1D8 pitcher
    cFEScreen* mHud;           // 0x1DC what the parts are on
    cFEGroup* mChargeMound;    // 0x1E0
    cFEGroup* mArgumentMeter;  // 0x1E4
    // The parts of the two boxes with the score.
    cFEGroup* mInning[NUM_STATUS_BOXES];        // 0x1E8
    cFEShapeList* mHalfInning[NUM_STATUS_BOXES]; // 0x1F0
    cFEGroup* mCount[NUM_STATUS_BOXES];         // 0x1F8
    cFEGroup* mOuts[NUM_STATUS_BOXES];          // 0x200
    cFEGroup* mScore[NUM_STATUS_BOXES];         // 0x208
    cFETextList* mAwayName[NUM_STATUS_BOXES];   // 0x210
    cFETextList* mHomeName[NUM_STATUS_BOXES];   // 0x218
    cFEShapeList* mAwayLogo[NUM_STATUS_BOXES];  // 0x220
    cFEShapeList* mHomeLogo[NUM_STATUS_BOXES];  // 0x228
    cFETextButton* mHitDistance;                // 0x230
    cFEShape* mPressStart;                      // 0x234 only in a demonstration
    cFEGroup* mFielderGroup;                    // 0x238 whoever fields the ball, over that player
    cFEText* mFielderName;                      // 0x23C
    cFEText* mFielderShadow;                    // 0x240 the name again
    cFEShape* mNextFielder;                     // 0x244 "NEXTFIELDER"
    cFEShape* mRelay;                           // 0x248 "RELAY"
    cFEShapeList* mFielderIcons[NUM_ATTRIBUTES]; // 0x24C
    int mLargeMessageShown;                     // 0x25C
    int mSmallMessageShown;                     // 0x260
    int mMessageEnd;                            // 0x264 the frame in which the message goes away
    int mLastPitchesBatter;                     // 0x268 the roster id of the batter that the
                                                //       pitches were shown for
    int mLastNamedBatter;                       // 0x26C the same for the batter's name

    static const int sMessageTexts[NUM_FE_MESSAGES];
};

#endif
