// feingamebmg.h: INGAMEBMG, the screen over the batting minigame. The factory (0x800BCF98) builds
// cFEIngameBMG for that name; the other names are ours (evidence.tsv).
#ifndef FEINGAMEBMG_H
#define FEINGAMEBMG_H

#include "common/frontend/screens/feminigamehud.h"

class cFETextButton;
class cTPScene;

// What the batter sees: the points, the pitches that are left, where the next ball should go and the
// card with the points of a hit. Most of it is on a screen of its own, which stands on the side of
// the picture that the batter leaves free.
class cFEIngameBMG : public cFEMiniGameHud {
public:
    cFEIngameBMG(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEIngameBMG() {}

    virtual void Init();
    virtual void Update();
    virtual void OnExit();
    virtual void GoToRoundSummary();
    virtual void GoToGameSummary();
    virtual void OnLeave();
    // The two meters of the swing.
    virtual void SetSwingMeterShown(cTPScene* scene, bool shown);
    virtual void SetSwingTypeMeterShown(bool shown);

    // How many of the ten pitches are left.
    void ShowPitchesLeft(int pitches);
    // The number of the round.
    void ShowRound(int round);
    // The points of the round, with what it asks for.
    void ShowPoints(int points, int goal);

    // Shows or hides the card with the points of a hit.
    void SetScoreCardShown(int shown);
    // How far the hit went, and all the points it brings in, on the card.
    void ShowHit(int distance, int points);
    // What the hit's direction brings in, on the card.
    void ShowDirectionPoints(int points);
    // Takes away the marks of a large bonus.
    void HideBonusText();
    // What a target brings in flies up.
    void ShowTargetPoints(int points);

    // Where the next ball should go, an eHitGoal.
    void ShowHitGoal(int goal);
    // Shows or hides that goal.
    void SetHitGoalShown(bool shown);
    // Plays the animation and the sound of a foul ball.
    void ShowFoul(bool shown);
    // Shows or hides the number of the round.
    void SetRoundShown(int shown);

    // Shows or hides the meter of how good the pitcher is.
    void SetPitcherMeterShown(int shown);
    // Fills that meter, from 0 to 1.
    void ShowPitcherEffectiveness(float effectiveness);

private:
    static bool CanShowPitchTypes();

    // The parts of the screen beside the batter.
    struct cParts {
        cFEElement* mStatus;         // 0x00 group
        cFEElement* mPitches;        // 0x04 text button
        cFEElement* mPitchOnes;      // 0x08 shape list, the digits of the pitches that are left
        cFEElement* mPitchTens;      // 0x0C shape list
        cFEElement* mGoal;           // 0x10 text, the points that the round asks for
        cFEElement* mPoints;         // 0x14 text
        cFEElement* mPointBar;       // 0x18 shape
        cFEElement* mDistance;       // 0x1C text button, on the card like the next two
        cFEElement* mDirection;      // 0x20 text button
        cFEElement* mTotal;          // 0x24 text button
        cFEElement* mScoreCard;      // 0x28 group
        cFEElement* mBonus500;       // 0x2C shape
        cFEElement* mBonus750;       // 0x30 shape
        cFEElement* mTargetPoints;   // 0x34 text button
        cFEElement* mHitGoal;        // 0x38 group
        cFEElement* mFoulBall;       // 0x3C group
        cFEElement* mHitGoalText;    // 0x40 text
        cFEElement* mGoalDirection;  // 0x44 shape list
        cFEElement* mGoalHitType;    // 0x48 shape list
        cFEElement* mLineDriveLeft;  // 0x4C shape
        cFEElement* mLineDriveRight; // 0x50 shape
        cFEElement* mLineDriveText;  // 0x54 shape
        cFEElement* mPitchTypes;     // 0x58 group, which color each pitch has
        cFEElement* mPitcherMeter;   // 0x5C group
        cFEElement* mEffectiveness;  // 0x60 text button, percent
        cFEElement* mEffectivenessBar; // 0x64 shape
    };

    int mUnk138;                 // 0x138 set to 0 only
    cParts mParts;               // 0x13C
    cFEScreen* mHud;             // 0x1A4 what they are on
    cFEGroup* mSwingMeter;       // 0x1A8
    cFEGroup* mSwingTypeMeter;   // 0x1AC
    int mUnk1B0;                 // 0x1B0 set to 0 only
    cFETextButton* mHitDistance; // 0x1B4 how far the last hit went, over the field
    int mPointBarHeight;         // 0x1B8 of the full bar
    int mEffectivenessBarWidth;  // 0x1BC of the full bar
    int mPointBarY;              // 0x1C0 the top of the full bar
    int mScoreCardShown;         // 0x1C4
    int mRoundShown;             // 0x1C8
    int mUnk1CC;                 // 0x1CC set to 0 only
    int mPitchTypesShown;        // 0x1D0
    int mPitcherMeterShown;      // 0x1D4
    int mPitchesLeft;            // 0x1D8 as shown, -1 before that
    int mController;             // 0x1DC of the batter
};

#endif
