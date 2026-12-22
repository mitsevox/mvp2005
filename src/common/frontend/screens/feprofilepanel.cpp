#include "common/frontend/screens/feprofilepanel.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

extern "C" int fn_8007DA34(const cDatabaseTableManager* manager, int controller);
extern "C" void fn_8007DA8C(cDatabaseTableManager* manager, int controller, int row);

// Starts without the parts of the layout.
cFEProfilePanel::cFEProfilePanel(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEPanel(name, visible, enabled, x, y, width, height, layer)
{
    mGroup = 0;
    mList = 0;
    mUserName = 0;
    mShowsAt = true;
}

// Finds the half of the popup that belongs to the side.
void cFEProfilePanel::Init()
{
    cFEPanel::Init();
    if (mIsHome)
        mGroup = mScreen->Get("HOMETEAM", true)->AsGroup();
    else
        mGroup = mScreen->Get("AWAYTEAM", true)->AsGroup();
    mList = mGroup->Get("CELL", true)->AsGridGroup();
    mUserName = mGroup->Get("USERNAME", true)->AsText();
    mGroup->SetVisible(false);
    mList->SetSoundEnabled(false);
    mResult = 0;
}

// Comes up with the user's profile selected.
void cFEProfilePanel::OpenExtra()
{
    FillList();
    ShowUserName();
    mGroup->SetVisible(true);
    mGroup->Get("AT", true)->SetVisible(mShowsAt);
    mResult = 0;
}

// Takes its half of the popup away.
void cFEProfilePanel::Hide()
{
    mGroup->SetVisible(false);
}

// Closed by the screen, without a result.
void cFEProfilePanel::CloseExtra()
{
    Hide();
}

// It is done once it has hidden itself.
int cFEProfilePanel::IsExtraDone()
{
    return !mGroup->IsVisible();
}

// The list moves up.
bool cFEProfilePanel::OnUp(int pad)
{
    mList->OnUp();
    return true;
}

// The list stops.
bool cFEProfilePanel::OnUpReleased(int pad)
{
    mList->OnUpReleased();
    return true;
}

// The list moves down.
bool cFEProfilePanel::OnDown(int pad)
{
    mList->OnDown();
    return true;
}

// The list stops.
bool cFEProfilePanel::OnDownReleased(int pad)
{
    mList->OnDownReleased();
    return true;
}

// The first row is for no profile.
void cFEProfilePanel::FillList()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->GetStoredRowCount();
    mList->SetRowCount(count + 1, false);
    mList->Init();
    mList->SetCellText(0, 0, lbl_8061977C->GetText(16309), FEELEMENT_TEXT_BUTTON);
    int profile = fn_8007DA34(manager, mController);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned short text[10];
        manager->CopyRowLabel(i, text, 9);
        mList->SetCellText(i + 1, 0, text, FEELEMENT_TEXT_BUTTON);
    }
    UpdateRows();
    if (profile == -1)
        mList->SetSelection(0, 0);
    else
        mList->SetSelection(profile + 1, 0);
    mList->SetHighlighted(true);
}

// Greys out the profiles of the other users.
void cFEProfilePanel::UpdateRows()
{
    if (mController != -1) {
        cDatabaseTableManager* manager = lbl_8061930C;
        int i;
        for (i = 1; i < mList->GetRowCount(); ++i)
            mList->SetCellEnabled(i, 0, true);
        for (i = 0; i < 4; ++i) {
            if (i != mController) {
                int profile = fn_8007DA34(manager, i);
                if (profile != -1)
                    mList->SetCellEnabled(profile + 1, 0, false);
            }
        }
    }
}

// Another user can pick a profile at the same time.
void cFEProfilePanel::Update()
{
    UpdateRows();
}

// The pointer does nothing.
bool cFEProfilePanel::OnPointer(cFEElement* element, int row, int column, int value)
{
    return false;
}

// Shows the selected name over the list.
void cFEProfilePanel::ShowUserName()
{
    if (mList->GetRow())
        mUserName->SetText(mList->GetSelectedCell()
                               ->GetType(FEELEMENT_TEXT_BUTTON, true)
                               ->AsTextButton()
                               ->GetText());
    else
        mUserName->SetTextId(3004);
}

// The user stays without one when somebody else took it in the meantime.
void cFEProfilePanel::Store()
{
    if (mList->GetRow() == 0) {
        fn_8007DA8C(lbl_8061930C, mController, -1);
    } else {
        int profile = mList->GetRow() - 1;
        cDatabaseTableManager* manager = lbl_8061930C;
        for (int i = 0; i < 4; ++i) {
            if (i != mController) {
                int other = fn_8007DA34(manager, i);
                if (other != -1 && profile == other) {
                    profile = -1;
                    break;
                }
            }
        }
        fn_8007DA8C(lbl_8061930C, mController, profile);
    }
}

// Closes the panel, with the selected profile or without a change.
void cFEProfilePanel::OnNavBar(int command, int pad)
{
    if (command == PANEL_COMMAND_FORWARD) {
        FrontendAudio::Get()->Play(163);
        Store();
        Hide();
        mResult = 1;
    } else if (command == PANEL_COMMAND_BACK) {
        FrontendAudio::Get()->Play(160);
        mResult = 2;
        Hide();
    }
}
