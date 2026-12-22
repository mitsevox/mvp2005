// fefinancetrends.h: FINANCETRENDS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFinanceTrends for that name.
#ifndef FEFINANCETRENDS_H
#define FEFINANCETRENDS_H

#include "common/frontend/fescreen.h"

class cFENavBar;
class cFETextList;

// A bar graph of one category of the owner's money matters over time. In progress.
class cFEFinanceTrends : public cFEMenuScreen {
public:
    cFEFinanceTrends(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEFinanceTrends();

    virtual void OnEnter();
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

    void FillCategories();

    // Draws the bars of the chosen category.
    void UpdateGraph();
    void UpdateNavBar();

private:
    char mPad134[0x8]; // Not read yet.
    int mUnk13C;
    char mPad140[0x24]; // Not read yet.
    int mUnk164;
    char mPad168[0xca4]; // Not read yet.
    cFESpinGroup* mCategorySpin;
    cFETextList* mCategoryList;
    cFENavBar* mNavBar;
};

#endif
