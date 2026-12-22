#include "common/frontend/screens/fefemailitem.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/ondemandmanager.h"

// Starts with no email to show.
cFEFEmailItem::cFEFEmailItem(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(NULL),
      mPlayerInfoBar(NULL), mWithoutPicture(NULL), mUnk140(-1) {}

// Looks up the bar with the player's details.
void cFEFEmailItem::Init() {
    cFEMenuScreen::Init();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Stops loading pictures.
void cFEFEmailItem::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// The hash of a player's name.
int cFEFEmailItem::GetNameHash(int row) {
    char name[104];
    lbl_8061930C->ReadLookupTextByRow(0, row, name);
    return HashTableKey(name);
}

// The answer to AskDelete: with yes the list deletes the message once this screen has gone back to
// it.
void cFEFEmailItem::OnDeleteAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        cFESettings::Get()->mData.mUnk060 = 1;
        owner->SetUnk130(1);
        owner->OnNavBar(0, 0);
        break;
    }
}

// Asks whether to delete the message.
void cFEFEmailItem::AskDelete() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnDeleteAnswer, 0, 7486, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    popup->Open();
}

// Tells the user something about the message: text 7405.
void cFEFEmailItem::Unk804AE660() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, 7405, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    popup->Open();
}

// Tells the user something about the message: text 7406.
void cFEFEmailItem::Unk804AE71C() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, 7406, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    popup->Open();
}

// Tells the user something about the message: text 7402.
void cFEFEmailItem::Unk804AE920() {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Set(this, OnMessageClosed, 0, 7402, 1, -1, 1, 9950, 0, 0, 0, 0, 0);
    popup->Open();
}
