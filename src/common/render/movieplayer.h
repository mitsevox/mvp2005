// movieplayer.h: cMoviePlayer, which decodes a movie and draws it on the screen. The front end
// tells it what to play (cFEMoviePlayer). The names are ours (evidence.tsv).
#ifndef MOVIEPLAYER_H
#define MOVIEPLAYER_H

#include "eagl/singledraw.h"
#include "rcmp/avplayer.h"

namespace RCMP { class VD; }

// Plays one movie at a time, once or over and over. A movie that repeats has a second player
// waiting at its first picture, so that it starts again without a gap.
class cMoviePlayer {
public:
    cMoviePlayer();
    ~cMoviePlayer();

    // Makes the game's one movie player, and gives the movie library its memory.
    static void Create();
    static cMoviePlayer* Get();
    static void Destroy();

    // Opens a movie and starts it. False when another one is playing or this one has no picture.
    int Play(const char* path, bool sound, int loop);
    // Ends the movie.
    void Stop();
    // Closes the files and frees the memory of the movie.
    void Close();
    // Where the movie is drawn and how large, in pixels.
    void SetWindow(float left, float top, float width, float height);
    // Draws the next movies over the whole screen.
    void ResetWindow();
    void Draw();
    // Decodes the next picture when it is due. False when no movie plays any more.
    int Update();
    // Goes back to the start of a movie that repeats, if it has reached its end.
    void RestartIfNeeded();

    // Stop the picture and the sound, and let both go on.
    void Pause()
    {
        mPlayer->Pause();
        mPaused = 1;
    }
    void UnPause()
    {
        mPlayer->UnPause();
        mPaused = 0;
    }
    RCMP::AV_PLAYER* GetPlayer() { return mPlayer; }

private:
    enum { kIdle = 0, kPlaying = 2 };

    void SetUpDisplay();
    void Restart();

    int mState;                    // 0x000
    RCMP::AV_PLAYER* mPlayer;      // 0x004 the one of the two that is playing
    RCMP::AV_PLAYER* mPlayers[2];  // 0x008 the second only when the movie repeats
    RCMP::VD* mDisplay;            // 0x010 what draws the pictures
    float mMovieWidth;             // 0x014 in pixels
    float mMovieHeight;            // 0x018
    float mScreenWidth;            // 0x01C
    float mScreenHeight;           // 0x020
    float mLeft;                   // 0x024
    float mTop;                    // 0x028
    float mScaleX;                 // 0x02C
    float mScaleY;                 // 0x030
    int mStopped;                  // 0x034
    int mLoop;                     // 0x038
    int mSound;                    // 0x03C
    int mFrameDrawn;               // 0x040 the picture has been drawn before
    int mAudioFinished;            // 0x044
    RCMP::FRAME* mFrame;           // 0x048 the picture that is shown, 0 after the last
    char mPath[128];               // 0x04C
    EAGL::DrawTextured mDraw;      // 0x0CC made ready but never drawn with
    int mRestart;                  // 0x1A8
    int mPaused;                   // 0x1AC
};

#endif
