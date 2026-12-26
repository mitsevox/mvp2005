// fecreditscheck.h: CREDITSCHECK, one of the menu screens. The factory (0x800BCF98) builds
// cFECreditsCheck for that name.
#ifndef FECREDITSCHECK_H
#define FECREDITSCHECK_H

#include "common/database/mvppoints.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEText;

// The credits that a user profile has earned, by category.
class cFECreditsCheck : public cFEMenuScreen {
public:
    cFECreditsCheck(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    // Lists the credits of the category.
    void UpdateList();
    // Loads the pictures of the rows in view.
    void UpdatePictures();

private:
    enum { NUM_GAME_GOALS = 38, NUM_SHOWDOWN_GOALS = 36, NUM_MINIGAME_GOALS = 30 };
    static const int sTextIds[NUM_POINTS_GOALS];
    static const unsigned int sPictures[NUM_POINTS_GOALS];
    static const int sAllGoals[NUM_POINTS_GOALS];
    static const int sGameGoals[NUM_GAME_GOALS];
    static const int sShowdownGoals[NUM_SHOWDOWN_GOALS];
    static const int sMinigameGoals[NUM_MINIGAME_GOALS];

    // What a goal has for a picture, an eCreditPicture.
    unsigned int GetPicture(int goal);

    cFEGroup* mUser;
    cFEText* mScreenTitle;
    cFEGridGroup* mCell;
    cFESpinGroup* mCategorySpin;
    int mProfile;     // the user whose credits show
    int mCategory;    // an eCreditCategory
    int mFirstRow;
    int mPictureRow;  // the first row when the pictures were loaded last, or -1
};

#endif
