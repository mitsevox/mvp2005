// fecspromotions.h: CSPROMOTIONS, one of the menu screens. The factory (0x800BCF98) builds
// cFECsPromotions for that name.
#ifndef FECSPROMOTIONS_H
#define FECSPROMOTIONS_H

#include "common/database/ownerpromotions.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShape;
class cFEText;

// The promotions for the home games: one is picked for each date.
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
    void ShowDate();
    void FillGrid();
    float GetPrice(int promotion);
    void AskToBook();
    static void OnBookAnswer(int choice, cFEMenuScreen* owner);
    // Does nothing: the popup has only one answer.
    static void IgnoreAnswer(int choice, cFEMenuScreen* owner) {}
    void Book();

private:
    enum { COMMAND_BACK, COMMAND_BOOK };
    enum { MAX_LOTS = 20 };

    int mCanSwitchGames;
    int mGame; // which of mGames
    cFENavBar* mNavBar;
    cFEText* mDate;
    cFESpinGroup* mToggle;
    cFEGroup* mInfo;
    cFEGridGroup* mGrid;
    cFEShape* mPicture;
    cFEText* mTitle;
    cOwnerPromotions* mPromotions;
    int mLots[kNumPromotions]; // how many of each the user wants
    int mGames[2];             // the home games of the day, -1 when one cannot be picked
};

#endif
