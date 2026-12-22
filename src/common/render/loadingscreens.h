// loadingscreens.h: picks the picture shown while the game loads. The class name is EA's, from its
// debug text; the others are ours.
#ifndef LOADINGSCREENS_H
#define LOADINGSCREENS_H

// The pictures are numbered files. Each kind starts at a random one of its own and then shows them
// in order.
class cLoadingScreenManager {
public:
    cLoadingScreenManager();

    // Each writes the path of the next picture's archive and the picture's name inside it.
    void GetFrontendScreen(char* archive, int archiveSize, char* picture, int pictureSize);
    void GetGameScreen(char* archive, int archiveSize, char* picture, int pictureSize);
    void GetBootScreen(char* archive, int archiveSize, char* picture, int pictureSize);

private:
    void GetScreenFiles(int screen, char* archive, int archiveSize, char* picture, int pictureSize);
    int GetNextGameScreen();
    int GetNextFrontendScreen();
    int GetFirstGameScreen();
    int GetLastGameScreen();
    int GetFirstFrontendScreen();
    int GetLastFrontendScreen();

    int mGameScreen; // 0x0 the last one shown, -1 before the first
    int mFrontendScreen;
};

#endif
