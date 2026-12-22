// loadingscreens.cpp: picks the picture shown while the game loads (loadingscreens.h). Built inside
// unk_80303AC4.cpp; the file name is ours.
#include "unk/loadingscreens.h"
#include "gc/exception/gameloop.h"
#include <stdio.h>
#include <stdlib.h>

// A random one of the numbers that start at first.
#define RANDOM_FROM(first, count) ((count) > 0 ? (first) + rand() % (count) : (first))

cLoadingScreenManager::cLoadingScreenManager()
{
    mGameScreen = -1;
    mFrontendScreen = -1;
}

// The picture shown on the way from a game back to the menus.
void cLoadingScreenManager::GetFrontendScreen(char* archive, int archiveSize, char* picture, int pictureSize)
{
    GetScreenFiles(GetNextFrontendScreen(), archive, archiveSize, picture, pictureSize);
    fn_8033E958("cLoadingScreenManager::Loading screen - %s - %s\n", archive, picture);
}

// The picture shown on the way from the menus into a game.
void cLoadingScreenManager::GetGameScreen(char* archive, int archiveSize, char* picture, int pictureSize)
{
    GetScreenFiles(GetNextGameScreen(), archive, archiveSize, picture, pictureSize);
    fn_8033E958("cLoadingScreenManager::Loading screen - %s - %s\n", archive, picture);
}

// The picture shown when the console starts the game. There is only one.
void cLoadingScreenManager::GetBootScreen(char* archive, int, char* picture, int)
{
    sprintf(archive, "data/frontend/splash.big");
    sprintf(picture, "splash.%s", "gsh");
}

void cLoadingScreenManager::GetScreenFiles(int screen, char* archive, int, char* picture, int)
{
    sprintf(archive, "frontend/load%d.big", screen);
    sprintf(picture, "load%d.%s", screen, "gsh");
}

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

int cLoadingScreenManager::GetFirstGameScreen()
{
    return 0;
}

int cLoadingScreenManager::GetLastGameScreen()
{
    return 7;
}

int cLoadingScreenManager::GetFirstFrontendScreen()
{
    return 8;
}

int cLoadingScreenManager::GetLastFrontendScreen()
{
    return 48;
}
