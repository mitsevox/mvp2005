// happytrack.h: the programmers' record of how happy the clubs and the players of an organization
// are. It goes to the files HappyTrack.csv and TeamHappiness.csv, which the retail game does not
// write any more. The names are ours, after the first file (evidence.tsv).
#ifndef HAPPYTRACK_H
#define HAPPYTRACK_H

// One day of the record. The values are in the order majors, Triple-A, Double-A, Single-A.
struct DiagnosticSample {
    enum { MAX_SAMPLES = 1000 };

    int mDay;
    float mChemistry[4];
    float mWinning[4];
    const unsigned short* mGrade; // how the manager does, in words
};

extern DiagnosticSample* gDiagnosticSamples; // null while no record is kept
extern int gNumDiagnosticSamples;               // the days in it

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

#endif
