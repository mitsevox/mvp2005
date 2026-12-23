// playerprogress.h: how the players get better and worse from one year to the next. The path and the
// names are ours; the tables are named after EA's files.
#ifndef COMMON_DATABASE_PLAYERPROGRESS_H
#define COMMON_DATABASE_PLAYERPROGRESS_H

class cDatabaseTableManager;

// Which way a rating goes.
enum eProgress {
    PROGRESS_UP,
    PROGRESS_DOWN,
    PROGRESS_NONE,
    NUM_PROGRESS
};

// The odds of a change by age, for the hitters or for the pitchers. Each group of numbers holds
// shares, which add up to 1 or less.
class cProgressTable {
public:
    enum { kFirstAge = 18, kNumAges = 28, kNumStars = 5, kNumRatingGroups = 4, kNumSizes = 3 };

    cProgressTable() : mStep(5) {}

    void LoadAdjust(const char* path);
    void LoadChanges(const char* increases, const char* decreases);
    // The odds of the sizes of a change, by the rating's group.
    const float* GetSizes(float rating, int age, int progress) const;
    // What a rating becomes in a year.
    float Change(float rating, int age, int stars, int shift, int sizeShift) const;

    float mAdjust[kNumAges][kNumStars][NUM_PROGRESS];        // 0x000 that a rating changes at all
    float mIncreases[kNumAges][kNumRatingGroups][kNumSizes]; // 0x690
    float mDecreases[kNumAges][kNumRatingGroups][kNumSizes]; // 0xBD0
    int mStep;                                               // 0x1110 how many points a size stands for
};

// What an organization's staff adds to the odds that each kind of rating gets better, in percent.
struct cStaffEffects {
    int mPower;         // 0x00 the first four are the hitting coach's
    int mContact;       // 0x04
    int mBunting;       // 0x08
    int mDiscipline;    // 0x0C
    int mUnk10;         // 0x10 the next five the pitching coach's
    int mControl;       // 0x14
    int mUnk18;         // 0x18
    int mUnk1C;         // 0x1C
    int mUnk20;         // 0x20
    int mDurability;    // 0x24 then three of the trainer's
    int mArmStrength;   // 0x28
    int mLegStrength;   // 0x2C
    int mBaserunning;   // 0x30 and two of the manager's
    int mFielding;      // 0x34
};

// Lets the players grow a year older.
class cPlayerProgress {
public:
    cPlayerProgress();
    ~cPlayerProgress();

    cProgressTable* mHitters;  // 0x0
    cProgressTable* mPitchers; // 0x4
};

// Changes the ratings of one player, for the class.
extern "C" void fn_80556FB4(cPlayerProgress* progress, unsigned int player, const cStaffEffects* effects, int shift);

#endif
