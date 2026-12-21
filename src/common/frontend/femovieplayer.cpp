// femovieplayer.cpp: the movies behind and between the menus. See femovieplayer.h.
#include "common/frontend/femovieplayer.h"

#include "gamelib/gamelib.h"

#include <stdio.h>

namespace Snd {
class System {
public:
    static bool IsInited();
};
}

namespace RCMP {
// The library's player for one movie with its sound.
class AV_PLAYER {
public:
    void Pause();
    void UnPause();
};
}

// The game's one movie player, which this code tells what to play. In progress.
struct cMoviePlayer {
    int mUnk000;
    RCMP::AV_PLAYER* mPlayer; // 0x004
    char mPad008[0x1A4];
    int mPaused;              // 0x1AC
};

extern "C" cMoviePlayer* fn_8031CECC();
extern "C" void fn_8031D014(cMoviePlayer* player);
extern "C" void fn_8031D134(cMoviePlayer* player);
extern "C" void fn_8031D2DC(cMoviePlayer* player, const char* path, bool sound, int);
extern "C" void fn_8031D494(cMoviePlayer* player, float left, float top, float right, float bottom);
extern "C" void fn_8031D54C(cMoviePlayer* player);
extern "C" void fn_8031D61C(cMoviePlayer* player);
extern "C" int fn_8031D6B0(cMoviePlayer* player);
extern "C" int fn_8033E958(const char* format, ...);

static cFEMoviePlayer* sMoviePlayer = 0;

static const char* sMovieFiles[] = {
    "mainmenu", "generic", "season", "playnow", "franchis", "tournamt", "hrderby", "season",
    "creditm", "easports", "thx", "mvpintro", "demo", "x_sell", "trun_b", "tfield_b", "tbat_b",
    "tpitch_b", "tbatpit", "cameo01", "cameo02", "cameo03", "cameo04", "cameo05", "cameo06",
    "cameo07", "cameo09", "cameo10", "cameo11", "cameo12", "cameo13", "cameo14", "cameo15",
    "cameo17", "cameo18", "cameo19", "cameo20", "cameo21", "cameo22", "cameo23", "cameo24",
    "cameo25", "cameo26", "cameo27", "cameo28", "cameo29", "cameo30", "cameo31", "cameo32",
    "cameo33", "cameo34", "cameo35", "cameo36", "cameo37", "cameo38", "cameo39", "cameo40",
    "TSGENERIC", "TSCELEBRATE"
};
enum { FE_NUM_MOVIES = sizeof(sMovieFiles) / sizeof(sMovieFiles[0]) };

static char sMoviePath[200];

// Made once, when the game starts.
void cFEMoviePlayer::Create()
{
    sMoviePlayer = new (0) cFEMoviePlayer;
}

// 0 before Create and after Destroy.
cFEMoviePlayer* cFEMoviePlayer::Get()
{
    return sMoviePlayer;
}

// Can be called when there is no player.
void cFEMoviePlayer::Destroy()
{
    if (sMoviePlayer) {
        delete sMoviePlayer;
        sMoviePlayer = 0;
    }
}

// The next update starts the movie again.
void cFEMoviePlayer::RestartMovie()
{
    if (sMoviePlayer && sMoviePlayer->mMovie != FE_MOVIE_NONE)
        sMoviePlayer->mRestart = 1;
}

// Pauses the picture and the sound, or lets both go on.
void cFEMoviePlayer::PauseMovie(int pause)
{
    if (sMoviePlayer)
        sMoviePlayer->Pause(pause, 0);
}

// No movie plays, and none is remembered.
cFEMoviePlayer::cFEMoviePlayer()
{
    mRestart = 0;
    mMenuMovie = FE_MOVIE_NONE;
    mPaused = 0;
    mOnFinished = 0;
    mDisabled = 0;
    mMovie = FE_MOVIE_NONE;
    mLastMovie = FE_MOVIE_NONE;
}

// Stops the movie that is playing.
cFEMoviePlayer::~cFEMoviePlayer()
{
    Play(FE_MOVIE_NONE, 1);
}

// Passed on to the game's movie player.
void cFEMoviePlayer::SetWindow(float left, float top, float right, float bottom)
{
    fn_8031D494(fn_8031CECC(), left, top, right, bottom);
}

// Passed on to the game's movie player.
void cFEMoviePlayer::ResetWindow()
{
    fn_8031D54C(fn_8031CECC());
}

// The eight movies behind the menus are not played. The ones after CREDIT_MAIN, up to the last
// cameo, have sound.
void cFEMoviePlayer::Play(int movie, int)
{
    if (!mDisabled) {
        if ((movie < 0 || movie > 7) && movie != mMovie && movie != FE_MOVIE_CURRENT) {
            bool sound = false;
            if (movie >= 9 && movie <= 56) {
                sound = true;
                if (!Snd::System::IsInited()) {
                    fn_8033E958("Skipping movie because audio is turned off!\n");
                    movie = FE_MOVIE_NONE;
                }
            }
            mMovie = FE_MOVIE_NONE;
            int next = FE_MOVIE_NONE;
            fn_8031D134(fn_8031CECC());
            fn_8031D014(fn_8031CECC());
            if (movie == FE_MOVIE_NONE) {
                if (mMovie != FE_MOVIE_NONE)
                    mLastMovie = mMovie;
                mMovie = next;
                if (mOnFinished) {
                    mOnFinished();
                    mOnFinished = 0;
                }
            } else {
                next = movie == FE_MOVIE_LAST ? mLastMovie : movie;
                if (next < 0 || next >= FE_NUM_MOVIES) {
                    mMovie = FE_MOVIE_NONE;
                } else {
                    const char* path = GetPath(next);
                    fn_8031D2DC(fn_8031CECC(), path, sound, 0);
                    mMovie = next;
                }
            }
        }
    }
}

// With keepSound only the library's player is paused, and the game's player is not told.
void cFEMoviePlayer::Pause(int pause, int keepSound)
{
    if (mPaused || mPaused != pause) {
        mPaused = pause;
        if (mMovie != FE_MOVIE_NONE) {
            if (pause) {
                if (keepSound) {
                    fn_8031CECC()->mPlayer->Pause();
                } else {
                    cMoviePlayer* player = fn_8031CECC();
                    player->mPlayer->Pause();
                    player->mPaused = 1;
                }
            } else {
                cMoviePlayer* player = fn_8031CECC();
                player->mPlayer->UnPause();
                player->mPaused = 0;
            }
        }
    }
}

// A player that is switched off ends every movie at once.
void cFEMoviePlayer::Draw()
{
    if (mDisabled) {
        if (mOnFinished) {
            mOnFinished();
            mOnFinished = 0;
        }
    } else if (mMovie != FE_MOVIE_NONE) {
        fn_8031D61C(fn_8031CECC());
    }
}

// A restart must not look like the end of the movie, so what waits for the end is put aside
// meanwhile.
void cFEMoviePlayer::Update()
{
    if (mRestart) {
        void (*onFinished)() = sMoviePlayer->mOnFinished;
        int movie = sMoviePlayer->mMovie;
        sMoviePlayer->mOnFinished = 0;
        sMoviePlayer->Play(FE_MOVIE_NONE, 0);
        sMoviePlayer->mOnFinished = onFinished;
        sMoviePlayer->Play(movie, 0);
        mRestart = 0;
    } else {
        if (!fn_8031D6B0(fn_8031CECC()) && mOnFinished) {
            mOnFinished();
            mOnFinished = 0;
        }
    }
}

// "frontend/movies/", the name in the list, ".vp6".
const char* cFEMoviePlayer::GetPath(int movie)
{
    sprintf(sMoviePath, "%s%s%s", "frontend/movies/", sMovieFiles[movie], ".vp6");
    return sMoviePath;
}
