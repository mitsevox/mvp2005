// loadingscreens.cpp: picks the picture shown while the game loads (loadingscreens.h). Built inside
// render_all.cpp; the file name is ours.
#include "common/render/loadingscreens.h"
#include "gc/exception/gameloop.h"
#include <stdio.h>
#include <stdlib.h>

// A random one of the numbers that start at first.
#define RANDOM_FROM(first, count) ((count) > 0 ? (first) + rand() % (count) : (first))

// No picture has been shown yet.
cLoadingScreenManager::cLoadingScreenManager()
{
    mGameScreen = -1;
    mFrontendScreen = -1;
}

// The picture shown on the way from a game back to the menus.
void cLoadingScreenManager::GetFrontendScreen(char* archive, int archiveSize, char* picture, int pictureSize)
{
    GetScreenFiles(GetNextFrontendScreen(), archive, archiveSize, picture, pictureSize);
    ReportDebugMessage("cLoadingScreenManager::Loading screen - %s - %s\n", archive, picture);
}

// The picture shown on the way from the menus into a game.
void cLoadingScreenManager::GetGameScreen(char* archive, int archiveSize, char* picture, int pictureSize)
{
    GetScreenFiles(GetNextGameScreen(), archive, archiveSize, picture, pictureSize);
    ReportDebugMessage("cLoadingScreenManager::Loading screen - %s - %s\n", archive, picture);
}

// The picture shown when the console starts the game. There is only one.
void cLoadingScreenManager::GetBootScreen(char* archive, int, char* picture, int)
{
    sprintf(archive, "data/frontend/splash.big");
    sprintf(picture, "splash.%s", "gsh");
}

// A numbered picture is alone in an archive of the same number.
void cLoadingScreenManager::GetScreenFiles(int screen, char* archive, int, char* picture, int)
{
    sprintf(archive, "frontend/load%d.big", screen);
    sprintf(picture, "load%d.%s", screen, "gsh");
}

// A random picture the first time, then the next one in order. After the last comes the first.
int cLoadingScreenManager::GetNextGameScreen()
{
    if (mGameScreen == -1) {
        mGameScreen = RANDOM_FROM(0, GetLastGameScreen() - GetFirstGameScreen() + 1);
    } else {
        int next = mGameScreen + 1;
        if (next > GetLastGameScreen())
            next = GetFirstGameScreen();
        mGameScreen = next;
    }
    return mGameScreen;
}

// The same for the pictures shown on the way back to the menus.
int cLoadingScreenManager::GetNextFrontendScreen()
{
    if (mFrontendScreen == -1) {
        mFrontendScreen =
            GetLastGameScreen() + RANDOM_FROM(1, GetLastFrontendScreen() - GetFirstFrontendScreen() + 1);
    } else {
        int next = mFrontendScreen + 1;
        if (next > GetLastFrontendScreen())
            next = GetFirstFrontendScreen();
        mFrontendScreen = next;
    }
    return mFrontendScreen;
}

// Pictures 0 to 7 are shown on the way into a game.
int cLoadingScreenManager::GetFirstGameScreen()
{
    return 0;
}

// The last of the pictures shown on the way into a game.
int cLoadingScreenManager::GetLastGameScreen()
{
    return 7;
}

// Pictures 8 to 48 are shown on the way back to the menus.
int cLoadingScreenManager::GetFirstFrontendScreen()
{
    return 8;
}

// The last of the pictures shown on the way back to the menus.
int cLoadingScreenManager::GetLastFrontendScreen()
{
    return 48;
}
