// fetrophyroom.h: TROPHYROOM, one of the menu screens. The factory (0x800BCF98) builds
// cFETrophyRoom for that name.
#ifndef FETROPHYROOM_H
#define FETROPHYROOM_H

#include "common/database/awards.h"
#include "common/frontend/fescreen.h"

class cFEShape;
class cFEText;
class cFETextList;

// The trophies of a user profile, one at a time.
class cFETrophyRoom : public cFEMenuScreen {
public:
    cFETrophyRoom(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnBack(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

    // Shows the picture of the trophy and when it was won.
    void ShowTrophy();

private:
    static const int sNames[NUM_HONOR_ENTRIES];
    static const int sTexts[NUM_HONOR_ENTRIES];
    static const int sPictures[NUM_HONOR_ENTRIES];

    cFEGroup* mUser;
    cFESpinGroup* mTrophySpin;
    cFETextList* mTrophyList;
    cFEText* mDescription;
    cFEShape* mTrophyShape;
    cFEGroup* mHistory;
    cFEGroup* mTotal;
    int mProfile;     // the selected profile, or -1
    int mShownTrophy; // eHonorEntry
};

#endif
