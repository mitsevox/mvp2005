#include "common/frontend/screens/fepanelstack.h"

#include "common/frontend/fepanelscreen.h"

// Starts without panels.
cFEPanelStack::cFEPanelStack()
    : mIsEnabled(1), mCount(0), mExtraCount(0), mCurrent(0), mExtra(-1), mController(-1), mOwner(0)
{
    for (int i = 0; i < MAX_PANELS; ++i)
        mPanels[i] = 0;
}

// Puts all the panels on the home side of a screen or on the other, for a team. The extra panels do
// not get it: the second loop goes through the first panels once more.
void cFEPanelStack::Attach(cFEScreen* screen, int isHome, unsigned int team)
{
    for (int i = 0; i < mCount; ++i)
        mPanels[i]->Attach(screen, isHome, team);
    for (int i = 0; i < mExtraCount; ++i)
        mPanels[i]->Attach(screen, isHome, team);
}

// Lets the user into the panels, or keeps the user out.
void cFEPanelStack::Enable(bool enabled)
{
    mIsEnabled = enabled;
    SetPanelsEnabled(enabled);
}

// The same for a while, without writing it down.
void cFEPanelStack::SetPanelsEnabled(bool enabled)
{
    for (int i = 0; i < mCount; ++i)
        mPanels[i]->SetEnabled(enabled);
}

// Calls a function of every panel and every extra panel.
void cFEPanelStack::ForEach(PanelFunction function)
{
    for (int i = 0; i < mCount; ++i)
        (mPanels[i]->*function)();
    for (int i = 0; i < mExtraCount; ++i)
        (mExtras[i].mPanel->*function)();
}

// An open extra panel comes before the others.
cFEPanel* cFEPanelStack::GetCurrent()
{
    return mExtra != -1 ? mExtras[mExtra].mPanel : mPanels[mCurrent];
}

// Closes the extra panel once its user is done, and tells the screen what came of it.
void cFEPanelStack::Update()
{
    if (IsExtraOpen() && mExtras[mExtra].mPanel->IsExtraDone()) {
        bool confirmed = GetCurrent()->GetResult() == 1;
        int id = mExtras[mExtra].mId;
        mExtra = -1;
        SetPanelsEnabled(true);
        GetCurrent()->Refresh();
        if (mOwner) {
            mOwner->OnExtraClosed(id, GetCurrent()->IsHome(), confirmed);
            mOwner = 0;
        }
    }
    GetCurrent()->Update();
}

// Whether there is no panel to go on to.
bool cFEPanelStack::IsAtLast()
{
    return !IsExtraOpen() && mCurrent == mCount - 1;
}

// Whether there is no panel to go back to.
bool cFEPanelStack::IsAtFirst()
{
    return !IsExtraOpen() && mCurrent == 0;
}

// Puts a panel behind the others.
void cFEPanelStack::Add(cFEPanel* panel)
{
    mPanels[mCount] = panel;
    mCount++;
}

// Goes on to the next panel, if there is one.
void cFEPanelStack::GoForward()
{
    if (mCurrent < mCount - 1) {
        mPanels[mCurrent]->CloseForward();
        mPanels[mCurrent]->OnExit();
        mCurrent++;
        mPanels[mCurrent]->Open();
    }
}

// Goes back to the panel before, if there is one.
void cFEPanelStack::GoBack()
{
    if (mCurrent > 0) {
        mPanels[mCurrent]->CloseBack();
        mPanels[mCurrent]->OnExit();
        mCurrent--;
        mPanels[mCurrent]->Open();
    }
}

// Goes through the panels that are left and has all of them keep what was chosen.
void cFEPanelStack::Confirm()
{
    for (int i = mCurrent; i < mCount; ++i)
        mPanels[i]->CloseForward();
    for (int i = 0; i < mCount; ++i)
        mPanels[i]->Confirm();
}

// Goes back through the panels and has all of them forget what was chosen.
void cFEPanelStack::Cancel()
{
    for (int i = mCurrent; i >= 0; --i)
        mPanels[i]->CloseBack();
    for (int i = 0; i < mCount; ++i)
        mPanels[i]->Cancel();
}

// Closes the extra panel and goes to one of the others.
void cFEPanelStack::GoTo(int index)
{
    if (mExtra != -1) {
        mExtras[mExtra].mPanel->CloseExtra();
        mExtra = -1;
    }
    if (index < mCurrent) {
        mPanels[mCurrent]->CloseBack();
        mCurrent = index;
        mPanels[mCurrent]->Open();
    } else if (index > mCurrent) {
        mPanels[mCurrent]->CloseForward();
        mCurrent = index;
        mPanels[mCurrent]->Open();
    }
}

// Opens the first panel.
void cFEPanelStack::GoToFirst()
{
    if (mCurrent)
        mPanels[mCurrent]->CloseBack();
    mCurrent = 0;
    mPanels[mCurrent]->Open();
}

// The panels belong to the user of this controller.
void cFEPanelStack::SetController(int pad)
{
    mController = pad;
    for (int i = 0; i < mCount; ++i)
        mPanels[i]->SetController(pad);
    for (int i = 0; i < mExtraCount; ++i)
        mExtras[i].mPanel->SetController(pad);
}

// Keeps an extra panel under a number.
void cFEPanelStack::AddExtra(int id, cFEPanel* panel)
{
    if (mExtraCount < MAX_EXTRAS) {
        mExtras[mExtraCount].mId = id;
        mExtras[mExtraCount].mPanel = panel;
        mExtraCount++;
    }
}

// Opens the extra panel with a number in front of the others.
void cFEPanelStack::OpenExtra(int id, cFEPanelScreen* screen)
{
    for (int i = 0; i < mExtraCount; ++i) {
        if (mExtras[i].mId == id) {
            SetPanelsEnabled(false);
            mExtras[i].mPanel->OpenExtra();
            mExtra = i;
            mOwner = screen;
            return;
        }
    }
}
