// highscores.cpp: the best scores in the three mini-games. The path is ours (evidence.tsv).
#include "common/database/highscores.h"

#include "common/database/databaseindex.h"
#include "common/database/gamesettings.h"
#include "realcore/realstd/ustr.h"

#include <string.h>

// One score of the tables a new profile starts with.
struct sDefaultScore {
    char mName[12];
    int mScore;
};

// A new table has a name and a score in every place.
cHighScores::cHighScores()
{
    Reset();
}

// Goes back to the scores a new profile starts with. Nothing is new.
void cHighScores::Reset()
{
    sDefaultScore secondGame[NUM_LEVELS][NUM_PLACES] = {
        {{"Avery", 45125}, {"Katie", 30018}, {"Emma11", 20357}, {"Leili", 12498}, {"Amir", 10206}},
        {{"Genereux", 120100}, {"Kartik", 107359}, {"ManChild", 82351}, {"Bashar", 69765}, {"scaught", 31337}},
        {{"Eluder", 115552}, {"Matt Orr", 111253}, {"RogerONO", 77850}, {"case_", 52841}, {"Cory", 39850}},
        {{"DAL", 108031}, {"Brinky", 97956}, {"FraserL", 77096}, {"BigPete", 56412}, {"Artifice", 39853}}
    };
    sDefaultScore thirdGame[NUM_LEVELS][NUM_PLACES] = {
        {{"Ulysse", 45125}, {"Jacob", 30018}, {"JubJub", 20357}, {"False", 12498}, {"Lisa", 10206}},
        {{"BabyBant", 110100}, {"Alboy", 107359}, {"Jenny", 82351}, {"AJ", 59765}, {"RCJ", 34552}},
        {{"JoshHarv", 115552}, {"T.Roy", 111253}, {"JonDowd", 77850}, {"kCurran", 52841}, {"ScottVen", 39850}},
        {{"Nelly", 151205}, {"Waysid", 97956}, {"FraserL", 77096}, {"CoOpBoi", 56412}, {"MojoBear", 39853}}
    };
    sDefaultScore firstGame[NUM_LEVELS][NUM_PLACES] = {
        {{"SimTab", 45125}, {"Rigi", 30018}, {"WillLutz", 20357}, {"RaePeet", 12498}, {"MonPat", 10206}},
        {{"TylerB", 47651}, {"Buchwitz", 44733}, {"Kumichan", 42351}, {"Noah", 39765}, {"Fed", 34552}},
        {{"Echemus", 55552}, {"Witty", 50253}, {"Bidge", 47850}, {"tRacey", 42841}, {"TC", 39850}},
        {{"T.Roy", 65552}, {"BigDaddy", 60956}, {"Benjamin", 57096}, {"YaYaLita", 56412}, {"HDog", 39853}}
    };
    for (int game = 0; game < NUM_GAMES; ++game) {
        int level = 0;
        for (int i = 0; i < NUM_LEVELS; ++i, ++level) {
            mCounts[game][level] = NUM_PLACES;
            for (int place = 0; place < NUM_PLACES; ++place) {
                if (game == 0) {
                    mScores[game][level][place] = firstGame[level][place].mScore;
                    USTR_decodehex(mNames[game][level][place], (const unsigned char*)firstGame[level][place].mName);
                } else if (game == 1) {
                    mScores[game][level][place] = secondGame[level][place].mScore;
                    USTR_decodehex(mNames[game][level][place], (const unsigned char*)secondGame[level][place].mName);
                } else if (game == 2) {
                    mScores[game][level][place] = thirdGame[level][place].mScore;
                    USTR_decodehex(mNames[game][level][place], (const unsigned char*)thirdGame[level][place].mName);
                }
            }
        }
    }
    for (int i = 0; i < NUM_PLACES; ++i)
        mIsPlaceNew[i] = 0;
    mBestRound = -1;
}

static int GetLevel(int difficulty);

// Puts a score in its place on the list, and moves the lower ones down. Returns whether it is one
// of the five best.
int cHighScores::AddScore(const unsigned short* name, int difficulty, int score, int game)
{
    int isAdded = 0;
    if (score > 0) {
        int level = GetLevel(difficulty);
        for (int place = 0; place < NUM_PLACES; ++place) {
            if (place > mCounts[game][level] - 1 || score >= mScores[game][level][place]) {
                for (int i = NUM_PLACES - 1; i > place; --i) {
                    mScores[game][level][i] = mScores[game][level][i - 1];
                    USTR_strcpy(mNames[game][level][i], mNames[game][level][i - 1]);
                }
                mScores[game][level][place] = score;
                USTR_strcpy(mNames[game][level][place], name);
                if (mCounts[game][level] < NUM_PLACES)
                    ++mCounts[game][level];
                mIsPlaceNew[place] = 1;
                isAdded = 1;
                break;
            }
        }
    }
    return isAdded;
}

// The tables of a difficulty, or -1.
static int GetLevel(int difficulty)
{
    int level = -1;
    switch (difficulty) {
    case 0:
        level = 0;
        break;
    case 1:
        level = 1;
        break;
    case 2:
        level = 2;
        break;
    case 3:
        level = 3;
        break;
    }
    return level;
}

// Saves or loads the table, without the best round and what is new.
void cHighScores::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, mScores, sizeof(mScores));
    transfer.TransferBytes(cursor, mNames, sizeof(mNames));
    transfer.TransferBytes(cursor, mCounts, sizeof(mCounts));
}

// Takes over another table.
void cHighScores::Copy(const cHighScores* other)
{
    Reset();
    memcpy(mScores, other->mScores, sizeof(mScores));
    memcpy(mNames, other->mNames, sizeof(mNames));
    memcpy(mCounts, other->mCounts, sizeof(mCounts));
    memcpy(mIsPlaceNew, other->mIsPlaceNew, sizeof(mIsPlaceNew));
    mBestRound = other->mBestRound;
}

// Gets the name and the score in a place on a list. The score of an empty place is -1.
void cHighScores::GetScore(int game, int difficulty, int place, unsigned short* name, int* score) const
{
    int level = GetLevel(difficulty);
    if (place < mCounts[game][level]) {
        *score = mScores[game][level][place];
        USTR_strcpy(name, mNames[game][level][place]);
    } else {
        *score = -1;
    }
}

// Whether the user has taken this place on one of the lists.
int cHighScores::IsPlaceNew(int place) const
{
    return mIsPlaceNew[place];
}

// The highest round the user has reached, or -1.
int cHighScores::GetBestRound() const
{
    return mBestRound;
}

// The user has reached a round. Only a higher one than before counts; -1 forgets it.
void cHighScores::SetBestRound(int round)
{
    if (round == -1)
        mBestRound = round;
    else if (round > mBestRound)
        mBestRound = round;
}

// Forgets what is new.
void cHighScores::ClearNew()
{
    for (int i = 0; i < NUM_PLACES; ++i)
        mIsPlaceNew[i] = 0;
    mBestRound = -1;
}
