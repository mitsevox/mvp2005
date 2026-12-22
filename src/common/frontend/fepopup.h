// fepopup.h: the box that asks the player something over a menu screen. The factory builds it for
// "POPUP" (0x800BCF98), which gives the class its name; the rest is ours (evidence.tsv).
#ifndef FEPOPUP_H
#define FEPOPUP_H

#include "common/frontend/fescreen.h"
#include "realcore/realmem.h"

// What a popup calls when the player has picked one of its lines.
typedef void (*cFEPopupCallback)(int choice, cFEMenuScreen* owner);
// What it asks when the player wants to leave it without picking one.
typedef bool (*cFEPopupBackCallback)();
// What a popup that has the player wait calls.
typedef void (*cFEPopupWaitCallback)(cFEMenuScreen* owner);

// The screens that lie over another one (POPUP, AUTOCOMPLETE, TRADECONFIRM). In progress: virtual
// functions named by their slot are not read yet.
class cFEOverlay : public cFEMenuScreen {
public:
    cFEOverlay(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);

    virtual void Init();
    virtual void Unk2A0(int value) { mUnk140 = value; }
    virtual void Unk2A8(int value) { mUnk144 = value; }
    virtual void Open();
    virtual void Close();
    virtual void SetOwner(cFEMenuScreen* owner) { mOwner = owner; }
    virtual void Unk2C8(bool value);
    virtual int Unk2D0() { return mUnk140; }
    virtual int Unk2D8() { return mUnk144; }

protected:
    int mUnk134;
    int mUnk138;
    int mUnk13C;
    int mUnk140;
    int mUnk144;
    cFEMenuScreen* mOwner;
    unsigned short mMessage[200]; // for a text that is put together
};

// The box itself: a question and up to four lines to pick from.
class cFEPopup : public cFEOverlay {
public:
    enum {
        MAX_CHOICES = 4,
        MAX_SAVED = 4,
        PAD_ANY = -1,
        PAD_NONE = 5, // no controller has this number
        PAD_OWNER = -99 // the controller that the front end's settings name
    };

    cFEPopup(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);
    virtual ~cFEPopup();

    virtual void Init();
    virtual void OnEnter();
    virtual void Draw();
    virtual void Update();
    virtual bool OnButton4(int pad);
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void Open();
    virtual void Close();
    // How much memory the text takes.
    virtual int GetTextSize() { return mText ? MEM_getblocksize(mText) : 0; }

    // Sets the box up; Open shows it. The texts are ids in the language file, 0 for none. A width
    // of -1 leaves it to the box.
    void Set(cFEMenuScreen* owner, cFEPopupCallback callback, cFEPopupBackCallback mayLeave,
             int textId, int choiceCount, int width, int alignment, int choice1, int choice2,
             int choice3, int choice4, int withDate, bool isSaving);
    // The same with the texts themselves.
    void Set(cFEMenuScreen* owner, cFEPopupCallback callback, cFEPopupBackCallback mayLeave,
             const unsigned short* text, int choiceCount, int width, int alignment,
             const unsigned short* choice1, const unsigned short* choice2,
             const unsigned short* choice3, const unsigned short* choice4, int withDate,
             bool isSaving);
    // The same with the look of a reward.
    void SetReward(cFEMenuScreen* owner, cFEPopupCallback callback, cFEPopupBackCallback mayLeave,
                   const unsigned short* text, int choiceCount, int width, int alignment,
                   const unsigned short* choice1, const unsigned short* choice2,
                   const unsigned short* choice3, const unsigned short* choice4, int withDate);

    // The same for a box without a choice, which shows for at least so many seconds: onFrame is
    // called in every frame, onTimeUp when the time is over. The box closes and calls onDone once
    // EndWait has been called.
    void SetWait(cFEMenuScreen* owner, cFEPopupWaitCallback onFrame, cFEPopupWaitCallback onDone,
                 cFEPopupWaitCallback onTimeUp, int textId, int width, float seconds,
                 int alignment);
    void EndWait() { mWaitOver = true; }
    // The controller that may answer, or one of the three values above.
    void SetPad(int pad) { mPad = pad; }

    // Picks the selected line for the player.
    void ChooseSelected();
    // Keeps the box as it is, so that another one can take its place.
    bool Save();
    // Drops the kept boxes.
    bool ClearSaved();
    bool HasNoSaved();
    // The next sound is left out.
    void SkipSound();

    // Callbacks for Set: one keeps the box until it is answered, the other does nothing with the
    // answer.
    static bool MayAlwaysStay();
    // For Set too: the back button does nothing.
    static bool IgnoreBack() { return false; }
    static void IgnoreAnswer(int choice, cFEMenuScreen* owner);

private:
    enum { KIND_NORMAL, KIND_REWARD, KIND_WAIT };

    // A box that Save kept.
    struct Saved {
        cFEMenuScreen* mOwner;
        unsigned short* mText;
        int mChoiceCount;
        unsigned short mChoiceTexts[MAX_CHOICES][65];
        cFEPopupCallback mCallback;
        cFEPopupBackCallback mMayLeave;
        cFEPopupWaitCallback mOnFrame;
        cFEPopupWaitCallback mOnDone;
        int mWidth;
        int mAlignment;
        int mKind;
        float mSeconds;
    };

    void Choose(int choice, int pad);
    bool Leave();
    void SetKind(int kind, float seconds);
    void SetTexts(const unsigned short* text, int choiceCount, const unsigned short* choice1,
                  const unsigned short* choice2, const unsigned short* choice3,
                  const unsigned short* choice4, int withDate);
    void ShowTexts();
    void Arrange(int hasArt, int textGap, int choiceGap, int top, int bottom, int side, int width);
    void SetMayLeave(cFEPopupBackCallback mayLeave);
    bool IsPadAllowed(int pad);
    void Reset();
    void Center();

    cFEPopupCallback mCallback;
    cFEPopupBackCallback mMayLeave;
    cFEPopupWaitCallback mOnDone;
    cFEPopupWaitCallback mOnFrame;
    cFEPopupWaitCallback mOnTimeUp;
    int mPad;
    int mAnswerPad; // the controller that picked a line, -1 until then
    int mKind;
    int mChoiceCount;
    int mWidth;
    int mEndFrame; // when the time of a box that waits is over
    float mSeconds;
    bool mIsSaving; // shows the sign that the game is saving
    int mUnk310;
    bool mWaitOver;
    int mDrawn;
    int mSkipSound;
    int mShowsSaving;
    int mAlignment;
    unsigned short* mText;
    unsigned short mChoiceTexts[MAX_CHOICES][65];
    Saved mSaved[MAX_SAVED];
    int mSavedCount;
    int mAreaX; // where on the screen the box may be
    int mAreaY;
    int mAreaWidth;
    int mAreaHeight;
};

#endif
