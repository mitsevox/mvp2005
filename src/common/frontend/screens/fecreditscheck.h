// fecreditscheck.h: CREDITSCHECK, one of the menu screens. The factory (0x800BCF98) builds
// cFECreditsCheck for that name.
#ifndef FECREDITSCHECK_H
#define FECREDITSCHECK_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEText;

// The credits that a user profile has earned, by category. In progress.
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
    cFEGroup* mUser;
    cFEText* mScreenTitle;
    cFEGridGroup* mCell;
    cFESpinGroup* mCategorySpin;
    int mUnk144;
    int mCategory;
    int mFirstRow;
    int mUnk150;
};

#endif
