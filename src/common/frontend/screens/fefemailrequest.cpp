#include "common/frontend/screens/fefemailrequest.h"

#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

// Starts with nothing looked up and no players.
cFEFEmailRequest::cFEFEmailRequest(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(NULL),
      mCell(NULL), mCellGrid(NULL), mPlayer(NULL), mAskedPlayer(0), mPlayerInfoBar(NULL) {}

// Lists the requests under today's date. The panel with the players starts out hidden, one layer
// in front of the list.
void cFEFEmailRequest::OnEnter() {
    cFEMenuScreen::OnEnter();
    for (int i = 0; i < MAX_REQUESTS; i++)
        SetRow(i, kEmailKindCount, -1);
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 1, true, false, true, false);
    mCell = Get("CELL", true)->AsGridGroup();
    mCell->SetHighlightsRow(true);
    mPlayer = Get("PLAYER", false)->AsGroup();
    mPlayer->SetVisible(false);
    mPlayer->SetLayer(mPlayer->mLayer + 1);
    mCellGrid = mPlayer->Get("CELL", true)->AsGridGroup();
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    unsigned short text[32];
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetDay());
    FormatDate(&date, text, FEDATE_WEEKDAY);
    Get("DATE", true)->AsText()->SetText(text);
    ListRequests();
    ShowSelectedRequest();
}

// Lists the questions of every kind of email that takes any, with the day each one was asked and a
// mark for an answer that is ready. The reports on players have no such marks.
void cFEFEmailRequest::ListRequests() {
    int row = 0;
    const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    mCell->SetRowCount(50, false);
    mCell->Init();
    for (int i = 0; i < kEmailKindCount; i++) {
        const DatabaseEmailKind* kind = inbox->GetKind(i);
        int count = kind->CountSlots();
        for (int j = 0; j < count; j++) {
            const DatabaseEmailSlot* slot = kind->GetSlot(j);
            if (slot) {
                mCell->SetCellValue(row, 0, slot->mSubject, FEELEMENT_TEXT_BUTTON);
                mCell->SetCellEnabled(row, 0, true);
                ShowDay(slot->mAsked, row);
                if (i == kEmailPlayerReport) {
                    mCell->SetCellVisible(row, 2, false);
                    mCell->SetCellVisible(row, 3, false);
                } else {
                    mCell->SetCellVisible(row, 2, slot->mReplied);
                    mCell->SetCellVisible(row, 3, true);
                }
                SetRow(row, i, j);
                row++;
            }
        }
    }
    mCell->SetRow(0);
    mCell->SetRowCount(row, false);
    mCell->SetHighlighted(true);
}

// Remembers which question one of the ten rows of the list asks.
void cFEFEmailRequest::SetRow(int row, int kind, int slot) {
    if (row < MAX_REQUESTS) {
        mRows[row].mKind = kind;
        mRows[row].mSlot = slot;
    }
}

// Writes the day a question was asked in its row, or nothing for day 0.
void cFEFEmailRequest::ShowDay(int day, int row) {
    unsigned short text[32];
    if (day == 0) {
        USTR_strcpy(text, lbl_8061977C->GetText(3004));
    } else {
        PackedCalendarDate date = GetDayDate(day);
        FormatDate(&date, text, FEDATE_MONTH_AND_DAY);
    }
    mCell->SetCellText(row, 1, text, FEELEMENT_TEXT_BUTTON);
    mCell->SetCellVisible(row, 1, true);
}

// Offers what can be done with the selected question: ask it, pick the player to ask about first,
// or read the answer that is ready. A question on its way offers nothing.
void cFEFEmailRequest::ShowSelectedRequest() {
    if (!mPlayer->mVisible) {
        int needsPlayer = 0;
        bool canAsk = false;
        bool hasReply = false;
        int row = mCell->GetRow();
        int slot = mRows[row].mSlot;
        int kind = mRows[row].mKind;
        const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        if (kind != kEmailKindCount) {
            const DatabaseEmailSlot* request = inbox->GetSlot(kind, slot);
            if (!request->IsAsked()) {
                if (request->mReplied) {
                    hasReply = true;
                } else {
                    needsPlayer = request->mUnk28;
                    canAsk = true;
                }
            }
        }
        if (canAsk) {
            if (needsPlayer)
                mNavBar->Add(0, 7437, COMMAND_PICK_PLAYER);
            else
                mNavBar->Add(0, 7437, COMMAND_ASK);
        } else if (hasReply) {
            mNavBar->Add(0, 7443, COMMAND_READ);
        } else {
            mNavBar->Remove(0);
        }
    }
}

// Goes back, asks the selected question, opens or closes the list of players, or reads an answer.
void cFEFEmailRequest::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ASK: {
        FrontendAudio::Get()->Play(157);
        if (mPlayer->mVisible) {
            mAskedPlayer = mPlayers[mCellGrid->GetRow()];
            ShowPlayerList(false);
        }
        int row = mCell->GetRow();
        int kind = mRows[row].mKind;
        int slot = mRows[row].mSlot;
        DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        inbox->Ask(kind, slot, mAskedPlayer);
        mAskedPlayer = 0;
        ShowDay(inbox->GetSlot(kind, slot)->mAsked, row);
        mCell->SetHighlighted(true);
        ShowSelectedRequest();
        break;
    }
    case COMMAND_PICK_PLAYER:
        FrontendAudio::Get()->Play(157);
        mAskedPlayer = 0;
        GetPath("TITLESLIDE/TITLE")->AsText()->SetTextId(23820);
        ShowPlayerList(true);
        break;
    case COMMAND_CLOSE_PLAYERS:
        FrontendAudio::Get()->Play(158);
        mAskedPlayer = 0;
        GetPath("TITLESLIDE/TITLE")->AsText()->SetTextId(7439);
        ShowPlayerList(false);
        break;
    case COMMAND_READ: {
        int row = mCell->GetRow();
        const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        int slot = mRows[row].mSlot;
        int kind = mRows[row].mKind;
        DatabaseCompactRow email = inbox->GetSlot(kind, slot)->GetEmail();
        cFEScreenData* data = &cFESettings::Get()->mData;
        data->SetEmail(email, -1, 0, 0);
        cFEScreenName name;
        name = "CACHED";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Opens or closes the panel with the players of the team that the selected question is for. Each
// has a face for how happy they are. The bar shows the details of the selected one.
void cFEFEmailRequest::ShowPlayerList(bool isShown) {
    if (isShown) {
        mNavBar->Save();
        mCell->SetEnabled(false);
        mPlayer->SetVisible(true);
        mCellGrid->SetEnabled(true);
        int row = mCell->GetRow();
        const DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
        int kind = mRows[row].mKind;
        int slot = mRows[row].mSlot;
        const DatabaseEmailSlot* request = inbox->GetSlot(kind, slot);
        unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
        int field;
        switch (request->mSender) {
        case 7451:
            field = ORG_TEAM_AAA;
            break;
        case 7452:
            field = ORG_TEAM_AA;
            break;
        case 7453:
            field = ORG_TEAM_A;
            break;
        case 7450:
            field = ORG_TEAM_MLB;
            break;
        default:
            field = ORG_TEAM_MLB;
            break;
        }
        unsigned int team = lbl_8061930C->ReadPayloadIntByKey(field, organization);
        mPlayers.cPickListBase<int>::Clear();
        ListTeamPlayers(&mPlayers, team);
        SortByName(&mPlayers, false);
        mCellGrid->SetRowCount(mPlayers.GetCount(), false);
        mCellGrid->Init();
        if (mPlayers.GetCount()) {
            mPlayers.Rewind();
            for (unsigned int i = 0; i < mPlayers.GetCount(); i++) {
                unsigned short text[100];
                FormatPlayerName(text, mPlayers.GetPicked(), FENAME_INITIAL);
                mCellGrid->SetCellText(i, 1, text, FEELEMENT_TEXT_BUTTON);
                mCellGrid->SetCellValue(i, 0, GetHappinessLevel(mPlayers.GetPicked()),
                                        FEELEMENT_SHAPE_LIST);
                mPlayers.Step();
            }
            mCellGrid->SetSelection(0, 1);
            mCellGrid->SetEnabled(true);
            mCellGrid->SetHighlighted(true);
            mNavBar->Add(0, 7437, COMMAND_ASK);
            mPlayerInfoBar->SetPlayer1(mPlayers.GetPicked());
        } else {
            mCellGrid->SetEnabled(false);
            mCellGrid->SetHighlighted(false);
            mNavBar->Remove(0);
            mPlayerInfoBar->SetPlayer1(0);
        }
        mNavBar->Add(1, 6667, COMMAND_CLOSE_PLAYERS);
        mPlayerInfoBar->ShowArrows(0, mPlayers.GetCount() > 1);
    } else {
        mNavBar->Restore();
        mCell->SetEnabled(true);
        mPlayer->SetVisible(false);
        mCellGrid->SetEnabled(false);
        mPlayerInfoBar->SetPlayer1(0);
    }
}

// Shows the details of the selected player while the list of players is open.
void cFEFEmailRequest::ShowSelectedPlayer() {
    if (mPlayer->mVisible && mPlayers.GetCount()) {
        mPlayerInfoBar->SetPlayer1(mPlayers[mCellGrid->GetRow()]);
        mPlayerInfoBar->ShowArrows(0, mPlayers.GetCount() > 1);
    }
}

// Another row was selected: shows what belongs to it.
void cFEFEmailRequest::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCellGrid) {
        ShowSelectedPlayer();
    } else if (grid == mCell) {
        ShowSelectedRequest();
    }
}

// Moves up in the requests and shows the player of the one there.
bool cFEFEmailRequest::OnUp(int pad) {
    mCell->OnUp();
    mCellGrid->OnUp();
    ShowSelectedPlayer();
    ShowSelectedRequest();
    return true;
}

// Up was let go: both lists stop scrolling.
bool cFEFEmailRequest::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    mCellGrid->OnUpReleased();
    return true;
}

// Moves down in the requests and shows the player of the one there.
bool cFEFEmailRequest::OnDown(int pad) {
    mCell->OnDown();
    mCellGrid->OnDown();
    ShowSelectedPlayer();
    ShowSelectedRequest();
    return true;
}

// Down was let go: both lists stop scrolling.
bool cFEFEmailRequest::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    mCellGrid->OnDownReleased();
    return true;
}
