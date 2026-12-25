#include "common/frontend/screens/fetkeyboard.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fetext.h"
#include "realcore/realstd/ustr.h"
#include "realgraph/realfont/font.h"
#include "common/audio/audio.h"
#include "common/render/native_render_api.h"
#include "common/database/databaselocale.h"
#include "common/frontend/feutil.h"

// The two signs of every key that is not a letter, without the shift key and with it.
struct cKeyPair {
    char mPlain;
    char mShifted;
};
enum { NUM_KEY_PAIRS = 21 };
static const cKeyPair sKeyPairs[NUM_KEY_PAIRS] = {
    {'`', '~'}, {'1', '!'}, {'2', '@'}, {'3', '#'},   {'4', '$'}, {'5', '%'}, {'6', '^'},
    {'7', '&'}, {'8', '*'}, {'9', '('}, {'0', ')'},   {'-', '_'}, {'=', '+'}, {'[', '{'},
    {']', '}'}, {'|', '|'}, {';', ':'}, {'\'', '\"'}, {',', '<'}, {'.', '>'}, {'/', '?'},
};

// The parts are found in Init.
cFETKeyboard::cFETKeyboard(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEOverlay(name, visible, enabled, x, y, width, height, layer), mText(0), mKeyboard(0),
      mMaxLength(MAX_LENGTH), mUnk3B4(0), mHasPausedMovie(false), mIsUpper(false),
      mAllowed(ALLOW_LETTERS), mMayBeEmpty(true), mWidthKind(0), mCursorPosition(0), mBlinkFrame(0),
      mWasOff(false), mIsNew(false) {}

// Finds the parts of the layout. The keyboard stays hidden until a screen opens it.
void cFETKeyboard::Init() {
    cFEOverlay::Init();
    mKeyboard = Get("KEYBOARD", true)->AsGridGroup();
    mText = Get("ENTEREDTEXT", true)->AsText();
    mText->SetBreaksWords(true);
    mCursor = Get("TEXTCURSOR", true);
    mCursor->SetLayer(mCursor->mLayer + 1);
    mCursorPosition = 0;
    PlaceCursor();
    SetEnabled(false);
    SetVisible(false);
    mKeyboard->SetSelection(2, 12);
}

// Closes the keyboard and lets the screen below go on.
void cFETKeyboard::Finish() {
    if (mHasPausedMovie)
        cFEMoviePlayer::Get()->Pause(0, 0);
    cFEManager::Get()->SetUnkC0(!mWasOff);
    SetClosed(true);
}

// Opens the keyboard. The first letter is a capital and takes the place of the text.
void cFETKeyboard::Start(int allowed, bool withSound, int widthKind) {
    mWasOff = !cFEManager::Get()->GetUnkC0();
    mIsNew = true;
    cFEManager::Get()->SetUnkC0(false);
    mAllowed = allowed;
    mWidthKind = widthKind;
    ShowKeys(true);
    mCapitalFirst = true;
    mReplacesText = true;
    if (withSound)
        FrontendAudio::Get()->Play(157);
    SetClosed(false);
    if (cFEMoviePlayer::Get()->IsPaused()) {
        mHasPausedMovie = false;
    } else {
        mHasPausedMovie = true;
        cFEMoviePlayer::Get()->Pause(1, 1);
    }
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (navBar)
        navBar->SetEnabled(false);
    mCursorPosition = USTR_strlen(mText->GetText());
    PlaceCursor();
}

// Keeps the cursor inside a text that was made shorter.
void cFETKeyboard::Unk238() {
    int length = USTR_strlen(mText->GetText());
    if (length < mCursorPosition) {
        mCursorPosition = length;
        PlaceCursor();
    }
}

// The cursor blinks: 16 frames on, 16 frames off.
void cFETKeyboard::Update() {
    cFEMenuScreen::Update();
    if (mIsNew)
        mIsNew = false;
    mBlinkFrame &= 31;
    mCursor->SetVisible(mBlinkFrame <= 15);
    ++mBlinkFrame;
}

// Nothing of its own to draw.
void cFETKeyboard::Draw() {
    cFEMenuScreen::Draw();
}

// Presses the selected key.
bool cFETKeyboard::OnAccept(int pad) {
    PressKey(mKeyboard->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton());
    return true;
}

// Leaves without the text.
bool cFETKeyboard::OnBack(int pad) {
    FrontendAudio::Get()->Play(160);
    Finish();
    if (mOnCancel)
        mOnCancel();
    return true;
}

// The shift key.
bool cFETKeyboard::OnButton2(int pad) {
    FrontendAudio::Get()->Play(163);
    ShowKeys(!mIsUpper);
    return true;
}

// The backspace key.
bool cFETKeyboard::OnButton3(int pad) {
    FrontendAudio::Get()->Play(163);
    Backspace();
    return true;
}

// The row above.
bool cFETKeyboard::OnUp(int pad) {
    MoveRow(0);
    return true;
}

// The row below.
bool cFETKeyboard::OnDown(int pad) {
    MoveRow(1);
    return true;
}

// Moves the selection.
bool cFETKeyboard::OnLeft(int pad) {
    mKeyboard->OnLeft();
    return true;
}

// Moves the selection.
bool cFETKeyboard::OnRight(int pad) {
    mKeyboard->OnRight();
    return true;
}

// The start button is the key DONE, but not in the frame in which it opened the keyboard.
bool cFETKeyboard::OnButton4(int pad) {
    if (mIsNew) {
        mIsNew = false;
        return true;
    }
    FrontendAudio::Get()->Play(157);
    Done();
    return true;
}

// Takes out the letter before the cursor.
void cFETKeyboard::Backspace() {
    const unsigned short* old = mText->GetText();
    int length = USTR_strlen(old);
    if (length > 0 && mCursorPosition > 0) {
        unsigned short text[100];
        USTR_strcpy(text, old);
        for (int i = mCursorPosition; i <= length; ++i)
            text[i - 1] = text[i];
        --mCursorPosition;
        mText->SetText(text);
        PlaceCursor();
    }
}

// Hands the text to the screen that asked for it. When it must not be empty the player is told so.
void cFETKeyboard::Done() {
    USTR_strcpy(mResult, mText->GetText());
    if (!mMayBeEmpty && !USTR_strlen(mResult)) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        popup->Set(this, OnEmptyAnswer, 0, 18566, 1, -1, 1, 9950, 0, 0, 0, 0, false);
        popup->Open();
    } else {
        mMayBeEmpty = true;
        Finish();
        mOnDone(mResult);
    }
}

// Takes out the whole text.
void cFETKeyboard::Clear() {
    mText->SetText("");
    mCursorPosition = 0;
    PlaceCursor();
}

// The cursor goes one letter back.
void cFETKeyboard::MoveCursorLeft() {
    if (mCursorPosition > 0) {
        FrontendAudio::Get()->Play(153);
        --mCursorPosition;
    }
    PlaceCursor();
}

// The cursor goes one letter on.
void cFETKeyboard::MoveCursorRight() {
    if (mCursorPosition < USTR_strlen(mText->GetText())) {
        FrontendAudio::Get()->Play(153);
        ++mCursorPosition;
    }
    PlaceCursor();
}

// Writes on the keys what they give, with the shift key or without, and switches off those that may
// not be typed.
void cFETKeyboard::ShowKeys(bool isUpper) {
    for (int row = 0; row < mKeyboard->GetRowCount(); ++row) {
        for (int column = 0; column < mKeyboard->GetColumnCount(); ++column) {
            cFEElement* element =
                mKeyboard->GetCell(row, column)->FindType(FEELEMENT_TEXT_BUTTON, true);
            if (element) {
                cFETextButton* key = element->AsTextButton();
                const unsigned short* text = key->GetText();
                if (USTR_strlen(text) == 1) {
                    int letter = text[0];
                    if (!isUpper) {
                        if (letter >= 'A' && letter <= 'Z') {
                            letter += 'a' - 'A';
                        } else {
                            for (int i = 0; i < NUM_KEY_PAIRS; ++i) {
                                if (letter == sKeyPairs[i].mShifted) {
                                    letter = sKeyPairs[i].mPlain;
                                    break;
                                }
                            }
                        }
                    } else {
                        if (letter >= 'a' && letter <= 'z') {
                            letter -= 'a' - 'A';
                        } else {
                            for (int i = 0; i < NUM_KEY_PAIRS; ++i) {
                                if (letter == sKeyPairs[i].mPlain) {
                                    letter = sKeyPairs[i].mShifted;
                                    break;
                                }
                            }
                        }
                    }
                    bool isAllowed = IsAllowed(letter);
                    key->SetEnabled(isAllowed);
                    unsigned short label[2] = {letter, 0};
                    key->SetText(label);
                } else if (strcmp(key->mName, "SPACE") == 0) {
                    key->SetEnabled(IsAllowed(' '));
                }
            }
        }
    }
    mIsUpper = isUpper;
}

// Goes up or down one row, around at the end. A wide key covers more than one column: only one of
// them has the key, and "R" says that it is on the right.
void cFETKeyboard::MoveRow(int isDown) {
    int row = mKeyboard->GetRow();
    int column = mKeyboard->GetColumn();
    if (isDown == 0) {
        --row;
        if (row < 0)
            row = mKeyboard->GetRowCount() - 1;
    } else if (isDown == 1) {
        ++row;
        if (row >= mKeyboard->GetRowCount())
            row = 0;
    }
    cFEGroup* cell;
    while (!(cell = mKeyboard->GetCell(row, column))->IsEnabled()) {
        if (cell->AsGroup()->Find("R", true)) {
            ++column;
            if (column >= mKeyboard->GetColumnCount())
                column = 0;
        } else {
            --column;
            if (column < 0)
                column = mKeyboard->GetColumnCount() - 1;
        }
    }
    FrontendAudio::Get()->Play(153);
    mKeyboard->SetSelection(row, column);
}

// What a key does goes by its name; one without a name types what is written on it.
void cFETKeyboard::PressKey(cFETextButton* key) {
    const char* name = key->mName;
    const unsigned short* text = key->AsTextButton()->GetText();
    if (strcmp("DONE", name) == 0) {
        FrontendAudio::Get()->Play(153);
        Done();
    } else if (strcmp("BACK", name) == 0) {
        mCapitalFirst = false;
        mReplacesText = false;
        FrontendAudio::Get()->Play(153);
        Backspace();
    } else if (strcmp("CLEAR", name) == 0) {
        ShowKeys(true);
        mReplacesText = false;
        mCapitalFirst = true;
        FrontendAudio::Get()->Play(153);
        Clear();
    } else if (strcmp("LEFTARROW", name) == 0) {
        mCapitalFirst = false;
        mReplacesText = false;
        MoveCursorLeft();
    } else if (strcmp("RIGHTARROW", name) == 0) {
        mCapitalFirst = false;
        mReplacesText = false;
        MoveCursorRight();
    } else if (strcmp("SPACE", name) == 0) {
        mCapitalFirst = false;
        mReplacesText = false;
        Type(lbl_8061977C->GetText(3004));
    } else if (strcmp("SHIFT", name) == 0) {
        mCapitalFirst = false;
        mReplacesText = false;
        FrontendAudio::Get()->Play(153);
        ShowKeys(!mIsUpper);
    } else {
        if (mReplacesText) {
            mReplacesText = false;
            Clear();
        }
        Type(text);
        if (mCapitalFirst && mIsUpper) {
            ShowKeys(!mIsUpper);
            mCapitalFirst = false;
        }
    }
}

// Puts a letter in at the cursor, if it is allowed and there is room.
void cFETKeyboard::Type(const unsigned short* letter) {
    if (IsAllowed(letter[0])) {
        const unsigned short* old = mText->GetText();
        int length = USTR_strlen(old);
        if (length < mMaxLength) {
            unsigned short text[100];
            int i;
            for (i = 0; i < mCursorPosition; ++i)
                text[i] = old[i];
            text[mCursorPosition] = letter[0];
            for (i = mCursorPosition; i <= length + 1; ++i)
                text[i + 1] = old[i];
            bool isTooWide = false;
            if (mWidthKind && IsTextTooWide(text, mText->GetFont(), mWidthKind))
                isTooWide = true;
            if (!isTooWide) {
                FrontendAudio::Get()->Play(153);
                mText->SetText(text);
                ++mCursorPosition;
                PlaceCursor();
            }
        }
    }
}

// The text to begin with, or 0 for none. The cursor goes to its end.
void cFETKeyboard::SetText(const unsigned short* text) {
    Clear();
    if (text)
        mText->SetText(text);
    mCursorPosition = USTR_strlen(mText->GetText());
    PlaceCursor();
}

// How many letters the text can have.
void cFETKeyboard::SetMaxLength(int length) {
    mMaxLength = length;
}

// Presses the key that the pointer picked.
bool cFETKeyboard::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mKeyboard)
        PressKey(((cFEGridGroup*)element)
                     ->GetCell(column, value)
                     ->GetType(FEELEMENT_TEXT_BUTTON, true)
                     ->AsTextButton());
    return false;
}

// Takes no value.
bool cFETKeyboard::Unk0B8(int value) {
    return false;
}

// Puts the cursor behind the letters before it, on the line they end on.
void cFETKeyboard::PlaceCursor() {
    unsigned short text[1000];
    unsigned short before[1000];
    USTR_strcpy(text, mText->GetText());
    for (int i = 0; i < mCursorPosition; ++i)
        before[i] = text[i];
    before[mCursorPosition] = 0;
    cAssetManager* assets = gAssetManager;
    FONT* font = assets->GetFont(mText->GetFont());
    int lineHeight = FONT_getlineadvance(font);
    mText->SetText(before);
    int height = mText->GetWrappedHeight();
    int spacing = mText->GetLineSpacing();
    int y = mText->mY;
    if (height > 0)
        y += height - lineHeight - spacing;
    mText->SetText(text);
    mCursor->SetY(y);
    int start = 0;
    if (USTR_strlen(text) > 0) {
        unsigned short space[2];
        unsigned short tilde[2];
        USTR_frombytes(space, (const unsigned char*)" ");
        USTR_frombytes(tilde, (const unsigned char*)"~");
        for (;;) {
            int end =
                MeasureLine(text + start, mText->mWidth, font, space[0], tilde[0], true) + start;
            if (end < mCursorPosition)
                start = end;
            else
                break;
        }
    }
    float left = 0.0f;
    float width = 0.0f;
    text[mCursorPosition] = 0;
    MeasureText(text + start, font, &left, &width);
    mCursor->SetX((int)(mText->mX + left + width));
    mBlinkFrame = 0;
}

// Opens the keyboard with everything a screen can ask for.
void cFETKeyboard::AskFor(cFEKeyboardDoneCallback onDone, cFEKeyboardCancelCallback onCancel,
                          const unsigned short* text, int maxLength, int allowed, bool withSound,
                          int widthKind) {
    mOnDone = onDone;
    mOnCancel = onCancel;
    SetText(text);
    SetMaxLength(maxLength);
    Start(allowed, withSound, widthKind);
}

// Whether a letter may be typed.
bool cFETKeyboard::IsAllowed(char letter) {
    if ((letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z'))
        return mAllowed & ALLOW_LETTERS;
    if (letter >= '0' && letter <= '9')
        return mAllowed & ALLOW_DIGITS;
    if (letter == ' ')
        return mAllowed & ALLOW_SPACE;
    return mAllowed & ALLOW_SIGNS;
}
