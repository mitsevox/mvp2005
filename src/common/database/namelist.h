// namelist.h: the first and last names that the game draws from for the people it makes up. The file and
// every name here are ours (evidence.tsv).
#ifndef COMMON_DATABASE_NAMELIST_H
#define COMMON_DATABASE_NAMELIST_H

// The names of names.csv, held in memory while they are needed. The database and the generator of players
// each have a list.
class cNameList {
public:
    // Reads the names from the disc.
    void Load(const char* path);
    // Picks a first and a last name at random.
    void PickName(char* first, unsigned int firstSize, char* last, unsigned int lastSize) const;
    // Copies the first name at one place and the last name at another, cut to the room for them.
    void CopyName(char* first, unsigned int firstSize, unsigned int firstIndex, char* last,
                  unsigned int lastSize, unsigned int lastIndex) const;
    int GetCount() const { return mCount; }

private:
    enum { kMaxNames = 2000, kFirstNameLength = 10, kLastNameLength = 13 };

    void LoadFromText(const char* path);

    char mFirstNames[kMaxNames][kFirstNameLength + 1]; // 0x0000
    char mLastNames[kMaxNames][kLastNameLength + 1];   // 0x55F0
    int mIsPair[kMaxNames];                            // 0xC350 the last name goes with the first
    unsigned int mCount;                               // 0xE290
};

void OpenNameList();
void CloseNameList();
int IsNameListOpen();
void PickName(char* firstName, int firstSize, int firstNumber, char* lastName, int lastSize, int lastNumber);
int ScaleStaffRating(int number);

#endif
