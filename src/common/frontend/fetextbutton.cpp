// fetextbutton.cpp: a line of text with a color for each state. See fetext.h.
#include "common/frontend/fetext.h"

extern "C" int fn_802D7EE4(int slot);

cFETextButton::cFETextButton(const char* name, int depth, bool visible, bool enabled, int x, int y,
                             int width, int height, int offsetX, int offsetY, int font, int textId,
                             int alignment, bool wraps, int lineSpacing, const cFloatColor& color,
                             const cFloatColor& pressedColor, const cFloatColor& highlightedColor,
                             const cFloatColor& disabledColor, const cFloatColor& selectedColor,
                             bool editable, bool upperCase, bool flag8, bool flag9)
    : cFEText(name, depth, visible, enabled, x, y, width, height, offsetX, offsetY, font, textId,
              alignment, color, editable, wraps, lineSpacing, upperCase, flag8, flag9),
      mNormalColor(color), mHighlightedColor(highlightedColor), mPressedColor(pressedColor),
      mDisabledColor(disabledColor), mSelectedColor(selectedColor)
{
    mType = FEELEMENT_TEXT_BUTTON;
}

void cFETextButton::SetHighlighted(bool highlighted)
{
    cFEElement::SetHighlighted(highlighted);
    ShowStateColor();
}

void cFETextButton::SetEnabled(bool enabled)
{
    cFEElement::SetEnabled(enabled);
    ShowStateColor();
}

void cFETextButton::SetPressed(bool pressed)
{
    cFEElement::SetPressed(pressed);
    ShowStateColor();
}

void cFETextButton::SetSelected(bool selected)
{
    cFEElement::SetSelected(selected);
    ShowStateColor();
}

void cFETextButton::ShowStateColor()
{
    SetPulsing(false);
    if (!mEnabled) {
        ShowColor(mDisabledColor);
    } else if (mSelected) {
        ShowColor(mSelectedColor);
    } else if (mHighlighted) {
        SetPulsing(true);
        ShowColor(mHighlightedColor);
    } else if (mPressed) {
        ShowColor(mPressedColor);
    } else {
        ShowColor(mNormalColor);
    }
}

// The highlighted color fades to the normal one and back, half a second each way.
void cFETextButton::Update()
{
    if (IsPulsing()) {
        int step = cFEManager::sFrameCount % 30;
        float amount = step / 30.0f;
        int down = (cFEManager::sFrameCount / 30) % 2;
        if (!down)
            amount = 1.0f - amount;
        cFloatColor change = mHighlightedColor - mNormalColor;
        change = change * amount;
        cFloatColor color = mHighlightedColor - change;
        ShowColor(color);
    }
}

bool cFETextButton::CheckPointer(cFEScreen* screen)
{
    if (IsPointedAt())
        fn_802D7EE4(GetId());
    fn_802D7EE4(GetId());
    return cFEText::CheckPointer(screen);
}
