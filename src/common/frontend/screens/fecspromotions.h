// fecspromotions.h: CSPROMOTIONS, one of the menu screens. The factory (0x800BCF98) builds
// cFECsPromotions for that name.
#ifndef FECSPROMOTIONS_H
#define FECSPROMOTIONS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShape;
class cFEText;
class cOwnerItems;

// The promotions for the home games: one is picked for each date. In progress.
class cFECsPromotions : public cFEMenuScreen {
public:
    cFECsPromotions(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFECsPromotions() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);

    // Shows the picture and the text of the selected promotion.
    void ShowSelectedPromotion();
    void Unk804C0EC0();
    static void OnBookAnswer(int choice, cFEMenuScreen* owner);
    void Unk804C1100();

private:
    int mUnk134;
    int mUnk138;
    char mPad13C[0x4]; // Not read yet.
    cFEText* mDate;
    cFESpinGroup* mToggle;
    cFEGroup* mInfo;
    cFEGridGroup* mGrid;
    cFEShape* mPicture;
    cFEText* mTitle;
    cOwnerItems* mPromotions;
    char mPad15C[0x48]; // Not read yet.
};

#endif
