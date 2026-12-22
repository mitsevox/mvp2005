#include "common/frontend/screens/fefleaguenews.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// Starts with nothing looked up or chosen.
cFEFLeagueNews::cFEFLeagueNews(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mActiveScroll = 0;
    mTopic = 0;
    mShowVotes = false;
    mUnk210 = 1;
}

// Has nothing of its own to find in the layout.
void cFEFLeagueNews::Init() {
    cFEMenuScreen::Init();
}

// Shows one topic of the league news: hides everything, then brings up the page and the table that
// the topic needs and fills them.
void cFEFLeagueNews::SetTopic(int topic) {
    mReports->SetVisible(false);
    mReports->SetEnabled(false);
    mAllStarVoting->SetVisible(false);
    mAllStarVoting->SetEnabled(false);
    mRaces->SetVisible(false);
    mRaces->SetEnabled(false);
    mMvpRaceGrid->SetVisible(false);
    mMvpRaceGrid->SetEnabled(false);
    mAwardsGrid->SetVisible(false);
    mAwardsGrid->SetEnabled(false);
    mTransactionsGrid->SetVisible(false);
    mTransactionsGrid->SetEnabled(false);
    mAllStarTitles->SetVisible(false);
    mAllStarTitles->SetEnabled(false);
    mStatement->SetVisible(false);
    mVScroll->SetVisible(false);
    mVScroll->SetEnabled(false);
    mActiveScroll = 0;
    mTopic = topic;
    switch (topic) {
    case 0:
        mActivePage = mReports;
        mActiveGrid = mTransactionsGrid;
        mReports->SetVisible(true);
        mReports->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        Unk80466F94();
        break;
    case 1:
        mActivePage = mReports;
        mActiveGrid = mTransactionsGrid;
        mReports->SetVisible(true);
        mReports->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        Unk80468490();
        break;
    case 2:
        mActivePage = mReports;
        mActiveGrid = mTransactionsGrid;
        mReports->SetVisible(true);
        mReports->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        Unk80468628();
        break;
    case 3:
        SetAwardRaces(true);
        mActivePage = mRaces;
        mActiveGrid = mTransactionsGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        Unk804673EC();
        break;
    case 4:
        SetAwardRaces(true);
        mActivePage = mRaces;
        mActiveGrid = mTransactionsGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        Unk80469274();
        break;
    case 5:
        SetAwardRaces(true);
        mActivePage = mRaces;
        mActiveGrid = mTransactionsGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mTransactionsGrid->SetVisible(true);
        mTransactionsGrid->SetEnabled(true);
        mActiveScroll =
            mTransactionsGrid->Get("VSCROLL", true)->AsGroup()->Get("VS1", true)->AsVScroll();
        Unk80469C8C();
        break;
    case 6:
        SetAwardRaces(false);
        if (!mShowVotes) {
            mActivePage = mAllStarVoting;
            mActiveGrid = mAwardsGrid;
            mAllStarVoting->SetVisible(true);
            mAllStarVoting->SetEnabled(true);
            mVoteColumn1->SetVisible(false);
            mVoteColumn2->SetVisible(false);
            mVoteColumn3->SetVisible(false);
            mVoteColumn4->SetVisible(false);
            mVoteColumn5->SetVisible(false);
        } else {
            mActivePage = mRaces;
            mActiveGrid = mAwardsGrid;
            mRaces->SetVisible(true);
            mRaces->SetEnabled(true);
            mVScroll->SetVisible(true);
            mVScroll->SetEnabled(true);
            mVoteColumn1->SetVisible(true);
            mVoteColumn2->SetVisible(true);
            mVoteColumn3->SetVisible(true);
            mVoteColumn4->SetVisible(true);
            mVoteColumn5->SetVisible(true);
            mActiveScroll = mVScroll->Get("VS1", true)->AsVScroll();
        }
        mAwardsGrid->SetVisible(true);
        mAwardsGrid->SetEnabled(true);
        mAllStarTitles->SetVisible(true);
        mAllStarTitles->SetEnabled(true);
        ShowAllStarVoting();
        break;
    case 7:
    case 8:
        SetAwardRaces(false);
        mActivePage = mRaces;
        mActiveGrid = mMvpRaceGrid;
        mRaces->SetVisible(true);
        mRaces->SetEnabled(true);
        mMvpRaceGrid->SetVisible(true);
        mMvpRaceGrid->SetEnabled(true);
        Unk8046B390(mTopic);
        break;
    }
}

// Lists the award races: the two that are always there, and the other eight unless the topic has
// none for them. The selected one stays when it is still in the list.
void cFEFLeagueNews::SetAwardRaces(bool all) {
    int index = mRaceList->GetIndex();
    mRaceList->Clear();
    mRaceList->Add(16461, 0);
    mRaceList->Add(16462, 1);
    if (all) {
        mRaceList->Add(16463, 2);
        mRaceList->Add(16464, 3);
        mRaceList->Add(16465, 4);
        mRaceList->Add(16466, 5);
        mRaceList->Add(16467, 6);
        mRaceList->Add(22902, 7);
        mRaceList->Add(22903, 8);
        mRaceList->Add(22904, 9);
    }
    if (index < mRaceList->GetCount())
        mRaceList->SetIndex(index);
    else
        mRaceList->SetIndex(0);
}

// Shows the teams of the chosen league and the report on the first of them.
void cFEFLeagueNews::ShowLeague() {
    int league = mLeagueNameList->GetValue();
    mTeamLogos->SetLeague(league, false);
    mTeamList->SetLeague(league, false);
    OnSpin(mReports->Get("SG1", true)->AsSpinGroup(), true);
}

// Moves down in the list in use, where that is possible.
bool cFEFLeagueNews::OnDown(int pad) {
    if (Unk8046C5C0())
        mActiveGrid->OnDown();
    Unk8046BBC0(0);
    return true;
}

// Down was let go: the list in use stops scrolling.
bool cFEFLeagueNews::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    Unk8046BBC0(0);
    return true;
}

// Moves up in the list in use, where that is possible.
bool cFEFLeagueNews::OnUp(int pad) {
    if (Unk8046C5C0())
        mActiveGrid->OnUp();
    Unk8046BBC0(0);
    return true;
}

// Up was let go: the list in use stops scrolling.
bool cFEFLeagueNews::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    Unk8046BBC0(0);
    return true;
}

// Left turns back to the page before.
bool cFEFLeagueNews::OnLeft(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
    return true;
}

// Left was let go: stops turning pages back.
bool cFEFLeagueNews::OnLeftReleased(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Right turns on to the next page.
bool cFEFLeagueNews::OnRight(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnNext(true);
    return true;
}

// Right was let go: stops turning pages on.
bool cFEFLeagueNews::OnRightReleased(int pad) {
    mPage->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Goes on to the next screen.
bool cFEFLeagueNews::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the button alone.
bool cFEFLeagueNews::OnAccept(int pad) {
    return false;
}

// Turns on the first choice of the page that is shown.
bool cFEFLeagueNews::OnNext(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnNext(true);
    return false;
}

// Stops turning on the first choice of the page that is shown.
bool cFEFLeagueNews::OnNextReleased(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// Turns the page's own spin group back.
bool cFEFLeagueNews::OnPrevious(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnPrevious(true);
    Unk8046BBC0(1);
    return false;
}

// Stops turning the page's own spin group back.
bool cFEFLeagueNews::OnPreviousReleased(int pad) {
    mActivePage->Get("SG1", true)->AsSpinGroup()->OnPreviousReleased();
    Unk8046BBC0(1);
    return false;
}

// Turns the spinner of the shown page on; the pages with a league have theirs in common.
bool cFEFLeagueNews::OnNext2(int pad) {
    if (!mShowVotes && mTopic == 6) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnNext(true);
    } else if (mTopic >= 0 && mTopic <= 2) {
        mLeagueSpin->OnNext(true);
    }
    return false;
}

// Stops turning that spinner on.
bool cFEFLeagueNews::OnNext2Released(int pad) {
    if (!mShowVotes && mTopic == 6) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnNextReleased();
    } else if (mTopic >= 0 && mTopic <= 2) {
        mLeagueSpin->OnNextReleased();
    }
    return false;
}

// Turns the spinner of the shown page back.
bool cFEFLeagueNews::OnPrevious2(int pad) {
    if (!mShowVotes && mTopic == 6) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnPrevious(true);
    } else if (mTopic >= 0 && mTopic <= 2) {
        mLeagueSpin->OnPrevious(true);
    }
    return false;
}

// Stops turning that spinner back.
bool cFEFLeagueNews::OnPrevious2Released(int pad) {
    if (!mShowVotes && mTopic == 6) {
        mActivePage->Get("SG2", true)->AsSpinGroup()->OnPreviousReleased();
    } else if (mTopic >= 0 && mTopic <= 2) {
        mLeagueSpin->OnPreviousReleased();
    }
    return false;
}

// Leaves the name alone: the layout decides.
void cFEFLeagueNews::GetNextScreen(char* name) {}
