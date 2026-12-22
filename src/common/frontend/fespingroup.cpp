// fespingroup.cpp: a choice with an arrow on each side. See fespingroup.h.
#include "common/frontend/fespingroup.h"

#include "common/frontend/femeter.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

extern "C" int fn_802D7EE4(int slot);

cFESpinGroup::cFESpinGroup(const char* name, int depth, bool visible, bool enabled, int x, int y,
                           int width, int height, cFEScreen* screen, bool flag8, bool flag9,
                           float alpha)
    : cFEGroup(name, depth, visible, enabled, x, y, width, height, false, flag8, flag9, alpha),
      mNextArrow(0), mPreviousArrow(0), mScreen(screen)
{
    mType = FEELEMENT_SPIN_GROUP;
}

void cFESpinGroup::Init()
{
    cFEGroup::Init();
    mNextArrow = Get("NEXT", true)->AsButton();
    mPreviousArrow = Get("PREV", true)->AsButton();
}

void cFESpinGroup::Update()
{
    int steps = mNextRepeat.GetSteps();
    for (int i = 0; i < steps; ++i)
        OnNext(true);
    steps = mPreviousRepeat.GetSteps();
    for (int i = 0; i < steps; ++i)
        OnPrevious(true);
}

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

void cFESpinGroup::OnNextReleased()
{
    if (mNextArrow)
        mNextArrow->SetPressed(false);
    mNextRepeat.Release();
}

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

bool cFESpinGroup::CheckPointer(cFEScreen* screen)
{
    fn_802D7EE4(GetId());
    fn_802D7EE4(GetId());
    return false;
}

void cFESpinGroup::SetArrowsVisible(bool visible)
{
    mNextArrow->SetVisible(visible);
    mPreviousArrow->SetVisible(visible);
}
