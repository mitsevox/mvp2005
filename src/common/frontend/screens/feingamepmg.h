// feingamepmg.h: INGAMEPMG, the screen over the pitching minigame. The factory (0x800BCF98) builds
// cFEIngamePMG for that name; the other names are ours (evidence.tsv).
#ifndef FEINGAMEPMG_H
#define FEINGAMEPMG_H

#include "common/frontend/screens/feminigamehud.h"

class cFEShape;
class cFEShapeList;
class cFEText;
class cTPScene;

// What the pitcher sees: the pitches to pick from with what each is worth against this batter, the
// meter of the throw beside the pitcher, and the points. The rest depends on the kind of round: the
// pitches that are left, or the time with the next goal. That part is on a screen of its own.
class cFEIngamePMG : public cFEMiniGameHud {
public:
    cFEIngamePMG(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEIngamePMG() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void Update();
    virtual void OnGameOver();
    virtual void GoToRoundSummary();
    virtual void GoToGameSummary();
    virtual void OnLeave();

    // The pitches to pick from, and the meter of the throw.
    virtual void SetPitchTypesShown(cTPScene* scene, bool shown);
    virtual void SetPitcherMeterShown(cTPScene* scene, bool shown);
    // Whether the pitcher let go of the ball too early, too late or just right.
    virtual void ShowPitchTiming(cTPScene* scene, int early, int late);

    // The points of a pitch fly in, large or small.
    void ShowPitchPoints(int points, int large);
    // The player paid for new colors.
    void ShowPenalty();
    // The seconds a goal adds.
    void ShowBonusSeconds(int seconds);
    // The points of the round, with what it asks for.
    void ShowPoints(int points, int goal);
    // How many of the ten pitches are left.
    void ShowPitchesLeft(int pitches);
    // The time left in a round against the clock.
    void ShowTimeLeft(float seconds);
    // The next goal against the clock, and how far up the bar it is, from 0 to 1.
    void ShowGoal(float place, int points);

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

    void ShowRound();
    void HideMessages();
    void SetTimeShown(bool shown);
    void SetPitchesLeftShown(bool shown);
    void ShowGameSummary();
    cFEGroup* GetPitchGroup(int place);
    cFEShapeList* GetPitchName(int place);
    cFEShape* GetPitchBar(int place);
    cFEScreenAnim* FindPitchesAnim(bool newBatter);

    // The parts of the screen with the pitches and the points.
    struct cParts {
        cFEElement* mPitches;          // 0x00 group
        cFEElement* mPitchesAtLeft;    // 0x04 group, only for where the pitches go
        cFEElement* mPitchesAtRight;   // 0x08 group, the same for the other camera
        cFEElement* mPitchDiamond;     // 0x0C shape list, a picture for each number of pitches
        cFEElement* mBottom;           // 0x10 group, one for each pitch
        cFEElement* mRight;            // 0x14 group
        cFEElement* mLeft;             // 0x18 group
        cFEElement* mTop;              // 0x1C group
        cFEElement* mShoulder;         // 0x20 group
        cFEElement* mLeftShoulder;     // 0x24 group, there only with runners on base
        cFEElement* mBottomName;       // 0x28 shape list
        cFEElement* mRightName;        // 0x2C shape list
        cFEElement* mLeftName;         // 0x30 shape list
        cFEElement* mTopName;          // 0x34 shape list
        cFEElement* mShoulderName;     // 0x38 shape list
        cFEElement* mBottomBar;        // 0x3C shape
        cFEElement* mRightBar;         // 0x40 shape
        cFEElement* mLeftBar;          // 0x44 shape
        cFEElement* mTopBar;           // 0x48 shape
        cFEElement* mShoulderBar;      // 0x4C shape
        cFEElement* mStamina;          // 0x50 text, percent
        cFEElement* mStatus;           // 0x54 group
        cFEElement* mGoal;             // 0x58 text, the points that the round asks for
        cFEElement* mPoints;           // 0x5C text
        cFEElement* mPointBar;         // 0x60 shape
        cFEElement* mPitchOnes;        // 0x64 shape list, the digits of the pitches that are left
        cFEElement* mPitchTens;        // 0x68 shape list
        cFEElement* mNextGoal;         // 0x6C group, a mark on the bar
    };

    cParts mParts;          // 0x138
    cFEGroup* mMeterLeft;   // 0x1A8 the meter of the throw, on either side of the pitcher
    cFEGroup* mMeterRight;  // 0x1AC
    cFEScreen* mHud;        // 0x1B0 what the parts are on
    cFEText* mTime;         // 0x1B4
    cFEGroup* mBonus;       // 0x1B8 the seconds that a goal adds
    cFEGroup* mPenalty;     // 0x1BC
    cFEGroup* mSmallPoints; // 0x1C0 what a pitch brings in
    cFEGroup* mLargePoints; // 0x1C4
    int mUnk1C8;            // 0x1C8 set to 0 only
    int mUnk1CC;            // 0x1CC set to 0 only
    int mUnk1D0;            // 0x1D0 not read or set
    int mLastBatter;        // 0x1D4 the roster id of the batter that the pitches were shown for
    float mPitchBarWidth;   // 0x1D8 of the full bar
    int mPointBarHeight;    // 0x1DC of the full bar
    int mPointBarY;         // 0x1E0 the top of the full bar
};

#endif
