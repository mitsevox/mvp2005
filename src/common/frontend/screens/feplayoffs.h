// feplayoffs.h: what the menu screens about the playoffs share. The names are ours (evidence.tsv).
#ifndef FEPLAYOFFS_H
#define FEPLAYOFFS_H

// Goes through the four clubs of an organization, from the major league down.
class cOrganizationWalk {
public:
    cOrganizationWalk();

    void Start(int level, unsigned int team);
    unsigned int GetTeam();
    // The next club down; 0 after the last.
    unsigned int GetNext();

private:
    int mLevel;
    unsigned int mMajorTeam; // the key of the organization
};

int GetPlayoffStatusText(int status);
int GetPlayoffRoundText(int round, int league, int half);
int GetChampionsRoundText(int round, int league, int half);
int GetPlayoffTrophy(int league);
// Tells the front end's settings how the series stands that a playoff game belongs to.
void SetGameSeries(unsigned int game, int level);

#endif
