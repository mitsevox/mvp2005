// feingamebmg.h: INGAMEBMG, the screen over the batting minigame. In progress: only what the event
// handler of the minigame uses. The class and member names are ours (evidence.tsv).
#ifndef FEINGAMEBMG_H
#define FEINGAMEBMG_H

#include "common/frontend/screens/feminigamehud.h"

class cFEIngameBMG : public cFEMiniGameHud {
public:
    cFEIngameBMG(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEIngameBMG();
    virtual void OnLeave();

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
    char mPad138[0xA8]; // Not read yet.
};

#endif
