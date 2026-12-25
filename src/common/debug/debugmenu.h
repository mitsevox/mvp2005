// debugmenu.h: the programmers' menu that can be opened during a game: pages of lines, each of
// which shows a value and changes it, does something or opens another page. Names are ours
// (evidence.tsv).
#ifndef DEBUGMENU_H
#define DEBUGMENU_H

#include "common/animation/animactor.h"
#include "common/database/picklist.h"
#include "eagl/singledraw.h"
#include "realcore/realmath.h"

class cMenuPages;

// What a button means to the menu.
enum eMenuButton {
    MENU_NONE,
    MENU_UP,
    MENU_DOWN,
    MENU_DECREASE,
    MENU_INCREASE,
    MENU_LOWEST,
    MENU_HIGHEST,
    MENU_DEFAULT,
    MENU_DECREASE_MORE,
    MENU_INCREASE_MORE,
    MENU_BACK,
    MENU_OPEN,
    MENU_SELECT,
    MENU_PREVIOUS_FORM,
    MENU_NEXT_FORM
};

// A line of a page.
class cMenuItem {
public:
    cMenuItem()
    {
        mPosition.x = 0.0f;
        mPosition.y = 0.0f;
    }
    virtual ~cMenuItem() {}

    // The line becomes the one that takes the buttons, or stops being it.
    virtual void Enter() {}
    virtual void Leave() = 0;
    // Returns whether the button meant something to the line.
    virtual int HandleButton(int button) { return 0; }
    virtual void Draw() = 0;
    virtual const char* GetLabel() { return ""; }
    // The size of its text, in fractions of the screen.
    virtual float GetWidth() = 0;
    virtual float GetHeight() = 0;

    void MoveTo(float x, float y)
    {
        mPosition.x = x;
        mPosition.y = y;
    }

protected:
    float GetX() const { return mPosition.x; }
    float GetY() const { return mPosition.y; }

    COORD2 mPosition; // 0x0 where it is drawn, in fractions of the screen
};

// A line with a label.
class cMenuLabel : public cMenuItem {
public:
    cMenuLabel(const char* label) : mCurrent(0) { SetLabel(label); }
    virtual ~cMenuLabel() {}

    virtual const char* GetLabel() { return mLabelIsShared ? mSharedLabel : mLabel; }
    virtual void Enter() { mCurrent = 1; }
    virtual void Leave() { mCurrent = 0; }
    virtual int HandleButton(int button);
    virtual void Draw();
    virtual float GetWidth();
    virtual float GetHeight();

    // Shows text that somebody else keeps.
    void SetLabel(const char* label);
    // The same, but keeps the label it has if there is no text.
    void ReplaceLabel(const char* label)
    {
        if (label)
            SetLabel(label);
    }
    // Shows a copy of a text.
    void CopyLabel(const char* label);

protected:
    // Draws the label, in grey if it would run past a place on the screen.
    void DrawLabel(float right);

    int mCurrent; // 0x0C whether it is the line that takes the buttons

private:
    char mLabel[48];
    const char* mSharedLabel; // 0x40
    int mLabelIsShared;       // 0x44
};

// A line that opens another page.
class cMenuPageItem : public cMenuLabel {
public:
    cMenuPageItem(const char* label, cMenuPages* page) : cMenuLabel(label), mPage(page) {}
    virtual ~cMenuPageItem() {}

    virtual int HandleButton(int button);
    virtual void Draw();
    virtual float GetWidth();

private:
    cMenuPages* mPage;
};

// A line that calls a function.
class cMenuAction : public cMenuLabel {
public:
    cMenuAction(const char* label, void (*action)()) : cMenuLabel(label) { SetAction(action); }
    virtual ~cMenuAction() {}

    virtual int HandleButton(int button);

    void SetAction(void (*action)()) { mAction = action; }

private:
    void (*mAction)();
};

// A line with a pair of numbers, changed one at a time. The pair is the line's own or somebody
// else's.
class cMenuCoord2 : public cMenuLabel {
public:
    cMenuCoord2(const char* label, COORD2* target, int readOnly, float* step, COORD2 value,
                COORD2 lowest, COORD2 highest);
    cMenuCoord2(const char* label, int readOnly, COORD2 value, COORD2 lowest,
                COORD2 highest, float step);
    virtual ~cMenuCoord2() {}

    virtual int HandleButton(int button);
    virtual void Draw();

    COORD2 GetValue() const;
    void SetValue(COORD2 value);
    // Puts the pair back to what it was at first.
    void Reset() { SetValue(mDefault); }
    void SetStep(float step)
    {
        if (!mStepSource)
            mStep = step;
        else
            *mStepSource = step;
    }

private:
    COORD2* mTarget;   // 0x48
    COORD2 mValue;     // 0x4C
    float* mStepSource; // 0x54 what the step is read from, if it can be changed
    float mStep;
    COORD2 mDefault;   // 0x5C
    COORD2 mLowest;    // 0x64
    COORD2 mHighest;   // 0x6C
    int mReadOnly;     // 0x74
    int mAxis;         // 0x78 the number that is being changed
};

// The same with three numbers, and a choice of how many digits are shown.
class cMenuCoord3 : public cMenuLabel {
public:
    cMenuCoord3(const char* label, COORD3* target, int readOnly, float* step, int digits,
                COORD3 value, COORD3 lowest, COORD3 highest);
    cMenuCoord3(const char* label, int readOnly, int digits, COORD3 value,
                COORD3 lowest, COORD3 highest, float step);
    virtual ~cMenuCoord3() {}

    virtual int HandleButton(int button);
    virtual void Draw();

    COORD3 GetValue() const;
    void SetValue(COORD3 value);
    // Puts the numbers back to what they were at first.
    void Reset() { SetValue(mDefault); }
    float GetValueX() const { return GetValue().x; }
    float GetValueY() const { return GetValue().y; }
    float GetValueZ() const { return GetValue().z; }
    // Sets one of the three numbers.
    void SetValueX(float x)
    {
        COORD3 value = GetValue();
        value.x = x;
        SetValue(value);
    }
    void SetValueY(float y)
    {
        COORD3 value = GetValue();
        value.y = y;
        SetValue(value);
    }
    void SetValueZ(float z)
    {
        COORD3 value = GetValue();
        value.z = z;
        SetValue(value);
    }

private:
    COORD3* mTarget;   // 0x48
    COORD3 mValue;     // 0x4C
    float* mStepSource; // 0x58
    float mStep;
    COORD3 mDefault;   // 0x60
    COORD3 mLowest;    // 0x6C
    COORD3 mHighest;   // 0x78
    int mReadOnly;     // 0x84
    int mAxis;         // 0x88
    int mAxisCount;    // 0x8C
    int mDigits;       // 0x90
};

// A line with a number.
class cMenuFloat : public cMenuLabel {
public:
    cMenuFloat(const char* label, float value, float step, float lowest, float highest);
    cMenuFloat(const char* label, float* target, float* step, float value, float lowest,
               float highest);
    cMenuFloat(const char* label, float* target, float value, float step, float lowest,
               float highest);
    virtual ~cMenuFloat() {}

    virtual int HandleButton(int button);
    virtual void Draw();

    float GetValue() const { return !mTarget ? mValue : *mTarget; }
    void SetValue(float value)
    {
        if (!mTarget)
            mValue = value;
        else
            *mTarget = value;
    }
    void SetStep(float step)
    {
        if (!mStepSource)
            mStep = step;
        else
            *mStepSource = step;
    }

private:
    float GetStep() const { return !mStepSource ? mStep : *mStepSource; }

    float* mTarget;    // 0x48
    float mValue;      // 0x4C
    float* mStepSource; // 0x50
    float mStep;       // 0x54
    float mDefault;    // 0x58
    float mLowest;     // 0x5C
    float mHighest;    // 0x60
};

// A line with a whole number, shown in binary, decimal or hexadecimal.
class cMenuInt : public cMenuLabel {
public:
    enum eForm { FORM_BINARY, FORM_DECIMAL, FORM_HEXADECIMAL, NUM_FORMS };

    cMenuInt(const char* label, int* target, int value, int step, int lowest, int highest);
    cMenuInt(const char* label, int value, int step, int lowest, int highest);
    cMenuInt(int value = 0, int step = 1, int lowest = 0, int highest = 100);
    virtual ~cMenuInt() {}

    virtual int HandleButton(int button);
    virtual void Draw();
    virtual float GetWidth();

    int GetValue() const { return !mTarget ? mValue : *mTarget; }
    void SetValue(int value)
    {
        if (mTarget)
            *mTarget = value;
        else
            mValue = value;
    }
    void SetLowest(int lowest) { mLowest = lowest; }
    void SetHighest(int highest) { mHighest = highest; }
    void SetStep(int step) { mStep = step; }
    // Shows a number that somebody else keeps.
    void SetTarget(int* target)
    {
        mTarget = target;
        mValue = *target;
    }

protected:
    int* mTarget;  // 0x48
    int mValue;    // 0x4C
    int mStep;     // 0x50
    int mDefault;  // 0x54
    int mLowest;   // 0x58
    int mHighest;  // 0x5C
    int mForm;     // 0x60 an eForm
    int mUnk64;    // 0x64 set to 0, and nothing reads it
};

// A line that is answered with yes or no.
class cMenuYesNo : public cMenuLabel {
public:
    cMenuYesNo(const char* label, bool value);
    cMenuYesNo(const char* label, bool* target, bool value);
    virtual ~cMenuYesNo() {}

    virtual int HandleButton(int button);
    virtual void Draw();

    bool GetValue() const { return mTarget ? *mTarget : mValue; }
    void SetValue(bool value)
    {
        if (mTarget)
            *mTarget = value;
        else
            mValue = value;
    }

private:
    bool* mTarget; // 0x48
    bool mValue;   // 0x4C
    bool mDefault; // 0x50
};

// A line with a choice of named values. In a long list only the names that begin like the one
// chosen are gone through; how much of the beginning has to be the same can be changed.
class cMenuChoice : public cMenuLabel {
public:
    cMenuChoice(const char* label, int* target, const char* const* names, int count, int choice);
    cMenuChoice(const char* label, const char* const* names, int count, int choice);
    cMenuChoice(const char* const* names = 0, int count = 0, int choice = 0);
    virtual ~cMenuChoice() {}

    virtual int HandleButton(int button);
    virtual void Draw();
    // The value that the choice stands for.
    virtual int GetValue() { return mChoice; }
    virtual void SetValue(int value) { Choose(value); }
    // Hands the value on to whoever it is for.
    virtual void Apply();

    int FirstInPrefix(int index) const;
    int LastInPrefix(int index) const;

    // Chooses a name by its place in the list.
    void Choose(int index);
    int GetChoice() const { return mChoice; }
    // Offers other names, if there are any.
    void SetNames(const char* const* names, int count)
    {
        if (names && count > 0) {
            mNames = names;
            mCount = count;
            Choose(mDefault);
        }
    }

protected:
    bool HaveSamePrefix(int first, int second) const;

    int* mTarget;             // 0x48
    int mChoice;              // 0x4C
    const char* const* mNames; // 0x50
    int mCount;               // 0x54
    int mPrefixLength;        // 0x58
    int mDefault;             // 0x5C
};

// The same where each name has a value of its own.
class cMenuKeyedChoice : public cMenuChoice {
public:
    cMenuKeyedChoice(const char* label, int* target, const char* const* names, const int* values,
                     int count, int value);
    cMenuKeyedChoice(const char* label, const char* const* names, const int* values, int count,
                     int value);
    virtual ~cMenuKeyedChoice() {}

    virtual int GetValue() { return mValues[mChoice]; }
    virtual void SetValue(int value);
    virtual void Apply();

private:
    const int* mValues; // 0x60
};

// Something that is told what has been chosen on a line.
class cMenuListener {
public:
    virtual void Choose(int value) = 0;
};

// A choice with listeners.
class cMenuSharedChoice : public cMenuKeyedChoice {
public:
    cMenuSharedChoice(const char* label, const char* const* names, const int* values, int count,
                      int value)
        : cMenuKeyedChoice(label, names, values, count, value), mListenerCount(0)
    {
    }

    virtual void Apply();

private:
    cMenuListener* mListeners[2]; // 0x64
    unsigned int mListenerCount;  // 0x6C
};

// A line with a team, out of a list.
class cMenuTeam : public cMenuLabel, public cPickListBase<int> {
public:
    cMenuTeam(const char* label, int onlyGameTeams);
    virtual ~cMenuTeam() {}

    virtual int HandleButton(int button);
    virtual void Draw();

    int GetValue() { return Get(); }
    void SetValue(int team);

private:
    int mOnlyGameTeams;        // 0x5C whether the choice is between the two teams of the game
    int mAwayTeam;             // 0x60 the two teams
    int mHomeTeam;             // 0x64
    int mIndex;                // 0x68 its place in the list while SetValue looks for a team
    int mTeamIDs[126];         // 0x6C
};

// A line with a player of the team at bat.
class cMenuPlayer : public cMenuLabel, public cPickListBase<int> {
public:
    cMenuPlayer(const char* label, cMenuTeam* team, int unused = 0);

    virtual int HandleButton(int button);
    virtual void Draw();

    // Takes the team's batters in the order they are up.
    void ListBatters();

private:
    int mTeam;                   // 0x5C the team that they are listed for
    cMenuTeam* mTeamItem;        // 0x60
    int mPlayerIDs[10];          // 0x64
};

// A page of lines, with the pages that can be opened from it. In progress.
class cMenuPages {
public:
    cMenuPages(cMenuPages* parent = 0)
        : mCurrent(0), mItemCount(0), mMenuCount(0), mParent(parent), mInitialized(0) {}
    virtual ~cMenuPages();

    // The page is opened, or left.
    virtual void Enter()
    {
        mFirstVisible = 0;
        mLastVisible = 0;
        mItems[mCurrent]->Leave();
        mCurrent = 0;
        mItems[mCurrent]->Enter();
    }
    virtual void Leave() {}
    virtual void DrawBackground();
    // Draws the page; called for every frame.
    virtual void Update();
    virtual void HandleButton(int button);
    // Its size in fractions of the screen.
    virtual float GetWidth() { return mWidth; }
    virtual float GetHeight();

    // Adds a line at the end of the page.
    void AddItem(cMenuItem* item);
    // Adds a page that is opened from this one.
    void AddMenu(cMenuPages* menu);
    // Shows this page in place of the one that is open.
    void Open();
    // Bring the whole menu up and take it away.
    void Show();
    void Hide();
    // Puts lines first by the order of a list.
    void SortItems();

    cMenuPages* GetParent() const { return mParent; }

protected:
    // Makes the page wide enough for its lines.
    void FitWidth();

    cMenuItem* mItems[93];
    int mCurrent;             // 0x174
    int mItemCount;           // 0x178
    cMenuPages* mMenus[32];   // 0x17C
    int mMenuCount;           // 0x1FC
    cMenuPages* mParent;      // 0x200
    int mFirstVisible;        // 0x204 the lines that fit on the screen
    int mLastVisible;         // 0x208
    float mWidth;             // 0x20C
    EAGL::DrawGouraud mDraw;  // 0x210
    int mInitialized;         // 0x2D8 whether mDraw is ready
};

// The same, owning its lines and pages: it deletes them with itself.
class cOwningMenuPages : public cMenuPages {
public:
    cOwningMenuPages(cMenuPages* parent = 0) : cMenuPages(parent) {}
    virtual ~cOwningMenuPages();
};

// The menu's pages for a game.
class cDebugMenu : public cOwningMenuPages {
public:
    cDebugMenu() { AddPages(); }
    virtual ~cDebugMenu() {}

    void AddPages();
};

// Puts names in the order of the alphabet, and the values that belong to them in the same order.
void SortNamedKeys(int* keys, const char** names, int count);

// The page that is open, and whether the menu is up.
extern cMenuPages* gOpenMenuPage;
extern int lbl_80620414;

// Whether the menu can be brought up.
extern int lbl_806204E4;

// Reads what the controllers ask of the menu.
eMenuButton ReadMenuButton();

// Draws a debug menu over the game and passes the buttons to it.
class cDebugMenuDisplay : public cAnimClient, public cMenuPages {
public:
    cDebugMenuDisplay(cMenuPages* menu, int alwaysShown);
    virtual ~cDebugMenuDisplay() {}

    // Reads the controllers.
    virtual void ClientSlot5()
    {
        if (lbl_806204E4 == 1)
            HandleButton(ReadMenuButton());
    }
    // Draws the page that is open.
    virtual void Update()
    {
        if (lbl_80620414)
            gOpenMenuPage->Update();
    }
    // Opens that page again.
    virtual void Enter() { gOpenMenuPage->Enter(); }
    virtual void HandleButton(int button);

private:
    cMenuPages* mMenu; // 0x304
    int mAlwaysShown;  // 0x308 whether it is there from the start and cannot be taken away
};

extern cDebugMenuDisplay* lbl_8061B998;
extern cDebugMenu* lbl_8061B99C;

// The front end's own debug menu.
extern cMenuPages* lbl_8061B9A0;

// The two controls that open a debug menu when they are held together.
extern int gDebugMenuFirstControl;
extern int gDebugMenuSecondControl;

// The controller that has the menu, -1 for any.
extern int lbl_80620418;

inline void SetDebugMenuController(int controller) { lbl_80620418 = controller; }

inline void SetDebugMenuControls(int first, int second)
{
    gDebugMenuFirstControl = first;
    gDebugMenuSecondControl = second;
}

// Adds a page to a menu, with a line that opens it, and goes on with that page.
#define ADD_PAGE(menu, label, type)                       \
    {                                                     \
        type* page = new (0) type(menu);                  \
        menu->AddItem(new (0) cMenuPageItem(label, page)); \
        menu->AddMenu(page);                              \
        menu = page;                                      \
    }

#endif
