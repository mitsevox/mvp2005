// fesimprogress.h: SIMPROGRESS, one of the menu screens. The factory (0x800BCF98) builds
// cFESimProgress for that name.
#ifndef FESIMPROGRESS_H
#define FESIMPROGRESS_H

#include "common/frontend/screens/fenotifiedsimprog.h"

// The same popup for the parts of the year that the main menu of the franchise plays at once. A
// stretch of a few days is over in no time, so its meter fills with the time that passes.
class cFESimProgress : public cFENotifiedSimProg {
public:
    cFESimProgress(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFESimProgress() {}

    virtual void End(const char* reason);
    virtual void ShowStart();
    virtual void UpdateMeter();
    virtual bool IsMeterFull();

    void PlayOffseason();
    void PlayRegularSeason();
    void FixOtherRosters();
    void PlaySpringTraining();
    // Tells how the club and its affiliates did in the playoffs before it plays on.
    void ShowPlayoffResults();
    // Plays the next round of the playoffs when the last one is over at every level.
    void SetupNextPlayoffScheduleIfPossible();
    void WaitForFreeAgents();
    void WaitForNextStage();

    static void OnResultsClosed(int choice, cFEMenuScreen* screen);

private:
    int mStartFrame;
    int mEndFrame;
    int mFrames;
    float mFilled;
    int mIsTimed; // the meter goes by the time that passes and not by the days played
};

#endif
