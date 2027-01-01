// felayout.cpp: the screens of one layout file. See felayout.h.
#include "common/frontend/felayout.h"

#include "common/frontend/femanager.h"

#include <string.h>

// Room for 100 screens, none of them there yet.
cFELayout::cFELayout(const char* name) : mWidth(0), mHeight(0), mNumScreens(0)
{
    strncpy(mName, name, 41);
    for (int screen = 0; screen < 100; ++screen)
        mScreens[screen] = 0;
}

// The screens belong to the layout.
cFELayout::~cFELayout()
{
    for (int screen = 0; screen < mNumScreens; ++screen) {
        delete mScreens[screen];
        mScreens[screen] = 0;
    }
    mNumScreens = 0;
}

// Called by the screen factory for each screen in the file.
void cFELayout::AddScreen(cFEScreen* screen)
{
    mScreens[mNumScreens++] = screen;
}

// Compares the names of the screens in the order they were added.
cFEScreen* cFELayout::FindScreen(const char* name)
{
    for (int screen = 0; screen < mNumScreens; ++screen) {
        if (strcmp(mScreens[screen]->mName, name) == 0)
            return mScreens[screen];
    }
    return 0;
}

// The same as FindScreen.
cFEScreen* cFELayout::GetScreen(const char* name)
{
    return FindScreen(name);
}

// In the order the screens were added.
void cFELayout::Update()
{
    for (int screen = 0; screen < mNumScreens; ++screen)
        mScreens[screen]->Update();
}

// The frame after the screens' own steps is always drawn.
void cFELayout::OnEnter()
{
    cFEManager::sDrawOnce = 1;
    CallAll(&cFEScreen::OnEnter);
}

// The frame after the screens' own steps is always drawn.
void cFELayout::OnExit()
{
    cFEManager::sDrawOnce = 1;
    CallAll(&cFEScreen::OnExit);
}

// In the order the screens were added.
void cFELayout::CallAll(ScreenFunction function)
{
    for (int screen = 0; screen < mNumScreens; ++screen)
        (mScreens[screen]->*function)();
}

// The same as CallAll.
void cFELayout::CallAllScreens(ScreenFunction function)
{
    for (int screen = 0; screen < mNumScreens; ++screen)
        (mScreens[screen]->*function)();
}

// The last screen added is the one on top.
void cFELayout::CallUntilUsed(int pad, ButtonFunction function)
{
    for (int screen = mNumScreens - 1; screen >= 0; --screen) {
        if (mScreens[screen]->IsEnabled() && (mScreens[screen]->*function)(pad))
            break;
    }
}

// Each screen looks through its groups too.
cFEElement* cFELayout::FindElement(const char* name)
{
    for (int screen = 0; screen < mNumScreens; ++screen) {
        cFEElement* element = mScreens[screen]->Find(name, true);
        if (element)
            return element;
    }
    return 0;
}
