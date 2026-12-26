// debugmenu.cpp: the lines and pages of the programmers' menu, and the functions its lines call.
// Included by debug_all.cpp. The file name is ours.
#include "common/debug/debugmenu.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/camera/camerasettings.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/playerlists.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameloop.h"
#include "common/render/debugtext.h"
#include "common/render/native_render_api.h"
#include "common/input/controllers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The font of the menu.
const int MENU_FONT = 22;

// Where the lines go, and how far the panel behind them reaches past them, in fractions of the
// screen.
const float kMenuTop = 0.15f;
const float kMenuBottom = 0.75f;
const float kMenuMargin = 0.05f;

// Shows a text that the caller keeps.
void cMenuLabel::SetLabel(const char* label)
{
    mSharedLabel = label;
    mLabel[0] = '\0';
    mLabelIsShared = 1;
}

// Copies a text, cut to fit.
void cMenuLabel::CopyLabel(const char* label)
{
    strncpy(mLabel, label, sizeof(mLabel));
    mLabel[sizeof(mLabel) - 1] = '\0';
    mSharedLabel = 0;
    mLabelIsShared = 0;
}

// A plain label takes no buttons.
int cMenuLabel::HandleButton(int button)
{
    return 0;
}

// Draws the label; no place on the screen is too far right for it.
void cMenuLabel::Draw()
{
    DrawLabel(10.0f);
}

// Draws the label. One that would run past right is drawn in grey, under what covers it.
void cMenuLabel::DrawLabel(float right)
{
    float width = cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)GetLabel());
    if (GetX() + width > right) {
        cRenderManager::Get()->DrawColouredText(GetX(), GetY(), GetLabel(),
                                                mCurrent ? 0x80A0A0A0 : 0x80606060, MENU_FONT);
    } else {
        cRenderManager::Get()->DrawText(GetX(), GetY(), GetLabel(), mCurrent, MENU_FONT);
    }
}

// The height of the label.
float cMenuLabel::GetHeight()
{
    return cRenderManager::Get()->MeasureTextHeightFraction((const unsigned char*)GetLabel());
}

// The width of the label.
float cMenuLabel::GetWidth()
{
    return cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)GetLabel());
}

// Opens the page when the line is selected.
int cMenuPageItem::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    if (!handled && button == MENU_SELECT) {
        mPage->Open();
        handled = 1;
    }
    return handled;
}

// The width of the label in its brackets.
float cMenuPageItem::GetWidth()
{
    char text[52];
    sprintf(text, "<%s>", GetLabel());
    return cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
}

// Draws the label in brackets, which tell a page from a value.
void cMenuPageItem::Draw()
{
    char text[52];
    sprintf(text, "<%s>", GetLabel());
    cRenderManager::Get()->DrawText(GetX(), GetY(), text, mCurrent, MENU_FONT);
}

// Calls the function when the line is selected.
int cMenuAction::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    if (!handled && button == MENU_SELECT) {
        if (mAction)
            mAction();
        handled = 1;
    }
    return handled;
}

// Shows a pair that somebody else keeps and sets it to value. The step can be changed elsewhere.
cMenuCoord2::cMenuCoord2(const char* label, COORD2* target, int readOnly, float* step,
                         COORD2 value, COORD2 lowest, COORD2 highest)
    : cMenuLabel(label), mTarget(target), mStepSource(step), mStep(*step), mDefault(value),
      mLowest(lowest), mHighest(highest), mReadOnly(readOnly), mAxis(0)
{
    Reset();
}

// Keeps a pair of its own.
cMenuCoord2::cMenuCoord2(const char* label, int readOnly, COORD2 value,
                         COORD2 lowest, COORD2 highest, float step)
    : cMenuLabel(label), mTarget(0), mStepSource(0), mStep(step), mDefault(value),
      mLowest(lowest), mHighest(highest), mReadOnly(readOnly), mAxis(0)
{
    Reset();
}

// Draws the label and the pair, with brackets round the number that is being changed.
void cMenuCoord2::Draw()
{
    char text[48];
    COORD2 value = GetValue();
    if (!mReadOnly) {
        if (mAxis == 0)
            sprintf(text, "[%2.4f],%2.4f", value.x, value.y);
        else
            sprintf(text, "%2.4f,[%2.4f]", value.x, value.y);
    } else {
        sprintf(text, "(%2.4f,%2.4f)", value.x, value.y);
    }
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    DrawLabel(x);
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Changes one of the two numbers, or goes to the other.
int cMenuCoord2::HandleButton(int button)
{
    if (mReadOnly == 1)
        return 0;
    int handled = cMenuLabel::HandleButton(button);
    float step = mStepSource ? *mStepSource : mStep;
    float change = 0.0f;
    if (!handled) {
        handled = 1;
        switch (button) {
        case MENU_DECREASE:
            change -= step;
            break;
        case MENU_INCREASE:
            change += step;
            break;
        case MENU_DECREASE_MORE:
            mAxis ^= 1;
            break;
        case MENU_INCREASE_MORE:
            mAxis ^= 1;
            break;
        default:
            handled = 0;
            break;
        }
    }
    COORD2 value = GetValue();
    if (mAxis == 0)
        value.x = CLAMP(value.x + change, mLowest.x, mHighest.x);
    else
        value.y = CLAMP(value.y + change, mLowest.y, mHighest.y);
    SetValue(value);
    return handled;
}

// The pair, wherever it is kept.
COORD2 cMenuCoord2::GetValue() const
{
    if (mTarget)
        return *mTarget;
    return mValue;
}

// Sets the pair where it is kept.
void cMenuCoord2::SetValue(COORD2 value)
{
    if (mTarget)
        *mTarget = value;
    else
        mValue = value;
}

// Shows three numbers that somebody else keeps and sets them to value.
cMenuCoord3::cMenuCoord3(const char* label, COORD3* target, int readOnly, float* step, int digits,
                         COORD3 value, COORD3 lowest, COORD3 highest)
    : cMenuLabel(label), mTarget(target), mStepSource(step), mStep(*step), mDefault(value),
      mLowest(lowest), mHighest(highest), mReadOnly(readOnly), mAxis(0), mAxisCount(3),
      mDigits(digits)
{
    Reset();
}

// Keeps three numbers of its own.
cMenuCoord3::cMenuCoord3(const char* label, int readOnly, int digits, COORD3 value,
                         COORD3 lowest, COORD3 highest, float step)
    : cMenuLabel(label), mTarget(0), mStepSource(0), mStep(step), mDefault(value),
      mLowest(lowest), mHighest(highest), mReadOnly(readOnly), mAxis(0), mAxisCount(3),
      mDigits(digits)
{
    Reset();
}

// The three numbers, wherever they are kept.
COORD3 cMenuCoord3::GetValue() const
{
    if (mTarget)
        return *mTarget;
    return mValue;
}

// Sets the three numbers where they are kept.
void cMenuCoord3::SetValue(COORD3 value)
{
    if (mTarget)
        *mTarget = value;
    else
        mValue = value;
}

// Draws the label and the numbers, with brackets round the one that is being changed. The format is
// put together first, for the number of digits.
void cMenuCoord3::Draw()
{
    COORD3 value = GetValue();
    char text[48];
    char format[48];
    if (!mReadOnly) {
        switch (mAxis) {
        case 0:
            sprintf(format, "[%%2.%df],%%2.%df,%%2.%df", mDigits, mDigits, mDigits);
            break;
        case 1:
            sprintf(format, "%%2.%df,[%%2.%df],%%2.%df", mDigits, mDigits, mDigits);
            break;
        case 2:
            sprintf(format, "%%2.%df,%%2.%df,[%%2.%df]", mDigits, mDigits, mDigits);
            break;
        }
        sprintf(text, format, value.x, value.y, value.z);
    } else {
        sprintf(text, "(%2.4f,%2.4f,%2.4f)", value.x, value.y, value.z);
    }
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    DrawLabel(x);
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Changes one of the three numbers, or goes to the next or the one before.
int cMenuCoord3::HandleButton(int button)
{
    if (mReadOnly == 1)
        return 0;
    int handled = cMenuLabel::HandleButton(button);
    COORD3 value = GetValue();
    float step = mStepSource ? *mStepSource : mStep;
    float change = 0.0f;
    if (!handled) {
        handled = 1;
        switch (button) {
        case MENU_DECREASE:
            change -= step;
            break;
        case MENU_INCREASE:
            change += step;
            break;
        case MENU_INCREASE_MORE:
            mAxis = (mAxis + 1) % mAxisCount;
            break;
        case MENU_DECREASE_MORE:
            --mAxis;
            if (mAxis < 0)
                mAxis = mAxisCount - 1;
            mAxis %= mAxisCount;
            break;
        default:
            handled = 0;
            break;
        }
    }
    if (mAxis == 0)
        value.x = CLAMP(value.x + change, mLowest.x, mHighest.x);
    else if (mAxis == 1)
        value.y = CLAMP(value.y + change, mLowest.y, mHighest.y);
    else if (mAxis == 2)
        value.z = CLAMP(value.z + change, mLowest.z, mHighest.z);
    SetValue(value);
    return handled;
}

// Keeps a number of its own.
cMenuFloat::cMenuFloat(const char* label, float value, float step, float lowest, float highest)
    : cMenuLabel(label), mTarget(0), mStepSource(0), mStep(step), mDefault(value),
      mLowest(lowest), mHighest(highest)
{
    SetValue(mDefault);
}

// Shows a number that somebody else keeps and sets it to value. The step can be changed elsewhere.
cMenuFloat::cMenuFloat(const char* label, float* target, float* step, float value, float lowest,
                       float highest)
    : cMenuLabel(label), mTarget(target), mValue(*target), mStepSource(step), mStep(*step),
      mDefault(value), mLowest(lowest), mHighest(highest)
{
    SetValue(mDefault);
}

// The same with a fixed step.
cMenuFloat::cMenuFloat(const char* label, float* target, float value, float step, float lowest,
                       float highest)
    : cMenuLabel(label), mTarget(target), mValue(*target), mStepSource(0), mStep(step),
      mDefault(value), mLowest(lowest), mHighest(highest)
{
    SetValue(mDefault);
}

// Draws the label and the number.
void cMenuFloat::Draw()
{
    char text[48];
    sprintf(text, "[%2.4f]", GetValue());
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    cMenuLabel::Draw();
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Changes the number by a step or ten, or sets it to one of its limits or to what it was at first.
int cMenuFloat::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    float value = GetValue();
    float step = GetStep();
    if (!handled) {
        handled = 1;
        switch (button) {
        case MENU_DECREASE:
            value -= step;
            break;
        case MENU_INCREASE:
            value += step;
            break;
        case MENU_HIGHEST:
            value = mHighest;
            break;
        case MENU_LOWEST:
            value = mLowest;
            break;
        case MENU_DECREASE_MORE:
            value -= step * 10.0f;
            break;
        case MENU_INCREASE_MORE:
            value += step * 10.0f;
            break;
        case MENU_DEFAULT:
            value = mDefault;
            break;
        default:
            handled = 0;
            break;
        }
    }
    SetValue(CLAMP(value, mLowest, mHighest));
    return handled;
}

// Shows a number and sets it to value. Without a target the line keeps the number itself.
cMenuInt::cMenuInt(const char* label, int* target, int value, int step, int lowest, int highest)
    : cMenuLabel(label), mTarget(target), mStep(step), mDefault(value), mLowest(lowest),
      mHighest(highest), mForm(FORM_DECIMAL), mUnk64(0)
{
    SetValue(value);
}

// Keeps a number of its own.
cMenuInt::cMenuInt(const char* label, int value, int step, int lowest, int highest)
    : cMenuLabel(label), mTarget(0), mStep(step), mDefault(value), mLowest(lowest),
      mHighest(highest), mForm(FORM_DECIMAL), mUnk64(0)
{
    SetValue(value);
}

// The same for a line that gets its label later.
cMenuInt::cMenuInt(int value, int step, int lowest, int highest)
    : cMenuLabel("No Text - Int"), mTarget(0), mStep(step), mDefault(value), mLowest(lowest),
      mHighest(highest), mForm(FORM_DECIMAL), mUnk64(0)
{
    SetValue(value);
}

// The width of the label with the number behind it.
float cMenuInt::GetWidth()
{
    char text[48];
    sprintf(text, "%s [%.6d]", GetLabel(), GetValue());
    return cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
}

// Draws the label and the number, in binary, decimal or hexadecimal.
void cMenuInt::Draw()
{
    char binary[48];
    char decimal[48];
    char hexadecimal[16];
    const char* text = 0;
    switch (mForm) {
    case FORM_BINARY: {
        int length = 0;
        binary[length++] = '[';
        int bits = GetValue();
        if (GetValue() < 0)
            binary[length++] = '-';
        for (int i = 31; i >= 0; --i) {
            binary[length + i] = bits % 2 == 1 ? '1' : '0';
            bits >>= 1;
        }
        length += 32;
        binary[length++] = ']';
        binary[length] = '\0';
        text = binary;
        break;
    }
    case FORM_DECIMAL:
        sprintf(decimal, "[%.6d]", GetValue());
        text = decimal;
        break;
    case FORM_HEXADECIMAL:
        sprintf(hexadecimal, "[%.8x]", GetValue());
        text = hexadecimal;
        break;
    }
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    DrawLabel(x);
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Changes the number like a cMenuFloat, or shows it in another form.
int cMenuInt::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    int value = GetValue();
    int step = mStep;
    if (!handled) {
        handled = 1;
        switch (button) {
        case MENU_INCREASE_MORE:
            value += step * 10;
            break;
        case MENU_INCREASE:
            value += step;
            break;
        case MENU_DECREASE_MORE:
            value -= step * 10;
            break;
        case MENU_DECREASE:
            value -= step;
            break;
        case MENU_PREVIOUS_FORM:
            if (mForm == FORM_BINARY)
                mForm = NUM_FORMS;
            --mForm;
            break;
        case MENU_NEXT_FORM:
            ++mForm;
            if (mForm == NUM_FORMS)
                mForm = 0;
            break;
        case MENU_DEFAULT:
            value = mDefault;
            break;
        case MENU_LOWEST:
            value = mLowest;
            break;
        case MENU_HIGHEST:
            value = mHighest;
            break;
        default:
            handled = 0;
            break;
        }
    }
    SetValue(CLAMP(value, mLowest, mHighest));
    return handled;
}

// Keeps an answer of its own.
cMenuYesNo::cMenuYesNo(const char* label, bool value)
    : cMenuLabel(label), mTarget(0), mDefault(value)
{
    mValue = value;
}

// Shows a flag and sets it to value. Without a target the line keeps the answer itself.
cMenuYesNo::cMenuYesNo(const char* label, bool* target, bool value)
    : cMenuLabel(label), mTarget(target), mDefault(value)
{
    SetValue(value);
}

// Draws the label and the answer.
void cMenuYesNo::Draw()
{
    char text[48];
    sprintf(text, "[%s]", GetValue() ? "Yes" : "No");
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    cMenuLabel::Draw();
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Turns the answer round, or sets it to what it was at first.
int cMenuYesNo::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    if (!handled) {
        bool value = GetValue();
        switch (button) {
        case MENU_DECREASE:
        case MENU_INCREASE:
            SetValue(!value);
            handled = 1;
            break;
        case MENU_DEFAULT:
            SetValue(mDefault);
            break;
        default:
            handled = 0;
            break;
        }
    }
    return handled;
}

// Chooses among count names and hands the place of the one chosen to target.
cMenuChoice::cMenuChoice(const char* label, int* target, const char* const* names, int count,
                         int choice)
    : cMenuLabel(label), mTarget(target), mNames(names), mCount(count), mPrefixLength(0),
      mDefault(choice)
{
    Choose(choice);
}

// The same for a line that keeps the choice itself. The list may still be empty.
cMenuChoice::cMenuChoice(const char* label, const char* const* names, int count, int choice)
    : cMenuLabel(label), mTarget(0), mChoice(0), mNames(names), mCount(count), mPrefixLength(0),
      mDefault(choice)
{
    if (count > 0)
        Choose(choice);
}

// The same for a line that gets its label later.
cMenuChoice::cMenuChoice(const char* const* names, int count, int choice)
    : cMenuLabel("No Text"), mTarget(0), mNames(names), mCount(count), mPrefixLength(0),
      mDefault(choice)
{
    if (count > 0)
        Choose(choice);
}

// Chooses a name and hands it on.
void cMenuChoice::Choose(int index)
{
    mChoice = index;
    Apply();
}

// Hands the choice to the target, if there is one.
void cMenuChoice::Apply()
{
    if (mTarget) {
        *mTarget = mChoice;
    }
}

// Finds the first of the names that begin like the one at index.
int cMenuChoice::FirstInPrefix(int index) const
{
    while (index > 0) {
        int previous = index - 1;
        if (!HaveSamePrefix(previous, index)) {
            break;
        }
        index = previous;
    }
    return index;
}

// Finds the last of the names that begin like the one at index.
int cMenuChoice::LastInPrefix(int index) const
{
    while (index < mCount - 1) {
        int next = index + 1;
        if (!HaveSamePrefix(index, next)) {
            break;
        }
        index = next;
    }
    return index;
}

// Whether two names begin alike. A name that is too short to tell is like no longer one.
bool cMenuChoice::HaveSamePrefix(int first, int second) const
{
    int firstLength = strlen(mNames[first]);
    int secondLength = strlen(mNames[second]);
    int length;
    if (firstLength > secondLength)
        length = secondLength;
    else
        length = firstLength;
    if (length < mPrefixLength && firstLength != secondLength)
        return false;
    if (length > mPrefixLength)
        length = mPrefixLength;
    return strncmp(mNames[first], mNames[second], length) == 0;
}

// Goes through the names that begin alike, or on to the next beginning, and changes how much counts
// as the beginning.
int cMenuChoice::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    int choice = mChoice;
    if (!handled) {
        handled = 1;
        switch (button) {
        case MENU_DECREASE:
            if (choice > 0) {
                int previous = choice - 1;
                if (HaveSamePrefix(choice, previous))
                    choice = previous;
            }
            break;
        case MENU_INCREASE:
            if (choice < mCount - 1) {
                int next = choice + 1;
                if (HaveSamePrefix(choice, next))
                    choice = next;
            }
            break;
        case MENU_HIGHEST:
            choice = LastInPrefix(choice);
            break;
        case MENU_INCREASE_MORE:
            choice = LastInPrefix(choice);
            if (choice < mCount - 1)
                ++choice;
            break;
        case MENU_DECREASE_MORE:
            choice = FirstInPrefix(choice);
            if (choice > 0)
                --choice;
            choice = FirstInPrefix(choice);
            break;
        case MENU_LOWEST:
            choice = FirstInPrefix(choice);
            break;
        case MENU_PREVIOUS_FORM:
            if (mPrefixLength > 0)
                --mPrefixLength;
            break;
        case MENU_NEXT_FORM:
            ++mPrefixLength;
            break;
        case MENU_DEFAULT:
            choice = mDefault;
            break;
        default:
            handled = 0;
            break;
        }
        Choose(choice);
    }
    return handled;
}

// Draws the label and the name chosen, with brackets round its beginning and an arrow at each end
// where the list goes on.
void cMenuChoice::Draw()
{
    char text[64];
    const char* before = "\0";
    const char* after = "\0";
    if (mChoice > 0)
        before = "<";
    if (mChoice < mCount - 1)
        after = ">";
    if (mNames) {
        const char* name = mNames[mChoice];
        if (mPrefixLength > 0) {
            int rest = strlen(name) - mPrefixLength;
            if (rest < 0) {
                sprintf(text, "%s[%s%s", before, name, after);
            } else {
                char prefix[56];
                char suffix[56];
                strncpy(prefix, name, mPrefixLength);
                prefix[mPrefixLength] = '\0';
                strncpy(suffix, name + mPrefixLength, rest);
                suffix[rest] = '\0';
                sprintf(text, "%s[%s]%s%s", before, prefix, suffix, after);
            }
        } else {
            sprintf(text, "%s%s%s", before, name, after);
        }
    }
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    if (x < 0.05f)
        x = 0.05f;
    DrawLabel(x);
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Chooses among names that stand for values, and hands the value to target. A value below 0 chooses
// the first name.
cMenuKeyedChoice::cMenuKeyedChoice(const char* label, int* target, const char* const* names,
                                   const int* values, int count, int value)
    : cMenuChoice(label, target, names, count, 0), mValues(values)
{
    if (value < 0)
        SetValue(mValues[0]);
    else
        SetValue(value);
}

// The same for a line that keeps the choice itself.
cMenuKeyedChoice::cMenuKeyedChoice(const char* label, const char* const* names, const int* values,
                                   int count, int value)
    : cMenuChoice(label, names, count, 0), mValues(values)
{
    if (value < 0)
        SetValue(mValues[0]);
    else
        SetValue(value);
}

// Hands the value of the choice to the target, if there is one.
void cMenuKeyedChoice::Apply()
{
    if (mTarget)
        *mTarget = GetValue();
}

// Chooses the first name that stands for value, and leaves the choice as it is if none does.
void cMenuKeyedChoice::SetValue(int value)
{
    for (int index = 0; index < mCount; ++index) {
        if (mValues[index] == value) {
            Choose(index);
            break;
        }
    }
}

// The names that the sort compares.
const char* const* gSortedNames;
// Nothing in the game reads these three.
int gUnk80691DC8;
int gUnk80691DCC;
int gUnk80691DD0;

// Sorts indices by their associated strings without moving the strings during comparison.
int CompareStringIndices(const void* left, const void* right)
{
    const int first = *(const int*)left;
    const int second = *(const int*)right;
    return strcmp(gSortedNames[first], gSortedNames[second]);
}

// Puts an array in the order that a list of indices gives.
template <class T>
void Reorder(const int* order, T* values, int count)
{
    T* sorted = new ((cMemHeap*)0x100) T[count];
    for (int i = 0; i < count; ++i)
        sorted[i] = values[order[i]];
    for (int i = 0; i < count; ++i)
        values[i] = sorted[i];
    delete[] sorted;
}

// Applies the string order to both parallel arrays so keys remain paired with their names.
void SortNamedKeys(int* keys, const char** names, int count)
{
    int* order = new ((cMemHeap*)0x100) int[count];
    for (int index = 0; index < count; ++index) {
        order[index] = index;
    }
    gSortedNames = names;
    qsort(order, count, sizeof(int), CompareStringIndices);
    Reorder(order, keys, count);
    Reorder(order, names, count);
    if (order) {
        delete[] order;
    }
}

// Hands the value on and tells the listeners.
void cMenuSharedChoice::Apply()
{
    cMenuKeyedChoice::Apply();
    for (unsigned int i = 0; i < mListenerCount; ++i)
        mListeners[i]->Choose(GetValue());
}

// Lists every team, sorted by name, or leaves the list for the two teams of the game to be filled
// in when it is drawn.
cMenuTeam::cMenuTeam(const char* label, int onlyGameTeams)
    : cMenuLabel(label), cPickListBase<int>(mTeamIDs, 126), mOnlyGameTeams(onlyGameTeams)
{
    if (!mOnlyGameTeams && !cFEManager::Get()->GetInGame()) {
        cTeamList<130> teams;
        ListTeams(&teams, TEAMS_ALL);
        SortTeamsByCity(&teams, 0);
        Clear();
        teams.Rewind();
        for (unsigned int i = 0; i < teams.GetCount(); ++i) {
            Append(teams.Get());
            teams.Step();
        }
    }
}

// Goes to a team in the list.
void cMenuTeam::SetValue(int team)
{
    First();
    for (mIndex = 0; mIndex < (int)GetCount() && Get() != team; ++mIndex)
        Step();
    SetPosition(mIndex);
}

// Goes to the team before or after.
int cMenuTeam::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    if (!handled) {
        switch (button) {
        case MENU_DECREASE:
        case MENU_INCREASE:
            if (button == MENU_DECREASE)
                Unk38();
            else
                Unk30();
            handled = 1;
            break;
        case MENU_DEFAULT:
            handled = 1;
            break;
        }
    }
    return handled;
}

// Draws the label and the team.
void cMenuTeam::Draw()
{
    char text[72];
    char city[32];
    char name[32];
    if (mOnlyGameTeams == 1) {
        cTeamList<40> teams;
        ListMatchup(&teams, mHomeTeam, mAwayTeam);
        Clear();
        teams.Rewind();
        for (unsigned int i = 0; i < teams.GetCount(); ++i) {
            Append(teams.Get());
            teams.Step();
        }
    }
    gDatabase->ReadLookupTextByKey(3, Get(), city);
    gDatabase->ReadLookupTextByKey(1, Get(), name);
    sprintf(text, "<%3s %s>", city, name);
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    DrawLabel(x);
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Starts with no players: they are listed when the line is drawn.
cMenuPlayer::cMenuPlayer(const char* label, cMenuTeam* team, int)
    : cMenuLabel(label), cPickListBase<int>(mPlayerIDs, 10), mTeam(0), mTeamItem(team)
{
}

// Goes to the player before or after, past the ends as well.
int cMenuPlayer::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    if (!handled) {
        handled = 1;
        switch (button) {
        case MENU_DECREASE:
            if (IsFirst())
                Last();
            else
                Unk38();
            break;
        case MENU_INCREASE:
            Unk30();
            break;
        case MENU_DEFAULT:
            break;
        default:
            handled = 0;
            break;
        }
    }
    return handled;
}

// Draws the label and the player's name.
void cMenuPlayer::Draw()
{
    if (mTeam != mTeamItem->GetValue())
        ListBatters();
    char text[72];
    cBackend* backend = gFirstGameLoop->GetScene(0)->mBackend;
    cInGameTeam* team = backend->GetTeam(backend->GetBattingSide());
    char firstBuffer[32] = "";
    char lastBuffer[32] = "";
    sprintf(text, "<%s %s>",
            Get() ? team->GetPlayerText(0, team->FindRosterIndex(Get(), 1), firstBuffer) : " none",
            Get() ? team->GetPlayerText(1, team->FindRosterIndex(Get(), 1), lastBuffer) : "");
    float x = 0.78f - cRenderManager::Get()->MeasureTextWidthFraction((const unsigned char*)text);
    DrawLabel(x);
    cRenderManager::Get()->DrawText(x, GetY(), text, mCurrent, MENU_FONT);
}

// Lists the batters of the team at bat, the next one first.
void cMenuPlayer::ListBatters()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (scene) {
        cBackend* backend = scene->mBackend;
        cInGameTeam* team = backend->GetTeam(backend->GetBattingSide());
        Clear();
        for (unsigned int i = 0; i < team->mLineup.mOrder.GetCount(); ++i) {
            int rosterIndex = team->mLineup.mOrder[team->GetUpcomingBatter(i)];
            Append(team->mPlayers.mEntries[rosterIndex].mPlayerID);
        }
        mTeam = mTeamItem->GetValue();
    }
}

// Deletes the lines and the pages below this one.
cOwningMenuPages::~cOwningMenuPages()
{
    int i;
    for (i = 0; i < mItemCount; ++i) {
        delete mItems[i];
        mItems[i] = 0;
    }
    for (i = 0; i < mMenuCount; ++i) {
        delete mMenus[i];
        mMenus[i] = 0;
    }
}

// Closes the menu if this page is the one that is open.
cMenuPages::~cMenuPages()
{
    if (this == gOpenMenuPage) {
        gIsDebugMenuUp = 0;
        gOpenMenuPage = 0;
    }
}

// The page that is open.
cMenuPages* gOpenMenuPage = 0;
// Whether the menu is up.
int gIsDebugMenuUp = 0;
// The controller that has the menu, -1 for any.
int gDebugMenuController = 0;
int gUnk8062041C = 0;
int gUnk80620420 = 0;
// The two controls that open the menu, either of them.
int gDebugMenuFirstControl = 27;
int gDebugMenuSecondControl = 28;

// Reads the controllers: while the menu is up only the one that brought it up counts. Either of
// two controls opens the menu.
eMenuButton ReadMenuButton()
{
    for (int i = 0; i <= 3; ++i) {
        if (gDebugMenuController == -1 || !gIsDebugMenuUp || i == gDebugMenuController) {
            if (IsControllerControlActive(i, gDebugMenuFirstControl)
                || IsControllerControlActive(i, gDebugMenuSecondControl)) {
                if (!gIsDebugMenuUp)
                    gDebugMenuController = i;
                return MENU_OPEN;
            }
            if (IsControllerControlActive(i, 33))
                return MENU_SELECT;
            if (IsControllerControlActive(i, 34))
                return MENU_UP;
            if (IsControllerControlActive(i, 35))
                return MENU_DOWN;
            if (IsControllerControlActive(i, 44))
                return MENU_PREVIOUS_FORM;
            if (IsControllerControlActive(i, 45))
                return MENU_NEXT_FORM;
            if (IsControllerControlActive(i, 36))
                return MENU_DECREASE;
            if (IsControllerControlActive(i, 37))
                return MENU_INCREASE;
            if (IsControllerControlActive(i, 38))
                return MENU_DECREASE_MORE;
            if (IsControllerControlActive(i, 39))
                return MENU_INCREASE_MORE;
            if (IsControllerControlActive(i, 40))
                return MENU_BACK;
            if (IsControllerControlActive(i, 41))
                return MENU_DEFAULT;
            if (IsControllerControlActive(i, 42))
                return MENU_HIGHEST;
            if (IsControllerControlActive(i, 43))
                return MENU_LOWEST;
        }
    }
    return MENU_NONE;
}

// The controller mask while the menu is down.
int gClosedMenuControllers = 1;

// Adds a line and makes room for it.
void cMenuPages::AddItem(cMenuItem* item)
{
    mItems[mItemCount] = item;
    ++mItemCount;
    FitWidth();
}

// Adds a page that this one owns or leads to.
void cMenuPages::AddMenu(cMenuPages* menu)
{
    mMenus[mMenuCount] = menu;
    ++mMenuCount;
    FitWidth();
}

// Makes this the open page.
void cMenuPages::Open()
{
    if (gOpenMenuPage && gIsDebugMenuUp)
        gOpenMenuPage->Leave();
    gOpenMenuPage = this;
    Enter();
}

// Moves to the line above or below, and gives every other button to the line.
void cMenuPages::HandleButton(int button)
{
    switch (button) {
    case MENU_UP:
    case MENU_DOWN: {
        int previous = mCurrent;
        mCurrent = button == MENU_UP ? previous - 1 : previous + 1;
        if (mCurrent < 0)
            mCurrent = 0;
        else if (mCurrent >= mItemCount)
            mCurrent = mItemCount - 1;
        mItems[previous]->Leave();
        mItems[mCurrent]->Enter();
        break;
    }
    default:
        mItems[mCurrent]->HandleButton(button);
        break;
    }
}

// Draws the dark panel behind the lines, as wide as they are.
void cMenuPages::DrawBackground()
{
    if (!mInitialized) {
        mDraw.Init();
        mInitialized = 1;
        EAGL::GeoPrimState* state = mDraw.GetState();
        state->SetAlphaBlendMode(EAGL::ABM_BLEND);
        state->SetTransparencyMethod(EAGL::TM_ALPHA);
    }
    const unsigned int width = cRenderManager::Get()->GetTargetWidth();
    const unsigned int height = cRenderManager::Get()->GetTargetHeight();
    float left = (0.5f - mWidth * 0.5f - kMenuMargin) * width;
    float right = (mWidth * 0.5f + 0.5f + kMenuMargin) * width;
    left = CLAMP(left, 0.0f, (float)width);
    right = CLAMP(right, 0.0f, (float)width);
    float top = height * (kMenuTop - kMenuMargin);
    float bottom = height * (kMenuBottom + kMenuMargin);
    COORD4 topLeft;
    topLeft.x = left;
    topLeft.y = top;
    topLeft.z = 0.0f;
    topLeft.w = 1.0f;
    COORD4 topRight;
    topRight.x = right;
    topRight.y = top;
    topRight.z = 0.0f;
    topRight.w = 1.0f;
    COORD4 bottomRight;
    bottomRight.x = right;
    bottomRight.y = bottom;
    bottomRight.z = 0.0f;
    bottomRight.w = 1.0f;
    COORD4 bottomLeft;
    bottomLeft.x = left;
    bottomLeft.y = bottom;
    bottomLeft.z = 0.0f;
    bottomLeft.w = 1.0f;
    static cFloatColor colour(64, 64, 128, 229);
    EAGL::Colour packed(colour.PackRgba());
    mDraw.Begin(EAGL::PT_TRIANGLELIST);
    mDraw.AddVertex(topLeft, packed);
    mDraw.AddVertex(topRight, packed);
    mDraw.AddVertex(bottomRight, packed);
    mDraw.AddVertex(topLeft, packed);
    mDraw.AddVertex(bottomRight, packed);
    mDraw.AddVertex(bottomLeft, packed);
    mDraw.End();
    mDraw.Flush();
}

// Draws the lines from top to bottom. A page that is too long for the screen scrolls so that the
// current line shows, with an arrow at each end where there are more.
void cMenuPages::Update()
{
    char above[] = "^";
    char below[] = "v";
    cRenderManager* manager = cRenderManager::Get();
    int last = mItemCount - 1;
    mLastVisible = last;
    float y = kMenuTop;
    DrawBackground();
    int scrolled;
    do {
        y = kMenuTop;
        scrolled = 0;
        mLastVisible = mItemCount - 1;
        for (int i = mFirstVisible; i < mItemCount; ++i) {
            float height = mItems[i]->GetHeight();
            float x = 0.5f - mWidth * 0.5f - 0.04f;
            if (x < 0.06f)
                x = 0.06f;
            mItems[i]->MoveTo(x, y);
            y += height + height * 0.5f;
            if (y > kMenuBottom) {
                mLastVisible = i;
                break;
            }
        }
        if (mCurrent > mLastVisible) {
            ++mFirstVisible;
            scrolled = 1;
        }
        if (mCurrent < mFirstVisible) {
            --mFirstVisible;
            scrolled = 1;
        }
    } while (scrolled);
    if (mFirstVisible > 0) {
        manager->DrawText(
            0.5f - manager->MeasureTextWidthFraction((const unsigned char*)above) * 0.5f,
            kMenuTop - manager->MeasureTextHeightFraction((const unsigned char*)above),
            above, 0, MENU_FONT);
    }
    if (mLastVisible < last) {
        manager->DrawText(
            0.5f - manager->MeasureTextWidthFraction((const unsigned char*)below) * 0.5f, y, below,
            0, MENU_FONT);
    }
    for (int i = mFirstVisible; i <= mLastVisible; ++i)
        mItems[i]->Draw();
}

// Brings the menu up and takes the controllers away from the game.
void cMenuPages::Show()
{
    gIsDebugMenuUp = 1;
    Enter();
    if (gControlSet)
        gClosedMenuControllers = gControlSet;
    QueueControlSet(CONTROLS_DEBUG_MENU);
}

// Takes the menu down and gives the controllers back.
void cMenuPages::Hide()
{
    gIsDebugMenuUp = 0;
    Leave();
    QueueControlSet(gClosedMenuControllers);
}

// Finds the widest line. A page is at least half as wide as the screen.
void cMenuPages::FitWidth()
{
    mWidth = 0.0f;
    for (int i = 0; i < mItemCount; ++i) {
        float width = mItems[i]->GetWidth();
        if (width > mWidth)
            mWidth = width;
    }
    mWidth = mWidth < 0.5f ? 0.5f : mWidth;
}

// Every page is as high as the screen allows.
float cMenuPages::GetHeight()
{
    return 0.8f;
}
