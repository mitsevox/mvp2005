// feboxscore.h: writes the box score of a game into the two tables of a screen, one with the names
// and one with the numbers. The file name and every name here are ours.
#ifndef FEBOXSCORE_H
#define FEBOXSCORE_H

class cBackend;
class cFEGridGroup;

// The box score of one or two clubs: what each batter did, the notes below that (doubles, errors,
// stolen bases), what each pitcher did, and the notes about the walks and hit batters at the end. The
// tables are as long as it takes; mRow is the row that is written next.
class cFEBoxScore {
public:
    cFEBoxScore();
    ~cFEBoxScore();

    // Takes the tables and the game. isRecorded says that the season's statistics have the game in
    // them already.
    void Init(cFEGridGroup* names, cFEGridGroup* cells, cBackend* game, int isRecorded);
    // Which clubs to show, first to last (TeamSide).
    void SetSideCount(int count) { mSideCount = count; }
    void SetSide(int place, int side) { mSides[place] = side; }
    // Writes the box score of those clubs.
    void Show();

private:
    void Clear();
    void Finish();
    void ShowBatters(int side);
    void ShowExtraBaseHits(int side);
    void ShowErrors(int side);
    void ShowWildPitches(int side);
    void ShowSteals(int side);
    void ShowPitchers(int side);
    void ShowBattingNote(int side, int textId, int stat);

    cFEGridGroup* mNames; // 0x00 one column: the names and the notes
    cFEGridGroup* mCells; // 0x04 the columns of numbers
    cBackend* mGame;      // 0x08
    int mIsRecorded;      // 0x0C
    int mRow;             // 0x10
    char mDashes[200];    // 0x14 a line as wide as the names
    int mIsSingleGame;    // 0xDC the game belongs to no season: its own averages are shown
    int mIsTournament;    // 0xE0
    int mIsAllStarGame;   // 0xE4 the same as mIsSingleGame for a season's all-star game
    int mRound;           // 0xE8 the round of the playoffs, or -1; the season's menus set 5 for any
    int mSides[2];        // 0xEC the clubs to show, first to last
    int mSideCount;       // 0xF4
};

#endif
