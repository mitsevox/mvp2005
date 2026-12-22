// fefinancetrends.h: FINANCETRENDS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFinanceTrends for that name.
#ifndef FEFINANCETRENDS_H
#define FEFINANCETRENDS_H

#include "common/frontend/fescreen.h"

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

private:
    char mPad134[0xcd8]; // Not read yet.
    cFESpinGroup* mCategorySpin;
    cFETextList* mCategoryList;
    char mPadE14[0x4]; // Not read yet.
};

#endif
