// namelist.h: the first and last names that the game draws from for the people it makes up. The file and
// every name here are ours (evidence.tsv).
#ifndef COMMON_DATABASE_NAMELIST_H
#define COMMON_DATABASE_NAMELIST_H

// The names of names.csv, held in memory while they are needed.
struct cNameList {
    enum { MAX_NAMES = 2000, FIRST_NAME_SIZE = 11, LAST_NAME_SIZE = 14 };

    char mFirstNames[MAX_NAMES][FIRST_NAME_SIZE];  // 0x0000
    char mLastNames[MAX_NAMES][LAST_NAME_SIZE];    // 0x55F0
    int mUnkC350[MAX_NAMES];                       // 0xC350 1 for a first name that 0x80534EA0 gives with
                                                   //        the last name of the same place
    int mCount;                                    // 0xE290
};

extern "C" {
// Reads the names from the disc.
void fn_80534E80(cNameList* list, const char* fileName);
// Copies the first name at one place and the last name at another, cut to the room for them.
void fn_80534F64(const cNameList* list, char* firstName, int firstSize, int first, char* lastName, int lastSize,
                 int last);
}

void OpenNameList();
void CloseNameList();
int IsNameListOpen();
void PickName(char* firstName, int firstSize, int firstNumber, char* lastName, int lastSize, int lastNumber);
int ScaleStaffRating(int number);

#endif
