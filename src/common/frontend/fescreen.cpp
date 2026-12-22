// fescreen.cpp: the base class of the menu screens. See fescreen.h.
#include "common/frontend/fescreen.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fescroll.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/native_render_api.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The element that the pointer is being tested against.
extern cFEElement* lbl_8061ABE4;

// Makes a shape as wide as a line of text.
extern "C" void fn_800DD204(cFEText* text, cFEShape* shape);

// Starts without elements and animations, as the screen that is seen.
cFEScreen::cFEScreen(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer)
    : cFEGroup(name, 0, visible, enabled, x, y, width, height, false, false, false, 1.0f) {
    mEntered = false;
    mIsArrangement = false;
    mLastElement = 0;
    mFirstAnim = 0;
    mShown = this;
    mType = FEELEMENT_SCREEN;
    SetLayer(layer);
    mArrangementName[0] = 0;
    mArrangementsFound = false;
}

// The screen owns its elements and its animations.
cFEScreen::~cFEScreen() {
    cFEElement* element = mNext;
    while (element) {
        cFEElement* old = element;
        element = element->mNext;
        delete old;
    }
    cFEScreenAnim* anim = mFirstAnim;
    while (anim) {
        cFEScreenAnim* old = anim;
        anim = anim->mNext;
        delete old;
    }
}

// Puts an element at the end of the list, in the layer of the screen.
void cFEScreen::AddElement(cFEElement* element) {
    element->SetLayer(mLayer);
    if (mLastElement)
        mLastElement->mNext = element;
    if (!mNext)
        mNext = element;
    mLastElement = element;
}

// Puts an animation at the front of the list.
void cFEScreen::AddAnim(cFEScreenAnim* anim) {
    if (!mFirstAnim) {
        mFirstAnim = anim;
    } else {
        anim->mNext = mFirstAnim;
        mFirstAnim = anim;
    }
}

// Draws the elements that are straight below the screen; groups draw their own.
void cFEScreen::Draw() {
    if (mVisible) {
        for (cFEElement* element = mFirstChild; element; element = element->mNextSibling) {
            if (element->mVisible)
                element->Draw();
        }
    }
}

// Whether one of the animations is under way.
bool cFEScreen::IsAnimating() {
    for (cFEScreenAnim* anim = mFirstAnim; anim; anim = anim->mNext) {
        if (anim->mPlaying)
            return true;
    }
    return false;
}

// The arrangements are screens of the same layout called NAME0, NAME1 and so on. An element that is
// in one of them can be moved by the animations.
void cFEScreen::FindArrangements() {
    const char* name = mName;
    if (mArrangementName[0])
        name = mArrangementName;
    if (mArrangementsFound || IsArrangement() || HasNoArrangements())
        return;

    cFEScreen* screen = cFEManager::Get()->FindScreen(name);
    if (screen && screen != this) {
        screen->mShown = this;
        screen->FindArrangements();
    }
    int i;
    for (i = 0; i < 50; ++i) {
        char text[20];
        mArrangements[i] = 0;
        sprintf(text, "%s%d", name, i);
        cFEScreen* arrangement = cFEManager::Get()->FindScreen(text);
        if (arrangement && arrangement->IsArrangement())
            mArrangements[i] = arrangement;
    }
    for (i = 0; i < 50; ++i) {
        if (mArrangements[i]) {
            for (cFEElement* element = mArrangements[i]->mNext; element; element = element->mNext) {
                cFEElement* found = Find(element->mName, true);
                if (found)
                    found->mUnkBit10 = true;
            }
        }
    }
    mArrangementsFound = true;
}

// Animates the screen, then updates each of its elements.
void cFEScreen::Update() {
    if (!IsArrangement()) {
        FindArrangements();
        UpdateAnims();
        for (cFEElement* element = mNext; element; element = element->mNext)
            element->Update();
    }
}

// Collects where every animation is now, and has the front end draw again if there is one.
void cFEScreen::UpdateAnims() {
    float time = cFEManager::sFrameCount * (1.0f / 60.0f);
    Blend blends[50];
    float amount = 0.0f;
    int from;
    int to;
    int count = 0;
    for (cFEScreenAnim* anim = mFirstAnim; anim; anim = anim->mNext) {
        if (anim->mPlaying) {
            anim->mKey = 0;
            while (anim->NextKey(time)) {
                anim->GetKey(time, &from, &to, &amount);
                cFEScreen* fromScreen = mArrangements[from];
                cFEScreen* toScreen = mArrangements[to];
                if (fromScreen && toScreen && fromScreen->IsArrangement() &&
                    toScreen->IsArrangement()) {
                    blends[count].mFrom = from;
                    blends[count].mTo = to;
                    blends[count].mAmount = amount;
                    ++count;
                }
            }
        }
    }
    if (count) {
        BlendElements(mShown->mNext, blends, count);
        cFEManager::Get()->SetKeepDrawing(1);
    }
}

// The element is placed between where it is in the one arrangement and in the other.
void cFEScreen::BlendElements(cFEElement* element, const Blend* blends, int count) {
    if (!element)
        return;
    for (cFEElement* child = element; child; child = child->mNextSibling) {
        if (child->mUnkBit10) {
            int i;
            for (i = 0; i < count; ++i) {
                cFEScreen* fromScreen = mArrangements[blends[i].mFrom];
                cFEScreen* toScreen = mArrangements[blends[i].mTo];
                cFEElement* from = fromScreen->Find(child->mName, true);
                cFEElement* to = toScreen->Find(child->mName, true);
                if (from && to)
                    child->Blend(from, to, blends[i].mAmount);
            }
        }
        if (child->mType == FEELEMENT_GROUP || child->mType == FEELEMENT_SPIN_GROUP)
            BlendElements(((cFEGroup*)child)->mFirstChild, blends, count);
    }
}

// Shows or hides the screen, with the animation that belongs to it.
void cFEScreen::SetVisible(bool visible) {
    cFEElement::SetVisible(visible);
    cFEScreenAnim* anim;
    if (visible)
        anim = FindAnim("VISIBLE");
    else
        anim = FindAnim("INVISIBLE");
    if (anim)
        anim->Start();
}

// Stops the movie behind the menus from being read while the screen loads, and fits the shape behind
// the title to its text.
void cFEScreen::Init() {
    cFEGroup::Init();
    cFEMoviePlayer::Get()->Pause(0, 0);
    cFEElement* title = Find("TITLESLIDE", false);
    if (title) {
        cFEGroup* group = title->AsGroup();
        cFEElement* text = group->FindType(FEELEMENT_TEXT, true);
        cFEElement* shape = group->FindType(FEELEMENT_SHAPE, true);
        if (shape && text)
            fn_800DD204(text->AsText(), shape->AsShape());
    }
}

// Starts the "ENTER" animation. The bar at the bottom goes over the full width of a wide picture.
void cFEScreen::OnEnter() {
    if (lbl_8061FEDC->GetWideAspectMode()) {
        cFEElement* bar = Find("BOTBAR", true);
        if (bar)
            bar->mUnkBit8 = true;
    }
    Unk270();
    cFEScreenAnim* anim = FindAnim("ENTER");
    if (anim)
        anim->Start();
}

// Nothing to do.
void cFEScreen::Unk270() {}

// Leaves the button alone.
bool cFEScreen::OnUp(int pad) { return false; }

// Leaves the button alone.
bool cFEScreen::OnDown(int pad) { return false; }

// Only the loop over the depth is left of what printed each element.
void cFEScreen::PrintElements() {
    for (cFEElement* element = mNext; element; element = element->mNext) {
        for (int i = 0; i < (int)element->mDepth; ++i)
            ;
    }
}

// Asks the elements in turn, leaving out what is in a group that is hidden or disabled. While they
// are asked, the front end knows the screen as the one the pointer is on.
bool cFEScreen::CheckPointer(cFEScreen* screen) {
    if (!IsVisible() || !IsEnabled())
        return false;
    {
        cFEElement* element = mNext;
        bool skip = false;
        unsigned int depth = 0;
        lbl_8061ABE4 = this;
        if (element && !(element->IsVisible() && element->IsEnabled())) {
            depth = element->mDepth;
            skip = true;
        }
        while (element) {
            if (!skip && element->CheckPointer(screen)) {
                lbl_8061ABE4 = 0;
                return true;
            }
            element = element->mNext;
            if (element) {
                if (skip) {
                    if (element->IsVisible() && element->IsEnabled() && element->mDepth <= depth)
                        skip = false;
                } else {
                    if (!(element->IsVisible() && element->IsEnabled()))
                        skip = true;
                    if (skip)
                        depth = element->mDepth;
                }
            }
        }
        lbl_8061ABE4 = 0;
    }
    return false;
}

// The same walk for the elements that can be seen, enabled or not.
bool cFEScreen::Unk0B8(int value) {
    if (!IsVisible())
        return false;
    {
        cFEElement* element = mNext;
        bool skip = false;
        unsigned int depth = 0;
        lbl_8061ABE4 = this;
        if (element && !element->IsVisible()) {
            depth = element->mDepth;
            skip = true;
        }
        while (element) {
            if (!skip && element->Unk0B8(value)) {
                lbl_8061ABE4 = 0;
                return true;
            }
            element = element->mNext;
            if (element) {
                if (skip) {
                    if (element->IsVisible() && element->mDepth <= depth)
                        skip = false;
                } else {
                    skip = !element->IsVisible();
                    if (skip)
                        depth = element->mDepth;
                }
            }
        }
        lbl_8061ABE4 = 0;
    }
    return false;
}

// Tells the screen that it is gone, if it asked for that, and lets the movie go on.
void cFEScreen::OnExit() {
    if (mEntered) {
        mEntered = false;
        OnExited();
    }
    cFEMoviePlayer::Get()->Pause(1, 0);
}

// Looks through the list of animations.
cFEScreenAnim* cFEScreen::FindAnim(const char* name) {
    for (cFEScreenAnim* anim = mFirstAnim; anim; anim = anim->mNext) {
        if (strcmp(anim->mName, name) == 0)
            return anim;
    }
    return 0;
}

// A screen that loses the controller lets go of every direction it still has pressed.
void cFEScreen::SetEnabled(bool enabled) {
    cFEElement::SetEnabled(enabled);
    if (!enabled) {
        for (cFEElement* element = mNext; element; element = element->mNext) {
            switch (element->mType) {
            case FEELEMENT_SPIN_GROUP:
                element->AsSpinGroup()->OnPreviousReleased();
                element->AsSpinGroup()->OnNextReleased();
                break;
            case FEELEMENT_GRID_GROUP:
                element->AsGridGroup()->OnUpReleased();
                element->AsGridGroup()->OnDownReleased();
                element->AsGridGroup()->OnLeftReleased();
                element->AsGridGroup()->OnRightReleased();
                break;
            case FEELEMENT_HSCROLL:
                element->AsHScroll()->OnLeftReleased();
                element->AsHScroll()->OnRightReleased();
                break;
            case FEELEMENT_VSCROLL:
                element->AsVScroll()->OnUpReleased();
                element->AsVScroll()->OnDownReleased();
                break;
            }
        }
    }
}

// Screens that share a design share their arrangements this way.
void cFEScreen::SetArrangementName(const char* name) { strcpy(mArrangementName, name); }

// The remainder of the library's random number.
unsigned int cFEScreen::GetRandom(unsigned int limit) {
    return limit ? rand() % limit : 0;
}
