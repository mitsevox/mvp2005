#include "common/frontend/fepopup.h"

#include "common/assetmanager/assetmanager.h"
#include "common/calendar.h"
#include "common/clamp.h"
#include "common/database/databaselocale.h"
#include "common/database/season.h"
#include "common/frontend/febutton.h"
#include "common/frontend/feframe.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"

// Nothing is asked yet.
cFEPopup::cFEPopup(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFEOverlay(name, false, enabled, x, y, width, height, layer) {
    mCallback = 0;
    mMayLeave = 0;
    mOnDone = 0;
    mOnFrame = 0;
    mOnTimeUp = 0;
    mPad = PAD_ANY;
    mAnswerPad = -1;
    mKind = KIND_NORMAL;
    mChoiceCount = 0;
    mWidth = 0;
    mEndFrame = 0;
    mSeconds = 0.0f;
    mUnk310 = 0;
    mWaitOver = false;
    mDrawn = 0;
    mSkipSound = 0;
    mAlignment = 1;
    mText = 0;
    mSavedCount = 0;
    mAreaX = 0;
    mAreaY = 0;
    mAreaWidth = 0;
    mAreaHeight = 0;
    SetEnabled(false);
    SetVisible(false);
}

// Lets go of the text and of the kept boxes.
cFEPopup::~cFEPopup() {
    if (!HasNoSaved())
        ClearSaved();
    if (mText)
        delete mText;
}

// The layouts with pictures say where the box may be. The others leave it the whole screen.
void cFEPopup::Init() {
    cFEScreen::Init();
    mAreaWidth = cFEManager::Get()->GetScreenWidth();
    mAreaHeight = cFEManager::Get()->GetScreenHeight();
    if (Find("ART", true)) {
        cFEGroup* group = Get("POPUPGRP", true)->AsGroup();
        mAreaX = group->mX;
        mAreaY = group->mY;
        mAreaWidth = group->mWidth;
        mAreaHeight = group->mHeight;
    }
}

// Nothing of its own.
void cFEPopup::OnEnter() {
    cFEOverlay::OnEnter();
}

// Remembers whether the player sees it: the time of a box that waits starts when they do.
void cFEPopup::Draw() {
    cFEOverlay::Draw();
    int visible = mVisible;
    if (visible)
        mDrawn = 1;
    else
        mDrawn = 0;
}

// During a game the button picks a line as well.
bool cFEPopup::OnButton4(int pad) {
    bool used;
    if (!cFEManager::Get()->GetInGame()) {
        used = false;
    } else {
        OnAccept(pad);
        used = true;
    }
    return used;
}

// Picks the selected line. A box that only tells something can be closed while the game saves.
bool cFEPopup::OnAccept(int pad) {
    bool used = false;
    if (IsPadAllowed(pad) && mKind != KIND_WAIT && mChoiceCount > 0) {
        mUnk310 = 0;
        Choose(Get("GRID", true)->AsGridGroup()->GetRow(), pad);
        used = true;
    } else if (IsPadAllowed(pad) && mKind != KIND_WAIT && mIsSaving) {
        mUnk310 = 0;
        Choose(0, pad);
        used = true;
    }
    return used;
}

// The answer comes from the controller that may give it.
void cFEPopup::ChooseSelected() {
    if (mChoiceCount > 0) {
        mUnk310 = 0;
        Choose(Get("GRID", true)->AsGridGroup()->GetRow(), mPad);
    }
}

// Closes the box if its owner lets it go without an answer.
bool cFEPopup::OnBack(int pad) {
    if (IsPadAllowed(pad) && mKind != KIND_WAIT && Leave()) {
        if (!mSkipSound && HasCloseSound())
            FrontendAudio::Get()->Play(160);
        mSkipSound = 0;
        SetClosed(true);
    }
    return true;
}

// Hides the box and hands the owner the answer.
void cFEPopup::Choose(int choice, int pad) {
    mAnswerPad = pad;
    SetClosed(true);
    if (!mSkipSound && HasCloseSound())
        FrontendAudio::Get()->Play(157);
    mSkipSound = 0;
    mCallback(choice, mOwner);
}

// Asks the owner first.
bool cFEPopup::Leave() {
    bool left;
    if (!mMayLeave()) {
        left = false;
    } else {
        Close();
        left = true;
    }
    return left;
}

// Moves the selection.
bool cFEPopup::OnUp(int pad) {
    bool used = false;
    if (IsPadAllowed(pad)) {
        Get("GRID", true)->AsGridGroup()->OnUp();
        used = true;
    }
    return used;
}

// The selection stops.
bool cFEPopup::OnUpReleased(int pad) {
    bool used = false;
    if (IsPadAllowed(pad)) {
        Get("GRID", true)->AsGridGroup()->OnUpReleased();
        used = true;
    }
    return used;
}

// Moves the selection.
bool cFEPopup::OnDown(int pad) {
    bool used = false;
    if (IsPadAllowed(pad)) {
        Get("GRID", true)->AsGridGroup()->OnDown();
        used = true;
    }
    return used;
}

// The selection stops.
bool cFEPopup::OnDownReleased(int pad) {
    bool used = false;
    if (IsPadAllowed(pad)) {
        Get("GRID", true)->AsGridGroup()->OnDownReleased();
        used = true;
    }
    return used;
}

// Picks the line under the pointer.
bool cFEPopup::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == Get("GRID", true)->AsGridGroup()) {
        Choose(column, -1);
        return true;
    }
    return false;
}

// Shows the parts of the layout that belong to a kind of box. A box that waits is seen for at least
// a fifth of a second.
void cFEPopup::SetKind(int kind, float seconds) {
    mKind = kind;
    if (Find("ART", true)) {
        switch (mKind) {
        case KIND_NORMAL:
            Get("NORMAL", true)->SetVisible(true);
            Get("REWARD", true)->SetVisible(false);
            Get("SAVEANIM", true)->SetVisible(mIsSaving);
            break;
        case KIND_REWARD:
            Get("NORMAL", true)->SetVisible(false);
            Get("REWARD", true)->SetVisible(true);
            Get("SAVEANIM", true)->SetVisible(false);
            break;
        case KIND_WAIT:
            Get("NORMAL", true)->SetVisible(true);
            Get("REWARD", true)->SetVisible(false);
            Get("SAVEANIM", true)->SetVisible(seconds > 0.0f);
            mSeconds = MAX(seconds, 0.2f);
            break;
        }
    }
}

// Sets the box up with lines of the language file.
void cFEPopup::Set(cFEMenuScreen* owner, cFEPopupCallback callback, cFEPopupBackCallback mayLeave,
                   int textId, int choiceCount, int width, int alignment, int choice1, int choice2,
                   int choice3, int choice4, int withDate, bool isSaving) {
    Reset();
    mIsSaving = isSaving;
    SetKind(KIND_NORMAL, 0.0f);
    SetEnabled(false);
    SetVisible(false);
    mCallback = callback;
    SetMayLeave(mayLeave);
    SetOwner(owner);
    cFEGridGroup* grid = Get("GRID", true)->AsGridGroup();
    grid->SetRowCount(choiceCount, false);
    grid->Init();
    mAlignment = alignment;
    mChoiceCount = choiceCount;
    SetTexts(textId ? gLocale->GetText(textId) : 0, choiceCount,
             choice1 ? gLocale->GetText(choice1) : 0,
             choice2 ? gLocale->GetText(choice2) : 0,
             choice3 ? gLocale->GetText(choice3) : 0,
             choice4 ? gLocale->GetText(choice4) : 0, withDate);
    ShowTexts();
    if (Find("ART", true))
        Arrange(1, 25, 4, 12, 12, 12, width);
    else
        Arrange(0, 25, 12, 12, 12, 0, width);
    Center();
}

// Sets the box up with texts.
void cFEPopup::Set(cFEMenuScreen* owner, cFEPopupCallback callback, cFEPopupBackCallback mayLeave,
                   const unsigned short* text, int choiceCount, int width, int alignment,
                   const unsigned short* choice1, const unsigned short* choice2,
                   const unsigned short* choice3, const unsigned short* choice4, int withDate,
                   bool isSaving) {
    Reset();
    mIsSaving = isSaving;
    SetKind(KIND_NORMAL, 0.0f);
    SetEnabled(false);
    SetVisible(false);
    mCallback = callback;
    SetMayLeave(mayLeave);
    SetOwner(owner);
    cFEGridGroup* grid = Get("GRID", true)->AsGridGroup();
    grid->SetRowCount(choiceCount, false);
    grid->Init();
    mAlignment = alignment;
    mChoiceCount = choiceCount;
    SetTexts(text, choiceCount, choice1, choice2, choice3, choice4, withDate);
    ShowTexts();
    if (Find("ART", true))
        Arrange(1, 25, 4, 12, 12, 12, width);
    else
        Arrange(0, 25, 12, 12, 12, 0, width);
    Center();
}

// Only the look is different.
void cFEPopup::SetReward(cFEMenuScreen* owner, cFEPopupCallback callback,
                         cFEPopupBackCallback mayLeave, const unsigned short* text, int choiceCount,
                         int width, int alignment, const unsigned short* choice1,
                         const unsigned short* choice2, const unsigned short* choice3,
                         const unsigned short* choice4, int withDate) {
    Set(owner, callback, mayLeave, text, choiceCount, width, alignment, choice1, choice2, choice3,
        choice4, withDate, 0);
    SetKind(KIND_REWARD, 0.0f);
}

// A box without lines.
void cFEPopup::SetWait(cFEMenuScreen* owner, cFEPopupWaitCallback onFrame,
                       cFEPopupWaitCallback onDone, cFEPopupWaitCallback onTimeUp, int textId,
                       int width, float seconds, int alignment) {
    Reset();
    SetEnabled(false);
    SetVisible(false);
    SetKind(KIND_WAIT, seconds);
    mOnDone = onDone;
    mOnFrame = onFrame;
    mOnTimeUp = onTimeUp;
    SetOwner(owner);
    cFEGridGroup* grid = Get("GRID", true)->AsGridGroup();
    grid->SetRowCount(0, false);
    grid->Init();
    mAlignment = alignment;
    mChoiceCount = 0;
    SetTexts(textId ? gLocale->GetText(textId) : 0, 0, 0, 0, 0, 0, 0);
    ShowTexts();
    if (Find("ART", true))
        Arrange(1, 25, 4, 12, 12, 12, width);
    else
        Arrange(0, 25, 12, 12, 12, 0, width);
    Center();
}

// Sets the box up again as it was when Save kept it. Open shows it. Whether a box was kept at all is
// not tested.
void cFEPopup::Restore(int age) {
    Reset();
    SetEnabled(false);
    SetVisible(false);
    Saved* saved = new ((cMemHeap*)0x100) Saved;
    TakeSaved(saved, age);
    mCallback = saved->mCallback;
    SetMayLeave(saved->mMayLeave);
    mOnDone = saved->mOnDone;
    mOnFrame = saved->mOnFrame;
    SetOwner(saved->mOwner);
    SetKind(saved->mKind, saved->mSeconds);
    cFEGridGroup* grid = Get("GRID", true)->AsGridGroup();
    grid->SetRowCount(saved->mChoiceCount, false);
    grid->Init();
    mAlignment = saved->mAlignment;
    mChoiceCount = saved->mChoiceCount;
    SetTexts(saved->mText, saved->mChoiceCount, saved->mChoiceTexts[0], saved->mChoiceTexts[1],
             saved->mChoiceTexts[2], saved->mChoiceTexts[3], 0);
    ShowTexts();
    if (Find("ART", true))
        Arrange(1, 25, 4, 12, 12, 12, saved->mWidth);
    else
        Arrange(0, 25, 12, 12, 12, 0, saved->mWidth);
    Center();
    delete saved;
}

// Keeps copies of the text and of the lines. Text 9107 of the language file joins the text with
// today's date when the box is to show it. A line is cut after 64 letters, but only once all of it
// has been copied, so that a longer one runs into what comes after it. How many lines there are it
// takes from mChoiceCount, not from choiceCount.
void cFEPopup::SetTexts(const unsigned short* text, int choiceCount, const unsigned short* choice1,
                        const unsigned short* choice2, const unsigned short* choice3,
                        const unsigned short* choice4, int withDate) {
    if (mText) {
        delete mText;
        mText = 0;
    }
    if (text) {
        if (withDate) {
            PackedCalendarDate today = GetDayDate(cSeason::Get()->GetCurrentDay());
            unsigned short date[40];
            FormatDate(&today, date, 0);
            int length = USTR_strlen(text) + USTR_strlen(date) +
                         USTR_strlen(gLocale->GetText(9107)) + 2;
            mText = new ((cMemHeap*)0x100) unsigned short[length];
            unsigned short* copy = new ((cMemHeap*)0x100) unsigned short[USTR_strlen(text) + 1];
            USTR_strcpy(copy, text);
            USTR_substitute2(mText, gLocale->GetText(9107), date, copy);
            delete copy;
        } else {
            mText = new ((cMemHeap*)0x100) unsigned short[USTR_strlen(text) + 1];
            USTR_strcpy(mText, text);
        }
    } else {
        mText = 0;
    }
    if (mChoiceCount <= 0)
        return;
    int length = USTR_strlen(choice1);
    USTR_strncpy(mChoiceTexts[0], choice1, length);
    mChoiceTexts[0][MAX_CHOICE_LENGTH] = 0;
    if (mChoiceCount <= 1)
        return;
    length = USTR_strlen(choice2);
    USTR_strncpy(mChoiceTexts[1], choice2, length);
    mChoiceTexts[1][MAX_CHOICE_LENGTH] = 0;
    if (mChoiceCount <= 2)
        return;
    length = USTR_strlen(choice3);
    USTR_strncpy(mChoiceTexts[2], choice3, length);
    mChoiceTexts[2][MAX_CHOICE_LENGTH] = 0;
    if (mChoiceCount <= 3)
        return;
    length = USTR_strlen(choice4);
    USTR_strncpy(mChoiceTexts[3], choice4, length);
    mChoiceTexts[3][MAX_CHOICE_LENGTH] = 0;
}

// Fills the text and the lines. A blank keeps the text's place when there is none.
void cFEPopup::ShowTexts() {
    cFEText* text = Get("MAINTEXT", true)->AsText();
    text->SetAlignment(mAlignment);
    if (mText)
        text->SetText(mText);
    else
        text->SetText(" ");
    Get("OPTION0", true)->AsTextButton()->SetText(mChoiceTexts[0]);
    Get("OPTION1", true)->AsTextButton()->SetText(mChoiceTexts[1]);
    Get("OPTION2", true)->AsTextButton()->SetText(mChoiceTexts[2]);
    Get("OPTION3", true)->AsTextButton()->SetText(mChoiceTexts[3]);
}

// The font of a text.
inline FONT* GetTextFont(cFEText* text) {
    cAssetManager* assets = gAssetManager;
    return assets->GetFont(text->GetFont());
}

// Makes the box as wide and as high as its text and its lines need, and puts them in their places.
// A box that is too flat for its text becomes narrower and one that is too tall becomes wider, a
// step at a time. In the look with pictures that is done only for a text that is wider than the
// lines, and never for a width that the caller gives. In the other look a given width can still
// grow, and nothing stops it at the largest one.
void cFEPopup::Arrange(int hasArt, int textGap, int choiceGap, int top, int bottom, int side,
                       int width) {
    cFEElement* frame = 0;
    int centerX;
    int centerY;
    bool grown = false;
    int height;
    cFEText* text = Get("MAINTEXT", true)->AsText();
    cFEText* options[MAX_CHOICES] = {
        Get("OPTION0", true)->AsText(), Get("OPTION1", true)->AsText(),
        Get("OPTION2", true)->AsText(), Get("OPTION3", true)->AsText()};
    centerX = mAreaWidth / 2;
    centerY = mAreaHeight / 2;
    cFEGridGroup* grid = Get("GRID", true)->AsGridGroup();
    if (hasArt) {
        float left;
        float optionWidth;
        float widest = 0.0f;
        float textWidth = 0.0f;
        int lineHeight = 0;
        cFEElement* animation = GetPath("POPUPGRP/SAVEANIM/BASEBALL");
        int buttonWidth = Get("PLAYNOWBUT", true)->AsButton()->mWidth;
        frame = Get("FRAME", true);
        int textMargin = side + 2 * BORDER;
        int optionMargin = buttonWidth + (side + BORDER) * 2 + 10;
        int animationWidth = animation->mWidth * 2 + BORDER;
        int optionsWidth;
        int innerWidth;
        int optionX;
        int textX;
        widest = 0.0f;
        FONT* font = GetTextFont(options[0]);
        for (int i = 0; i < mChoiceCount; ++i) {
            MeasureText(options[i]->GetText(), font, &left, &optionWidth);
            if (widest < optionWidth)
                widest = optionWidth;
        }
        widest += optionMargin;
        MeasureText(text->GetText(), GetTextFont(text), &left, &textWidth);
        textWidth += textMargin;
        if (width != -1) {
            mWidth = width;
            mWidth = CLAMP(mWidth, MIN_WIDTH, MAX_WIDTH);
            optionsWidth = mWidth - optionMargin;
            innerWidth = mWidth - textMargin;
            optionX = centerX - (optionsWidth - buttonWidth + 10) / 2;
            if (mKind == KIND_WAIT && animation)
                innerWidth -= animationWidth;
            textX = mAreaX + (centerX - innerWidth / 2);
            text->SetWidth(innerWidth);
            height = 0;
            if (mText)
                height = text->GetWrappedHeight();
            height += top;
            height += bottom;
            height += 2 * BORDER;
            if (mChoiceCount > 0) {
                lineHeight = grid->Get("BACKING", true)->mHeight;
                height += mChoiceCount * lineHeight + (mChoiceCount - 1) * choiceGap;
            }
            if (mText && mChoiceCount)
                height += textGap;
        } else if (widest > textWidth) {
            mWidth = (int)widest;
            if (mKind == KIND_WAIT && animation)
                mWidth += animationWidth;
            mWidth = CLAMP(mWidth, MIN_WIDTH, MAX_WIDTH);
            optionsWidth = mWidth - optionMargin;
            innerWidth = mWidth - textMargin;
            optionX = centerX - (optionsWidth - buttonWidth + 10) / 2;
            if (mKind == KIND_WAIT && animation)
                innerWidth -= animationWidth;
            textX = mAreaX + (centerX - innerWidth / 2);
            text->SetWidth(innerWidth);
            height = 0;
            if (mText)
                height = text->GetWrappedHeight() + textGap;
            height += top;
            height += bottom;
            height += 2 * BORDER;
            lineHeight = grid->Get("BACKING", true)->mHeight;
            height += mChoiceCount * lineHeight + (mChoiceCount - 1) * choiceGap;
        } else {
            mWidth = (int)textWidth;
            if (mKind == KIND_WAIT && animation)
                mWidth += animationWidth;
            mWidth = CLAMP(mWidth, MIN_WIDTH, MAX_WIDTH);
            for (;;) {
                optionsWidth = mWidth - optionMargin;
                innerWidth = mWidth - textMargin;
                optionX = centerX - (optionsWidth - buttonWidth + 10) / 2;
                if ((mKind == KIND_WAIT || mIsSaving) && animation)
                    innerWidth -= animationWidth;
                textX = mAreaX + (centerX - innerWidth / 2);
                text->SetWidth(innerWidth);
                height = text->GetWrappedHeight();
                if (mChoiceCount) {
                    height += textGap;
                    lineHeight = grid->Get("BACKING", true)->mHeight;
                    height += mChoiceCount * lineHeight + (mChoiceCount - 1) * choiceGap;
                }
                height += top;
                height += bottom;
                height += 2 * BORDER;
                float shape;
                if (mKind == KIND_WAIT && animation)
                    shape = (float)(mWidth - animationWidth) / (float)height;
                else
                    shape = (float)mWidth / (float)height;
                if (shape > 2.2f && mWidth - WIDTH_STEP >= MAX((int)widest, MIN_WIDTH) && !grown) {
                    if (mWidth % WIDTH_STEP == 0)
                        mWidth -= WIDTH_STEP;
                    else
                        mWidth -= mWidth % WIDTH_STEP;
                } else if (shape < 1.2f && mWidth + WIDTH_STEP <= MAX_WIDTH) {
                    grown = true;
                    mWidth = mWidth / WIDTH_STEP * WIDTH_STEP + WIDTH_STEP;
                } else {
                    break;
                }
            }
        }
        if (height < MIN_HEIGHT)
            height = MIN_HEIGHT;
        else if (height > MAX_HEIGHT)
            height = MAX_HEIGHT;
        frame->SetWidth(mWidth);
        frame->SetX(mAreaX + (centerX - mWidth / 2));
        frame->SetHeight(height);
        int frameY = centerY - height / 2;
        frame->SetY(frameY);
        text->SetX(textX);
        if (mChoiceCount)
            text->SetY(frameY + top + BORDER);
        else
            text->SetY(centerY - text->GetWrappedHeight() / 2);
        int frameEnd = centerY + height / 2;
        for (int i = 0; i < mChoiceCount; ++i) {
            cFEGroup* cell = grid->GetCell(i, 0);
            cell->SetHeight(lineHeight);
            cell->SetX(mAreaX + (optionX - buttonWidth + 5));
            int y = frameEnd - (lineHeight + choiceGap) * (mChoiceCount - (i + 1)) - BORDER;
            cell->SetY(y - (lineHeight + bottom));
            int backingWidth = optionsWidth + buttonWidth + 5;
            cell->SetWidth(backingWidth);
            cell->GetType(FEELEMENT_TEXT_BUTTON, true)->SetWidth(optionsWidth);
            cell->GetType(FEELEMENT_TEXT_BUTTON, true)->SetX(mAreaX + optionX);
            cell->Get("BACKING", true)->AsButton()->SetAllWidths(backingWidth);
            cell->Get("BACKING", true)->SetX(mAreaX + (optionX - buttonWidth + 5));
            cell->Get("PLAYNOWBUT", true)->SetX(mAreaX + (optionX - buttonWidth));
        }
        if (animation) {
            animation->SetX(mAreaX + (centerX - mWidth / 2 + 2 * BORDER));
            animation->SetY(centerY - height / 2 + 2 * BORDER);
        }
        PlaceBackground(mWidth, height);
    } else {
        int minWidth = 0;
        cFEShape* first = Get("F1", true)->AsShape();
        cFEShape* last = Get("F9", true)->AsShape();
        mWidth = 0;
        first->SetX(160);
        first->SetY(161);
        last->SetX(438);
        last->SetY(284);
        frame = Get("FC1", true);
        int border = first->mWidth + last->mWidth;
        float measured;
        float shape;
        float textWidth; // not used
        float widest = 0.0f;
        float left;
        for (int i = 0; i < mChoiceCount; ++i) {
            MeasureText(options[i]->GetText(), GetTextFont(options[i]), &left, &measured);
            if (measured > widest) {
                widest = measured;
                minWidth = (int)measured + border;
                mWidth = minWidth;
            }
        }
        bool given = false;
        if (width != -1) {
            mWidth = width;
            given = true;
        } else {
            MeasureText(text->GetText(), GetTextFont(text), &left, &measured);
            if (measured > mWidth)
                mWidth = (int)measured + border;
        }
        if (mWidth < MIN_WIDTH)
            mWidth = MIN_WIDTH;
        if (mWidth > MAX_WIDTH)
            mWidth = MAX_WIDTH;
        int innerWidth;
        int textX;
        int lineHeight;
        for (;;) {
            innerWidth = mWidth - border;
            textX = centerX - innerWidth / 2 - (last->mWidth - first->mWidth) / 2;
            text->SetWidth(innerWidth);
            if (mText) {
                height = text->GetWrappedHeight() + textGap;
                height += top;
                height += bottom;
            } else {
                height = top + bottom;
            }
            lineHeight = grid->GetCell(0, 0)->mHeight;
            height += mChoiceCount * lineHeight + (mChoiceCount - 1) * choiceGap;
            shape = (float)mWidth / (float)height;
            if (shape > 2.2f && mWidth - WIDTH_STEP >= minWidth && !grown && !given) {
                if (mWidth % WIDTH_STEP == 0)
                    mWidth -= WIDTH_STEP;
                else
                    mWidth -= mWidth % WIDTH_STEP;
            } else if (shape < 1.2f) {
                grown = true;
                mWidth = mWidth / WIDTH_STEP * WIDTH_STEP + WIDTH_STEP;
            } else {
                break;
            }
        }
        frame->SetWidth(mWidth);
        frame->SetX(centerX - mWidth / 2);
        frame->SetHeight(height);
        frame->SetY(centerY - height / 2);
        text->SetX(textX);
        text->SetY(first->mY + top);
        int frameEnd = last->mY + last->mHeight;
        for (int i = 0; i < MAX_CHOICES; ++i) {
            cFEGroup* cell = grid->GetCell(i, 0);
            cell->SetX(textX);
            cell->SetY(frameEnd - (lineHeight + choiceGap) * (mChoiceCount - (i + 1)) -
                       (lineHeight + bottom));
            cell->SetWidth(innerWidth);
            cell->GetType(FEELEMENT_TEXT_BUTTON, true)->SetWidth(innerWidth);
            cell->GetType(FEELEMENT_TEXT_BUTTON, true)->SetX(textX);
            int buttonWidth = mWidth - 48;
            cell->Get("BU1", true)->AsButton()->SetAllWidths(buttonWidth);
            cell->Get("BU1", true)->SetX(centerX - buttonWidth / 2);
            cell->Get("BU2", true)->AsButton()->SetAllWidths(buttonWidth);
            cell->Get("BU2", true)->SetX(centerX - buttonWidth / 2);
        }
    }
}

// Puts the backgrounds of both looks in the middle, a border of 12 smaller than the box, and a
// shade over three tenths of the box at either end.
void cFEPopup::PlaceBackground(int width, int height) {
    cFEShape* left = Get("GRADLEFT", true)->AsShape();
    cFEShape* right = Get("GRADRIGHT", true)->AsShape();
    cFEElement* normal = Get("NORMAL", true);
    cFEElement* reward = Get("REWARD", true);
    const float share = 0.3f;
    int value = width - 2 * BORDER;
    normal->SetWidth(value);
    reward->SetWidth(value);
    int halfWidth = normal->mWidth / 2;
    value = mAreaX + (mAreaWidth / 2 - halfWidth);
    normal->SetX(value);
    reward->SetX(value);
    value = height - 2 * BORDER;
    normal->SetHeight(value);
    reward->SetHeight(value);
    value = mAreaHeight / 2 - normal->mHeight / 2;
    normal->SetY(value);
    reward->SetY(value);
    value = width * share;
    left->SetWidth(value);
    right->SetWidth(value);
    left->SetX(normal->mX);
    right->SetX(normal->mX + normal->mWidth - right->mWidth);
    int shadeHeight = normal->mHeight;
    left->SetHeight(shadeHeight);
    right->SetHeight(shadeHeight);
    int shadeY = normal->mY;
    left->SetY(shadeY);
    right->SetY(shadeY);
}

// Shows the box with its first line selected.
void cFEPopup::Open() {
    ReadPadBackendWord();
    if (!mSkipSound && HasOpenSound())
        FrontendAudio::Get()->Play(157);
    mSkipSound = 0;
    SetClosed(false);
    if (Find("ART", true))
        Get("FRAME", true)->AsFrame()->SetHighlighted(true);
    cFEGridGroup* grid = Get("GRID", true)->AsGridGroup();
    grid->SetRow(0);
    grid->SetHighlighted(true);
}

// Hides the box, and the sign that the game is saving with it.
void cFEPopup::Close() {
    if (mShowsSaving) {
        cFEElement* saving = FindPath("POPUPGRP/SAVEANIM");
        if (saving)
            saving->SetVisible(false);
        mShowsSaving = 0;
    }
    mAnswerPad = -1;
    cFEOverlay::Close();
}

// A box whose owner does not say has to be answered.
void cFEPopup::SetMayLeave(cFEPopupBackCallback mayLeave) {
    if (mayLeave)
        mMayLeave = mayLeave;
    else
        mMayLeave = MayAlwaysStay;
}

// Whether a controller may answer.
bool cFEPopup::IsPadAllowed(int pad) {
    if (mPad == PAD_OWNER) {
        int owner = cFESettings::Get()->mData.mController;
        return pad == owner || owner == -1;
    }
    return mPad == PAD_ANY || pad == mPad;
}

// Forgets the last question, and closes its box if it is still up.
void cFEPopup::Reset() {
    mCallback = 0;
    mMayLeave = 0;
    mOnDone = 0;
    mOnFrame = 0;
    mOnTimeUp = 0;
    SetKind(KIND_NORMAL, 0.0f);
    mEndFrame = 0;
    mWaitOver = false;
    mIsSaving = false;
    if (mEnabled)
        Close();
}

// Runs a box that waits. Its time starts when it has been drawn.
void cFEPopup::Update() {
    if (mEnabled) {
        cFEOverlay::Update();
        if (mKind == KIND_WAIT) {
            if (mSeconds > 0.0f && !mDrawn)
                return;
            if (mSeconds > 0.0f && mDrawn == 1 && mEndFrame <= 0)
                mEndFrame = cFEManager::sFrameCount + (int)(mSeconds * 60.0f);
            if (mWaitOver == true) {
                if (cFEManager::sFrameCount >= mEndFrame) {
                    if (mOnDone)
                        mOnDone(mOwner);
                    cFEOverlay::Close();
                }
            } else {
                if (cFEManager::sFrameCount >= mEndFrame && mOnTimeUp && mDrawn == 1)
                    mOnTimeUp(mOwner);
                if (mOnFrame && mDrawn == 1)
                    mOnFrame(mOwner);
            }
        }
    }
}

// What a box asks when its owner does not say.
bool cFEPopup::MayAlwaysStay() {
    return false;
}

// Does nothing with the answer, for a box that only tells something.
void cFEPopup::IgnoreAnswer(int choice, cFEMenuScreen* owner) {}

// Up to four boxes can be kept. Only a box with an owner is.
bool cFEPopup::Save() {
    if (!mOwner) {
        SkipSound();
        return false;
    }
    if (!mText)
        mText = new ((cMemHeap*)0x100) unsigned short[1];
    mSaved[mSavedCount].mText = new ((cMemHeap*)0x100) unsigned short[USTR_strlen(mText) + 1];
    USTR_strcpy(mSaved[mSavedCount].mText, mText);
    mSaved[mSavedCount].mChoiceCount = mChoiceCount;
    if (mChoiceCount > 0)
        USTR_strcpy(mSaved[mSavedCount].mChoiceTexts[0], mChoiceTexts[0]);
    if (mChoiceCount > 1)
        USTR_strcpy(mSaved[mSavedCount].mChoiceTexts[1], mChoiceTexts[1]);
    if (mChoiceCount > 2)
        USTR_strcpy(mSaved[mSavedCount].mChoiceTexts[2], mChoiceTexts[2]);
    if (mChoiceCount > 3)
        USTR_strcpy(mSaved[mSavedCount].mChoiceTexts[3], mChoiceTexts[3]);
    mSaved[mSavedCount].mOwner = mOwner;
    mSaved[mSavedCount].mCallback = mCallback;
    mSaved[mSavedCount].mMayLeave = mMayLeave;
    mSaved[mSavedCount].mOnDone = mOnDone;
    mSaved[mSavedCount].mOnFrame = mOnFrame;
    mSaved[mSavedCount].mWidth = mWidth;
    mSaved[mSavedCount].mAlignment = mAlignment;
    mSaved[mSavedCount].mKind = mKind;
    mSaved[mSavedCount].mSeconds = mSeconds;
    ++mSavedCount;
    SkipSound();
    return true;
}

// Takes one of the kept boxes out, and moves those that were kept after it one place down. Their
// kinds and seconds stay behind, though, and their texts are copied into the memory of the box
// before, which is only as long as that one's text was.
bool cFEPopup::TakeSaved(Saved* saved, int age) {
    if (mSavedCount > 0) {
        --mSavedCount;
        int index = 0;
        switch (age) {
        case 0:
            index = mSavedCount;
            break;
        case 1:
            index = mSavedCount - 1;
            break;
        case 2:
            index = mSavedCount - 2;
            break;
        case 3:
            index = mSavedCount - 3;
            break;
        }
        saved->mText =
            new ((cMemHeap*)0x100) unsigned short[USTR_strlen(mSaved[index].mText) + 1];
        USTR_strcpy(saved->mText, mSaved[index].mText);
        saved->mChoiceCount = mSaved[index].mChoiceCount;
        saved->mOwner = mSaved[index].mOwner;
        saved->mCallback = mSaved[index].mCallback;
        saved->mMayLeave = mSaved[index].mMayLeave;
        saved->mOnDone = mSaved[index].mOnDone;
        saved->mOnFrame = mSaved[index].mOnFrame;
        saved->mWidth = mSaved[index].mWidth;
        saved->mAlignment = mSaved[index].mAlignment;
        saved->mKind = mSaved[index].mKind;
        saved->mSeconds = mSaved[index].mSeconds;
        if (mSaved[index].mChoiceCount > 0) {
            USTR_strcpy(saved->mChoiceTexts[0], mSaved[index].mChoiceTexts[0]);
            if (mSaved[index].mChoiceCount > 1) {
                USTR_strcpy(saved->mChoiceTexts[1], mSaved[index].mChoiceTexts[1]);
                if (mSaved[index].mChoiceCount > 2) {
                    USTR_strcpy(saved->mChoiceTexts[2], mSaved[index].mChoiceTexts[2]);
                    if (mSaved[index].mChoiceCount > 3)
                        USTR_strcpy(saved->mChoiceTexts[3], mSaved[index].mChoiceTexts[3]);
                }
            }
        }
        if (index != mSavedCount) {
            for (int i = index; i < mSavedCount; ++i) {
                USTR_strcpy(mSaved[i].mText, mSaved[i + 1].mText);
                mSaved[i].mChoiceCount = mSaved[i + 1].mChoiceCount;
                USTR_strcpy(mSaved[i].mChoiceTexts[0], mSaved[i + 1].mChoiceTexts[0]);
                USTR_strcpy(mSaved[i].mChoiceTexts[1], mSaved[i + 1].mChoiceTexts[1]);
                USTR_strcpy(mSaved[i].mChoiceTexts[2], mSaved[i + 1].mChoiceTexts[2]);
                USTR_strcpy(mSaved[i].mChoiceTexts[3], mSaved[i + 1].mChoiceTexts[3]);
                mSaved[i].mOwner = mSaved[i + 1].mOwner;
                mSaved[i].mCallback = mSaved[i + 1].mCallback;
                mSaved[i].mMayLeave = mSaved[i + 1].mMayLeave;
                mSaved[i].mOnDone = mSaved[i + 1].mOnDone;
                mSaved[i].mOnFrame = mSaved[i + 1].mOnFrame;
                mSaved[i].mWidth = mSaved[i + 1].mWidth;
                mSaved[i].mAlignment = mSaved[i + 1].mAlignment;
            }
        }
        SkipSound();
        return true;
    }
    SkipSound();
    return false;
}

// Lets go of their texts.
bool cFEPopup::ClearSaved() {
    for (int i = 0; i < mSavedCount; ++i) {
        if (mSaved[i].mText)
            delete mSaved[i].mText;
        MEM_fill(&mSaved[i], 0, sizeof(Saved));
    }
    mSavedCount = 0;
    return true;
}

// Whether no box is kept.
bool cFEPopup::HasNoSaved() {
    return mSavedCount == 0;
}

// Used when one box follows another.
void cFEPopup::SkipSound() {
    mSkipSound = 1;
}

// Puts the box in the middle of its area.
void cFEPopup::Center() {
    cFEGroup* group = Get("POPUPGRP", true)->AsGroup();
    int width = group->mWidth;
    int height = group->mHeight;
    group->SetX(mAreaX + (mAreaWidth - width) / 2);
    group->SetY(mAreaY + (mAreaHeight - height) / 2);
}
