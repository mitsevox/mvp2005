#include "common/frontend/screens/fefticker.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"

// Starts with an empty line.
cFEFTicker::cFEFTicker(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTopic = 0;
    mStopped = 0;
    mTextWidth = 0.0f;
    mText[0] = 0;
}

// Goes on with the news where the last screen left off. There is no news outside a franchise.
void cFEFTicker::Init() {
    cFEMenuScreen::Init();
    mScrollText = Get("SCROLLTEXT", true)->AsText();
    if (!cFESettings::Get()->IsFranchise()) {
        mStopped = 1;
        SetTopic(0);
        SetVisible(false);
    } else {
        int x = cFESettings::Get()->mData.mUnk020;
        int topic = cFESettings::Get()->mData.mUnk024;
        if (!topic) {
            SetTopic(2);
        } else {
            SetTopic(topic);
            mTextX = x;
        }
        mStopped = 0;
    }
    Update();
}

// Counts as entered at once: there is nothing to wait for.
void cFEFTicker::OnEnter() {
    cFEMenuScreen::OnEnter();
    MarkEntered();
}

// Moves the line on. When the last of it has left the screen, the other topic comes in.
void cFEFTicker::Update() {
    cFEMenuScreen::Update();
    if (!mStopped) {
        int width = cFEManager::Get()->GetScreenWidth();
        mScrollText->SetX(mTextX);
        mScrollText->SetText(mText);
        mTextX--;
        if (mTextX < -mTextWidth) {
            mTextX = width - 1;
            switch (mTopic) {
            case 2:
                SetTopic(3);
                break;
            case 3:
                SetTopic(2);
                break;
            }
        }
    }
}

// Remembers what the ticker was showing, so that it goes on from there on the next screen.
void cFEFTicker::OnExited() {
    cFESettings::Get()->mData.mUnk024 = mTopic;
    cFESettings::Get()->mData.mUnk020 = mTextX;
}

// Changes between the two topics that take turns.
void cFEFTicker::Unk230(int value, int value2) {
    switch (mTopic) {
    case 2:
        SetTopic(3);
        break;
    case 3:
        SetTopic(2);
        break;
    }
}
