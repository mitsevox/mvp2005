// fetext.cpp: a line of text on a menu screen. See fetext.h.
#include "common/frontend/fetext.h"

#include "common/assetmanager/assetmanager.h"
#include "common/database/databaselocale.h"
#include "common/frontend/femanager.h"
#include "realcore/realstd/ustr.h"
#include "realgraph/realfont/font.h"
#include "unk/native_render_api.h"

#include <ctype.h>
#include <string.h>

extern "C" int fn_802D7EE4(int slot);
// An empty text.
extern unsigned short lbl_8061AC58[];

void MeasureText(const unsigned short* text, FONT* font, float* left, float* width);

// A field that a player types in has room for 399 letters. Other texts get it as needed.
cFEText::cFEText(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                 int height, int offsetX, int offsetY, int font, int textId, int alignment,
                 const cFloatColor& color, bool editable, bool wraps, int lineSpacing,
                 bool upperCase, bool flag8, bool flag9)
    : cFEElement(name, FEELEMENT_TEXT, depth, visible, enabled, x, y, width, height, flag8, flag9,
                 0, 1.0f),
      mText(0), mTextId(-1), mFont(font), mColor(color), mOffsetX(offsetX), mOffsetY(offsetY),
      mAlignment(alignment), mEditable(editable), mWraps(wraps), mUnkBit3(false), mUnk6C(15)
{
    mUpperCase = upperCase;
    mCut = false;
    mHasDrawnLine = false;
    mBreaksWords = false;
    mCapacity = 0;
    mCutKind = FETEXT_CUT_OFF;
    mUnk88 = 0;
    mLineSpacing = lineSpacing;
    if (mEditable) {
        mText = new ((cMemHeap*)((unsigned int)cFEManager::Get()->GetScreenHeap() | 0x100))
            unsigned short[399];
        mCapacity = 399;
        mUnk88 = 0;
        mCursor = -2;
        cFEText::SetText("");
    } else {
        cFEText::SetTextId(textId);
    }
}

// Frees the letters the element keeps.
cFEText::~cFEText()
{
    if (mText) {
        delete[] mText;
        mText = 0;
    }
}

// Without the dots, a text that may be cut loses its last letter even when it fits.
void cFEText::Draw()
{
    if (!mVisible)
        return;
    float pixelWidth = cFEManager::Get()->GetPixelWidth();
    float pixelHeight = cFEManager::Get()->GetPixelHeight();
    if (mWraps) {
        DrawWrapped(true);
        return;
    }
    int left = mAlignedLeft;
    const unsigned short* text = GetText();
    unsigned short buffer[400];
    if (mCut) {
        FONT* font = lbl_8061E978->GetFont(mFont);
        float unused;
        float width;
        switch (mCutKind) {
        case FETEXT_CUT_OFF: {
            unsigned short shortened[400];
            USTR_strcpy(shortened, text);
            do {
                shortened[USTR_strlen(shortened) - 1] = 0;
                MeasureText(shortened, font, &unused, &width);
            } while (width > mWidth && USTR_strlen(shortened) > 0);
            USTR_strcpy(buffer, shortened);
            text = buffer;
            break;
        }
        case FETEXT_CUT_WITH_DOTS: {
            MeasureText(text, font, &unused, &width);
            if (width > mWidth) {
                unsigned short dots[400];
                unsigned short shortened[400];
                float dotsWidth = 0.0f;
                USTR_frombytes(dots, (const unsigned char*)"...");
                MeasureText(dots, font, &unused, &dotsWidth);
                USTR_strcpy(shortened, text);
                do {
                    shortened[USTR_strlen(shortened) - 1] = 0;
                    MeasureText(shortened, font, &unused, &width);
                } while (width + dotsWidth > mWidth && USTR_strlen(shortened) > 0);
                USTR_substitute2(buffer, lbl_8061977C->GetText(9012), shortened, dots);
                text = buffer;
            }
            break;
        }
        }
        left = AlignLeft(text);
    }
    if (text) {
        if (mColor.GetColor().w > 0.0f) {
            if (*text)
                cRenderManager::Get()->DrawText(text, (mX + left + mOffsetX) * pixelWidth,
                                                (mY + mOffsetY) * pixelHeight, mLayer,
                                                GetPackedColor(), mFont);
        }
    }
}

// A line of the language file is read from the file each time, unless it is shown in capitals.
const unsigned short* cFEText::GetText()
{
    if (mEditable || mTextId == -1 || mUpperCase)
        return mText ? mText : lbl_8061AC58;
    return lbl_8061977C->GetText(mTextId);
}

// A field and a text in capitals take a copy of the line. -1 takes the text away.
void cFEText::SetTextId(int id)
{
    if (id == mTextId)
        return;
    if (id == -1) {
        mTextId = id;
        if (mText && !GetEditable()) {
            delete[] mText;
            mText = 0;
        }
    } else if (mUpperCase || GetEditable()) {
        const unsigned short* text = lbl_8061977C->GetText(id);
        SetText(text);
        mTextId = id;
        if (mEditable)
            mTextId = -1;
    } else {
        mTextId = id;
        mAlignedLeft = AlignLeft(GetText());
    }
}

// Only plain letters have a capital here: accented ones stay as they are.
void cFEText::SetText(const unsigned short* text)
{
    mTextId = -1;
    int length = USTR_strlen(text) + 1;
    if (mUpperCase) {
        unsigned short upper[399];
        for (int i = 0; i < length; ++i) {
            if (text[i] <= 127)
                upper[i] = toupper(text[i]);
            else
                upper[i] = text[i];
        }
        if (!mText || USTR_strcmp(upper, mText)) {
            if (!mEditable && length > mCapacity) {
                if (mText)
                    delete[] mText;
                length = MAX(length, 16);
                mText = new ((cMemHeap*)((unsigned int)cFEManager::Get()->GetScreenHeap() | 0x100))
                    unsigned short[length];
                mCapacity = length;
            }
            USTR_strcpy(mText, upper);
        }
    } else {
        if (!mText || USTR_strcmp(text, mText)) {
            if (!mEditable && length > mCapacity) {
                if (mText)
                    delete[] mText;
                length = MAX(length, 16);
                mText = new ((cMemHeap*)((unsigned int)cFEManager::Get()->GetScreenHeap() | 0x100))
                    unsigned short[length];
                mCapacity = length;
            }
            USTR_strcpy(mText, text);
        }
    }
    mAlignedLeft = AlignLeft(GetText());
}

// The text is made 16-bit first.
void cFEText::SetText(const char* text)
{
    unsigned short wide[400];
    USTR_frombytes(wide, (const unsigned char*)text);
    SetText(wide);
}

// How wide a text is, in the 640 pixels that the elements are placed on. The last letter counts with
// the room it takes in a line, which can be more or less than its picture.
void MeasureText(const unsigned short* text, FONT* font, float* left, float* width)
{
    FONT_getrect16(font, text, left, 0, width, 0);
    int length = USTR_strlen(text);
    if (length > 0) {
        const FONTCHAR* letter = FONT_getchar(font, text[length - 1]);
        if (letter) {
            int advance = FONT_getadvance(font, letter);
            *width -= letter->width;
            *width += advance;
        }
    }
    float screenWidth = 640.0f;
    if (lbl_8061FEDC->GetWideAspectMode() && !lbl_8061FEDC->GetWideAspectOverride())
        screenWidth = 960.0f;
    float scale = 640.0f / screenWidth;
    *width *= scale;
    *left *= scale;
}

// The letters' own space on the left is taken off, so that the picture of the text is in the
// middle or at the right.
int cFEText::AlignLeft(const unsigned short* text)
{
    if (mAlignment == FETEXT_LEFT)
        return 0;
    float left;
    float width;
    MeasureText(text, lbl_8061E978->GetFont(mFont), &left, &width);
    int offset = 0;
    switch (mAlignment) {
    case FETEXT_LEFT:
        break;
    case FETEXT_CENTER:
        offset = (int)((mWidth - width) * 0.5f);
        offset -= (int)left;
        break;
    case FETEXT_RIGHT:
        offset = (int)(mWidth - width);
        offset -= (int)left;
        break;
    }
    return offset;
}

// The GameCube has no pointer to pick a field with.
bool cFEText::CheckPointer(cFEScreen* screen)
{
    if (mEditable && mEnabled)
        fn_802D7EE4(GetId());
    return false;
}

// No text on the GameCube takes the value.
bool cFEText::Unk0B8(int value)
{
    return false;
}

// How much of a text goes on its first line: up to a "\n" that is written out, or as many words as
// fit. The spaces before the break are left off.
int MeasureLine(const unsigned short* text, float limit, FONT* font, int space, int,
                bool breaksWords)
{
    int i = 0;
    while (text[i]) {
        if ((i == 0 || text[i - 1] != '\\') && text[i] == '\\' && text[i + 1] == 'n')
            return i + 2;
        unsigned short line[400];
        USTR_strncpy(line, text, i + 1);
        line[i + 1] = 0;
        float width;
        FONT_getrect16(font, line, 0, 0, &width, 0);
        float screenWidth = 640.0f;
        if (lbl_8061FEDC->GetWideAspectMode() && !lbl_8061FEDC->GetWideAspectOverride())
            screenWidth = 960.0f;
        width *= 640.0f / screenWidth;
        if (text[i]) {
            if (!(width > limit)) {
                ++i;
                continue;
            }
            int end = i;
            while (i > 0) {
                if (text[i] == space) {
                    while (text[i - 1] == space)
                        --i;
                    break;
                }
                --i;
            }
            if (i == 0 || breaksWords)
                i = end;
        }
        while (text[i - 1] == space && i > 0)
            --i;
        break;
    }
    return i;
}

// A backslash takes the letter after it away with it, except that two of them draw one.
int cFEText::DrawWrapped(bool draw)
{
    int screenWidth = cFEManager::Get()->GetScreenWidth();
    int screenHeight = cFEManager::Get()->GetScreenHeight();
    unsigned short line[400];
    unsigned short plain[400];
    const unsigned short* text = GetText();
    float y = 0.0f;
    float width = mWidth;
    FONT* font = lbl_8061E978->GetFont(mFont);
    if (draw)
        mHasDrawnLine = false;
    USTR_frombytes(line, (const unsigned char*)" ");
    int space = line[0];
    USTR_frombytes(line, (const unsigned char*)"~");
    int tilde = line[0];
    while (*text) {
        int length = MeasureLine(text, width, font, space, tilde, mBreaksWords);
        USTR_strncpy(line, text, length);
        line[length] = 0;
        int count = 0;
        for (int i = 0; i < length; ++i) {
            if (line[i] == '\\') {
                ++i;
                if (line[i] == '\\')
                    plain[count++] = '\\';
            } else if (line[i] == 0xA0) {
                plain[count++] = ' ';
            } else {
                plain[count++] = line[i];
            }
        }
        plain[count] = 0;
        int left = AlignLeft(plain);
        if (draw && plain[0])
            cRenderManager::Get()->DrawText(plain, (float)(mX + left + mOffsetX) / screenWidth,
                                            (mY + mOffsetY + y) / screenHeight, mLayer,
                                            GetPackedColor(), mFont);
        text += length;
        while (*text == ' ')
            ++text;
        if (draw)
            mHasDrawnLine = true;
        float lineHeight = FONT_getlineadvance(lbl_8061E978->GetFont(mFont));
        lineHeight += mLineSpacing;
        y += lineHeight;
    }
    return (int)y;
}

// how is an eFETextCut.
void cFEText::SetCut(bool cut, int how)
{
    mCut = cut;
    mCutKind = how;
}
