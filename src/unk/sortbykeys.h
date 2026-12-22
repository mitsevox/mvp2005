// sortbykeys.h: sorts records by one number or by two. Names are ours (evidence.tsv).
#ifndef UNK_SORTBYKEYS_H
#define UNK_SORTBYKEYS_H

// The place that a thing had before the sort, with the numbers it is sorted by.
struct SortRecord {
    int mIndex;
    float mKey;
    float mSecondKey;
};

void SortByKeys(SortRecord* records, unsigned int count, int useSecondKey);

#endif
