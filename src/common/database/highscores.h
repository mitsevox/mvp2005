// highscores.h: the best scores in the three mini-games. The path and the names are ours
// (evidence.tsv).
#ifndef COMMON_DATABASE_HIGHSCORES_H
#define COMMON_DATABASE_HIGHSCORES_H

class DatabaseBufferTransfer;

// The five best scores in each mini-game on each difficulty, and who made them. Every user profile
// keeps its own table, and the game that is played has one.
class cHighScores {
public:
    enum {
        NUM_GAMES = 3,
        NUM_LEVELS = 4,
        NUM_PLACES = 5,
        NAME_SIZE = 9
    };

    cHighScores();

    void Reset();
    int AddScore(const unsigned short* name, int difficulty, int score, int game);
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void Copy(const cHighScores* other);
    void GetScore(int game, int difficulty, int place, unsigned short* name, int* score) const;

    // What the user has done since the table was made or cleared: the places taken, and the highest
    // round reached.
    int IsPlaceNew(int place) const;
    int GetBestRound() const;
    void SetBestRound(int round);
    void ClearNew();

private:
    int mScores[NUM_GAMES][NUM_LEVELS][NUM_PLACES];                       // 0x000
    unsigned short mNames[NUM_GAMES][NUM_LEVELS][NUM_PLACES][NAME_SIZE];  // 0x0F0
    signed char mCounts[NUM_GAMES][NUM_LEVELS];                           // 0x528
    int mBestRound;                                                       // 0x534 or -1
    int mIsPlaceNew[NUM_PLACES];                                          // 0x538
};

#endif
