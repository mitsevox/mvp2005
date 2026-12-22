// movieplayer.cpp: plays the movies of the front end. See movieplayer.h. Built inside
// unk_80303AC4.cpp; the file name is ours.
#include "unk/movieplayer.h"

#include "eagl/rendercontext.h"
#include "rcmp/hwvideodisplaylist.h"
#include "realcore/realmem.h"
#include "realgraph/realshape/shape.h"
#include "unk/native_render_api.h"

#include <string.h>

#define DELETE_AND_CLEAR(pointer) \
    if (pointer) { \
        delete pointer; \
        pointer = 0; \
    }

extern "C" void* MEM_allocalign(const char* name, int size, int alignment, int offset,
                                int memoryClass);

// The size of the buffer that a movie is read through.
enum { kMovieBufferSize = 0x132000 };

extern cMoviePlayer* lbl_80620144;
// How far the picture runs ahead of the sound, in milliseconds.
extern int lbl_80620148;

// The library takes its memory from the game's memory manager.
void cMoviePlayer::Create()
{
    RCMP::rcmp_sys.mAlloc = MEM_allocalign;
    RCMP::rcmp_sys.mFree = (void (*)(void*))MEM_free;
    RCMP::rcmp_sys.mAllocContext = 0x100;
    lbl_80620144 = new ((cMemHeap*)0) cMoviePlayer;
}

// The game has one.
cMoviePlayer* cMoviePlayer::Get()
{
    return lbl_80620144;
}

// Starts with no movie, drawn over the whole screen.
cMoviePlayer::cMoviePlayer()
{
    mDisplay = 0;
    mMovieWidth = 0.0f;
    mMovieHeight = 0.0f;
    mScreenWidth = 0.0f;
    mScreenHeight = 0.0f;
    mLeft = 0.0f;
    mTop = 0.0f;
    mScaleX = cRenderManager::Get()->GetTargetWidth() / 640.0f;
    mScaleY = cRenderManager::Get()->GetTargetHeight() / 448.0f;
    mStopped = 0;
    mPlayer = 0;
    mPlayers[0] = 0;
    mPlayers[1] = 0;
    mState = kIdle;
    mFrameDrawn = 0;
    mAudioFinished = 0;
    mFrame = 0;
    mDraw.Init();
    mRestart = 0;
    mPaused = 0;
}

// Both players are deleted; the current one is one of them.
void cMoviePlayer::Close()
{
    mState = kIdle;
    DELETE_AND_CLEAR(mDisplay);
    DELETE_AND_CLEAR(mPlayers[0]);
    DELETE_AND_CLEAR(mPlayers[1]);
    mPlayer = 0;
}

// Ends the movie that is playing.
cMoviePlayer::~cMoviePlayer()
{
    Close();
}

// Can be called when there is no player.
void cMoviePlayer::Destroy()
{
    DELETE_AND_CLEAR(lbl_80620144);
}

// The files stay open until Close.
void cMoviePlayer::Stop()
{
    mStopped = 1;
    mState = kIdle;
}

// Makes the display for the movie's kind of picture, in the middle of the screen.
void cMoviePlayer::SetUpDisplay()
{
    DELETE_AND_CLEAR(mDisplay);
    mDisplay = RCMP::EAGL_VD_create(mPlayer->GetVideoDecoder(), mFrame,
                                    cRenderManager::Get()->GetDevice(),
                                    cRenderManager::Get()->GetRenderContext());
    SHAPE* shape = mFrame->GetShape();
    mMovieWidth = shape->width;
    mMovieHeight = shape->height;
    cRenderManager::Get()->GetRenderContext()->GetSize(mScreenWidth, mScreenHeight);
    mLeft = (mScreenWidth - mMovieWidth * mScaleX) * 0.5f;
    mTop = (mScreenHeight - mMovieHeight * mScaleY) * 0.5f;
    mDisplay->SetPosition(mLeft, mTop, 0.0f);
    mDisplay->SetScale(mScaleX, mScaleY);
}

// A movie that repeats is opened twice.
int cMoviePlayer::Play(const char* path, bool sound, int loop)
{
    if (mState != kIdle)
        return 0;
    mState = kPlaying;
    mSound = sound;
    mPaused = 0;
    mFrameDrawn = 0;
    mAudioFinished = 0;
    mFrame = 0;
    mLoop = loop;
    strcpy(mPath, path);
    if (mLoop) {
        mPlayers[0] = new RCMP::AV_PLAYER(mPath, kMovieBufferSize, RCMP::AV_PLAYER::LOAD_STREAM,
                                          mSound ? RCMP::AV_PLAYER::SOUND_ON
                                                 : RCMP::AV_PLAYER::SOUND_OFF);
        mPlayers[1] = new RCMP::AV_PLAYER(mPath, kMovieBufferSize, RCMP::AV_PLAYER::LOAD_STREAM,
                                          mSound ? RCMP::AV_PLAYER::SOUND_ON
                                                 : RCMP::AV_PLAYER::SOUND_OFF);
    } else {
        mPlayers[0] = new RCMP::AV_PLAYER(mPath, kMovieBufferSize, RCMP::AV_PLAYER::LOAD_STREAM,
                                          sound ? RCMP::AV_PLAYER::SOUND_ON
                                                : RCMP::AV_PLAYER::SOUND_OFF);
        mPlayers[1] = 0;
    }
    mPlayer = mPlayers[0];
    mFrame = mPlayer->Start(2, lbl_80620148);
    mPlayer->Pause();
    if (!mFrame)
        return 0;
    SetUpDisplay();
    mStopped = 0;
    mPlayer->UnPause();
    return 1;
}

// Moves and resizes the movie that is playing.
void cMoviePlayer::SetWindow(float left, float top, float width, float height)
{
    mLeft = left;
    mTop = top;
    mScaleX = width / mMovieWidth;
    mScaleY = height / mMovieHeight;
    mDisplay->SetPosition(mLeft, mTop, 0.0f);
    mDisplay->SetScale(mScaleX, mScaleY);
}

// Takes effect when the next movie starts.
void cMoviePlayer::ResetWindow()
{
    mLeft = 0.0f;
    mTop = 0.0f;
    mScaleX = cRenderManager::Get()->GetTargetWidth() / 640.0f;
    mScaleY = cRenderManager::Get()->GetTargetHeight() / 448.0f;
}

// Leaves the work to RestartIfNeeded.
void cMoviePlayer::Restart()
{
    mRestart = 1;
}

// A picture that was drawn before is only shown again. Movies lie behind everything else.
void cMoviePlayer::Draw()
{
    cRenderManager::Get()->DisableDepthWrites();
    if (mFrameDrawn) {
        mDisplay->Redraw();
    } else {
        mDisplay->Draw(mFrame);
        mFrameDrawn = 1;
    }
    cRenderManager::Get()->EnableDepthWrites();
}

// The movie is over when its sound is, unless it repeats.
int cMoviePlayer::Update()
{
    if (!mFrameDrawn && mFrame)
        return 1;
    if (mState != kPlaying)
        return 0;
    if (mStopped) {
        mState = kIdle;
        return 0;
    }
    if (mPaused)
        return 1;
    if (!mFrame) {
        mFrameDrawn = 1;
        mAudioFinished = mPlayer->IsAudioFinished();
    } else if (mPlayer->IsTimeForDecode()) {
        mDisplay->BeforeDecode();
        mFrame = mPlayer->GetFrame(mPlayer->GetRequestedFrame());
        if (mFrame)
            mFrameDrawn = 0;
        else
            mFrameDrawn = 1;
    }
    if (mAudioFinished && mLoop) {
        Restart();
        mAudioFinished = 0;
    }
    if (mAudioFinished || mStopped) {
        mState = kIdle;
        return 0;
    }
    return 1;
}

// Changes to the player that waits at the start, and opens the movie again for the time after that.
void cMoviePlayer::RestartIfNeeded()
{
    if (mRestart) {
        if (mDisplay) {
            mDisplay->BeforeDecode();
            DELETE_AND_CLEAR(mDisplay);
        }
        if (mPlayer == mPlayers[0]) {
            mPlayer = mPlayers[1];
            delete mPlayers[0];
            mPlayers[0] = new RCMP::AV_PLAYER(mPath, kMovieBufferSize, RCMP::AV_PLAYER::LOAD_STREAM,
                                              mSound ? RCMP::AV_PLAYER::SOUND_ON
                                                     : RCMP::AV_PLAYER::SOUND_OFF);
        } else {
            mPlayer = mPlayers[0];
            delete mPlayers[1];
            mPlayers[1] = new RCMP::AV_PLAYER(mPath, kMovieBufferSize, RCMP::AV_PLAYER::LOAD_STREAM,
                                              mSound ? RCMP::AV_PLAYER::SOUND_ON
                                                     : RCMP::AV_PLAYER::SOUND_OFF);
        }
        mFrame = mPlayer->Start(2, lbl_80620148);
        SetUpDisplay();
        mAudioFinished = 0;
        mRestart = 0;
        mFrameDrawn = 0;
    }
}
