// femovieplayer.h: cFEMoviePlayer, which plays the movies of the front end: the intro, the
// tutorials, the franchise celebrations. The path and the names are ours; the movies' names are
// EA's (evidence.tsv).
#ifndef FEMOVIEPLAYER_H
#define FEMOVIEPLAYER_H

// Movie numbers with a meaning of their own; the others are places in the list of file names.
enum eFEMovie {
    FE_MOVIE_CURRENT = -3, // go on with the movie that is playing
    FE_MOVIE_LAST = -2,    // the one before
    FE_MOVIE_NONE = -1,
    FE_MOVIE_PUBLISHER = 9,
    FE_MOVIE_GAME = 11, // the opening film of the game
    FE_MOVIE_DEMO = 13,
    FE_MOVIE_FIRST_CAMEO = 19, // the films with a player start here
    NUM_FE_CAMEO_MOVIES = 38,
    FE_NUM_MOVIES = 59
};

class cFEMoviePlayer {
public:
    cFEMoviePlayer();
    ~cFEMoviePlayer();

    static void Create();
    static cFEMoviePlayer* Get();
    static void Destroy();
    // For the console's own events: the disc drive opened and closed again.
    static void RestartMovie();
    static void PauseMovie(int pause);

    // Where on the screen the movie is drawn.
    void SetWindow(float left, float top, float width, float height);
    void ResetWindow();

    // Changes the movie. Nothing happens for the movie that is playing already.
    void Play(int movie, int immediate);
    void Pause(int pause, int keepSound);
    void Draw();
    void Update();
    // The file a movie is in. The text is overwritten by the next call.
    const char* GetPath(int movie);

    int IsPaused() const { return mPaused; }
    // Remembers the movie that is playing, for the way back from a game.
    void KeepMenuMovie() { mMenuMovie = mMovie; }

    int mDisabled;            // 0x00 no movie is started or drawn
    int mRestart;             // 0x04 start the movie again at the next update
    int mMovie;               // 0x08
    int mUnk0C;
    int mLastMovie;           // 0x10 what FE_MOVIE_LAST goes back to
    int mMenuMovie;           // 0x14
    int mPaused;              // 0x18
    void (*mOnFinished)();    // 0x1C called once when the movie ends
};

#endif
