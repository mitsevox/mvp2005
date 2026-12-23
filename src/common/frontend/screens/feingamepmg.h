// feingamepmg.h: INGAMEPMG, the screen over the pitching minigame. In progress: only what the event
// handler of the minigame uses. The class and member names are ours (evidence.tsv).
#ifndef FEINGAMEPMG_H
#define FEINGAMEPMG_H

#include "common/frontend/screens/feminigamehud.h"

class cTPScene;

class cFEIngamePMG : public cFEMiniGameHud {
public:
    cFEIngamePMG(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEIngamePMG();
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
    // The next goal against the clock, and how far along the meter it is, from 0 to 1.
    void ShowGoal(float place, int points);

private:
    char mPad138[0xAC]; // Not read yet.
};

#endif
