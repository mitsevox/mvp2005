// fespingroup.cpp: a choice with an arrow on each side. See fespingroup.h.
#include "common/frontend/fespingroup.h"

#include "common/frontend/femeter.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"

// The screen is the one that hears of each step.
cFESpinGroup::cFESpinGroup(const char* name, int depth, bool visible, bool enabled, int x, int y,
                           int width, int height, cFEScreen* screen, bool absolute, bool keepsX,
                           float alpha)
    : cFEGroup(name, depth, visible, enabled, x, y, width, height, false, absolute, keepsX, alpha),
      mNextArrow(0), mPreviousArrow(0), mScreen(screen)
{
    mType = FEELEMENT_SPIN_GROUP;
}

// The arrows are the buttons "NEXT" and "PREV" of the group.
void cFESpinGroup::Init()
{
    cFEGroup::Init();
    mNextArrow = Get("NEXT", true)->AsButton();
    mPreviousArrow = Get("PREV", true)->AsButton();
}

// An arrow that is held steps on by itself.
void cFESpinGroup::Update()
{
    int steps = mNextRepeat.GetSteps();
    for (int i = 0; i < steps; ++i)
        OnNext(true);
    steps = mPreviousRepeat.GetSteps();
    for (int i = 0; i < steps; ++i)
        OnPrevious(true);
}

// An arrow that is hidden makes no sound.
void cFESpinGroup::OnNext(bool playSound)
{
    if (mEnabled) {
        if (mNextArrow) {
            if (mNextArrow->mVisible && playSound)
                FrontendAudio::Get()->Play(156);
            mNextArrow->SetPressed(true);
        }
        SpinNext();
        mNextRepeat.Press();
    }
}

// The arrow stops looking pressed.
void cFESpinGroup::OnNextReleased()
{
    if (mNextArrow)
        mNextArrow->SetPressed(false);
    mNextRepeat.Release();
}

// The other way round from OnNext.
void cFESpinGroup::OnPrevious(bool playSound)
{
    if (mEnabled) {
        if (mPreviousArrow) {
            if (mPreviousArrow->mVisible && playSound)
                FrontendAudio::Get()->Play(155);
            mPreviousArrow->SetPressed(true);
        }
        SpinPrevious();
        mPreviousRepeat.Press();
    }
}

// The arrow stops looking pressed.
void cFESpinGroup::OnPreviousReleased()
{
    if (mPreviousArrow)
        mPreviousArrow->SetPressed(false);
    mPreviousRepeat.Release();
}

// A choice is a list of texts or of pictures, or a meter that goes from empty to full in a hundred
// steps.
void cFESpinGroup::SpinNext()
{
    for (cFEElement* element = mNext; element && element->mDepth > mDepth;
         element = element->mNext) {
        if (element->mType == FEELEMENT_TEXT_LIST)
            element->AsTextList()->Next();
        else if (element->mType == FEELEMENT_SHAPE_LIST)
            element->AsShapeList()->Next();
        else if (element->mType == FEELEMENT_GROUP && IsMeter(element->AsGroup())
                 && element->mEnabled) {
            float value = GetMeterValue(element->AsGroup());
            SetMeterValue(element->AsGroup(), value + 0.01f);
        }
    }
    mScreen->OnSpin(this, true);
}

// The other way round from SpinNext.
void cFESpinGroup::SpinPrevious()
{
    for (cFEElement* element = mNext; element && element->mDepth > mDepth;
         element = element->mNext) {
        if (element->mType == FEELEMENT_TEXT_LIST)
            element->AsTextList()->Previous();
        else if (element->mType == FEELEMENT_SHAPE_LIST)
            element->AsShapeList()->Previous();
        else if (element->mType == FEELEMENT_GROUP && IsMeter(element->AsGroup())
                 && element->mEnabled) {
            float value = GetMeterValue(element->AsGroup());
            SetMeterValue(element->AsGroup(), value - 0.01f);
        }
    }
    mScreen->OnSpin(this, false);
}

// The meters of the group stay as they are, and the screen is not told.
void cFESpinGroup::SetIndex(int index)
{
    for (cFEElement* element = mNext; element && element->mDepth > mDepth;
         element = element->mNext) {
        if (element->mType == FEELEMENT_TEXT_LIST)
            element->AsTextList()->SetIndex(index);
        else if (element->mType == FEELEMENT_SHAPE_LIST)
            element->AsShapeList()->SetIndex(index);
    }
}

// One look for each arrow. The GameCube has no pointer to press them with.
bool cFESpinGroup::CheckPointer(cFEScreen* screen)
{
    GetControllerBackendWord(GetId());
    GetControllerBackendWord(GetId());
    return false;
}

// The choice still steps while its arrows are hidden.
void cFESpinGroup::SetArrowsVisible(bool visible)
{
    mNextArrow->SetVisible(visible);
    mPreviousArrow->SetVisible(visible);
}
