// fetext.h: the lines of text on a menu screen ("Text", "TextButton" and "TextList" in the element
// type table). The class names are EA's type names with the front end's prefix; the rest is ours
// (evidence.tsv).
#ifndef FETEXT_H
#define FETEXT_H

#include "common/frontend/feelement.h"
#include "common/frontend/feitemlist.h"
#include "gc/exception/floatcolor.h"

// One line of text. In progress: virtual functions named by their slot are not read yet.
class cFEText : public cFEElement {
public:
    cFEText(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
            int height, int unk5C, int unk60, int font, int textId, int alignment,
            const cFloatColor& color, bool unkBit0, bool unkBit1, int unk74, bool unkBit2,
            bool flag8, bool flag9);

    virtual void Draw();
    virtual int Unk030();
    virtual void SetWidth(int width);
    virtual void SetAlpha(float alpha);
    virtual void Unk0A8(float value);
    virtual bool Unk0B0(int value);
    virtual bool Unk0B8(int value);

    // What the line says: 16-bit text, the id of a line in the language file, or plain text.
    virtual void SetText(const unsigned short* text);
    virtual void SetTextId(int id);
    virtual void SetText(const char* text);
    virtual const unsigned short* GetText();
    virtual int GetTextId() { return mTextId; }
    virtual void SetFont(int font);
    virtual int GetFont() { return mFont; }

    virtual void SetTextColor(const cFloatColor& color);
    virtual void SetPackedColor(int color);
    virtual cFloatColor GetTextColor();
    virtual int Unk130();
    virtual int Unk138();
    virtual void SetAlignment(int alignment);
    virtual int Unk148();
    virtual int Unk150();
    virtual void Unk158(int value);
    virtual bool Unk160();
    virtual void Unk168(bool value, int value2);
    virtual void Unk170(int value, int value2);
    virtual int Unk178(bool value);
    virtual unsigned short* GetBuffer() { return mText; }

private:
    unsigned short* mText;
    int mTextId; // -1 when the text was given directly.
    int mFont;
    char mPad4C[0x40]; // Colors, alignment and flags, not read yet.
};

// A line of text with a color for each of its states.
class cFETextButton : public cFEText {
public:
    cFETextButton(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                  int height, int unk5C, int unk60, int font, int textId, int alignment,
                  bool unkBit1, int unk74, const cFloatColor& color, const cFloatColor& colorAC,
                  const cFloatColor& color9C, const cFloatColor& colorBC,
                  const cFloatColor& colorCC, bool unkBit0, bool unkBit2, bool flag8, bool flag9);

    virtual void Update();
    virtual void SetHighlighted(bool highlighted);
    virtual void SetPressed(bool pressed);
    virtual void SetEnabled(bool enabled);
    virtual void Unk088(bool value);

    virtual void Unk188();

private:
    char mPad8C[0x50]; // The colors of the states, not read yet.
};

// A line of text that steps through several entries, or through a range of numbers.
class cFETextList : public cFETextButton, public cFEItemList {
public:
    cFETextList(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                int height, int unk5C, int unk60, int font, int alignment, const cFloatColor& color,
                const cFloatColor& colorAC, const cFloatColor& color9C, const cFloatColor& colorBC,
                const cFloatColor& colorCC, bool unkBit1, int unk74, bool wraps, bool unkBit2,
                bool flag8, bool flag9);

    virtual void Unk190(int value, int value2, int value3);
    virtual void Add(int textId, int value);
    virtual void Select(int value);
    virtual int Find(int textId);
    virtual int GetNumberAt(int index);
    virtual const unsigned short* GetTextAt(int index);
    virtual void Unk1C0(int value, int value2, int value3);
    // Makes the entries the numbers from first to last, written with a printf format.
    virtual void SetRange(const char* format, float first, float last, float step);
    virtual float GetNumber() { return mNumber; }
    virtual void SetNumber(float number);
    virtual float GetFirstNumber() { return mFirstNumber; }
    virtual float GetLastNumber() { return mLastNumber; }
    virtual float GetStep() { return mStep; }
    virtual void Refresh();

    virtual bool Next();
    virtual bool Previous();
    virtual void Remove(int index);
    virtual void RemoveValue(int value);
    virtual int GetIndex();
    virtual void SetIndex(int index);
    virtual int FindValue(int value);
    virtual void SelectValue(int value);
    virtual void SetValueAt(int index, int value) { mValues[index] = value; }
    virtual int GetValueAt(int index) { return mValues[index]; }
    virtual int GetValue() { return GetValueAt(GetIndex()); }
    virtual void SetValue(int value) { SetValueAt(GetIndex(), value); }
    virtual void AddTeam(int team);
    virtual void AddTeamByKey(unsigned int key);
    virtual void AddTeams(bool byTable);

private:
    int mUnk104;
    int mTextIds[66];
    int mValues[66];
    int mIsNumber;
    float mFirstNumber;
    float mLastNumber;
    float mStep;
    float mNumber;
    char mFormat[16];
};

#endif
