// fetkeyboard.h: TKEYBOARD, the keyboard on the screen for typing a name. The factory builds it
// for that name (0x800BCF98), which gives the class its name.
#ifndef FETKEYBOARD_H
#define FETKEYBOARD_H

#include "common/frontend/fepopup.h"

class cFEGridGroup;
class cFEText;
class cFETextButton;

// Called with the text that was typed.
typedef void (*cFEKeyboardDoneCallback)(const unsigned short* text);
// Called when the player leaves without it.
typedef void (*cFEKeyboardCancelCallback)();

// It lies over the screen that needs the text, and calls that screen back when the player is
// done.
class cFETKeyboard : public cFEOverlay {
public:
    cFETKeyboard(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFETKeyboard() {}

    virtual void Init();
    virtual void OnBeginFrame();
    virtual void Update();
    virtual void Draw();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
    virtual bool OnButton3(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnButton4(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool TakesValue(int value);

    // What may be typed.
    enum { ALLOW_LETTERS = 1, ALLOW_DIGITS = 2, ALLOW_SIGNS = 4, ALLOW_SPACE = 8 };

    enum { MAX_LENGTH = 96 };

    // The player has read that the text must not be empty.
    static void OnEmptyAnswer(int choice, cFEMenuScreen* owner) {}

    // The text to begin with, how long it can get, and the screen to call back.
    void SetText(const unsigned short* text);
    void SetMaxLength(int length);
    void SetDoneCallback(cFEKeyboardDoneCallback callback) { mOnDone = callback; }
    void SetCancelCallback(cFEKeyboardCancelCallback callback) { mOnCancel = callback; }
    // Opens the keyboard: what may be typed, whether it makes a sound, and which limit IsTextTooWide
    // checks.
    void Start(int allowed, bool withSound, int widthKind);
    // All of that in one.
    void AskFor(cFEKeyboardDoneCallback onDone, cFEKeyboardCancelCallback onCancel,
                const unsigned short* text, int maxLength, int allowed, bool withSound,
                int widthKind);

    // The player is done.
    virtual void Done();

private:
    // The two signs of every key that is not a letter, without the shift key and with it.
    struct cKeyPair {
        char mPlain;
        char mShifted;
    };
    enum { NUM_KEY_PAIRS = 21 };
    static const cKeyPair sKeyPairs[NUM_KEY_PAIRS];

    void Finish();
    void Backspace();
    void Clear();
    void MoveCursorLeft();
    void MoveCursorRight();
    void ShowKeys(bool isUpper);
    void MoveRow(int isDown);
    void PressKey(cFETextButton* key);
    void Type(const unsigned short* letter);
    void PlaceCursor();
    bool IsAllowed(char letter);

    cFEText* mText;                      // 0x2DC what has been typed
    cFEKeyboardDoneCallback mOnDone;     // 0x2E0
    unsigned short mResult[98];          // 0x2E4
    cFEGridGroup* mKeyboard;             // 0x3A8
    cFEKeyboardCancelCallback mOnCancel; // 0x3AC
    int mMaxLength;                      // 0x3B0
    int mUnk3B4;                         // not used
    bool mHasPausedMovie; // 0x3B8 the movie behind the menus is stopped until the end
    bool mIsUpper;        // 0x3BC the keys give capital letters
    int mAllowed;         // 0x3C0
    bool mMayBeEmpty;     // 0x3C4
    int mWidthKind;       // 0x3C8 which limit IsTextTooWide checks, or 0
    cFEElement* mCursor;  // 0x3CC
    int mCursorPosition;  // 0x3D0
    int mBlinkFrame;      // 0x3D4
    bool mWasOff;         // 0x3D8 what the front end manager had in mUnusedMenuFlag, turned round
    bool mIsNew;          // 0x3DC the start button has yet to be let go
    bool mCapitalFirst;   // 0x3E0 the next letter ends the capitals
    bool mReplacesText;   // 0x3E4 the next letter takes the place of the text
};

#endif
