#include "common/frontend/fenavbar.h"

#include "common/database/databaselocale.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"

// Belongs to no screen yet.
cFENavBar::cFENavBar(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mScreen(0),
      mGreyScreen(0) {}

// Nothing of its own to give back.
cFENavBar::~cFENavBar() {}

// Clears the bar and turns it on for a new screen.
bool cFENavBar::Attach(cFEMenuScreen* screen) {
    mScreen = screen;
    for (int place = 0; place < 4; ++place) {
        mButtonGroups[place]->SetEnabled(false);
        mButtonGroups[place]->SetVisible(false);
        mCommands[place].mUsed = 0;
        mCommands[place].mCommand = 0;
    }
    SetEnabled(true);
    SetVisible(true);
    return true;
}

// Takes a button away, wherever on the bar it is.
bool cFENavBar::Remove(int button) {
    for (int place = 0; place < 4; ++place) {
        if (mButtons[place] == button)
            return RemoveAt(place);
    }
    return false;
}

// Button 0 with "Select".
bool cFENavBar::AddAccept() {
    return Add(0, 6669);
}

// Button 1 with "Back".
bool cFENavBar::AddBack() {
    return Add(1, 6668);
}

// Button 0 with "Select", for a command of the screen.
bool cFENavBar::AddAccept(int command) {
    return Add(0, 6669, command);
}

// Button 1 with "Back", for a command of the screen.
bool cFENavBar::AddBack(int command) {
    return Add(1, 6668, command);
}

// A button with a line of the language file.
bool cFENavBar::Add(int button, int textId) {
    return Add(button, gLocale->GetText(textId));
}

// The same with a command.
bool cFENavBar::Add(int button, int textId, int command) {
    return Add(button, gLocale->GetText(textId), command);
}

// A button with a text, at the button's own place.
bool cFENavBar::Add(int button, const unsigned short* text) {
    return AddAt(GetPlace(button), button, text);
}

// The same with a command.
bool cFENavBar::Add(int button, const unsigned short* text, int command) {
    return AddAt(GetPlace(button), button, text, command);
}

// Where on the bar a button belongs.
int cFENavBar::GetPlace(int button) {
    int place = 0;
    switch (button) {
    case 2:
        place = 1;
        break;
    case 3:
        place = 2;
        break;
    case 0:
        place = 3;
        break;
    case 1:
        place = 0;
        break;
    }
    return place;
}

// A button with a line of the language file, at any place.
bool cFENavBar::AddAt(int place, int button, int textId) {
    return AddAt(place, button, gLocale->GetText(textId));
}

// Shows a button's sign and its text. It has no command.
bool cFENavBar::AddAt(int place, int button, const unsigned short* text) {
    mButtonGroups[place]->AsGroup()->Get("TEXT", true)->AsText()->SetText(text);
    mButtonGroups[place]->AsGroup()->Get("ICON", true)->AsShapeList()->SetIndex(button);
    mButtonGroups[place]->SetVisible(true);
    mButtonGroups[place]->SetEnabled(true);
    mButtons[place] = button;
    mCommands[place].mUsed = 0;
    mCommands[place].mCommand = 0;
    return true;
}

// A button with a line of the language file and a command, at any place.
bool cFENavBar::AddAt(int place, int button, int textId, int command) {
    return AddAt(place, button, gLocale->GetText(textId), command);
}

// Shows a button and gives it a command.
bool cFENavBar::AddAt(int place, int button, const unsigned short* text, int command) {
    bool added = AddAt(place, button, text);
    mCommands[place].mUsed = 1;
    mCommands[place].mCommand = command;
    return added;
}

// Finds the four places, where they are, and the shape that greys the bar out.
void cFENavBar::Init() {
    cFEMenuScreen::Init();
    cFEGroup* buttons = (cFEGroup*)Get("BUTTONS", true);
    mButtonGroups[0] = buttons->Get("BUTTON0", true);
    mButtonGroups[1] = buttons->Get("BUTTON1", true);
    mButtonGroups[2] = buttons->Get("BUTTON2", true);
    mButtonGroups[3] = buttons->Get("BUTTON3", true);
    mButtonX[0] = mButtonGroups[0]->mX;
    mButtonY[0] = mButtonGroups[0]->mY;
    mButtonX[1] = mButtonGroups[1]->mX;
    mButtonY[1] = mButtonGroups[1]->mY;
    mButtonX[2] = mButtonGroups[2]->mX;
    mButtonY[2] = mButtonGroups[2]->mY;
    mButtonX[3] = mButtonGroups[3]->mX;
    mButtonY[3] = mButtonGroups[3]->mY;
    mButtons[0] = -1;
    mButtons[1] = -1;
    mButtons[2] = -1;
    mButtons[3] = -1;
    cFEElement* greyScreen = Find("GREYSCREEN", true);
    if (greyScreen) {
        mGreyScreen = greyScreen->AsShape();
        mGreyScreen->SetVisible(false);
        mGreyScreen->SetLayer(mGreyScreen->mLayer + 1);
    }
}

// Nothing of its own.
void cFENavBar::OnEnter() {
    cFEMenuScreen::OnEnter();
}

// Only while the screen it works for is on.
bool cFENavBar::Press(int button, int pad) {
    if (mScreen && mScreen->mEnabled) {
        for (int place = 0; place < 4; ++place) {
            if (mButtons[place] == button && mCommands[place].mUsed) {
                mScreen->OnNavBar(mCommands[place].mCommand, pad);
                return true;
            }
        }
    }
    return false;
}

// Keeps the buttons together at each end of the bar.
void cFENavBar::CloseGaps() {
    if (!mButtonGroups[0]->mVisible && mButtonGroups[1]->mVisible)
        Move(0, 1);
    if (!mButtonGroups[3]->mVisible && mButtonGroups[2]->mVisible)
        Move(3, 2);
}

// Used to make room for a long text.
void cFENavBar::MoveButton(int place, int distance) {
    mButtonGroups[place]->SetX(mButtonX[place] + distance);
}

// Empties a place, if a button is there.
bool cFENavBar::RemoveAt(int place) {
    bool removed;
    if (mButtons[place] != -1) {
        mButtonGroups[place]->SetEnabled(false);
        mButtonGroups[place]->SetVisible(false);
        mCommands[place].mUsed = 0;
        mCommands[place].mCommand = 0;
        mButtons[place] = -1;
        removed = true;
    } else {
        removed = false;
    }
    return removed;
}

// Shows a button at another place, with its text and its command.
void cFENavBar::Move(int to, int from) {
    int button = mButtons[from];
    const unsigned short* text =
        mButtonGroups[from]->AsGroup()->Get("TEXT", true)->AsText()->GetText();
    RemoveAt(from);
    if (mCommands[from].mUsed)
        AddAt(to, button, text, mCommands[from].mCommand);
    else
        AddAt(to, button, text);
}

// Greys the bar out while it is off.
void cFENavBar::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled) {
        if (mGreyScreen)
            mGreyScreen->SetVisible(false);
    } else {
        if (mGreyScreen)
            mGreyScreen->SetVisible(true);
    }
}

// Used before a box or another screen borrows the bar.
void cFENavBar::Save() {
    mSavedScreen = mScreen;
    for (int place = 0; place < 4; ++place) {
        mSavedVisible[place] = mButtonGroups[place]->mEnabled;
        if (mSavedVisible[place]) {
            mSavedTexts[place] =
                mButtonGroups[place]->AsGroup()->Get("TEXT", true)->AsText()->GetText();
            mSavedButtons[place] = mButtons[place];
            mSavedCommands[place].mUsed = mCommands[place].mUsed;
            mSavedCommands[place].mCommand = mCommands[place].mCommand;
        } else {
            mSavedTexts[place] = 0;
            mSavedButtons[place] = -1;
            mSavedCommands[place].mUsed = 0;
            mSavedCommands[place].mCommand = 0;
        }
    }
}

// Shows the kept buttons again.
void cFENavBar::Restore() {
    mScreen = mSavedScreen;
    for (int place = 0; place < 4; ++place) {
        if (mSavedVisible[place]) {
            if (mSavedCommands[place].mUsed)
                AddAt(place, mSavedButtons[place], mSavedTexts[place],
                      mSavedCommands[place].mCommand);
            else
                AddAt(place, mSavedButtons[place], mSavedTexts[place]);
        } else {
            RemoveAt(place);
        }
    }
}

// Shows or hides the mark.
void cFENavBar::ShowProfileMark(bool visible) {
    mButtonGroups[1]->AsGroup()->Get("PROFDIRTY", true)->AsShape()->SetVisible(visible);
}

// Moves the two inner buttons apart by half of what is missing each.
void cFENavBar::PlaceProfileMark() {
    cAssetManager* assets = gAssetManager;
    int nextX = mButtonGroups[2]->AsGroup()->Get("ICON", true)->AsShape()->mX;
    int markWidth = mButtonGroups[1]->AsGroup()->Get("PROFDIRTY", true)->AsShape()->mWidth + 4;
    float left;
    float width;
    MeasureText(
        mButtonGroups[1]->AsGroup()->Get("TEXT", true)->AsText()->GetText(),
        assets->GetFont(mButtonGroups[1]->AsGroup()->Get("TEXT", true)->AsText()->GetFont()), &left,
        &width);
    int end = mButtonGroups[1]->AsGroup()->Get("TEXT", true)->mX + (int)width + markWidth;
    if (end > nextX) {
        int half = (end - nextX) / 2;
        MoveButton(1, -half);
        MoveButton(2, half);
    }
    MoveProfileMark();
}

// Puts the mark behind the text.
void cFENavBar::MoveProfileMark() {
    int x = mButtonGroups[1]->AsGroup()->Get("TEXT", true)->mX;
    cAssetManager* assets = gAssetManager;
    float left;
    float width;
    MeasureText(
        mButtonGroups[1]->AsGroup()->Get("TEXT", true)->AsText()->GetText(),
        assets->GetFont(mButtonGroups[1]->AsGroup()->Get("TEXT", true)->AsText()->GetFont()), &left,
        &width);
    mButtonGroups[1]->AsGroup()->Get("PROFDIRTY", true)->AsShape()->SetX(x + (int)width + 2);
}

// The buttons are the only thing the pointer can pick.
bool cFENavBar::CheckPointer(cFEScreen* screen) {
    if (!cFEMenuScreen::CheckPointer(screen))
        return false;
    return true;
}
