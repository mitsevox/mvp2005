#include "common/frontend/screens/fefinancetrends.h"

#include "common/frontend/fespingroup.h"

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
