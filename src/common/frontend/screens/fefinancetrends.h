// fefinancetrends.h: FINANCETRENDS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFinanceTrends for that name.
#ifndef FEFINANCETRENDS_H
#define FEFINANCETRENDS_H

#include "common/frontend/fescreen.h"
#include "common/frontend/screens/fegraph.h"

class cFENavBar;
class cOwnerLedger;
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

    // What the club earned at a home game: everything, or one of the three kinds of goods.
    float GetGameRevenue(int game, int category);
    void FillCategories();

    // Draws the bars of the chosen category.
    void UpdateGraph();
    void UpdateNavBar();

private:
    float mTopRevenue;         // above the best day of all the revenue together
    float mTopCategoryRevenue; // above the best day of the chosen category
    int mUsesTotalScale;       // the bars are measured against mTopRevenue
    cOwnerLedger* mLedger;
    cFEBarGraph mGraph;
    cFESpinGroup* mCategorySpin;
    cFETextList* mCategoryList;
    cFENavBar* mNavBar;
};

#endif
