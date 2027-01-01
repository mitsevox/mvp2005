// fetextbutton.cpp: a line of text with a color for each state. See fetext.h.
#include "common/frontend/fetext.h"
#include "common/input/controllers.h"

// It starts in its normal color.
cFETextButton::cFETextButton(const char* name, int depth, bool visible, bool enabled, int x, int y,
                             int width, int height, int offsetX, int offsetY, int font, int textId,
                             int alignment, bool wraps, int lineSpacing, const cFloatColor& color,
                             const cFloatColor& pressedColor, const cFloatColor& highlightedColor,
                             const cFloatColor& disabledColor, const cFloatColor& selectedColor,
                             bool editable, bool upperCase, bool absolute, bool keepsX)
    : cFEText(name, depth, visible, enabled, x, y, width, height, offsetX, offsetY, font, textId,
              alignment, color, editable, wraps, lineSpacing, upperCase, absolute, keepsX),
      mNormalColor(color), mHighlightedColor(highlightedColor), mPressedColor(pressedColor),
      mDisabledColor(disabledColor), mSelectedColor(selectedColor)
{
    mType = FEELEMENT_TEXT_BUTTON;
}

// The text takes the color of its new state.
void cFETextButton::SetHighlighted(bool highlighted)
{
    cFEElement::SetHighlighted(highlighted);
    ShowStateColor();
}

// The text takes the color of its new state.
void cFETextButton::SetEnabled(bool enabled)
{
    cFEElement::SetEnabled(enabled);
    ShowStateColor();
}

// The text takes the color of its new state.
void cFETextButton::SetPressed(bool pressed)
{
    cFEElement::SetPressed(pressed);
    ShowStateColor();
}

// The text takes the color of its new state.
void cFETextButton::SetSelected(bool selected)
{
    cFEElement::SetSelected(selected);
    ShowStateColor();
}

// Of several states the first one here decides. Only the highlighted color pulses.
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

// The GameCube has no pointer to press the text with.
bool cFETextButton::CheckPointer(cFEScreen* screen)
{
    if (IsPointedAt())
        GetControllerBackendWord(GetId());
    GetControllerBackendWord(GetId());
    return cFEText::CheckPointer(screen);
}
