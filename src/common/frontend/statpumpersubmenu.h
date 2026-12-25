// statpumpersubmenu.h: a page of the front end's debug menu that changes the statistics of a franchise's
// players. EA's name for the class is in its messages; the file name and the other names are ours
// (evidence.tsv).
#ifndef STATPUMPERSUBMENU_H
#define STATPUMPERSUBMENU_H

#include "common/debug/debugmenu.h"

// The kinds of statistics the page has, with one line each to choose a statistic and to change it.
enum eStatKind {
    STATKIND_CAREER_BATTING,
    STATKIND_BATTING_SPLIT, // against right-handers or left-handers
    STATKIND_BATTING,
    STATKIND_FIELDING,
    STATKIND_CAREER_PITCHING,
    STATKIND_PITCHING_SPLIT, // the same
    STATKIND_PITCHING,
    NUM_STATKINDS,
    STATKIND_ALL = NUM_STATKINDS
};

// The page shows one player of the user's organization at a time. "Execute Changes" writes the numbers
// on the page to the database.
class cPlayerStatPumperSubMenu : public cMenuPages {
public:
    cPlayerStatPumperSubMenu(cMenuPages* parent);
    virtual ~cPlayerStatPumperSubMenu();

    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    // Reads the statistic that is chosen, of one kind or of all.
    void ReadStats(int kind);
    void WriteStats();
    // Puts the player's name on the page.
    void ShowName();
    // Whether the user has gone to something else, and which kind has to be read again.
    bool HasChanged(int* kind);

    static void ExecuteChanges();

    cMenuAction mExecuteChanges;        // 0x2E0
    cMenuInt mPlayerItem;               // 0x32C
    cMenuYesNo mUsesRightItem;          // 0x394
    cMenuChoice mStatItems[NUM_STATKINDS]; // 0x3E8
    cMenuInt mValueItems[NUM_STATKINDS];   // 0x688
    int mValues[NUM_STATKINDS];         // 0x960 the numbers on the page
    int mStats[NUM_STATKINDS];          // 0x97C the statistics they are
    unsigned int* mPlayerIDs;           // 0x998 the organization's players
    unsigned int mPlayerCount;          // 0x99C
    int mPlayer;                        // 0x9A0 the place of the one shown
    int mLastPlayer;                    // 0x9A4
    bool mUsesRight;                    // 0x9A8 whether the splits are those against right-handers
    bool mLastUsesRight;                // 0x9AC
    char mName[48];                     // 0x9B0 the player's
    unsigned int mOrganization;         // 0x9E0

    static cPlayerStatPumperSubMenu* sInstance;
};

#endif
