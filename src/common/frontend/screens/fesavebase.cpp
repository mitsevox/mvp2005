#include "common/frontend/screens/fesavebase.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/memorycard/recordcallbackdriver.h"

// The screen whose question the popup shows.
static cFESaveBase* sAsking = 0;

// The screen starts as if a question was open, so that the first look closes the popup.
cFESaveBase::cFESaveBase(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer, bool archiveLoaded)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer),
      cFECardAccess(archiveLoaded), mPopup(0), mIsAsking(1) {}

// The popup belongs to the layout.
cFESaveBase::~cFESaveBase() {
    mPopup = 0;
}

// Finds the popup and closes it.
void cFESaveBase::OnEnter() {
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    sAsking = this;
    CloseQuestion();
}

// A question has to be answered.
bool cFESaveBase::MayLeave() {
    return false;
}

// Hands the player's choice to the driver.
void cFESaveBase::OnAnswer(int choice, cFEMenuScreen* owner) {
    sAsking->CloseQuestion();
    sAsking->mDriver->Answer(sAsking->mAnswers[choice]);
}

// Shows a question of the driver. One without a choice is a message, which goes when the driver is
// done.
void cFESaveBase::Ask(cTextRecordSource* question) {
    const unsigned short* choices[4] = {0};
    CloseQuestion();
    unsigned int count = question->CountRecords();
    for (unsigned int i = 0; i < count; ++i) {
        choices[i] = question->GetRecord(i)->GetText();
        mAnswers[i] = question->GetRecord(i)->GetTag();
    }
    if (count && choices[0][0] == 0)
        count = 0;
    int pad = cFEPopup::PAD_ANY;
    if (count == 0 && question->NeedsAnswer() == 0)
        pad = cFEPopup::PAD_NONE;
    mPopup->SetPad(pad);
    mPopup->SetVisible(true);
    mPopup->Set(this, OnAnswer, MayLeave, question->GetText(), count, -1, 1, choices[0], choices[1],
                choices[2], 0, 0, count == 0);
    mPopup->SetOpenSound(0);
    mPopup->Open();
    mIsAsking = 1;
}

// Closes the popup.
void cFESaveBase::CloseQuestion() {
    if (mIsAsking) {
        mPopup->Close();
        mIsAsking = 0;
        mPopup->SetPad(cFEPopup::PAD_ANY);
    }
}
