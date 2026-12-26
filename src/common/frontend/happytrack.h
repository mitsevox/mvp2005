// happytrack.h: the programmers' record of how happy the clubs and the players of an organization
// are. It goes to the files HappyTrack.csv and TeamHappiness.csv, which the retail game does not
// write any more. The names are ours, after the first file (evidence.tsv).
#ifndef HAPPYTRACK_H
#define HAPPYTRACK_H

#include "common/database/happiness.h"
#include "common/debug/debugmenu.h"

// One day of the record. The values are in the order majors, Triple-A, Double-A, Single-A.
struct DiagnosticSample {
    enum { MAX_SAMPLES = 1000 };

    int mDay;
    float mChemistry[4];
    float mWinning[4];
    const unsigned short* mGrade; // how the manager does, in words
};

extern DiagnosticSample* gHappinessSamples; // null while no record is kept
extern int gNumHappinessSamples;            // the days in it

void BeginDiagnosticSamples();
void WriteDiagnosticSamples();
// Writes a line for each player of the user's club: what makes the player happy, and how much of
// each part could be had.
void WriteTeamHappiness();
// Writes down how the clubs of the organization do on a day.
void AddDiagnosticSample(float major, float tripleA, float doubleA, float singleA,
                         float majorWinning, float tripleAWinning, float doubleAWinning,
                         float singleAWinning, const unsigned short* grade);
void ReleaseDiagnosticSamples();

// The page "Happiness Tuning" of the front end's debug menu: keeps the record, and changes how much
// each part counts for a player's happiness and how much a club has to win.
class cHappinessSubMenu : public cMenuPages {
public:
    cHappinessSubMenu(cMenuPages* parent);
    virtual ~cHappinessSubMenu() {}

    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuAction mStart;       // 0x2E0
    cMenuAction mDump;        // 0x32C
    cMenuAction mDumpTeam;    // 0x378
    cMenuAction mStop;        // 0x3C4
    cMenuFloat mChemistry;    // 0x410 how happy the user's organization is
    cMenuChoice mPersonality; // 0x474
    cMenuFloat mOwnWeight;    // 0x4D4 how much each part counts for a player of the personality
    cMenuFloat mTeamWeight;   // 0x538
    cMenuFloat mRoleWeight;   // 0x59C
    cMenuFloat mContractWeight; // 0x600
    cMenuInt mWinningStep;    // 0x664 counted from 1
    cMenuFloat mWinning;      // 0x6CC the share of games won that the step stands for
    int mShownPersonality;    // 0x730 what the numbers on the page belong to
    int mShownStep;           // 0x734
};

#endif
