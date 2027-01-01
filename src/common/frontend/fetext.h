// fetext.h: the lines of text on a menu screen ("Text" and "TextButton" in the element type table;
// "TextList" is in fetextlist.h). The class names are EA's type names with the front end's prefix;
// the rest is ours (evidence.tsv).
#ifndef FETEXT_H
#define FETEXT_H

#include "common/clamp.h"
#include "common/frontend/feelement.h"
#include "common/frontend/femanager.h"
#include "gc/exception/floatcolor.h"
#include "realcore/realmem.h"

enum eFETextAlignment {
    FETEXT_LEFT,
    FETEXT_CENTER,
    FETEXT_RIGHT
};

// What becomes of a text that is wider than its element.
enum eFETextCut {
    FETEXT_CUT_OFF,
    FETEXT_CUT_WITH_DOTS
};

struct FONT;

// Where the first letter of a text starts and how wide the text is, on a screen of 640 pixels.
void MeasureText(const unsigned short* text, FONT* font, float* left, float* width);
// How many letters of a text go on its first line.
int MeasureLine(const unsigned short* text, float limit, FONT* font, int space, int,
                bool breaksWords);

// One line of text. In progress: virtual functions named by their slot are not read yet.
class cFEText : public cFEElement {
public:
    cFEText(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
            int height, int offsetX, int offsetY, int font, int textId, int alignment,
            const cFloatColor& color, bool editable, bool wraps, int lineSpacing, bool upperCase,
            bool absolute, bool keepsX);

    virtual ~cFEText();

    virtual void Draw();
    virtual bool CheckPointer(cFEScreen* screen);
    virtual bool TakesValue(int value);
    virtual void SetWidth(int width)
    {
        mWidth = width;
        mAlignedLeft = AlignLeft(GetText());
    }

    // What the line says: 16-bit text, the id of a line in the language file, or plain text.
    virtual void SetText(const unsigned short* text);
    virtual void SetTextId(int id);
    virtual void SetText(const char* text);
    virtual const unsigned short* GetText();
    virtual int GetTextId() { return mTextId; }
    virtual void SetFont(int font)
    {
        mFont = font;
        mAlignedLeft = AlignLeft(GetText());
    }
    virtual int GetFont() { return mFont; }

    virtual void SetTextColor(const cFloatColor& color)
    {
        mColor = color;
        mColor.SetAlpha(GetAlpha());
    }
    virtual int GetPackedColor() { return mColor.PackRgba(); }
    virtual cFloatColor GetTextColor() { return mColor; }
    virtual int GetLineSpacing() { return mLineSpacing; }
    // How high the lines of a text that wraps are together.
    virtual int GetWrappedHeight() { return DrawWrapped(false); }
    virtual void SetAlignment(int alignment)
    {
        mAlignment = alignment;
        mAlignedLeft = AlignLeft(GetText());
    }
    virtual int GetOffsetX() { return mOffsetX; }
    virtual int GetOffsetY() { return mOffsetY; }
    virtual void SetAlpha(float alpha)
    {
        cFEElement::SetAlpha(alpha);
        mColor.SetAlpha(alpha);
    }
    virtual void SetBlendAlpha(float value) { SetAlpha(value); }
    virtual void SetUnreadNumber(int value) { mUnreadNumber = value; }
    // Whether a player is typing in it.
    virtual bool IsEditing() { return mEditable && mHighlighted; }
    // Whether a text that is too wide is cut, and how (eFETextCut).
    virtual void SetCut(bool cut, int how);
    virtual void SetCursor(int position, int value)
    {
        mCursor = position;
        mUnk88 = value;
    }
    // Draws the text on as many lines as it takes, or only counts them. Returns their height.
    virtual int DrawWrapped(bool draw);
    virtual int GetMemorySize() { return mText ? MEM_size(mText) : 0; }
    virtual unsigned short* GetBuffer() { return mText; }

    void ShowColor(cFloatColor color) { SetTextColor(color); }

    // Whether a line may end in the middle of a word.
    void SetBreaksWords(bool breaksWords) { mBreaksWords = breaksWords; }
    // Where the text starts in the element's width, for the way it is aligned.
    int AlignLeft(const unsigned short* text); // 0x800D43F0

private:
    int GetEditable() const { return mEditable; }

    unsigned short* mText;
    int mTextId; // -1 when the text was given directly.
    int mFont;
    cFloatColor mColor;           // 0x4C
    int mOffsetX;                 // 0x5C
    int mOffsetY;                 // 0x60
    int mAlignment;               // 0x64 eFETextAlignment
    unsigned int mEditable : 1;   // a field that a player types in: it keeps one large buffer
    unsigned int mWraps : 1;
    unsigned int mUpperCase : 1;
    unsigned int mUnkBit3 : 1;
    unsigned int mUnkBits : 28;
    int mUnreadNumber;            // 0x6C
    unsigned int mCut : 1;        // 0x70
    unsigned int mHasDrawnLine : 1;
    unsigned int mBreaksWords : 1;
    unsigned int mUnkBits70 : 29;
    int mLineSpacing;             // 0x74 added to the font's
    int mCursor;                  // 0x78
    int mAlignedLeft;             // 0x7C
    int mCapacity;                // 0x80 of mText, in characters
    int mCutKind;                 // 0x84 eFETextCut
    int mUnk88;                   // 0x88
};

// A line of text with a color for each of its states.
class cFETextButton : public cFEText {
public:
    cFETextButton(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                  int height, int offsetX, int offsetY, int font, int textId, int alignment,
                  bool wraps, int lineSpacing, const cFloatColor& color,
                  const cFloatColor& pressedColor, const cFloatColor& highlightedColor,
                  const cFloatColor& disabledColor, const cFloatColor& selectedColor,
                  bool editable, bool upperCase, bool absolute, bool keepsX);

    virtual void Update();
    virtual void SetHighlighted(bool highlighted);
    virtual void SetPressed(bool pressed);
    virtual void SetEnabled(bool enabled);
    virtual void SetSelected(bool selected);
    virtual bool CheckPointer(cFEScreen* screen);

    // Takes the color of the state the button is in.
    virtual void ShowStateColor();

    // Gives the button one color for each state that the player can bring it into.
    void SetColors(const cFloatColor& color)
    {
        mNormalColor = color;
        mPressedColor = color;
        mHighlightedColor = color;
    }
    // The colors of the button when it is not picked and when it is.
    void SetNormalColor(const cFloatColor& color) { mNormalColor = color; }
    void SetHighlightedColor(const cFloatColor& color) { mHighlightedColor = color; }
    void SetSelectedColor(const cFloatColor& color) { mSelectedColor = color; }

private:
    cFloatColor mNormalColor;      // 0x8C
    cFloatColor mHighlightedColor; // 0x9C
    cFloatColor mPressedColor;     // 0xAC
    cFloatColor mDisabledColor;    // 0xBC
    cFloatColor mSelectedColor;    // 0xCC
};

#endif
