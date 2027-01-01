// fetextlist.h: the line of text on a menu screen that steps through several entries ("TextList" in
// the element type table). The class name is EA's type name with the front end's prefix; the rest is
// ours (evidence.tsv).
#ifndef FETEXTLIST_H
#define FETEXTLIST_H

#include "common/frontend/feitemlist.h"
#include "common/frontend/fetext.h"

// Which of a team's names a list shows. A list has it from the text it was made with.
enum eFETeamText {
    FETEAMTEXT_UNKNOWN = -1,
    FETEAMTEXT_0,
    FETEAMTEXT_1,
    FETEAMTEXT_2,
    FETEAMTEXT_STADIUM,
    FETEAMTEXT_4
};

// A line of text that steps through several entries, or through a range of numbers.
class cFETextList : public cFETextButton, public cFEItemList {
public:
    cFETextList(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                int height, int offsetX, int offsetY, int font, int alignment,
                const cFloatColor& color, const cFloatColor& pressedColor,
                const cFloatColor& highlightedColor, const cFloatColor& disabledColor,
                const cFloatColor& selectedColor, bool wraps, int lineSpacing, bool startsOver,
                bool upperCase, bool absolute, bool keepsX);

    virtual void SetValue(int value) { SetValueAt(GetIndex(), value); }
    virtual int GetValue() { return GetValueAt(GetIndex()); }

    virtual void Insert(int index, int textId, int value);
    virtual void Add(int textId, int value);
    // Shows the entry whose text is this number.
    virtual void SelectNumber(int number);
    virtual int Find(int textId);
    virtual int GetNumberAt(int index);
    virtual const unsigned short* GetTextAt(int index);
    // Fills the list with the stadiums, by their own names or by their teams.
    virtual void AddStadiums(bool byTeam, bool withExtras, bool hideLocked);
    // Makes the entries the numbers from first to last, written with a printf format.
    virtual void SetRange(float first, float last, float step, const char* format);
    virtual float GetNumber() { return mNumber; }
    virtual void SetNumber(float number);
    virtual float GetFirstNumber() { return mFirstNumber; }
    virtual float GetLastNumber() { return mLastNumber; }
    virtual float GetStep() { return mStep; }
    // Takes the text of the entry that shows.
    virtual void Refresh();

    virtual bool Next();
    virtual bool Previous();
    virtual void Remove(int index);
    virtual void RemoveValue(int value);
    virtual int GetIndex();
    virtual void SetIndex(int index);
    virtual int FindValue(int value);
    virtual void SelectValue(int value);
    virtual void SetValueAt(int index, int value);
    virtual int GetValueAt(int index);
    virtual void AddTeam(int team);
    virtual void AddTeamByKey(unsigned int key);
    virtual void AddTeams(bool byTable);

private:
    int GetTeamTextKind();
    int GetTeamText(int kind, int team);

    int mTeamTextKind; // 0x104 eFETeamText
    int mTextIds[66];  // 0x108
    int mValues[66];   // 0x210
    int mIsNumber;     // 0x318 the entries are a range of numbers
    float mFirstNumber;
    float mLastNumber;
    float mStep;
    float mNumber;    // 0x328 the one that shows
    char mFormat[24]; // 0x32C for printf, or "$" for an amount of money
};

#endif
