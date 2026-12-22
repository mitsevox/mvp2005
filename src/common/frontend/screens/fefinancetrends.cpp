#include "common/frontend/screens/fefinancetrends.h"

#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// The button offers the kind of chart that is not shown.
void cFEFinanceTrends::UpdateNavBar() {
    if (mUnk164) {
        if (mUnk13C)
            mNavBar->Add(3, 23751, 1);
        else
            mNavBar->Add(3, 23750, 1);
    }
}

// Lists the four categories the graph can show, with the first one selected.
void cFEFinanceTrends::FillCategories() {
    mCategoryList->Clear();
    mCategoryList->Add(22713, 0);
    mCategoryList->Add(22527, 1);
    mCategoryList->Add(22529, 2);
    mCategoryList->Add(22531, 3);
    mCategoryList->SetIndex(0);
}

// Turns the category on.
bool cFEFinanceTrends::OnNext(int pad) {
    mCategorySpin->OnNext(true);
    return true;
}

// Stops turning the category on.
bool cFEFinanceTrends::OnNextReleased(int pad) {
    mCategorySpin->OnNextReleased();
    return true;
}

// Turns the category back.
bool cFEFinanceTrends::OnPrevious(int pad) {
    mCategorySpin->OnPrevious(true);
    return true;
}

// Stops turning the category back.
bool cFEFinanceTrends::OnPreviousReleased(int pad) {
    mCategorySpin->OnPreviousReleased();
    return true;
}

// Another category was chosen: draws its graph.
void cFEFinanceTrends::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mCategorySpin)
        UpdateGraph();
}
