// fefsimperinning.h: FSIMPERINNING, one of the menu screens. The factory (0x800BCF98) builds
// cFEFsimperinning for that name.
#ifndef FEFSIMPERINNING_H
#define FEFSIMPERINNING_H

#include "common/frontend/fescreen.h"

// Simulates a game of the franchise half an inning at a time while the user watches the line score
// and the two pitchers. The user picks how fast it goes, and can step in to play on or to give orders.
class cFEFsimperinning : public cFEMenuScreen {
public:
    // What the buttons work on.
    enum { MODE_WATCH, MODE_INTERVENE };

    cFEFsimperinning(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    void SetMode(int mode);
    void UpdateNavBar();

private:
    enum eCommand { COMMAND_ACCEPT, COMMAND_BACK, COMMAND_SWAP_STATISTICS };
    enum { SPEED_SLOW, SPEED_NORMAL, SPEED_FAST, NUM_SPEEDS };

    static const float sHalfInningTimes[NUM_SPEEDS]; // seconds from one half inning to the next

    int mMode;
    int mIsGameOver; // stays 0: Update keeps the answer of the simulator to itself
    unsigned int mTeam; // the user's, or the all-star team of its league
    int mGame; // its place in the schedule, or kNoGame
    float mTime; // since the last half inning
    int mSpeed;
    int mUserSide;
    cFEGroup* mOptions;
    cFEShapeList* mHomeLogo;
    cFEShapeList* mAwayLogo;
    cFEShapeList* mRightTeam;
    cFEShapeList* mLeftTeam;
    float mRatingBoost; // how far the home club's ratings are raised, when the screen was built
    cFEGroup* mRightPlayer;
    cFEGroup* mLeftPlayer;
    int mHomePitcher;
    int mAwayPitcher;
};

#endif
