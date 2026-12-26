// ownermodesubmenu.h: a page of the front end's debug menu that forces numbers of owner mode. The
// names are ours, after the line "Owner Mode Tuning" that opens the page (evidence.tsv).
#ifndef OWNERMODESUBMENU_H
#define OWNERMODESUBMENU_H

#include "common/debug/debugmenu.h"

class cOwnerModeSubMenu : public cMenuPages {
public:
    cOwnerModeSubMenu(cMenuPages* parent);
    virtual ~cOwnerModeSubMenu() {}

    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mShowActualValues;      // 0x2E0 nothing reads it
    cMenuYesNo mForceFanHappiness;     // 0x334
    cMenuFloat mFanHappiness;          // 0x388
    cMenuFloat mActualFanHappiness;    // 0x3EC
    cMenuYesNo mForceAttendance;       // 0x450
    cMenuFloat mLowerDeck;             // 0x4A4 the part of the seats that is taken
    cMenuFloat mUpperDeck;             // 0x508
    cMenuFloat mField;                 // 0x56C
    cMenuFloat mOutfield;              // 0x5D0
    cMenuFloat mLuxuryBoxes;           // 0x634
    cMenuYesNo mForceVisitorDraw;      // 0x698
    cMenuFloat mVisitorDraw;           // 0x6EC how many people the visitors draw, 0 to 1
    cMenuFloat mActualVisitorDraw;     // 0x750
    cMenuYesNo mForceGameImpact;       // 0x7B4
    cMenuInt mGameImpact;              // 0x808
    cMenuYesNo mForcePayroll;          // 0x870
    cMenuFloat mPayroll;               // 0x8C4
    cMenuYesNo mForceOwnerRating;      // 0x928
    cMenuInt mOwnerRating;             // 0x97C
};

#endif
