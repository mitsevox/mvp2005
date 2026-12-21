#include "common/database/databaseemail.h"
#include "common/database/databaseindex.h"
#include "common/database/databasepackedarray.h"
#include "common/database/databasepacking.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databasetuningstorage.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/database/databaseweightedrecords.h"
#include "realcore/realmem.h"
#include "realcore/realstd/ustr.h"
#include "common/database/databasedescriptorops.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/gamelib.h"
#include "unk/calendar.h"
#include "common/assetmanager/assetmanager.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const char lbl_805FE454[];
extern const float lbl_805FE458;
extern const float lbl_805FE45C;
extern const float lbl_80600CA0;

// Zones are zero, and both splits even, until hczone.csv is read.
void HotColdZoneTable::Clear()
{
    for (unsigned int bats = 0; bats < 2; ++bats) {
        for (unsigned int throws = 0; throws < 2; ++throws) {
            for (unsigned int tier = 0; tier < 3; ++tier) {
                for (unsigned int zone = 0; zone < 9; ++zone) {
                    mEntries[bats][throws][tier].mZones[zone] = 0;
                    mEntries[bats][throws][tier].mFirstSplit[0] = 33;
                    mEntries[bats][throws][tier].mFirstSplit[1] = 34;
                    mEntries[bats][throws][tier].mFirstSplit[2] = 33;
                    mEntries[bats][throws][tier].mFlag = 0;
                    mEntries[bats][throws][tier].mSecondSplit[0] = 33;
                    mEntries[bats][throws][tier].mSecondSplit[1] = 33;
                    mEntries[bats][throws][tier].mSecondSplit[2] = 33;
                }
            }
        }
    }
}

// Each line gives both hands and an L, M or H rating tier, then nine zones and seven values.
void HotColdZoneTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        ++cursor;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        ++cursor;
        while (cursor < end) {
            char hand;
            if ((hand = *cursor) == 'r' || hand == 'R' || hand == 'l' || hand == 'L') {
                int bats;
                if (hand == 'r' || hand == 'R')
                    bats = 1;
                else
                    bats = 0;
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int throws = 0;
                if (*cursor != 'r' && *cursor != 'R')
                    throws = 1;
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int tier = 2;
                if (*cursor == 'l' || *cursor == 'L')
                    tier = 0;
                else if (*cursor == 'm' || *cursor == 'M')
                    tier = 1;
                for (unsigned int zone = 0; zone < 9; ++zone) {
                    while (*cursor != ',' && cursor < end)
                        ++cursor;
                    ++cursor;
                    int value = atoi(cursor);
                    int clamped = value > 2 ? 2 : (value < 0 ? 0 : value);
                    mEntries[bats][throws][tier].mZones[zone] = clamped;
                }
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int first = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int second = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int third = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int flag = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int fourth = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int fifth = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int sixth = atoi(cursor);
                mEntries[bats][throws][tier].mFirstSplit[0] = first;
                mEntries[bats][throws][tier].mFirstSplit[1] = second;
                mEntries[bats][throws][tier].mFirstSplit[2] = third;
                mEntries[bats][throws][tier].mFlag = flag;
                mEntries[bats][throws][tier].mSecondSplit[0] = fourth;
                mEntries[bats][throws][tier].mSecondSplit[1] = fifth;
                mEntries[bats][throws][tier].mSecondSplit[2] = sixth;
            }
            while (*cursor != '\n' && cursor < end)
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Ratings up to 59 use the low tier and up to 79 the middle one.
static inline int GetRatingTier(int rating)
{
    int tier = 2;
    if (rating < 60)
        tier = 0;
    else if (rating < 80)
        tier = 1;
    return tier;
}

// Reads one of the nine zones, stored as 0, 1 or 2. A pitching hand above one falls back to the
// batter's own hand.
int HotColdZoneTable::GetZone(int bats, int throws, int rating, int zone) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mZones[zone];
}

// Reads the first value of the first three-way split.
int HotColdZoneTable::GetFirstSplitLeft(int bats, int throws, int rating) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mFirstSplit[0];
}

// Reads the middle value of the first three-way split.
int HotColdZoneTable::GetFirstSplitCenter(int bats, int throws, int rating) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mFirstSplit[1];
}

// Reads the last value of the first three-way split.
int HotColdZoneTable::GetFirstSplitRight(int bats, int throws, int rating) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mFirstSplit[2];
}

// Reads the single value between the two splits.
int HotColdZoneTable::GetFlag(int bats, int throws, int rating) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mFlag;
}

// Reads the first value of the second three-way split.
int HotColdZoneTable::GetSecondSplitLeft(int bats, int throws, int rating) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mSecondSplit[0];
}

// Reads the middle value of the second three-way split.
int HotColdZoneTable::GetSecondSplitCenter(int bats, int throws, int rating) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mSecondSplit[1];
}

// Reads the last value of the second three-way split.
int HotColdZoneTable::GetSecondSplitRight(int bats, int throws, int rating) const
{
    int tier = GetRatingTier(rating);
    if (throws > 1) {
        if (bats == 1)
            throws = 0;
        else
            throws = 1;
    }
    return mEntries[bats][throws][tier].mSecondSplit[2];
}

// Clears the fourteen row values and their five associated floats.
void PositionStarTable::Clear()
{
    for (unsigned int row = 0; row < 14; ++row) {
        mRowValues[row] = 0.0f;
        for (unsigned int column = 0; column < 5; ++column)
            mValues[row][column] = 0.0f;
    }
}

// Each line names a position, then gives its odds and the odds of its five star ratings.
void PositionStarTable::LoadFromText(const char* path)
{
    const char* positions[14] = {
        "SP", "C", "1B", "2B", "3B", "SS", "LF", "CF", "RF", "DH", "RP", "OF", "IF", "UTIL",
    };
    unsigned int index;
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* cursor = text;
    char* end = text + length;
    while (*cursor != '\n' && cursor < end)
        ++cursor;
    ++cursor;
    char c = *cursor;
    while ((c < '0' || c > '9') && (c < 'a' || c > 'z') && (c < 'A' || c > 'Z'))
        c = *++cursor;
    unsigned int position = 2;
    while (cursor < end) {
        int nameLength = GetIdentifierLength(cursor);
        for (index = 0; index < 14; ++index) {
            if (strncmp(positions[index], cursor, nameLength) == 0) {
                position = index;
                break;
            }
        }
        while (*cursor != ',' && cursor < end)
            ++cursor;
        ++cursor;
        float value = atof(cursor);
        mRowValues[position] = value;
        for (index = 0; index < 5; ++index) {
            while (*cursor != ',' && cursor < end)
                ++cursor;
            ++cursor;
            float odds = atof(cursor);
            mValues[position][index] = odds;
        }
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        c = *cursor;
        while ((c < '0' || c > '9') && (c < 'a' || c > 'z') && (c < 'A' || c > 'Z') && cursor < end)
            c = *++cursor;
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Reads the value stored alongside a row of weights.
float PositionStarTable::GetRowValue(unsigned int row) const
{
    return mRowValues[row];
}

// Reads a selected weight from the five-column grid.
float PositionStarTable::GetValue(unsigned int row, unsigned int column) const
{
    return mValues[row][column];
}

// Clears the five groups of twenty-float rows.
void RatingDistributionTable::Clear()
{
    for (unsigned int group = 0; group < 5; ++group)
        for (unsigned int row = 0; row < 8; ++row)
            for (unsigned int column = 0; column < 20; ++column)
                mValues[group][row][column] = 0.0f;
}

// The rating that starts each bucket, as the header lines give it.
static const unsigned char kBucketRatings[20] = {
    0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95,
};

static const int kPositionGroups[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

static const char* kPositionGroupNames[8] = {
    "1B", "3BC", "LF", "2BSSCF", "RF", "P", "RP", "SP",
};

// The header gives each column's rating, then each line a star rating, a position group and odds.
void RatingDistributionTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        unsigned int buckets[20];
        unsigned int column;
        while (*cursor != ',' && cursor < end)
            ++cursor;
        ++cursor;
        for (column = 0; column < 20; ++column) {
            while (*cursor != ',' && cursor < end)
                ++cursor;
            ++cursor;
            int rating = atoi(cursor);
            for (unsigned int bucket = 0; bucket < 20; ++bucket) {
                if (rating == kBucketRatings[bucket]) {
                    buckets[column] = bucket;
                    break;
                }
            }
        }
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end && (c < '0' || c > '9') && c != '-')
            c = *++cursor;
        int position = 0;
        while (cursor < end) {
            int stars = atoi(cursor) - 1;
            if (stars >= 0) {
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                char* name = cursor;
                while (cursor < end && *cursor != ',')
                    ++cursor;
                int nameLength = cursor - name;
                for (column = 0; column < 8; ++column) {
                    if (strncmp(kPositionGroupNames[column], name, nameLength) == 0) {
                        position = kPositionGroups[column];
                        break;
                    }
                }
                for (column = 0; column < 20; ++column) {
                    while (*cursor != ',' && cursor < end)
                        ++cursor;
                    ++cursor;
                    float value = atoi(cursor) * 0.01f;
                    SetValue(stars, position, buckets[column], value);
                }
            }
            while (*cursor != '\n' && cursor < end)
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Reads one bucket's odds for a star rating and position group.
float RatingDistributionTable::GetValue(unsigned int stars, unsigned int position, unsigned int bucket) const
{
    return mValues[stars][position][bucket];
}

// Replaces one bucket's odds without changing the rest of the row.
void RatingDistributionTable::SetValue(unsigned int stars, unsigned int position, unsigned int bucket, float value)
{
    mValues[stars][position][bucket] = value;
}

// Walks the running total of the odds until it passes the roll.
unsigned int RatingDistributionTable::PickBucket(unsigned int stars, unsigned int position, float roll) const
{
    unsigned int result = 0;
    float total = 0.0f;
    for (unsigned int bucket = 0; bucket < 20; ++bucket) {
        total += GetValue(stars, position, bucket);
        if (roll < total) {
            result = bucket;
            break;
        }
    }
    return result;
}

// Stores parsed values within the grid's upper bounds.
void BuntRatingTable::SetValue(int bucket, int column, float value)
{
    if (bucket < 20 && column < 3)
        mValues[bucket][column] = value;
}

// Walks the running total of one column's odds until it passes the roll.
unsigned int BuntRatingTable::PickBucket(int column, float roll) const
{
    unsigned int bucket = 0;
    unsigned int result = 0;
    float total = 0.0f;
    for (bucket = 0; bucket < 20; ++bucket) {
        total += mValues[bucket][column];
        if (roll < total) {
            result = bucket;
            break;
        }
    }
    return result;
}

// Clears the twenty rows of three floats.
void BuntRatingTable::Clear()
{
    for (unsigned int row = 0; row < 20; ++row)
        for (unsigned int column = 0; column < 3; ++column)
            mValues[row][column] = 0.0f;
}

// Each line starts with its column number, then gives that column's odds as percentages.
void BuntRatingTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int bucket = 0;
            int column = atoi(cursor) - 1;
            if (column >= 0 && column < 3) {
                while (bucket < 20 && cursor < end) {
                    while (cursor < end && *cursor != ',')
                        ++cursor;
                    ++cursor;
                    float value = atoi(cursor) * 0.01f;
                    SetValue(bucket, column, value);
                    ++bucket;
                }
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Stores parsed values within the grid's upper bounds.
void PlateDisciplineTable::SetValue(int bucket, int column, float value)
{
    if (bucket < 20 && column < 5)
        mValues[bucket][column] = value;
}

// Clears the twenty rows of five floats.
void PlateDisciplineTable::Clear()
{
    for (unsigned int row = 0; row < 20; ++row)
        for (unsigned int column = 0; column < 5; ++column)
            mValues[row][column] = 0.0f;
}

// Each line starts with its column number, then gives that column's odds as percentages.
void PlateDisciplineTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int bucket = 0;
            int column = atoi(cursor) - 1;
            if (column >= 0 && column < 5) {
                while (bucket < 20 && cursor < end) {
                    while (cursor < end && *cursor != ',')
                        ++cursor;
                    ++cursor;
                    float value = atoi(cursor) * 0.01f;
                    SetValue(bucket, column, value);
                    ++bucket;
                }
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Clears the twenty stored floats.
void RatingSeriesTable::Clear()
{
    for (unsigned int index = 0; index < 20; ++index)
        mValues[index] = 0.0f;
}

// Reads the odds into a local array and never stores them, so the table keeps its zeros.
void RatingSeriesTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        float values[20];
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end && (c < '0' || c > '9') && c != '-')
            c = *++cursor;
        int bucket = 0;
        while (cursor < end && bucket < 20) {
            values[bucket] = atoi(cursor) * 0.01f;
            ++bucket;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Stores one bucket's odds for a hand, and ignores buckets past the last.
void PickoffRatingTable::SetValue(int bucket, int hand, float value)
{
    if (bucket < 20)
        mValues[bucket][hand] = value;
}

// Clears the twenty pairs of floats.
void PickoffRatingTable::Clear()
{
    for (unsigned int row = 0; row < 20; ++row)
        for (unsigned int column = 0; column < 2; ++column)
            mValues[row][column] = 0.0f;
}

// Each line starts with L or R for the hand, then gives its odds as percentages.
void PickoffRatingTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int hand;
            if (*cursor != 'L' && *cursor != 'l') {
                if (*cursor == 'R' || *cursor == 'r')
                    hand = 1;
                else
                    hand = 2;
            } else {
                hand = 0;
            }
            int bucket = 0;
            if (hand != 2) {
                while (bucket < 20 && cursor < end) {
                    while (cursor < end && *cursor != ',')
                        ++cursor;
                    ++cursor;
                    float value = atoi(cursor) * 0.01f;
                    SetValue(bucket, hand, value);
                    ++bucket;
                }
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Ratings are held to 36 through 100 and grouped by tens.
void HitterTendencyTable::SetValue(int first, int second, int tendency, int rating, float value)
{
    rating = rating > 100 ? 100 : (rating < 36 ? 36 : rating);
    mValues[(rating - 30) / 10][tendency][first][second] = value;
}

// Clears each group of three two-by-two float planes.
void HitterTendencyTable::Clear()
{
    for (unsigned int group = 0; group < 7; ++group)
        for (unsigned int plane = 0; plane < 3; ++plane)
            for (unsigned int row = 0; row < 2; ++row)
                for (unsigned int column = 0; column < 2; ++column)
                    mValues[group][plane][row][column] = 0.0f;
}

// Each line gives the two two-way columns, the rating and the three tendencies' odds.
void HitterTendencyTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int first = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            int second = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            int rating = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value0 = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value1 = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value2 = atoi(cursor) * 0.01f;
            if (rating) {
                SetValue(first, second, 0, rating, value0);
                SetValue(first, second, 1, rating, value1);
                SetValue(first, second, 2, rating, value2);
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Replaces all four fields in the selected mixed row.
void EthnicityTable::SetRow(unsigned int index, unsigned int ethnicity, unsigned int second,
                            unsigned int third, float value)
{
    mRows[index].mEthnicity = ethnicity;
    mRows[index].mValue = value;
    mRows[index].mWord8 = second;
    mRows[index].mWordC = third;
}

// Reads the float that accompanies a stored record.
float EthnicityTable::GetValue(unsigned int index) const
{
    return mRows[index].mValue;
}

// Walks the running total of the odds until it passes the roll.
unsigned int EthnicityTable::PickRow(float roll) const
{
    unsigned int result = 0;
    float total = 0.0f;
    for (unsigned int index = 0; index < 15; ++index) {
        total += GetValue(index);
        if (roll < total) {
            result = index;
            break;
        }
    }
    return result;
}

// Clears each float and its three companion words.
void EthnicityTable::Clear()
{
    for (unsigned int index = 0; index < 15; ++index) {
        mRows[index].mEthnicity = 0;
        mRows[index].mValue = 0.0f;
        mRows[index].mWord8 = 0;
        mRows[index].mWordC = 0;
    }
}

// Each line gives two numbers, the odds and a background matched on its first three letters.
void EthnicityTable::LoadFromText(const char* path)
{
    const char* ethnicities[4] = { "african", "latin", "caucasian", "asian" };
    int length = 0;
    int row = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int second = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            int third = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            int ethnicity = 0;
            if (strncmp(cursor, ethnicities[1], 3) == 0)
                ethnicity = 1;
            else if (strncmp(cursor, ethnicities[2], 3) == 0)
                ethnicity = 2;
            else if (strncmp(cursor, ethnicities[3], 3) == 0)
                ethnicity = 3;
            if (third) {
                SetRow(row, ethnicity, second, third, value);
                ++row;
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Replaces one column of the selected four-float row.
void HairStyleTable::SetValue(unsigned int row, unsigned int column, float value)
{
    mValues[row][column] = value;
}

// Reads a selected weight from the four-column grid.
float HairStyleTable::GetValue(unsigned int row, unsigned int column) const
{
    return mValues[row][column];
}

// Walks the running total of one column's odds until it passes the roll.
unsigned int HairStyleTable::PickStyle(unsigned int column, float roll) const
{
    unsigned int row = 0;
    unsigned int result = 0;
    float total = 0.0f;
    for (row = 0; row < 10; ++row) {
        total += GetValue(row, column);
        if (roll < total) {
            result = row;
            break;
        }
    }
    return result;
}

// Clears the ten rows of four floats.
void HairStyleTable::Clear()
{
    for (unsigned int row = 0; row < 10; ++row)
        for (unsigned int column = 0; column < 4; ++column)
            mValues[row][column] = 0.0f;
}

// Each line gives a hair style number and its odds in the four columns.
void HairStyleTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int style = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value0 = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value1 = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value2 = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value3 = atoi(cursor) * 0.01f;
            if (style) {
                SetValue(style, 0, value0);
                SetValue(style, 1, value1);
                SetValue(style, 2, value2);
                SetValue(style, 3, value3);
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Stores a height and its build in the row for that many inches.
void HeightTable::SetHeight(int build, int inches, float value)
{
    unsigned int row = inches - 66;
    if (row < 19) {
        mRows[row].mInches = inches;
        mRows[row].mBuild = build;
        mRows[row].mValue = value;
    }
}

// Returns the build, with zero for a missing row.
unsigned int HeightTable::GetBuild(unsigned int index) const
{
    unsigned int build = 0;
    if (index < 19)
        build = mRows[index].mBuild;
    return build;
}

// Returns the height in inches, with the shortest for a missing row.
unsigned int HeightTable::GetInches(unsigned int index) const
{
    unsigned int inches = 66;
    if (index < 19)
        inches = mRows[index].mInches;
    return inches;
}

// Walks the running total of the odds until it passes the roll.
unsigned int HeightTable::PickRow(float roll) const
{
    unsigned int row = 0;
    unsigned int result = 0;
    float total = 0.0f;
    for (row = 0; row < 19; ++row) {
        total += mRows[row].mValue;
        if (roll < total) {
            result = row;
            break;
        }
    }
    return result;
}

// Clears each stored float and both companion words.
void HeightTable::Clear()
{
    for (unsigned int index = 0; index < 19; ++index) {
        mRows[index].mInches = 0;
        mRows[index].mBuild = 0;
        mRows[index].mValue = 0.0f;
    }
}

// Each line gives the odds, the height in inches and an S, A or T build.
void HeightTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            float value = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            int inches = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            int build = 3;
            if (*cursor == 'S' || *cursor == 's')
                build = 0;
            else if (*cursor == 'A' || *cursor == 'a')
                build = 1;
            else if (*cursor == 'T' || *cursor == 't')
                build = 2;
            if (build != 3)
                SetHeight(build, inches, value);
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Stores a weight in the row for its ten-pound step.
void WeightTable::SetWeight(unsigned int pounds, int build, float value)
{
    unsigned int row = (pounds - 150) / 10;
    if (row < 14 && build < 3) {
        mValues[build][row].mValue = value;
        mValues[build][row].mPounds = pounds;
    }
}

// Returns zero for a missing build or row.
unsigned int WeightTable::GetPounds(int build, unsigned int index) const
{
    unsigned int pounds = 0;
    if (build < 3 && index < 14)
        pounds = mValues[build][index].mPounds;
    return pounds;
}

// Walks the running total of one build's odds until it passes the roll.
unsigned int WeightTable::PickRow(int build, float roll) const
{
    unsigned int row = 0;
    unsigned int result = 0;
    float total = 0.0f;
    for (row = 0; row < 14; ++row) {
        total += mValues[build][row].mValue;
        if (roll < total) {
            result = row;
            break;
        }
    }
    return result;
}

// Clears the three groups of stored weights and companion words.
void WeightTable::Clear()
{
    for (unsigned int row = 0; row < 3; ++row) {
        for (unsigned int column = 0; column < 14; ++column) {
            mValues[row][column].mValue = 0.0f;
            mValues[row][column].mPounds = 0;
        }
    }
}

// Each line gives a weight in pounds and its odds for each of the three builds.
void WeightTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int pounds = atoi(cursor);
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value0 = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value1 = atoi(cursor) * 0.01f;
            while (cursor < end && *cursor != ',')
                ++cursor;
            ++cursor;
            float value2 = atoi(cursor) * 0.01f;
            if (pounds) {
                SetWeight(pounds, 0, value0);
                SetWeight(pounds, 1, value1);
                SetWeight(pounds, 2, value2);
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Stores a body type for a ten-pound step and a height in inches.
void BodyTypeTable::SetBodyType(unsigned int pounds, int inches, unsigned int bodyType)
{
    unsigned int column = (pounds - 150) / 10;
    unsigned int row = inches - 66;
    if (column < 14 && row < 19)
        mValues[row][column] = bodyType;
}

// Returns zero for a height or weight outside the table.
unsigned int BodyTypeTable::GetBodyType(unsigned int pounds, int inches) const
{
    unsigned int column = (pounds - 150) / 10;
    unsigned int row = inches - 66;
    unsigned int bodyType = 0;
    if (column < 14 && row < 19)
        bodyType = mValues[row][column];
    return bodyType;
}

// Clears the nineteen rows of fourteen words.
void BodyTypeTable::Clear()
{
    for (unsigned int row = 0; row < 19; ++row) {
        for (unsigned int index = 0; index < 14; ++index)
            mValues[row][index] = 0;
    }
}

// Reads only the weight from each line, and stores it as the body type for 66 inches.
void BodyTypeTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int pounds = atoi(cursor);
            if (pounds) {
                int bodyType = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                SetBodyType(pounds, 66, bodyType);
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Walks the running total of one position's odds, and falls back to row 2.
unsigned int SecondaryPositionTable::PickPosition(int primary, float roll) const
{
    unsigned int result = 2;
    float total = 0.0f;
    for (unsigned int position = 0; position < 14; ++position) {
        total += mValues[primary][position];
        if (roll < total) {
            result = position;
            break;
        }
    }
    return result;
}

// Clears the fourteen rows of fourteen floats.
void SecondaryPositionTable::Clear()
{
    for (unsigned int row = 0; row < 14; ++row)
        for (unsigned int column = 0; column < 14; ++column)
            mValues[row][column] = 0.0f;
}

// Each line names a secondary position, then gives its odds for the fourteen primary positions.
void SecondaryPositionTable::LoadFromText(const char* path)
{
    const char* positions[14] = {
        "SP", "C", "1B", "2B", "3B", "SS", "LF", "CF", "RF", "DH", "RP", "OF", "IF", "UTIL",
    };
    unsigned int index = 0;
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        ++cursor;
        while (cursor < end) {
            int nameLength = GetIdentifierLength(cursor);
            int secondary = 14;
            for (index = 0; index < 14; ++index) {
                if (strncmp(cursor, positions[index], nameLength) == 0) {
                    secondary = index;
                    break;
                }
            }
            if (secondary != 14) {
                int primary = 0;
                while (primary < 14 && cursor < end) {
                    while (cursor < end && *cursor != ',')
                        ++cursor;
                    ++cursor;
                    float value = atoi(cursor) * 0.01f;
                    if (primary < 14 && secondary < 14)
                        mValues[primary][secondary] = value;
                    ++primary;
                }
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Walks the running total of one row's odds from 98 mph down.
int FastballVelocityTable::PickSpeed(int row, float roll) const
{
    int result = 83;
    float total = 0.0f;
    for (unsigned int step = 0; step < 16; ++step) {
        total += mValues[row][step];
        if (roll < total) {
            result = 98 - step;
            break;
        }
    }
    return result;
}

// Clears the five rows of sixteen floats.
void FastballVelocityTable::Clear()
{
    for (unsigned int row = 0; row < 5; ++row)
        for (unsigned int column = 0; column < 16; ++column)
            mValues[row][column] = 0.0f;
}

// Each line starts with its row number, then gives the odds of the sixteen speeds.
void FastballVelocityTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            unsigned int step = 0;
            int row = atoi(cursor);
            if (row) {
                while (step < 16 && cursor < end) {
                    while (cursor < end && *cursor != ',')
                        ++cursor;
                    ++cursor;
                    float value = atoi(cursor) * 0.01f;
                    if (step < 16 && (unsigned int)(row - 1) < 5) {
                        mValues[row - 1][step] = value;
                        ++step;
                    }
                }
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

// Walks the running total of the odds from 70 mph down.
int KnuckleballVelocityTable::PickSpeed(float roll) const
{
    int result = 58;
    float total = 0.0f;
    for (unsigned int step = 0; step < 13; ++step) {
        total += mValues[step];
        if (roll < total) {
            result = 70 - step;
            break;
        }
    }
    return result;
}

// Clears the thirteen stored floats.
void KnuckleballVelocityTable::Clear()
{
    for (unsigned int index = 0; index < 13; ++index)
        mValues[index] = 0.0f;
}

// Each line gives a speed, which only has to be nonzero, and its odds.
void KnuckleballVelocityTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)fn_802B9300(path, 0x100, 6, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        int step = 0;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            if (atoi(cursor)) {
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                float value = atoi(cursor) * 0.01f;
                mValues[step] = value;
                ++step;
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
}

class DatabaseLocaleResources;
extern DatabaseLocaleResources* lbl_8061977C;

extern "C" {
unsigned short* fn_80090880(DatabaseLocaleResources* resources, int textId);
void fn_800DD44C(PackedCalendarDate* date, unsigned short* text, int style);
unsigned int fn_80077BC4(cDatabaseTableManager* manager, unsigned int player);
void fn_80119F48(char* text, float value);
void fn_80119FF0(char* text, float value);
unsigned int fn_80075948(cDatabaseTableManager* manager, unsigned int person);
int fn_80078A38(const cDatabaseTableManager* manager, unsigned int key);
int fn_800E6058(int injury);
void fn_800DFF0C(unsigned short* text, const unsigned short* suffix);
int fn_8057CED4(unsigned int team, unsigned int otherTeam);
}

// Transfers the slot state and the email it accompanies.
void DatabaseEmailSlot::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mAsked, sizeof(mAsked));
    transfer.TransferBytes(cursor, &mReplied, sizeof(mReplied));
    transfer.TransferBytes(cursor, &mEmail, sizeof(mEmail));
}

// What an email's button opens, by action.
const char* const kEmailActionNames[] = {
    "TRADE",   "DEPTH",   "MINORS",     "DISABLED", "LEAGUENEWS", "TRADEBLOCKS", "SCOUTINGREPORT",
    "LEADERS", "UPGRADE", "CONCESSION", "STORE",    "PROMODAY",   "ATTRACTIONS",
};

// Every kind of email starts turned on, with nothing asked.
DatabaseEmailKind::DatabaseEmailKind()
    : mBlocked(0)
{
    Reset();
}

// Clears the control word before resetting the existing slots.
void DatabaseEmailKind::Reset()
{
    mBlocked = 0;
    ClearSlots();
}

// Writes the name the email comes from.
void DatabaseEmailKind::GetSenderText(const DatabaseCompactRow& email, unsigned short* text, int limit) const
{
    GetText(0, email, text, limit);
}

// Writes the day the email was sent.
void DatabaseEmailKind::GetDateText(const DatabaseCompactRow& email, unsigned short* text) const
{
    PackedCalendarDate date = fn_80329FA0(email.mTiming.mDay);
    fn_800DD44C(&date, text, 2);
}

// Writes the subject line.
void DatabaseEmailKind::GetSubjectText(const DatabaseCompactRow& email, unsigned short* text, int limit) const
{
    GetText(1, email, text, limit);
}

// Writes the message.
void DatabaseEmailKind::GetBodyText(const DatabaseCompactRow& email, unsigned short* text, int limit) const
{
    GetText(2, email, text, limit);
}

// Fills the email's values into one part of its text. A reply's subject starts with its own prefix.
void DatabaseEmailKind::GetText(int part, const DatabaseCompactRow& email, unsigned short* text, int limit) const
{
    int textId;
    if (email.mReply) {
        textId = GetReplyTextId(part, email);
        if (part == 1) {
            USTR_strcpy(text, fn_80090880(lbl_8061977C, 0x1D0A));
            int length = USTR_strlen(fn_80090880(lbl_8061977C, 0x1D0A));
            limit -= length;
            text += length;
        }
    } else {
        textId = GetTextId(part, email);
    }
    DatabaseEmailReader reader(email);
    reader.FormatText(fn_80090880(lbl_8061977C, textId), text, limit);
}

// Most emails show the player they are about.
unsigned int DatabaseEmailKind::GetPlayer(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    return reader.GetPlayer();
}

// Tests whether the email has a button.
int DatabaseEmailKind::HasAction(const DatabaseCompactRow& email) const
{
    if (GetAction(email) == kEmailActionNone)
        return 0;
    return 1;
}

// Gives the button's label and the name of what it opens.
int DatabaseEmailKind::GetActionButton(const DatabaseCompactRow& email, int* textId, const char** name) const
{
    *textId = 0;
    int action = GetAction(email);
    if (HasAction(email)) {
        int textIds[13] = {
            0x1A2C, 0x3EE4, 0x41BB, 0xE35, 0x2371, 0x3FAE, 0x2EDD, 0x1905, 0x578B, 0x5C69, 0x583A, 0x5C68, 0x5C6A,
        };
        *name = kEmailActionNames[action];
        *textId = textIds[action];
        return 1;
    }
    return 0;
}

// Tests whether the button still makes sense: 1 when it does, otherwise what stands in the way.
int DatabaseEmailKind::CheckAction(const DatabaseCompactRow& email) const
{
    if (HasAction(email)) {
        int checks[16] = { 0, 6, 1, 1, 1, 0, 1, 0, 2, 0, 1, 0, 0, 0, 0, 0 };
        int check = checks[email.mKind];
        if (check) {
            DatabaseEmailReader reader(email);
            unsigned int player = reader.GetPlayer();
            unsigned int team = lbl_8061930C->GetLabelRowWord(0);
            if ((check & 1) && !IsPlayerInOrganization(player, team))
                return 7;
            if ((check & 2) && IsPlayerWithoutTeam(player))
                return 8;
            if ((check & 4) && IsPlayerOnOrganizationTeam(player, team))
                return 9;
        }
        return 1;
    }
    return 0;
}

// Asks for the reply that goes with a slot, unless one is already on its way.
void DatabaseEmailKind::Ask(int slot, int day, int choice)
{
    if (slot < CountSlots() && day) {
        if (!((const DatabaseEmailKind*)this)->GetSlot(slot)->IsAsked()) {
            if (choice)
                SetChoice(slot, choice);
            GetSlot(slot)->mAsked = day;
        }
    }
}

// Sends every reply that is ready, and works on the ones that were asked for.
void DatabaseEmailKind::Update(int day)
{
    for (int slot = 0; slot < CountSlots(); ++slot) {
        if (GetSlot(slot)->IsAsked()) {
            if (GetSlot(slot)->mReplied) {
                DatabasePackedCodesRow email = GetSlot(slot)->mEmail;
                Send(&email, email.GetDay(), 1, slot);
                GetSlot(slot)->mAsked = 0;
            } else if (SendReply(slot, day)) {
                GetSlot(slot)->mAsked = 0;
            }
        }
    }
}

// Forgets every question and reply.
void DatabaseEmailKind::ClearSlots()
{
    for (int slot = 0; slot < CountSlots(); ++slot)
        GetSlot(slot)->Clear();
}

// Forgets the replies but keeps the questions.
void DatabaseEmailKind::ClearReplies()
{
    for (int slot = 0; slot < CountSlots(); ++slot)
        GetSlot(slot)->ClearReply();
}

// Saves or loads the on or off setting and the slots.
void DatabaseEmailKind::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mBlocked, sizeof(mBlocked));
    for (int slot = 0; slot < CountSlots(); ++slot)
        GetSlot(slot)->Transfer(cursor, transfer);
}

// Dates the email and puts it in the inbox. A reply is also kept in its slot,
// and arrives even when this kind of email is turned off.
int DatabaseEmailKind::Send(DatabasePackedCodesRow* email, int day, int isReply, int slot)
{
    if (!day)
        day = lbl_8061930C->GetPairedRowBoundaryKey();
    email->mTiming.mDay = day;
    if (isReply) {
        email->SetReply();
        DatabaseEmailSlot* reply = GetSlot(slot);
        reply->mEmail = *email;
        reply->mEmail.SetReply();
        reply->mReplied = 1;
    }
    if (!mBlocked || isReply)
        lbl_8061930C->AppendCompactRow(email);
    return 1;
}

// Picks the text id of one part.
int DatabaseEmailKind::PickText(int part, DatabaseEmailText text) const
{
    switch (part) {
    case 0:
        return text.mSender;
    case 1:
        return text.mSubject;
    case 2:
        return text.mBody;
    default:
        return text.mSender;
    }
}

// Tests whether the inbox already has an email of this kind about the player.
int DatabaseEmailKind::WasPlayerEmailed(unsigned int player, int kind) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int row = manager->CountCompactRows() - 1; row >= 0; --row) {
        const DatabaseCompactRow* email = manager->GetCompactRow(row);
        if (kind == email->mKind) {
            DatabaseEmailReader reader(*email);
            if (reader.GetPlayer() == player)
                return 1;
        }
    }
    return 0;
}

// 1 for a starting pitcher, 2 for a reliever, 0 for a fielder.
int DatabaseEmailKind::GetPitcherRole(unsigned int player) const
{
    int role = 0;
    int position = lbl_8061930C->ReadAuxiliaryIntByKey(5, player);
    if (position == 0)
        role = 1;
    else if (position == 10)
        role = 2;
    return role;
}

// Picks one of three values by odds that count up to one.
int DatabaseEmailKind::PickWeighted(int first, int second, int third, float firstOdds, float secondOdds,
                                    float thirdOdds) const
{
    int firstLimit = (int)(firstOdds * 100.0f);
    int secondLimit = (int)(secondOdds * 100.0f);
    int roll = rand() % 100;
    if (roll >= 0 && roll < firstLimit)
        return first;
    return roll >= firstLimit && roll < secondLimit ? second : third;
}

// Tests whether the player is on no team.
int DatabaseEmailKind::IsPlayerWithoutTeam(unsigned int player) const
{
    return fn_80077BC4(lbl_8061930C, player) == 0;
}

// Tests whether the player is on one of the four teams of an organization.
int DatabaseEmailKind::IsPlayerOnOrganizationTeam(unsigned int player, unsigned int organization) const
{
    unsigned int current = fn_80077BC4(lbl_8061930C, player);
    if (current && fn_8057CED4(organization, current))
        return 1;
    return 0;
}

// 1 while the player is still injured. Otherwise 11 for the last injury code and 10 for the rest.
int DatabaseEmailKind::CheckInjury(unsigned int player, int injury) const
{
    if (lbl_8061930C->ReadAuxiliaryIntByKey(30, player))
        return 1;
    return injury != 0x31 ? 10 : 11;
}

// Writes a whole number.
static void WriteNumber(unsigned short* text, const int* value)
{
    unsigned short format[8];
    USTR_frombytes(format, (const unsigned char*)"%d");
    USTR_sprintf(text, format, *value);
}

// Writes a float with two decimals.
static void WriteHundredths(unsigned short* text, const int* value)
{
    char number[8];
    fn_80119FF0(number, *(const float*)value);
    USTR_decodehex(text, (const unsigned char*)number);
}

// Writes a player's first and last name.
static void WritePlayerName(unsigned short* text, const int* value)
{
    char first[104];
    char last[104];
    unsigned short firstText[100];
    unsigned short lastText[100];
    lbl_8061930C->ReadAuxiliaryTextByKey(0, *value, first);
    lbl_8061930C->ReadAuxiliaryTextByKey(1, *value, last);
    USTR_frombytes(firstText, (const unsigned char*)first);
    USTR_frombytes(lastText, (const unsigned char*)last);
    USTR_substitute2(text, fn_80090880(lbl_8061977C, 0x1DB0), firstText, lastText);
}

// Writes a player's first initial and last name.
static void WritePlayerShortName(unsigned short* text, const int* value)
{
    char first[104];
    char last[104];
    unsigned short firstText[100];
    unsigned short lastText[100];
    lbl_8061930C->ReadAuxiliaryTextByKey(0, *value, first);
    lbl_8061930C->ReadAuxiliaryTextByKey(1, *value, last);
    first[1] = '.';
    first[2] = ' ';
    first[3] = 0;
    USTR_frombytes(firstText, (const unsigned char*)first);
    USTR_frombytes(lastText, (const unsigned char*)last);
    USTR_substitute2(text, fn_80090880(lbl_8061977C, 0x1DB0), firstText, lastText);
}

// Writes text field 3 of a team, or nothing for team 0.
static void WriteTeamField3(unsigned short* text, const int* value)
{
    char name[104];
    if (*value) {
        lbl_8061930C->ReadLookupTextByKey(3, *value, name);
        USTR_frombytes(text, (const unsigned char*)name);
    } else {
        USTR_frombytes(text, (const unsigned char*)"");
    }
}

// Writes text field 3 of the team in a row.
static void WriteTeamRowField3(unsigned short* text, const int* value)
{
    char name[104];
    lbl_8061930C->ReadLookupTextByRow(3, *value, name);
    USTR_frombytes(text, (const unsigned char*)name);
}

// Writes text field 1 of a team, or nothing for team 0.
static void WriteTeamField1(unsigned short* text, const int* value)
{
    char name[104];
    if (*value) {
        lbl_8061930C->ReadLookupTextByKey(1, *value, name);
        USTR_frombytes(text, (const unsigned char*)name);
    } else {
        USTR_frombytes(text, (const unsigned char*)"");
    }
}

// Writes text field 1 of the team in a row.
static void WriteTeamRowField1(unsigned short* text, const int* value)
{
    char name[104];
    lbl_8061930C->ReadLookupTextByRow(1, *value, name);
    USTR_frombytes(text, (const unsigned char*)name);
}

// Writes text field 1 of the first team in the group a staff member belongs to.
static void WriteStaffTeam(unsigned short* text, const int* value)
{
    char name[104];
    unsigned int group = fn_80075948(lbl_8061930C, *value);
    unsigned int team = lbl_8061930C->ReadPayloadIntByKey(0, group);
    lbl_8061930C->ReadLookupTextByKey(1, team, name);
    USTR_frombytes(text, (const unsigned char*)name);
}

// Writes the text for one of nine codes.
static void WriteTextP(unsigned short* text, const int* value)
{
    unsigned int textIds[9] = { 0xE74, 0xE75, 0xE76, 0xE77, 0xE78, 0xE79, 0xE7A, 0xE7B, 0xE7C };
    if ((unsigned int)*value < 9)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes the text for one of four codes.
static void WriteTextLowerP(unsigned short* text, const int* value)
{
    unsigned int textIds[4] = { 0x1DB1, 0x1DB2, 0x1DB3, 0x1DB4 };
    if ((unsigned int)*value < 4)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes the name of one of the four league levels.
static void WriteLevelName(unsigned short* text, unsigned int level)
{
    unsigned int textIds[4] = { 0x3FB7, 0x3FB8, 0x3FB9, 0x5975 };
    if (level < 4)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[level]));
}

// Writes a league level.
static void WriteLevel(unsigned short* text, const int* value)
{
    WriteLevelName(text, *value);
}

// Writes the league level a team plays in.
static void WriteTeamLevel(unsigned short* text, const int* value)
{
    WriteLevelName(text, fn_80078A38(lbl_8061930C, *value));
}

// Writes the text for one of four codes. The x tag has another wording for the same four.
static void WriteTextX(unsigned short* text, const int* value)
{
    unsigned int textIds[4] = { 0x1DB8, 0x1DB6, 0x1DB7, 0x1DB5 };
    if ((unsigned int)*value < 4)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes the text for one of nine codes, or nothing for any other.
static void WriteTextS(unsigned short* text, const int* value)
{
    int textId = 0;
    switch (*value) {
    case 0:
        textId = 0x1DCD;
        break;
    case 1:
        textId = 0x1DCF;
        break;
    case 2:
        textId = 0x1DD0;
        break;
    case 3:
        textId = 0x1DD1;
        break;
    case 4:
        textId = 0x1DD2;
        break;
    case 5:
        textId = 0x1DD3;
        break;
    case 6:
        textId = 0x1DD5;
        break;
    case 7:
        textId = 0x1DD6;
        break;
    case 8:
        textId = 0x1DD7;
        break;
    }
    if (textId)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textId));
}

// Groups the S tag's nine codes into three texts.
static void WriteTextLowerS(unsigned short* text, const int* value)
{
    int textId = 0;
    switch (*value) {
    case 0:
        textId = 0x1DDA;
        break;
    case 1:
        textId = 0x1DDA;
        break;
    case 2:
        textId = 0x1DDB;
        break;
    case 3:
        textId = 0x1DDA;
        break;
    case 4:
        textId = 0x1DDA;
        break;
    case 5:
        textId = 0x1DDA;
        break;
    case 6:
        textId = 0x1DDC;
        break;
    case 7:
        textId = 0x1DDB;
        break;
    case 8:
        textId = 0x1DDC;
        break;
    }
    if (textId)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textId));
}

// Writes the other wording of the X tag's four codes.
static void WriteTextLowerX(unsigned short* text, const int* value)
{
    unsigned int textIds[4] = { 0x1DBC, 0x1DBA, 0x1DBB, 0x1DB9 };
    if ((unsigned int)*value < 4)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes one of two wordings.
static void WriteTextM(unsigned short* text, const int* value)
{
    unsigned int textIds[2] = { 0x1DC0, 0x1DC1 };
    USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[(unsigned int)*value % 2]));
}

// Writes one of three wordings.
static void WriteTextLowerM(unsigned short* text, const int* value)
{
    unsigned int textIds[3] = { 0x1DBD, 0x1DBE, 0x1DBF };
    USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[(unsigned int)*value % 3]));
}

// Writes the name of an injury.
static void WriteInjury(unsigned short* text, const int* value)
{
    if (*value <= 0x31)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, fn_800E6058(*value)));
}

// Writes the text for one of eight codes.
static void WriteTextA(unsigned short* text, const int* value)
{
    unsigned int textIds[8] = { 0x1DC2, 0x1DC3, 0x1DC4, 0x1DC5, 0x1DC6, 0x1DC7, 0x1DC8, 0x1DC9 };
    if ((unsigned int)*value < 8)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes the text for one of three codes.
static void WriteTextB(unsigned short* text, const int* value)
{
    unsigned int textIds[3] = { 0x1DDD, 0x1DDE, 0x1DDF };
    if ((unsigned int)*value < 3)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes the text for one of twelve codes.
static void WriteTextLowerB(unsigned short* text, const int* value)
{
    unsigned int textIds[12] = {
        0x1DE6, 0x1DE7, 0x1DE8, 0x1DE3, 0x1DE4, 0x1DE5, 0x1DE9, 0x1DEA, 0x1DEB, 0x1DEC, 0x1DED, 0x1DEE,
    };
    if ((unsigned int)*value < 12)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes the text for one of three codes.
static void WriteTextF(unsigned short* text, const int* value)
{
    unsigned int textIds[3] = { 0x1DE0, 0x1DE1, 0x1DE2 };
    if ((unsigned int)*value < 3)
        USTR_strcpy(text, fn_80090880(lbl_8061977C, textIds[*value]));
}

// Writes a value kept in thousandths with two decimals, the way an earned run average reads.
static void WriteEarnedRunAverage(unsigned short* text, const int* value)
{
    float scaled = *value * 0.001f;
    char number[8];
    fn_80119FF0(number, scaled);
    USTR_decodehex(text, (const unsigned char*)number);
}

// Writes a value kept in thousandths with three decimals, the way a batting average reads.
static void WriteBattingAverage(unsigned short* text, const int* value)
{
    float scaled = *value * 0.001f;
    char number[8];
    fn_80119F48(number, scaled);
    USTR_decodehex(text, (const unsigned char*)number);
}

// Writes a value kept in tenths.
static void WriteTenths(unsigned short* text, const int* value)
{
    float scaled = *value * 0.1f;
    char number[8];
    sprintf(number, "%.1f", scaled);
    USTR_decodehex(text, (const unsigned char*)number);
}

// Writes a value kept in tenths. It is the same as the i tag.
static void WriteTenths2(unsigned short* text, const int* value)
{
    float scaled = *value * 0.1f;
    char number[8];
    sprintf(number, "%.1f", scaled);
    USTR_decodehex(text, (const unsigned char*)number);
}

// Writes the name of the person in the fifth reference of a staff member's group.
static void WriteStaffHead(unsigned short* text, const int* value)
{
    char first[104];
    char last[104];
    unsigned short firstText[100];
    unsigned short lastText[100];
    unsigned int group = fn_80075948(lbl_8061930C, *value);
    unsigned int person = lbl_8061930C->ReadPayloadReferenceByKey(4, group);
    lbl_8061930C->ReadTable0TextByKey(0, person, first);
    lbl_8061930C->ReadTable0TextByKey(1, person, last);
    USTR_frombytes(firstText, (const unsigned char*)first);
    USTR_frombytes(lastText, (const unsigned char*)last);
    USTR_substitute2(text, fn_80090880(lbl_8061977C, 0x1DB0), firstText, lastText);
}

// The tags an email's text can hold, each with the function that writes its value.
struct DatabaseEmailTag {
    short mLetter;
    void (*mWrite)(unsigned short* text, const int* value);
};

static const DatabaseEmailTag kEmailTags[30] = {
    { 'd', WriteNumber },          { 'f', WriteHundredths },     { 'e', WriteEarnedRunAverage },
    { 'i', WriteTenths },          { 'a', WriteBattingAverage }, { 'N', WritePlayerName },
    { 'n', WritePlayerShortName }, { 'C', WriteTeamField3 },     { 'c', WriteTeamRowField3 },
    { 'T', WriteTeamField1 },      { 't', WriteTeamRowField1 },  { 'P', WriteTextP },
    { 'p', WriteTextLowerP },      { 'H', WriteStaffTeam },      { 'L', WriteLevel },
    { 'l', WriteTeamLevel },       { 'G', WriteStaffHead },      { 'g', WriteTenths2 },
    { 'X', WriteTextX },           { 'x', WriteTextLowerX },     { 'M', WriteTextM },
    { 'm', WriteTextLowerM },      { 'I', WriteInjury },         { 'S', WriteTextS },
    { 's', WriteTextLowerS },      { 'A', WriteTextA },          { 'B', WriteTextB },
    { 'b', WriteTextLowerB },      { 'F', WriteTextF },          { 0, 0 },
};

// Copies the text and replaces each tag. A tag is a percent sign, the letter that says how
// to write the value and the letter that says which of the email's values to write.
void DatabaseEmailReader::FormatText(const unsigned short* source, unsigned short* output, int limit) const
{
    unsigned short text[256];
    const unsigned short* format;
    for (format = source; *format; ++format) {
        if (*format == '%') {
            ++format;
            int tag;
            for (tag = 0; tag < 30; ++tag) {
                if (*format == kEmailTags[tag].mLetter)
                    break;
            }
            if (tag != 30) {
                int value = 0;
                int found = 1;
                switch (*++format) {
                case 'X':
                    value = mEmail.mWords[0];
                    break;
                case 'Y':
                    value = mEmail.mWords[1];
                    break;
                case 'U':
                    value = mEmail.mWords[1] & 0xFFFF;
                    break;
                case 'V':
                    value = (int)mEmail.mWords[1] >> 16;
                    break;
                case 'Z':
                    value = mEmail.mWords[2];
                    break;
                case 'x':
                    value = mEmail.mCodeX;
                    break;
                case 'y':
                    value = mEmail.mCodeY;
                    break;
                case 'z':
                    value = mEmail.GetInjury();
                    break;
                case 'u':
                    value = mEmail.mCodeU;
                    break;
                case 'v':
                    value = mEmail.mCodeV;
                    break;
                default:
                    found = 0;
                    break;
                }
                if (found) {
                    *output = 0;
                    kEmailTags[tag].mWrite(text, &value);
                    fn_800DFF0C(output, text);
                    output += USTR_strlen(text);
                    continue;
                }
                --format;
            }
            --format;
        }
        *output++ = *format;
    }
    *output = 0;
}

// Gives the player the email is about, or 0 when it is not about a player.
unsigned int DatabaseEmailReader::GetPlayer() const
{
    if (!lbl_8061930C->HasAuxiliaryKey(mEmail.mWords[0]))
        return 0;
    return mEmail.mWords[0];
}

// Clears the tag and both stored values.
void DatabasePairedRowValue::Clear()
{
    MEM_fill(this, 0, sizeof(*this));
}

// Transfers the tag followed by the two packed words.
void DatabasePairedRowValue::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mTag, sizeof(mTag));
    transfer.TransferBytes(cursor, mPackedWords, sizeof(mPackedWords));
}

// Copies the packed header and both values together.
DatabasePairedRow& DatabasePairedRow::operator=(const DatabasePairedRow& other)
{
    MEM_copy(this, &other, sizeof(*this));
    return *this;
}

// Resets the complete packed row, including the header.
void DatabasePairedRow::Clear()
{
    MEM_fill(this, 0, sizeof(*this));
}

// Clamps the sort key to the range held by the packed row.
void DatabasePairedRow::SetSortKey(int key)
{
    mHeaderFields.mSortKey = key > 0xFFFF ? 0xFFFF : (key < 0 ? 0 : key);
}

// Encodes the header value in its biased, bounded ten-bit field.
void DatabasePairedRow::SetHeaderValue(int value)
{
    if (value == 0)
        value = 0x21C;
    value -= 0x21C;
    int encoded;
    if (value > 0x383)
        encoded = 0x383;
    else if (value < 0)
        encoded = 0;
    else
        encoded = value;
    mHeaderBits.mEncodedValue = encoded;
}

// Sets the isolated header flag from the incoming flag value.
void DatabasePairedRow::SetHeaderFlag(int flag)
{
    mHeaderBits.mFlag = flag % 2;
}

// Reserves backing storage and starts with no active rows.
DatabasePairedRowArray::DatabasePairedRowArray(unsigned int capacity)
    : mCapacity(capacity), mCount(0), mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabasePairedRow[capacity];
    Clear();
}

// Releases the contiguous row array owned by this collection.
DatabasePairedRowArray::~DatabasePairedRowArray()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Empties the collection and clears the backing rows.
void DatabasePairedRowArray::Clear()
{
    mCount = 0;
    MEM_clear(mRows, mCapacity * sizeof(DatabasePairedRow));
}

// Returns -1 when the collection has no active rows.
int DatabasePairedRowArray::GetLastIndex() const
{
    int index = -1;
    if (mCount != 0) {
        index = mCount - 1;
    }
    return index;
}

// Shifts active sort keys by the change in the first row's key.
void DatabasePairedRowArray::RebaseSortKeys(int key)
{
    const int first = mRows[0].mHeaderFields.mSortKey;
    if (first != key) {
        const int delta = key - first;
        for (unsigned int index = 0; index < mCount; ++index) {
            mRows[index].SetSortKey(mRows[index].mHeaderFields.mSortKey + delta);
        }
    }
}

// Adds a paired element to the next reserved slot.
unsigned int DatabasePairedRowArray::Append(unsigned int firstTag, unsigned int secondTag,
                                            int sortKey, int value, int flag)
{
    mRows[mCount].mValues[0].mTag = firstTag;
    mRows[mCount].mValues[1].mTag = secondTag;
    mRows[mCount].SetSortKey(sortKey);
    mRows[mCount].SetHeaderValue(value);
    mRows[mCount].SetHeaderFlag(flag);
    return mCount++;
}

// Stores or loads the active count and every allocated row.
void DatabasePairedRowArray::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mCount, sizeof(mCount));
    for (unsigned int i = 0; i < mCapacity; ++i) {
        mRows[i].Transfer(cursor, transfer);
    }
}

// Allocates the payload's packed rows and sets the original fallback lookup key.
DatabasePayloadRowIndex::DatabasePayloadRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount), mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    mFallbackKey = HashTableKey(lbl_805FE454);
}

// Frees the owned row backing before the base index is released.
DatabasePayloadRowIndex::~DatabasePayloadRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Resets one allocated payload row without removing its lookup key.
void DatabasePayloadRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Supplies the payload column's native upper bound to the generic field reader.
int DatabasePayloadRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = -1;
        break;
    case 1:
        value = -1;
        break;
    case 2:
        value = -1;
        break;
    case 3:
        value = -1;
        break;
    case 4:
        value = -1;
        break;
    case 5:
        value = -1;
        break;
    case 6:
        value = -1;
        break;
    case 7:
        value = -1;
        break;
    case 8:
        value = -1;
        break;
    case 9:
        value = -1;
        break;
    case 10:
        value = -1;
        break;
    case 11:
        value = -1;
        break;
    case 12:
        value = -1;
        break;
    case 13:
        value = -1;
        break;
    case 14:
        value = 1;
        break;
    case 15:
        value = 31;
        break;
    case 16:
        value = 7;
        break;
    case 17:
        value = 1;
        break;
    case 18:
        value = 3;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 65535;
        break;
    case 22:
        value = 65535;
        break;
    case 23:
        value = 65535;
        break;
    case 24:
        value = 65535;
        break;
    case 25:
        value = 65535;
        break;
    case 26:
        value = 65535;
        break;
    case 27:
        value = 65535;
        break;
    case 28:
        value = 65535;
        break;
    case 29:
        value = 65535;
        break;
    case 30:
        value = 65535;
        break;
    case 31:
        value = 65535;
        break;
    case 32:
        value = 65535;
        break;
    case 33:
        value = 65535;
        break;
    case 34:
        value = 3;
        break;
    }
    return value;
}

// Supplies zero as the lower bound for payload columns.
int DatabasePayloadRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 0;
        break;
    case 15:
        value = 0;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 0;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 0;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    case 27:
        value = 0;
        break;
    case 28:
        value = 0;
        break;
    case 29:
        value = 0;
        break;
    case 30:
        value = 0;
        break;
    case 31:
        value = 0;
        break;
    case 32:
        value = 0;
        break;
    case 33:
        value = 0;
        break;
    case 34:
        value = 0;
        break;
    }
    return value;
}

// Reads a selected packed or full-width column, with zero for a missing row or field.
int DatabasePayloadRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mColumn0;
            break;
        case 1:
            value = mRows[row].mColumn1;
            break;
        case 2:
            value = mRows[row].mColumn2;
            break;
        case 3:
            value = mRows[row].mColumn3;
            break;
        case 4:
            value = mRows[row].mColumn4;
            break;
        case 5:
            value = mRows[row].mColumn5;
            break;
        case 6:
            value = mRows[row].mColumn6;
            break;
        case 7:
            value = mRows[row].mColumn7;
            break;
        case 8:
            value = mRows[row].mColumn8;
            break;
        case 9:
            value = mRows[row].mColumn9;
            break;
        case 10:
            value = mRows[row].mColumn10;
            break;
        case 11:
            value = mRows[row].mColumn11;
            break;
        case 12:
            value = mRows[row].mColumn12;
            break;
        case 13:
            value = mRows[row].mColumn13;
            break;
        case 14:
            value = mRows[row].mColumn14;
            break;
        case 15:
            value = mRows[row].mColumn15;
            break;
        case 16:
            value = mRows[row].mColumn16;
            break;
        case 17:
            value = mRows[row].mColumn17;
            break;
        case 18:
            value = mRows[row].mColumn18;
            break;
        case 19:
            value = mRows[row].mColumn19;
            break;
        case 20:
            value = mRows[row].mColumn20;
            break;
        case 21:
            value = mRows[row].mColumn21;
            break;
        case 22:
            value = mRows[row].mColumn22;
            break;
        case 23:
            value = mRows[row].mColumn23;
            break;
        case 24:
            value = mRows[row].mColumn24;
            break;
        case 25:
            value = mRows[row].mColumn25;
            break;
        case 26:
            value = mRows[row].mColumn26;
            break;
        case 27:
            value = mRows[row].mColumn27;
            break;
        case 28:
            value = mRows[row].mColumn28;
            break;
        case 29:
            value = mRows[row].mColumn29;
            break;
        case 30:
            value = mRows[row].mColumn30;
            break;
        case 31:
            value = mRows[row].mColumn31;
            break;
        case 32:
            value = mRows[row].mColumn32;
            break;
        case 33:
            value = mRows[row].mColumn33;
            break;
        case 34:
            value = mRows[row].mColumn34;
            break;
        }
    }
    return value;
}

// Dispatches reference columns through the concrete integer reader.
int DatabasePayloadRowIndex::ReadReference(int field, unsigned int row)
{
    return ReadInt(field, row);
}

// Dispatches scalar payload fields through the concrete integer reader.
int DatabasePayloadRowIndex::ReadValue(int field, unsigned int row)
{
    return ReadInt(field, row);
}

// Routes a scalar update to the concrete index's integer writer.
void DatabasePayloadRowIndex::WriteValue(int field, unsigned int row, int value)
{
    WriteInt(field, row, value);
}

// Supplies the database's empty text default in the caller's buffer.
char* DatabasePayloadRowIndex::ReadText(int, unsigned int, char* output)
{
    strcpy(output, lbl_80619308);
    return output;
}

// Supplies the original zero value for unrepresented float columns.
float DatabasePayloadRowIndex::ReadFloat(int, unsigned int)
{
    return lbl_805FE458;
}

// Leaves the packed payload intact when asked to write a text field.
void DatabasePayloadRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Writes full-width values directly and saturates packed values to their unsigned storage widths.
void DatabasePayloadRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mColumn0 = value;
        break;
    case 1:
        mRows[row].mColumn1 = value;
        break;
    case 2:
        mRows[row].mColumn2 = value;
        break;
    case 3:
        mRows[row].mColumn3 = value;
        break;
    case 4:
        mRows[row].mColumn4 = value;
        break;
    case 5:
        mRows[row].mColumn5 = value;
        break;
    case 6:
        mRows[row].mColumn6 = value;
        break;
    case 7:
        mRows[row].mColumn7 = value;
        break;
    case 8:
        mRows[row].mColumn8 = value;
        break;
    case 9:
        mRows[row].mColumn9 = value;
        break;
    case 10:
        mRows[row].mColumn10 = value;
        break;
    case 11:
        mRows[row].mColumn11 = value;
        break;
    case 12:
        mRows[row].mColumn12 = value;
        break;
    case 13:
        mRows[row].mColumn13 = value;
        break;
    case 14:
        mRows[row].mColumn14 = (unsigned int)value > 1u ? 1u : (unsigned int)value;
        break;
    case 15:
        mRows[row].mColumn15 = (unsigned int)value > 31u ? 31u : (unsigned int)value;
        break;
    case 16:
        mRows[row].mColumn16 = (unsigned int)value > 7u ? 7u : (unsigned int)value;
        break;
    case 17:
        mRows[row].mColumn17 = (unsigned int)value > 1u ? 1u : (unsigned int)value;
        break;
    case 18:
        mRows[row].mColumn18 = (unsigned int)value > 3u ? 3u : (unsigned int)value;
        break;
    case 19:
        mRows[row].mColumn19 = (unsigned int)value > 7u ? 7u : (unsigned int)value;
        break;
    case 20:
        mRows[row].mColumn20 = (unsigned int)value > 1u ? 1u : (unsigned int)value;
        break;
    case 21:
        mRows[row].mColumn21 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 22:
        mRows[row].mColumn22 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 23:
        mRows[row].mColumn23 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 24:
        mRows[row].mColumn24 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 25:
        mRows[row].mColumn25 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 26:
        mRows[row].mColumn26 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 27:
        mRows[row].mColumn27 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 28:
        mRows[row].mColumn28 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 29:
        mRows[row].mColumn29 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 30:
        mRows[row].mColumn30 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 31:
        mRows[row].mColumn31 = (unsigned int)value > 65535u ? 65535u : (unsigned int)value;
        break;
    case 32:
        mRows[row].mColumn32 = (unsigned int)value > 32767u ? 32767u : (unsigned int)value;
        break;
    case 33:
        mRows[row].mColumn33 = (unsigned int)value > 32767u ? 32767u : (unsigned int)value;
        break;
    case 34:
        mRows[row].mColumn34 = (unsigned int)value > 3u ? 3u : (unsigned int)value;
        break;
    }
}

// Transfers the shared index before its contiguous payload rows.
void DatabasePayloadRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the index object itself, including its row pointer.
unsigned int DatabasePayloadRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Reads one unit of the slot's stored weight.
float DatabaseWeightSlots::ReadWeight(int index)
{
    return DatabaseWeightSet::GetScaledWeight(index, 1);
}

// Admits only the signed positions already populated with IDs.
int DatabaseWeightSlots::IsIndexValid(int index)
{
    if (index >= 0 && index < mUsedCount)
        return 1;
    return 0;
}

// Uses the first ID slot when the requested position is outside the occupied range.
int* DatabaseWeightSlots::GetIdSlot(int index)
{
    if (IsIndexValid(index))
        return &mIds[index];
    return mIds;
}

// Returns the final selected position.
int DatabaseWeightSelection::GetIndex()
{
    return mIndex;
}

// Reports -1 when there is no next occupied position.
int DatabaseWeightSelection::GetNextIndex()
{
    if (mIndex + 1 >= mUsedCount)
        return -1;
    return mIndex + 1;
}

// Sums the second weight from the first record through the selected position.
float DatabaseWeightSelection::SumWeights(int index)
{
    if (IsIndexValid(index)) {
        float total = 0.0f;
        for (int i = 0; i <= index; ++i) {
            total += GetRecord(i)->mOtherWeight;
        }
        return total;
    }
    return 0.0f;
}

// Extends the selection in order and keeps the first position from being applied twice.
void DatabaseWeightSelection::AppendSelection(int index, float first, float second)
{
    if (IsIndexValid(index)) {
        int canAppend = 0;
        if (index == 0)
            canAppend = !GetSavedValue(0);
        else if (index == mIndex + 1)
            canAppend = 1;

        if (canAppend) {
            mIndex = index;
            DatabaseWeightSet::AddWeight(index, first, second, 1);
        }
    }
}

// Removes the final nonzero selection and moves back one position.
void DatabaseWeightSelection::RemoveSelection(int index)
{
    if (IsIndexValid(index) && index != 0 && index == mIndex) {
        DatabaseWeightSet::RemoveWeight(index, 1);
        --mIndex;
    }
}

// Transfers the saved counts before the current selection index.
void DatabaseWeightSelection::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    DatabaseWeightSet::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, &mIndex, sizeof(mIndex));
}

// Clears the saved counts and returns the selection to its empty state.
void DatabaseWeightSelection::ResetIndex()
{
    ClearSavedValues();
    mIndex = -1;
}

// Reads the saved count from the companion for the same position.
int DatabaseWeightBundle::GetCompanionValue(int index)
{
    return mCompanion->GetSavedValue(index);
}

// Sums the five values per row through the requested last row.
int DatabaseWeightBundle::SumStoredValues(int lastRow)
{
    int total = 0;
    for (int i = 0; i <= lastRow; ++i) {
        for (int j = 0; j < 5; ++j) {
            total += mStoredValues[i][j];
        }
    }
    return total;
}

// Returns the first stored weight after applying the set's scale.
float DatabaseWeightSet::GetWeight(int index)
{
    return mRecords[index].mWeight * mScale;
}

// Returns the selected record's integer multiplier.
int DatabaseWeightSet::GetRecordMultiplier(int index)
{
    return mRecords[index].mMultiplier;
}

// Returns the saved count for the indexed record.
int DatabaseWeightSet::GetSavedValue(int index)
{
    return mSavedValues[index];
}

// Subtracts the saved count from the count in the backing record.
int DatabaseWeightSet::GetValueDelta(int index)
{
    return mRecords[index].mValue - mSavedValues[index];
}

// Scales the first record weight by the supplied signed count.
float DatabaseWeightSet::GetScaledWeight(int index, int count)
{
    return mRecords[index].mWeight * mScale * count;
}

// Transfers the saved-count array using the count from the active cursor mode.
void DatabaseWeightSet::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    int mode = transfer.GetMode();
    if (mode == 0) {
        int count = 0;
        ReadDatabaseCursorBytes(lbl_8061930C, cursor, &count, sizeof(count));
        if (!transfer.GetSkipCopy())
            mCount = count;
        transfer.TransferBytes(cursor, mSavedValues, count * sizeof(*mSavedValues));
    } else {
        transfer.TransferBytes(cursor, &mCount, sizeof(mCount));
        transfer.TransferBytes(cursor, mSavedValues, mCount * sizeof(*mSavedValues));
    }
}

// Returns the backing record for the requested position.
DatabaseWeightSet::Record* DatabaseWeightSet::GetRecord(int index)
{
    return &mRecords[index];
}

// Stores the full weight pair and its three integer fields.
void DatabaseWeightSet::SetRecord(int index, float weight, float otherWeight, int tag, int value, int multiplier)
{
    mRecords[index].mMultiplier = multiplier;
    mRecords[index].mWeight = weight;
    mRecords[index].mOtherWeight = otherWeight;
    mRecords[index].mValue = value;
    mRecords[index].mTag = tag;
}

// Clears the saved counts for every allocated record.
void DatabaseWeightSet::ClearSavedValues()
{
    for (int i = 0; i < mCount; ++i) {
        mSavedValues[i] = 0;
    }
}

// Returns the ID supplied when the weighted set was constructed.
int DatabaseWeightSet::GetId()
{
    return mId;
}

// Uses the primary ID list when the index is outside the secondary lists.
DatabaseIdList* DatabaseWeightCollection::GetIdList(int index)
{
    switch (index) {
    case 0:
        return &mPrimaryIds;
    case 1:
        return &mSecondaryIds[0];
    case 2:
        return &mSecondaryIds[1];
    case 3:
        return &mSecondaryIds[2];
    case 4:
        return &mSecondaryIds[3];
    case 5:
        return &mSecondaryIds[4];
    case 6:
        return &mSecondaryIds[5];
    case 7:
        return &mSecondaryIds[6];
    case 8:
        return &mSecondaryIds[7];
    case 9:
        return &mSecondaryIds[8];
    case 10:
        return &mSecondaryIds[9];
    case 11:
        return &mSecondaryIds[10];
    case 12:
        return &mSecondaryIds[11];
    default:
        return &mPrimaryIds;
    }
}

// Uses the first weighted selection when the index has no assigned selection.
DatabaseWeightSelection* DatabaseWeightCollection::GetWeightSelection(int index)
{
    switch (index) {
    case 0:
        return &mWeightSelections[0];
    case 1:
        return &mWeightBundle;
    case 2:
        return &mWeightSelections[1];
    case 3:
        return &mWeightSelections[2];
    case 4:
        return &mWeightSelections[3];
    case 5:
        return &mWeightSelections[4];
    default:
        return &mWeightSelections[0];
    }
}

// Resets the primary selection before resetting its companion.
void DatabaseWeightBundle::ResetIndex()
{
    DatabaseWeightSelection::ResetIndex();
    mCompanion->ResetIndex();
}

// Transfers the primary selection and then the companion through the same cursor.
void DatabaseWeightBundle::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    DatabaseWeightSelection::Transfer(cursor, transfer);
    mCompanion->Transfer(cursor, transfer);
}

// Starts an unused sample definition with zero values and a zero tag.
inline SampledRecordArray::Record::Record() : mTag(0)
{
    mValue = lbl_80600CA0;
    mSecond = lbl_80600CA0;
    mThird = lbl_80600CA0;
    mFourth = lbl_80600CA0;
}

// Allocates the float samples and their corresponding definitions.
SampledRecordArray::SampledRecordArray(DatabaseSampleContext* context, int count, int tag)
    : mContext(context), mCount(count), mSamples(0), mRecords(0)
{
    mTag = tag;
    mSamples = new ((cMemHeap*)0) float[count];
    if (!mRecords)
        mRecords = new ((cMemHeap*)0) Record[count];
}

// Releases the samples before releasing their definitions.
SampledRecordArray::~SampledRecordArray()
{
    if (mSamples) {
        delete[] mSamples;
        mSamples = 0;
    }
    if (mRecords) {
        delete[] mRecords;
        mRecords = 0;
    }
}

// Returns the cached float for a sample index.
float SampledRecordArray::GetSample(int index)
{
    return mSamples[index];
}

// Replaces one cached float without changing its source record.
void SampledRecordArray::SetSample(int index, float value)
{
    mSamples[index] = value;
}

// Refreshes each cached sample from the first value in its virtual record.
void SampledRecordArray::RefreshSamples()
{
    for (int index = 0; index < mCount; ++index)
        SetSample(index, GetRecord(index)->mValue);
}

// Transfers the sample count before the corresponding float values.
void SampledRecordArray::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mCount, sizeof(mCount));
    transfer.TransferBytes(cursor, mSamples, mCount * sizeof(*mSamples));
}

// Returns the tag supplied when the sample array was created.
int SampledRecordArray::GetTag()
{
    return mTag;
}

// Returns the backing record for a sample index.
SampledRecordArray::Record* SampledRecordArray::GetRecord(int index)
{
    return &mRecords[index];
}

// Updates all five fields of one sample definition.
void SampledRecordArray::SetRecord(int index, float value, float second, float third, float fourth, int tag)
{
    mRecords[index].mValue = value;
    mRecords[index].mSecond = second;
    mRecords[index].mThird = third;
    mRecords[index].mFourth = fourth;
    mRecords[index].mTag = tag;
}

// Returns zero when the selected position is outside the stored IDs.
int DatabaseIdList::GetStoredId(const int* ids, int index)
{
    if (index >= 0 && index < Count()) {
        return ids[index];
    }
    return 0;
}

// Persists the selected list position through the shared cursor.
void DatabaseIdList::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mSelection, sizeof(mSelection));
}

// Selects the first slot through the list's normal selection validation.
void DatabaseIdList::SelectFirst()
{
    SetSelection(0);
}

extern "C" void fn_8058F774(DatabaseLongIdList* list);

// Restores the label, then requests selection of the first slot.
void DatabaseLongIdList::SelectFirst()
{
    fn_8058F774(this);
    DatabaseIdList::SelectFirst();
}

// Transfers the base selection followed by the long list's label and metadata.
void DatabaseLongIdList::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    DatabaseIdList::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mTransferState, sizeof(mTransferState));
}

// Appends the ID only if the 17-entry list has room.
void DatabaseLongIdList::AppendId(int id)
{
    if (Count() < 17) {
        mIds[Count()] = id;
        ++mCount;
    }
}

// Uses the long list's slots for the bounded ID lookup.
int DatabaseLongIdList::GetId(int index)
{
    return GetStoredId(mIds, index);
}

// Appends the ID only if the four-entry list has room.
void DatabaseShortIdList::AppendId(int id)
{
    if (Count() < 4) {
        mIds[Count()] = id;
        ++mCount;
    }
}

// Uses the short list's slots for the bounded ID lookup.
int DatabaseShortIdList::GetId(int index)
{
    return GetStoredId(mIds, index);
}

// Count is the number of occupied ID slots.
int DatabaseIdList::Count()
{
    return mCount;
}

// Returns the stored position within the list.
int DatabaseIdList::GetSelection()
{
    return mSelection;
}

// Leaves the current selection in place if the requested position is invalid.
void DatabaseIdList::SetSelection(int index)
{
    if (index >= 0 && index < Count()) {
        mSelection = index;
    }
}

// Clears an allocated compact row without changing its key.
void DatabaseTable1StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable1StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable1StorageRow* DatabaseTable1StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable1StorageRow* DatabaseTable1StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Encodes the primary row's calendar year and codes in the compact record.
extern "C" DatabaseTable1StorageRow* PackDatabaseTable1Row(DatabaseTable1StorageRow* destination, const DatabaseTable1Index::Row* source)
{
    const unsigned short baseYear = fn_80329FA0(1).year;
    const unsigned short rowYear = fn_80329FA0(source->mColumn0).year;
    destination->mFields.mYearOffset = rowYear - baseYear;
    destination->mFields.mFirstCode = source->mColumn11;
    destination->mFields.mSecondCode = source->mColumn12;
    return destination;
}

// Copies the complete compact row into this record.
DatabaseTable1StorageRow& DatabaseTable1StorageRow::CopyFrom(const DatabaseTable1StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable1StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable2StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable2StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable2StorageRow* DatabaseTable2StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable2StorageRow* DatabaseTable2StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Encodes the primary row's calendar year and codes in the compact record.
extern "C" DatabaseTable2StorageRow* PackDatabaseTable2Row(DatabaseTable2StorageRow* destination, const DatabaseTable2Index::Row* source)
{
    const unsigned short baseYear = fn_80329FA0(1).year;
    const unsigned short rowYear = fn_80329FA0(source->mColumn0).year;
    destination->mFields.mYearOffset = rowYear - baseYear;
    destination->mFields.mFirstCode = source->mColumn11;
    destination->mFields.mSecondCode = source->mColumn12;
    return destination;
}

// Copies the complete compact row into this record.
DatabaseTable2StorageRow& DatabaseTable2StorageRow::CopyFrom(const DatabaseTable2StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable2StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable3StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable3StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable3StorageRow* DatabaseTable3StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable3StorageRow* DatabaseTable3StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Encodes the primary row's calendar year and codes in the compact record.
extern "C" DatabaseTable3StorageRow* PackDatabaseTable3Row(DatabaseTable3StorageRow* destination, const DatabaseTable3Index::Row* source)
{
    const unsigned short baseYear = fn_80329FA0(1).year;
    const unsigned short rowYear = fn_80329FA0(source->mField0).year;
    destination->mFields.mYearOffset = rowYear - baseYear;
    destination->mFields.mFirstCode = source->mField9;
    destination->mFields.mSecondCode = source->mField5;
    return destination;
}

// Copies the complete compact row into this record.
DatabaseTable3StorageRow& DatabaseTable3StorageRow::CopyFrom(const DatabaseTable3StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable3StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable4StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable4StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable4StorageRow* DatabaseTable4StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable4StorageRow* DatabaseTable4StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Encodes the primary row's calendar year and codes in the compact record.
extern "C" DatabaseTable4StorageRow* PackDatabaseTable4Row(DatabaseTable4StorageRow* destination, const DatabaseTable4Index::Row* source)
{
    const unsigned short baseYear = fn_80329FA0(1).year;
    const unsigned short rowYear = fn_80329FA0(source->mField0).year;
    destination->mFields.mYearOffset = rowYear - baseYear;
    destination->mFields.mFirstCode = source->mField8;
    destination->mFields.mSecondCode = source->mField9;
    return destination;
}

// Copies the complete compact row into this record.
DatabaseTable4StorageRow& DatabaseTable4StorageRow::CopyFrom(const DatabaseTable4StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable4StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Allocates the packed row array and sets the lookup fallback.
DatabaseSecondaryPayloadRowIndex::DatabaseSecondaryPayloadRowIndex(const char* sourceName, cHashTable* lookup,
                                                                   unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    mFallbackKey = HashTableKey(lbl_805FE454);
}

// Releases the packed row array.
DatabaseSecondaryPayloadRowIndex::~DatabaseSecondaryPayloadRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Resets a live row without removing its key.
void DatabaseSecondaryPayloadRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Supplies a zero upper bound for each packed field.
int DatabaseSecondaryPayloadRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    }
    return value;
}

// Supplies a zero lower bound for each packed field.
int DatabaseSecondaryPayloadRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    }
    return value;
}

// Reads a packed field, with zero for a missing row or field.
int DatabaseSecondaryPayloadRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        }
    }
    return value;
}

// This index has no floating-point fields.
float DatabaseSecondaryPayloadRowIndex::ReadFloat(int, unsigned int)
{
    return lbl_805FE45C;
}

// Stores a packed field after limiting the unsigned value to the column width.
void DatabaseSecondaryPayloadRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 1:
        mRows[row].mField1 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 2:
        mRows[row].mField2 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 3:
        mRows[row].mField3 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 4:
        mRows[row].mField4 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 5:
        mRows[row].mField5 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 6:
        mRows[row].mField6 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 7:
        mRows[row].mField7 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 8:
        mRows[row].mField8 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 9:
        mRows[row].mField9 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 10:
        mRows[row].mField10 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 11:
        mRows[row].mField11 = (unsigned int)value > 2047 ? 2047 : value;
        break;
    case 12:
        mRows[row].mField12 = (unsigned int)value > 2047 ? 2047 : value;
        break;
    }
}

// Transfers the base index followed by its packed row bytes.
void DatabaseSecondaryPayloadRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Reads a reference through the integer field interface.
int DatabaseSecondaryPayloadRowIndex::ReadReference(int field, unsigned int row)
{
    return ReadInt(field, row);
}

// Reads a generic value through the integer field interface.
int DatabaseSecondaryPayloadRowIndex::ReadValue(int field, unsigned int row)
{
    return ReadInt(field, row);
}

// Supplies an empty result in the caller's text buffer.
char* DatabaseSecondaryPayloadRowIndex::ReadText(int, unsigned int, char* output)
{
    strcpy(output, lbl_80619308);
    return output;
}

// Writes a generic value through the integer field interface.
void DatabaseSecondaryPayloadRowIndex::WriteValue(int field, unsigned int row, int value)
{
    WriteInt(field, row, value);
}

// Packed rows have no text storage.
void DatabaseSecondaryPayloadRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Checksums the index object itself.
unsigned int DatabaseSecondaryPayloadRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears the row payload while keeping its dispatch table.
void DatabaseCompactRow::Clear()
{
    mWords[0] = 0;
    mWords[1] = 0;
    mWords[2] = 0;
    MEM_clear(&mFlags, sizeof(mFlags));
    MEM_clear(&mTiming, sizeof(mTiming));
}

// Transfers each payload word through the native cursor.
void DatabaseCompactRow::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mWords[0], sizeof(mWords[0]));
    transfer.TransferBytes(cursor, &mWords[1], sizeof(mWords[1]));
    transfer.TransferBytes(cursor, &mWords[2], sizeof(mWords[2]));
    transfer.TransferBytes(cursor, &mFlags, sizeof(mFlags));
    transfer.TransferBytes(cursor, &mTiming, sizeof(mTiming));
}

// Stores a row's expiry threshold and sets its high flag.
void DatabaseCompactRow::SetExpiry(unsigned short expiry)
{
    mTiming.mExpiry = expiry;
    mFlags |= 0x80000000;
}

// Resets the store and the payload of every slot.
void DatabaseCompactRows::Clear()
{
    mCount = 0;
    for (unsigned int row = 0; row < 32; ++row)
        mRows[row].Clear();
}

// Transfers the active count and all thirty-two fixed storage slots.
void DatabaseCompactRows::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mCount, sizeof(mCount));
    for (unsigned int row = 0; row < 32; ++row)
        mRows[row].Transfer(cursor, transfer);
}

extern "C" void fn_8052E10C(DatabaseCompactRow* row, int firstCode, unsigned int firstWord,
                            unsigned int secondWord, unsigned int thirdWord, signed char secondCode,
                            signed char thirdCode, signed char fourthCode, signed char fifthCode,
                            int timing);

// Splits the packed six-bit inputs before writing the compact row.
extern "C" void WriteDatabaseCompactRowPackedCodes(DatabaseCompactRow* row, int firstCode, unsigned int firstWord,
                                                   unsigned int secondWord, unsigned int thirdWord,
                                                   unsigned int packedCodes, unsigned int fourthCode,
                                                   unsigned int fifthCode, int timing)
{
    fn_8052E10C(row, firstCode, firstWord, secondWord, thirdWord, packedCodes & 63,
                (packedCodes >> 6) & 63, fourthCode & 63, fifthCode & 63, timing);
}

// Copies the compact payload through the base row copy.
DatabasePackedCodesRow::DatabasePackedCodesRow(const DatabaseCompactRow& row)
    : DatabaseCompactRow(row)
{
}

// Starts with one code and zero-valued payload words and timing.
DatabasePackedCodesRow::DatabasePackedCodesRow(int code)
{
    fn_8052E10C(this, code, 0, 0, 0, 0, 0, 0, 0, 0);
}

// Stores five separately supplied codes.
DatabasePackedCodesRow::DatabasePackedCodesRow(int first, unsigned int firstWord,
                                               unsigned int secondWord, unsigned int thirdWord,
                                               signed char second, signed char third, signed char fourth,
                                               signed char fifth, int timing)
{
    fn_8052E10C(this, first, firstWord, secondWord, thirdWord, second, third, fourth, fifth, timing);
}

// Expands the packed codes before storing them in the row.
DatabasePackedCodesRow::DatabasePackedCodesRow(int first, unsigned int firstWord,
                                               unsigned int secondWord, unsigned int thirdWord,
                                               unsigned int codes, unsigned int fourth,
                                               unsigned int fifth, int timing)
{
    WriteDatabaseCompactRowPackedCodes(this, first, firstWord, secondWord,
                                       thirdWord, codes, fourth, fifth, timing);
}

// Combines the two halves of the second payload word before unpacking the codes.
DatabasePackedCodesRow::DatabasePackedCodesRow(int first, unsigned int firstWord, unsigned int secondWord,
                                               unsigned int secondWordHigh, unsigned int thirdWord,
                                               unsigned int codes, unsigned int fourth, signed char fifth,
                                               int timing)
{
    WriteDatabaseCompactRowPackedCodes(this, first, firstWord, (secondWordHigh << 16) | secondWord,
                                       thirdWord, codes, fourth, fifth, timing);
}

// Combines the two halves of the second payload word while retaining separate codes.
DatabasePackedCodesRow::DatabasePackedCodesRow(int first, unsigned int firstWord, unsigned int secondWord,
                                               unsigned int secondWordHigh, unsigned int thirdWord,
                                               signed char second, signed char third, signed char fourth,
                                               signed char fifth, int timing)
{
    fn_8052E10C(this, first, firstWord, (secondWordHigh << 16) | secondWord,
                thirdWord, second, third, fourth, fifth, timing);
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable1StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable1StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable1StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable1StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable1StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable2StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable2StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable2StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable2StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable2StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable3StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable3StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable3StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable3StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable3StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable4StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable4StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable4StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable4StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable4StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

typedef float (DatabaseTable1Index::*Table1FloatReader)(unsigned int row);
typedef float (DatabaseTable2Index::*Table2FloatReader)(unsigned int row);
extern const Table1FloatReader lbl_8060130C[6];
extern const Table2FloatReader lbl_80601344[6];
extern const int lbl_8060133C[2];
extern const int lbl_80601374[2];

// Clears the entire packed record if the row is allocated.
void DatabaseTable1Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads an unsigned packed column, with zero for an unavailable row or column.
int DatabaseTable1Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mColumn0;
            break;
        case 1:
            value = mRows[row].mColumn1;
            break;
        case 2:
            value = mRows[row].mColumn2;
            break;
        case 3:
            value = mRows[row].mColumn3;
            break;
        case 4:
            value = mRows[row].mColumn4;
            break;
        case 5:
            value = mRows[row].mColumn5;
            break;
        case 6:
            value = mRows[row].mColumn6;
            break;
        case 7:
            value = mRows[row].mColumn7;
            break;
        case 8:
            value = mRows[row].mColumn8;
            break;
        case 9:
            value = mRows[row].mColumn9;
            break;
        case 10:
            value = mRows[row].mColumn10;
            break;
        case 11:
            value = mRows[row].mColumn11;
            break;
        case 12:
            value = mRows[row].mColumn12;
            break;
        case 13:
            value = mRows[row].mColumn13;
            break;
        case 14:
            value = mRows[row].mColumn14;
            break;
        case 15:
            value = mRows[row].mColumn15;
            break;
        case 16:
            value = mRows[row].mColumn16;
            break;
        }
    }
    return value;
}

// Copies either text column when the row exists and returns the original output.
char* DatabaseTable1Index::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            strcpy(output, mRows[row].mFirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mSecondText);
            break;
        }
    }
    return output;
}

// Invokes the registered conversion for the selected floating-point column.
float DatabaseTable1Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_8060130C[field])(row);
    return value;
}

// Clips the text length to the selected column's storage and terminates the copy.
void DatabaseTable1Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;
    if (length <= 0)
        length = strlen(text);
    int maxLength = lbl_8060133C[field] - 1;
    if (length > maxLength)
        length = maxLength;
    switch (field) {
    case 0:
        strncpy(mRows[row].mFirstText, text, length);
        mRows[row].mFirstText[length] = '\0';
        break;
    case 1:
        strncpy(mRows[row].mSecondText, text, length);
        mRows[row].mSecondText[length] = '\0';
        break;
    }
}

// Transfers the base index before its contiguous backing records.
void DatabaseTable1Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the complete native index object without following its pointers.
unsigned int DatabaseTable1Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears the entire packed record if the row is allocated.
void DatabaseTable2Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads an unsigned packed column, with zero for an unavailable row or column.
int DatabaseTable2Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mColumn0;
            break;
        case 1:
            value = mRows[row].mColumn1;
            break;
        case 2:
            value = mRows[row].mColumn2;
            break;
        case 3:
            value = mRows[row].mColumn3;
            break;
        case 4:
            value = mRows[row].mColumn4;
            break;
        case 5:
            value = mRows[row].mColumn5;
            break;
        case 6:
            value = mRows[row].mColumn6;
            break;
        case 7:
            value = mRows[row].mColumn7;
            break;
        case 8:
            value = mRows[row].mColumn8;
            break;
        case 9:
            value = mRows[row].mColumn9;
            break;
        case 10:
            value = mRows[row].mColumn10;
            break;
        case 11:
            value = mRows[row].mColumn11;
            break;
        case 12:
            value = mRows[row].mColumn12;
            break;
        case 13:
            value = mRows[row].mColumn13;
            break;
        case 14:
            value = mRows[row].mColumn14;
            break;
        case 15:
            value = mRows[row].mColumn15;
            break;
        case 16:
            value = mRows[row].mColumn16;
            break;
        case 17:
            value = mRows[row].mColumn17;
            break;
        }
    }
    return value;
}

// Copies either text column when the row exists and returns the original output.
char* DatabaseTable2Index::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            strcpy(output, mRows[row].mFirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mSecondText);
            break;
        }
    }
    return output;
}

// Invokes the registered conversion for the selected floating-point column.
float DatabaseTable2Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_80601344[field])(row);
    return value;
}

// Clips the text length to the selected column's storage and terminates the copy.
void DatabaseTable2Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;
    if (length <= 0)
        length = strlen(text);
    int maxLength = lbl_80601374[field] - 1;
    if (length > maxLength)
        length = maxLength;
    switch (field) {
    case 0:
        strncpy(mRows[row].mFirstText, text, length);
        mRows[row].mFirstText[length] = '\0';
        break;
    case 1:
        strncpy(mRows[row].mSecondText, text, length);
        mRows[row].mSecondText[length] = '\0';
        break;
    }
}

// Transfers the base index before its contiguous backing records.
void DatabaseTable2Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the complete native index object without following its pointers.
unsigned int DatabaseTable2Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

typedef float (DatabaseTable3Index::*Table3FloatReader)(unsigned int row);
extern const Table3FloatReader lbl_806015A8[6];
extern const int lbl_806015D8[2];

// Clears one existing row when its ordinal is in range.
void DatabaseTable3Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads the selected unsigned packed field when the row exists.
int DatabaseTable3Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        case 13:
            value = mRows[row].mField13;
            break;
        case 14:
            value = mRows[row].mField14;
            break;
        }
    }
    return value;
}

// Copies the requested text field to the caller's buffer.
char* DatabaseTable3Index::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            strcpy(output, mRows[row].mFirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mSecondText);
            break;
        }
    }
    return output;
}

// Reads a floating field through its native accessor.
float DatabaseTable3Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_806015A8[field])(row);
    return value;
}

// Stores a packed integer field within its recorded range.
void DatabaseTable3Index::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 14:
        mRows[row].mField14 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    }
}

// Copies the requested text field up to its capacity and terminates it.
void DatabaseTable3Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row < GetRowCapacity()) {
        if (length <= 0)
            length = strlen(text);
        int limit = lbl_806015D8[field] - 1;
        if (length > limit)
            length = limit;
        switch (field) {
        case 0:
            strncpy(mRows[row].mFirstText, text, length);
            mRows[row].mFirstText[length] = 0;
            break;
        case 1:
            strncpy(mRows[row].mSecondText, text, length);
            mRows[row].mSecondText[length] = 0;
            break;
        }
    }
}

// Transfers the primary table's rows after the common index fields.
void DatabaseTable3Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseTable3Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

typedef float (DatabaseTable4Index::*Table4FloatReader)(unsigned int row);
extern const Table4FloatReader lbl_80602274[6];
extern const int lbl_806022A4[2];

// Clears one existing row when its ordinal is in range.
void DatabaseTable4Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads the selected unsigned packed field when the row exists.
int DatabaseTable4Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        case 13:
            value = mRows[row].mField13;
            break;
        }
    }
    return value;
}

// Copies the requested text field to the caller's buffer.
char* DatabaseTable4Index::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            strcpy(output, mRows[row].mFirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mSecondText);
            break;
        }
    }
    return output;
}

// Reads a floating field through its native accessor.
float DatabaseTable4Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_80602274[field])(row);
    return value;
}

// Stores a packed integer field within its recorded range.
void DatabaseTable4Index::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    }
}

// Copies the requested text field up to its capacity and terminates it.
void DatabaseTable4Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row < GetRowCapacity()) {
        if (length <= 0)
            length = strlen(text);
        int limit = lbl_806022A4[field] - 1;
        if (length > limit)
            length = limit;
        switch (field) {
        case 0:
            strncpy(mRows[row].mFirstText, text, length);
            mRows[row].mFirstText[length] = 0;
            break;
        case 1:
            strncpy(mRows[row].mSecondText, text, length);
            mRows[row].mSecondText[length] = 0;
            break;
        }
    }
}

// Transfers the primary table's rows after the common index fields.
void DatabaseTable4Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseTable4Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

extern const unsigned char lbl_806012B0[];
extern "C" void fn_8059AD30(DatabaseStoredRow* row);
extern "C" void fn_8059BABC(DatabaseStoredRow* row, int field, unsigned int value);

// Transfers the two values in a short section entry separately.
extern "C" void TransferDatabaseStoredSectionWords(DatabaseStoredSectionWords* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &row->mFirstWord, sizeof(row->mFirstWord));
    transfer.TransferBytes(cursor, &row->mSecondWord, sizeof(row->mSecondWord));
}

// Clears the entry label and attributes while preserving its dispatch pointer.
extern "C" void ClearDatabaseStoredSectionText(DatabaseStoredSectionText* row)
{
    row->mPrefix = 0;
    MEM_clear(row->mText, sizeof(row->mText));
    MEM_clear(&row->mAttributes.mWord, sizeof(row->mAttributes.mWord));
}

// Copies the entry text with a prefix when one is present.
extern "C" void CopyDatabaseStoredSectionText(const DatabaseStoredSectionText* row, unsigned short* output, int)
{
    unsigned short prefix[2];
    prefix[0] = row->mPrefix;
    prefix[1] = 0;
    if (USTR_strlen(prefix)) {
        unsigned short format[32];
        USTR_decodehex(format, lbl_806012B0);
        USTR_substitute2(output, format, prefix, row->mText);
    } else {
        USTR_strcpy(output, row->mText);
    }
}

// Returns the selected packed attribute from a text entry.
extern "C" unsigned int ReadDatabaseStoredSectionTextField(const DatabaseStoredSectionText* row, int field)
{
    unsigned int value = 0;
    switch (field) {
    case 0: value = row->mAttributes.mFields.mYearOffset; break;
    case 1: value = row->mAttributes.mFields.mField1; break;
    case 2: value = row->mAttributes.mFields.mField2; break;
    case 3: value = row->mAttributes.mFields.mField3; break;
    }
    if (field == 0)
        value += 2004;
    return value;
}

// Transfers the prefix, stored characters and attribute word in their serialized order.
extern "C" void TransferDatabaseStoredSectionText(DatabaseStoredSectionText* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &row->mPrefix, sizeof(row->mPrefix));
    for (unsigned int i = 0; i < 14; ++i)
        transfer.TransferBytes(cursor, &row->mText[i], sizeof(row->mText[i]));
    transfer.TransferBytes(cursor, &row->mAttributes.mWord, sizeof(row->mAttributes.mWord));
}

// Clears the selector word and its five companion words.
extern "C" void ClearDatabaseScalarStore(DatabaseScalarStore* store)
{
    store->mValue = 0;
    MEM_clear(store->mOtherWords, sizeof(store->mOtherWords));
}

// Only selector ten updates the stored scalar.
extern "C" void WriteDatabaseScalar(DatabaseScalarStore* store, int field, unsigned int word)
{
    if (field == 10)
        store->mValue = word;
}

// Returns the stored scalar for selector ten.
extern "C" unsigned int ReadDatabaseScalar(const DatabaseScalarStore* store, int field)
{
    if (field == 10)
        return store->mValue;
    return 0;
}

// Transfers the selected scalar before the five additional words.
extern "C" void TransferDatabaseScalarStore(DatabaseScalarStore* store, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &store->mValue, sizeof(store->mValue));
    for (unsigned int i = 0; i < 5; ++i)
        transfer.TransferBytes(cursor, &store->mOtherWords[i], sizeof(store->mOtherWords[i]));
}

// Caps the wide label and marks the changed row.
extern "C" void WriteDatabaseStoredRowLabel(DatabaseStoredRow* row, const unsigned short* text, unsigned int length)
{
    if (length == 0)
        length = USTR_strlen(text);
    unsigned int count = length;
    if (count > 8)
        count = 8;
    USTR_strncpy(row->mLabel, text, count);
    row->mLabel[count] = 0;
    row->mFlags |= 0x80000000U;
}

// Resets the existing row before storing its new label and word.
extern "C" void ReplaceDatabaseStoredRowLabelAndWord(DatabaseStoredRow* row, const unsigned short* text, unsigned int word)
{
    fn_8059AD30(row);
    WriteDatabaseStoredRowLabel(row, text, 0);
    WriteDatabaseStoredLabelWord(row, 0, word);
}

// Returns the native entry limit for the selected section.
extern "C" int GetDatabaseStoredSectionCapacity(const DatabaseStoredRow*, int section)
{
    switch (section) {
    case 0: return 3;
    case 1: return 3;
    case 2: return 1;
    case 3: return 1;
    case 4: return 1;
    case 5: return 1;
    case 6: return 0;
    case 7: return 0;
    case 8: return 0;
    case 9: return 0;
    case 10: return 0;
    }
    return 0;
}

// Supplies a section type to the stored-entry reader.
extern "C" int GetDatabaseStoredSectionType(const DatabaseStoredRow*, int section)
{
    switch (section) {
    case 0: return 2;
    case 1: return 1;
    case 2: return 2;
    case 3: return 1;
    case 4: return 1;
    case 5: return 1;
    case 6: return 0;
    case 7: return 0;
    case 8: return 0;
    case 9: return 0;
    case 10: return 0;
    }
    return 0;
}

// Copies the selected section entry through the wide-text reader.
extern "C" void CopyDatabaseStoredRowSectionText(const DatabaseStoredRow* row, int section, int index, unsigned short* output, int forwardedValue)
{
    int start = 0;
    switch (section) {
    case 0: start = 0; break;
    case 1: start = 0; break;
    case 2: start = 3; break;
    case 3: start = 3; break;
    case 4: start = 4; break;
    case 5: start = 5; break;
    case 6: start = 0; break;
    case 7: start = 0; break;
    case 8: start = 0; break;
    case 9: start = 0; break;
    case 10: start = 0; break;
    }
    CopyDatabaseStoredSectionText(&row->mTextEntries[start + index], output, forwardedValue);
}

// Returns the count stored for the selected section.
extern "C" unsigned int CountDatabaseStoredSectionEntries(const DatabaseStoredRow* row, int section)
{
    switch (section) {
    case 0: return row->mSectionCounts[0];
    case 1: return row->mSectionCounts[1];
    case 2: return row->mSectionCounts[2];
    case 3: return row->mSectionCounts[3];
    case 4: return row->mSectionCounts[4];
    case 5: return row->mSectionCounts[5];
    case 6: return row->mSectionCounts[6];
    case 7: return row->mSectionCounts[7];
    case 8: return row->mSectionCounts[8];
    case 9: return row->mSectionCounts[9];
    case 10: return row->mSectionCounts[10];
    default: return 0;
    }
}

// Selector zero reads the stored label word.
extern "C" unsigned int ReadDatabaseStoredLabelWord(const DatabaseStoredRow* row, int field)
{
    unsigned int word = 0;
    if (field == 0)
        word = row->mLabelWord;
    return word;
}

// Selector zero updates the label word and marks the row dirty.
extern "C" void WriteDatabaseStoredLabelWord(DatabaseStoredRow* row, int field, unsigned int value)
{
    if (field == 0) {
        row->mLabelWord = value;
        row->mFlags |= 0x80000000U;
    }
}

// Column two keeps its largest value while other columns accumulate.
extern "C" void AccumulateDatabaseStoredColumn(DatabaseStoredRow* row, int field, unsigned int value)
{
    unsigned int oldValue = fn_8059B988(row, field);
    if (field == 2) {
        if (value > oldValue)
            fn_8059BABC(row, 2, value);
    } else {
        fn_8059BABC(row, field, oldValue + value);
    }
}

// Only selector zero sets the status bit. Returns one in every case.
extern "C" int SetDatabaseStoredRowStatusFlag(DatabaseStoredRow* row, int field)
{
    if (field == 0 && !(row->mStatusFlags & 0x100))
        row->mStatusFlags |= 0x100;
    return 1;
}

// Reads the status bit selected by field zero.
extern "C" int ReadDatabaseStoredRowStatusFlag(const DatabaseStoredRow* row, int field)
{
    if (field == 0)
        return (row->mStatusFlags >> 8) & 1;
    return 0;
}

// Returns the selected bit in the secondary flag group.
extern "C" int ReadDatabaseStoredRowSecondaryFlag(const DatabaseStoredRow* row, int field)
{
    switch (field) {
    case 0: return (row->mStatusFlags >> 7) & 1;
    case 1: return (row->mStatusFlags >> 6) & 1;
    case 2: return (row->mStatusFlags >> 5) & 1;
    case 3: return (row->mStatusFlags >> 4) & 1;
    case 4: return (row->mStatusFlags >> 3) & 1;
    case 5: return (row->mStatusFlags >> 2) & 1;
    case 6: return (row->mStatusFlags >> 1) & 1;
    case 7: return row->mStatusFlags & 1;
    case 8: return (row->mSecondaryFlags >> 31) & 1;
    case 9: return (row->mSecondaryFlags >> 30) & 1;
    case 10: return (row->mSecondaryFlags >> 29) & 1;
    case 11: return (row->mSecondaryFlags >> 28) & 1;
    case 12: return (row->mSecondaryFlags >> 27) & 1;
    case 13: return (row->mSecondaryFlags >> 26) & 1;
    case 14: return (row->mSecondaryFlags >> 25) & 1;
    default: return 0;
    }
}

// Returns one of the two tail flags.
extern "C" int ReadDatabaseStoredRowTailFlag(const DatabaseStoredRow* row, int field)
{
    switch (field) {
    case 0: return (row->mTailFlags >> 25) & 1;
    case 1: return (row->mTailFlags >> 24) & 1;
    default: return 0;
    }
}

// Counts the set bits reported by the primary flag reader.
extern "C" unsigned int CountDatabaseStoredRowPrimaryFlags(const DatabaseStoredRow* row)
{
    unsigned int count = 0;
    for (unsigned int field = 0; field < 119; ++field) {
        if (ReadDatabaseStoredRowPrimaryFlag(row, field))
            ++count;
    }
    return count;
}

// Counts the set bits reported by the secondary flag reader.
extern "C" unsigned int CountDatabaseStoredRowSecondaryFlags(const DatabaseStoredRow* row)
{
    unsigned int count = 0;
    for (unsigned int field = 0; field < 15; ++field) {
        if (ReadDatabaseStoredRowSecondaryFlag(row, field))
            ++count;
    }
    return count;
}

// Counts the set bits reported by the extended flag reader.
extern "C" unsigned int CountDatabaseStoredRowExtendedFlags(const DatabaseStoredRow* row)
{
    unsigned int count = 0;
    for (unsigned int field = 0; field < 63; ++field) {
        if (ReadDatabaseStoredRowExtendedFlag(row, field))
            ++count;
    }
    return count;
}

// Counts the two tail flags.
extern "C" unsigned int CountDatabaseStoredRowTailFlags(const DatabaseStoredRow* row)
{
    unsigned int count = 0;
    for (unsigned int field = 0; field < 2; ++field) {
        if (ReadDatabaseStoredRowTailFlag(row, field))
            ++count;
    }
    return count;
}

// Sets the numbered bit in the row’s separate bit array.
extern "C" void SetDatabaseStoredRowBit(DatabaseStoredRow* row, unsigned int bit)
{
    row->mBitWords[bit / 32] |= 1U << (bit % 32);
}

// Returns the numbered bit from the separate bit array.
extern "C" int TestDatabaseStoredRowBit(const DatabaseStoredRow* row, unsigned int bit)
{
    int result = 0;
    if ((row->mBitWords[bit / 32] >> (bit % 32)) & 1)
        result = 1;
    return result;
}

// Returns the inline payload of the selected record.
extern "C" DatabaseStoredRowPayload* GetDatabaseStoredRowPayload(DatabaseStoredRow* row)
{
    return &row->mPayload;
}

// Appends a labeled row or replaces the currently selected slot.
extern "C" int StoreDatabaseRowLabelAndWord(DatabaseStoredRows* rows, const unsigned short* text, unsigned int word)
{
    int index = -1;
    if (rows->mReplacementRow == -1) {
        if (rows->mCount < 4) {
            index = rows->mCount;
            WriteDatabaseStoredRowLabel(&rows->mRows[index], text, 0);
            WriteDatabaseStoredLabelWord(&rows->mRows[rows->mCount], 0, word);
            ++rows->mCount;
        }
    } else {
        DatabaseStoredRow* row = (unsigned int)rows->mReplacementRow < rows->mCount ? &rows->mRows[rows->mReplacementRow] : 0;
        ReplaceDatabaseStoredRowLabelAndWord(row, text, word);
        index = rows->mReplacementRow;
    }
    rows->mReplacementRow = -1;
    return index;
}

extern "C" void fn_800A724C(DatabaseStoredRowPayload* payload, char*& cursor, DatabaseBufferTransfer& transfer);

// Transfers the fixed row blocks before the entry arrays and trailing payload.
extern "C" void TransferDatabaseStoredRow(DatabaseStoredRow* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, row->mColumnStorage,
                           sizeof(row->mColumnStorage) + sizeof(row->mLabelWord) + sizeof(row->mFlags));
    transfer.TransferBytes(cursor, &row->mPrimaryWord54, 7 * sizeof(row->mPrimaryWord54));
    transfer.TransferBytes(cursor, row->mSectionCounts, sizeof(row->mSectionCounts) + sizeof(row->mUnknown52));
    transfer.TransferBytes(cursor, row->mBitWords, sizeof(row->mBitWords));
    unsigned int index;
    for (index = 0; index < 6; ++index)
        TransferDatabaseStoredSectionText(&row->mTextEntries[index], cursor, transfer);
    for (index = 0; index < 4; ++index)
        TransferDatabaseStoredSectionWords(&row->mWordEntries[index], cursor, transfer);
    for (index = 0; index < 8; ++index)
        transfer.TransferBytes(cursor, &row->mLabel[index], sizeof(row->mLabel[index]));
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        row->mLabel[8] = 0;
    fn_800A724C(&row->mPayload, cursor, transfer);
}

// Transfers the header and its four fixed records, then clears the replacement selector when loading with copying enabled.
extern "C" void TransferDatabaseStoredRows(DatabaseStoredRows* rows, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &rows->mCount, sizeof(rows->mCount));
    transfer.TransferBytes(cursor, &rows->mSelectedRow, sizeof(rows->mSelectedRow));
    transfer.TransferBytes(cursor, rows->mUnknown08, sizeof(rows->mUnknown08));
    for (int i = 0; i < 4; ++i)
        TransferDatabaseStoredRow(&rows->mRows[i], cursor, transfer);
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        rows->mReplacementRow = -1;
}

// Copies a bounded label and leaves its terminator in place.
extern "C" void WriteDatabaseLabelRowText(DatabaseLabelRow* row, const unsigned short* text, unsigned int length)
{
    if (length == 0)
        length = USTR_strlen(text);
    unsigned int count = length + 1;
    if (count > 9)
        count = 9;
    USTR_strncpy(row->mText, text, count);
    row->mText[count - 1] = 0;
}

// Copies the whole label if capacity is zero or also fits the terminator. Otherwise truncates to fit.
extern "C" void CopyDatabaseLabelRowText(const DatabaseLabelRow* row, unsigned short* text, unsigned int capacity)
{
    unsigned int count = USTR_strlen(row->mText);
    if (capacity > count || capacity == 0) {
        USTR_strcpy(text, row->mText);
    } else {
        USTR_strncpy(text, row->mText, capacity);
        text[capacity - 1] = 0;
    }
}

// Clears the label and payload bytes while keeping the dispatch pointer.
extern "C" void ClearDatabaseLabelRow(DatabaseLabelRow* row)
{
    MEM_clear(row, sizeof(row->mText) + sizeof(row->mUnknown12));
    row->mWord = 0;
    row->mByte15 = 0;
    row->mByte14 = 0;
}

// Transfers the companion word, metadata bytes and label in serialized order.
extern "C" void TransferDatabaseLabelRow(DatabaseLabelRow* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &row->mWord, sizeof(row->mWord));
    transfer.TransferBytes(cursor, &row->mByte14, sizeof(row->mByte14));
    transfer.TransferBytes(cursor, &row->mByte15, sizeof(row->mByte15));
    transfer.TransferBytes(cursor, row->mText, sizeof(row->mText));
}

// Clears the active count and resets all sixteen label slots.
extern "C" void ClearDatabaseLabelRows(DatabaseLabelRows* rows)
{
    rows->mCount = 0;
    for (unsigned int i = 0; i < 16; ++i)
        ClearDatabaseLabelRow(&rows->mRows[i]);
}

// Appends the label while free slots remain.
extern "C" int AppendDatabaseLabelRow(DatabaseLabelRows* rows, const unsigned short* text)
{
    int index = -1;
    if (rows->mCount < 16) {
        index = rows->mCount;
        WriteDatabaseLabelRowText(&rows->mRows[index], text, 0);
        ++rows->mCount;
    }
    return index;
}

// Transfers the count and every fixed label slot.
extern "C" void TransferDatabaseLabelRows(DatabaseLabelRows* rows, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &rows->mCount, sizeof(rows->mCount));
    for (unsigned int i = 0; i < 16; ++i)
        TransferDatabaseLabelRow(&rows->mRows[i], cursor, transfer);
}

extern "C" void TransferDatabaseLinkRow(DatabaseLinkRow* row, char*& cursor, DatabaseBufferTransfer& transfer);

// Transfers the two companion words before the tag.
extern "C" void TransferDatabaseLinkCompanionRow(DatabaseLinkCompanionRow* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &row->mFirstWord, sizeof(row->mFirstWord));
    transfer.TransferBytes(cursor, &row->mSecondWord, sizeof(row->mSecondWord));
    transfer.TransferBytes(cursor, &row->mTag, sizeof(row->mTag));
}

// Keeps the remaining section words in order after removal.
extern "C" void RemoveDatabaseLinkSectionWord(DatabaseLinkRow* row, unsigned int section, unsigned int index)
{
    if (index >= row->mSections[section].mCount)
        return;

    for (unsigned int position = index; position < row->mSections[section].mCount; ++position) {
        if (position + 1 == row->mSections[section].mCount)
            row->mSections[section].mWords[position] = 0;
        else
            row->mSections[section].mWords[position] = row->mSections[section].mWords[position + 1];
    }
    --row->mSections[section].mCount;
}

// Initializes the link rows and both companion lists before resetting their contents.
DatabaseLinkStore::DatabaseLinkStore()
{
    fn_8059A580(this);
}

// Transfers the three counts before all fixed link and companion records.
void DatabaseLinkStore::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    const DatabaseLinkRow* last = &mRows[29];
    DatabaseLinkRow* row = mRows;
    transfer.TransferBytes(cursor, &mLinkCount, sizeof(mLinkCount));
    transfer.TransferBytes(cursor, &mFirstListCount, sizeof(mFirstListCount));
    transfer.TransferBytes(cursor, &mSecondListCount, sizeof(mSecondListCount));
    do {
        TransferDatabaseLinkRow(row, cursor, transfer);
    } while (++row <= last);
    for (unsigned int i = 0; i < 30; ++i)
        TransferDatabaseLinkCompanionRow(&mFirstList[i], cursor, transfer);
    for (unsigned int i = 0; i < 30; ++i)
        TransferDatabaseLinkCompanionRow(&mSecondList[i], cursor, transfer);
}

// Clamps the selected entry attribute to the width of its stored field.
extern "C" void WriteDatabaseStoredSectionTextField(DatabaseStoredSectionText* row, int field, unsigned int value)
{
    switch (field) {
    case 0: row->mAttributes.mFields.mYearOffset = value > 255 ? 255 : value; break;
    case 1: row->mAttributes.mFields.mField1 = value > 31 ? 31 : value; break;
    case 2: row->mAttributes.mFields.mField2 = value > 7 ? 7 : value; break;
    case 3: row->mAttributes.mFields.mField3 = value > 31 ? 31 : value; break;
    }
}

// Reads the selected primary flag from its stored word.
extern "C" int ReadDatabaseStoredRowPrimaryFlag(const DatabaseStoredRow* row, int field)
{
    switch (field) {
    case 0: return (row->mPrimaryWord54 >> 31) & 1;
    case 1: return (row->mPrimaryWord54 >> 30) & 1;
    case 2: return (row->mPrimaryWord54 >> 29) & 1;
    case 3: return (row->mPrimaryWord54 >> 28) & 1;
    case 4: return (row->mPrimaryWord54 >> 27) & 1;
    case 5: return (row->mPrimaryWord54 >> 26) & 1;
    case 6: return (row->mPrimaryWord54 >> 25) & 1;
    case 7: return (row->mPrimaryWord54 >> 24) & 1;
    case 8: return (row->mPrimaryWord54 >> 23) & 1;
    case 9: return (row->mPrimaryWord54 >> 22) & 1;
    case 10: return (row->mPrimaryWord54 >> 21) & 1;
    case 11: return (row->mPrimaryWord54 >> 20) & 1;
    case 12: return (row->mPrimaryWord54 >> 19) & 1;
    case 13: return (row->mPrimaryWord54 >> 18) & 1;
    case 14: return (row->mPrimaryWord54 >> 17) & 1;
    case 15: return (row->mPrimaryWord54 >> 16) & 1;
    case 16: return (row->mPrimaryWord54 >> 15) & 1;
    case 17: return (row->mPrimaryWord54 >> 14) & 1;
    case 18: return (row->mPrimaryWord54 >> 13) & 1;
    case 19: return (row->mPrimaryWord54 >> 12) & 1;
    case 20: return (row->mPrimaryWord54 >> 11) & 1;
    case 21: return (row->mPrimaryWord54 >> 10) & 1;
    case 22: return (row->mPrimaryWord54 >> 9) & 1;
    case 23: return (row->mPrimaryWord54 >> 8) & 1;
    case 24: return (row->mPrimaryWord54 >> 7) & 1;
    case 25: return (row->mPrimaryWord54 >> 6) & 1;
    case 26: return (row->mPrimaryWord54 >> 5) & 1;
    case 27: return (row->mPrimaryWord54 >> 4) & 1;
    case 28: return (row->mPrimaryWord54 >> 3) & 1;
    case 29: return (row->mPrimaryWord54 >> 2) & 1;
    case 30: return (row->mPrimaryWord54 >> 1) & 1;
    case 31: return row->mPrimaryWord54 & 1;
    case 32: return (row->mPrimaryWord58 >> 31) & 1;
    case 33: return (row->mPrimaryWord58 >> 30) & 1;
    case 34: return (row->mPrimaryWord58 >> 29) & 1;
    case 35: return (row->mPrimaryWord58 >> 28) & 1;
    case 36: return (row->mPrimaryWord58 >> 27) & 1;
    case 37: return (row->mPrimaryWord58 >> 26) & 1;
    case 38: return (row->mPrimaryWord58 >> 25) & 1;
    case 39: return (row->mPrimaryWord58 >> 24) & 1;
    case 40: return (row->mPrimaryWord58 >> 23) & 1;
    case 41: return (row->mPrimaryWord58 >> 22) & 1;
    case 42: return (row->mPrimaryWord58 >> 21) & 1;
    case 43: return (row->mPrimaryWord58 >> 20) & 1;
    case 44: return (row->mPrimaryWord58 >> 19) & 1;
    case 45: return (row->mPrimaryWord58 >> 18) & 1;
    case 46: return (row->mPrimaryWord58 >> 17) & 1;
    case 47: return (row->mPrimaryWord58 >> 16) & 1;
    case 48: return (row->mPrimaryWord58 >> 15) & 1;
    case 49: return (row->mPrimaryWord58 >> 14) & 1;
    case 50: return (row->mPrimaryWord58 >> 13) & 1;
    case 51: return (row->mPrimaryWord58 >> 12) & 1;
    case 52: return (row->mPrimaryWord58 >> 11) & 1;
    case 53: return (row->mPrimaryWord58 >> 10) & 1;
    case 54: return (row->mPrimaryWord58 >> 9) & 1;
    case 55: return (row->mPrimaryWord58 >> 8) & 1;
    case 56: return (row->mPrimaryWord58 >> 7) & 1;
    case 57: return (row->mPrimaryWord58 >> 6) & 1;
    case 58: return (row->mPrimaryWord58 >> 5) & 1;
    case 59: return (row->mPrimaryWord58 >> 4) & 1;
    case 60: return (row->mPrimaryWord58 >> 3) & 1;
    case 61: return (row->mPrimaryWord58 >> 2) & 1;
    case 62: return (row->mPrimaryWord58 >> 1) & 1;
    case 63: return row->mPrimaryWord58 & 1;
    case 64: return (row->mPrimaryWord5C >> 31) & 1;
    case 65: return (row->mPrimaryWord5C >> 30) & 1;
    case 66: return (row->mPrimaryWord5C >> 29) & 1;
    case 67: return (row->mPrimaryWord5C >> 28) & 1;
    case 68: return (row->mPrimaryWord5C >> 27) & 1;
    case 69: return (row->mPrimaryWord5C >> 26) & 1;
    case 70: return (row->mPrimaryWord5C >> 25) & 1;
    case 71: return (row->mPrimaryWord5C >> 24) & 1;
    case 72: return (row->mPrimaryWord5C >> 23) & 1;
    case 73: return (row->mPrimaryWord5C >> 22) & 1;
    case 74: return (row->mPrimaryWord5C >> 21) & 1;
    case 75: return (row->mPrimaryWord5C >> 20) & 1;
    case 76: return (row->mPrimaryWord5C >> 19) & 1;
    case 77: return (row->mPrimaryWord5C >> 18) & 1;
    case 78: return (row->mPrimaryWord5C >> 17) & 1;
    case 79: return (row->mPrimaryWord5C >> 16) & 1;
    case 80: return (row->mPrimaryWord5C >> 15) & 1;
    case 81: return (row->mPrimaryWord5C >> 14) & 1;
    case 82: return (row->mPrimaryWord5C >> 13) & 1;
    case 83: return (row->mPrimaryWord5C >> 12) & 1;
    case 84: return (row->mPrimaryWord5C >> 11) & 1;
    case 85: return (row->mPrimaryWord5C >> 10) & 1;
    case 86: return (row->mPrimaryWord5C >> 9) & 1;
    case 87: return (row->mPrimaryWord5C >> 8) & 1;
    case 88: return (row->mPrimaryWord5C >> 7) & 1;
    case 89: return (row->mPrimaryWord5C >> 6) & 1;
    case 90: return (row->mPrimaryWord5C >> 5) & 1;
    case 91: return (row->mPrimaryWord5C >> 4) & 1;
    case 92: return (row->mPrimaryWord5C >> 3) & 1;
    case 93: return (row->mPrimaryWord5C >> 2) & 1;
    case 94: return (row->mPrimaryWord5C >> 1) & 1;
    case 95: return row->mPrimaryWord5C & 1;
    case 96: return (row->mStatusFlags >> 31) & 1;
    case 97: return (row->mStatusFlags >> 30) & 1;
    case 98: return (row->mStatusFlags >> 29) & 1;
    case 99: return (row->mStatusFlags >> 28) & 1;
    case 100: return (row->mStatusFlags >> 27) & 1;
    case 101: return (row->mStatusFlags >> 26) & 1;
    case 102: return (row->mStatusFlags >> 25) & 1;
    case 103: return (row->mStatusFlags >> 24) & 1;
    case 104: return (row->mStatusFlags >> 23) & 1;
    case 105: return (row->mStatusFlags >> 22) & 1;
    case 106: return (row->mStatusFlags >> 21) & 1;
    case 107: return (row->mStatusFlags >> 20) & 1;
    case 108: return (row->mStatusFlags >> 19) & 1;
    case 109: return (row->mStatusFlags >> 18) & 1;
    case 110: return (row->mStatusFlags >> 17) & 1;
    case 111: return (row->mStatusFlags >> 16) & 1;
    case 112: return (row->mStatusFlags >> 15) & 1;
    case 113: return (row->mStatusFlags >> 14) & 1;
    case 114: return (row->mStatusFlags >> 13) & 1;
    case 115: return (row->mStatusFlags >> 12) & 1;
    case 116: return (row->mStatusFlags >> 11) & 1;
    case 117: return (row->mStatusFlags >> 10) & 1;
    case 118: return (row->mStatusFlags >> 9) & 1;
    default: return 0;
    }
}

// Reads the selected extended flag from its stored word.
extern "C" int ReadDatabaseStoredRowExtendedFlag(const DatabaseStoredRow* row, int field)
{
    switch (field) {
    case 0: return (row->mSecondaryFlags >> 24) & 1;
    case 1: return (row->mSecondaryFlags >> 23) & 1;
    case 2: return (row->mSecondaryFlags >> 22) & 1;
    case 3: return (row->mSecondaryFlags >> 21) & 1;
    case 4: return (row->mSecondaryFlags >> 20) & 1;
    case 5: return (row->mSecondaryFlags >> 19) & 1;
    case 6: return (row->mSecondaryFlags >> 18) & 1;
    case 7: return (row->mSecondaryFlags >> 17) & 1;
    case 8: return (row->mSecondaryFlags >> 16) & 1;
    case 9: return (row->mSecondaryFlags >> 15) & 1;
    case 10: return (row->mSecondaryFlags >> 14) & 1;
    case 11: return (row->mSecondaryFlags >> 13) & 1;
    case 12: return (row->mSecondaryFlags >> 12) & 1;
    case 13: return (row->mSecondaryFlags >> 11) & 1;
    case 14: return (row->mSecondaryFlags >> 10) & 1;
    case 15: return (row->mSecondaryFlags >> 9) & 1;
    case 16: return (row->mSecondaryFlags >> 8) & 1;
    case 17: return (row->mSecondaryFlags >> 7) & 1;
    case 18: return (row->mSecondaryFlags >> 6) & 1;
    case 19: return (row->mSecondaryFlags >> 5) & 1;
    case 20: return (row->mSecondaryFlags >> 4) & 1;
    case 21: return (row->mSecondaryFlags >> 3) & 1;
    case 22: return (row->mSecondaryFlags >> 2) & 1;
    case 23: return (row->mSecondaryFlags >> 1) & 1;
    case 24: return row->mSecondaryFlags & 1;
    case 25: return (row->mExtendedFlags >> 31) & 1;
    case 26: return (row->mExtendedFlags >> 30) & 1;
    case 27: return (row->mExtendedFlags >> 29) & 1;
    case 28: return (row->mExtendedFlags >> 28) & 1;
    case 29: return (row->mExtendedFlags >> 27) & 1;
    case 30: return (row->mExtendedFlags >> 26) & 1;
    case 31: return (row->mExtendedFlags >> 25) & 1;
    case 32: return (row->mExtendedFlags >> 24) & 1;
    case 33: return (row->mExtendedFlags >> 23) & 1;
    case 34: return (row->mExtendedFlags >> 22) & 1;
    case 35: return (row->mExtendedFlags >> 21) & 1;
    case 36: return (row->mExtendedFlags >> 20) & 1;
    case 37: return (row->mExtendedFlags >> 19) & 1;
    case 38: return (row->mExtendedFlags >> 18) & 1;
    case 39: return (row->mExtendedFlags >> 17) & 1;
    case 40: return (row->mExtendedFlags >> 16) & 1;
    case 41: return (row->mExtendedFlags >> 15) & 1;
    case 42: return (row->mExtendedFlags >> 14) & 1;
    case 43: return (row->mExtendedFlags >> 13) & 1;
    case 44: return (row->mExtendedFlags >> 12) & 1;
    case 45: return (row->mExtendedFlags >> 11) & 1;
    case 46: return (row->mExtendedFlags >> 10) & 1;
    case 47: return (row->mExtendedFlags >> 9) & 1;
    case 48: return (row->mExtendedFlags >> 8) & 1;
    case 49: return (row->mExtendedFlags >> 7) & 1;
    case 50: return (row->mExtendedFlags >> 6) & 1;
    case 51: return (row->mExtendedFlags >> 5) & 1;
    case 52: return (row->mExtendedFlags >> 4) & 1;
    case 53: return (row->mExtendedFlags >> 3) & 1;
    case 54: return (row->mExtendedFlags >> 2) & 1;
    case 55: return (row->mExtendedFlags >> 1) & 1;
    case 56: return row->mExtendedFlags & 1;
    case 57: return (row->mTailFlags >> 31) & 1;
    case 58: return (row->mTailFlags >> 30) & 1;
    case 59: return (row->mTailFlags >> 29) & 1;
    case 60: return (row->mTailFlags >> 28) & 1;
    case 61: return (row->mTailFlags >> 27) & 1;
    case 62: return (row->mTailFlags >> 26) & 1;
    default: return 0;
    }
}

// Clears the three tail words without touching the following field.
extern "C" void IndexedRowClearTailWords(DatabaseIndexedRow* row)
{
    MEM_clear(row->mTailWords, sizeof(row->mTailWords));
}

// Returns the first matching backing word's index, or minus one on a miss.
extern "C" int IndexedRowFindBackingWord(const DatabaseIndexedRow* row, unsigned int word)
{
    int result = -1;
    for (unsigned int index = 0; index < row->mWordCount; ++index) {
        const unsigned int* wordAtIndex = &row->mWords[index];
        if (word == *wordAtIndex) {
            result = index;
            break;
        }
    }
    return result;
}

// Stores a word in the first vacant tail position.
extern "C" int IndexedRowAppendTailWord(DatabaseIndexedRow* row, unsigned int word)
{
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == 0) {
            row->mTailWords[index] = word;
            return 1;
        }
    }
    return 0;
}

// Removes the first matching tail word and closes the gap.
extern "C" void IndexedRowRemoveTailWord(DatabaseIndexedRow* row, unsigned int word)
{
    int found = 0;
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == word)
            found = 1;
        if (found) {
            if (index == 2)
                row->mTailWords[index] = 0;
            else
                row->mTailWords[index] = row->mTailWords[index + 1];
        }
    }
}

// Counts occupied tail positions from the front.
extern "C" unsigned int IndexedRowCountTailWords(const DatabaseIndexedRow* row)
{
    unsigned int count = 0;
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == 0)
            break;
        ++count;
    }
    return count;
}

// Checks all three tail positions for the requested word.
extern "C" int IndexedRowHasTailWord(const DatabaseIndexedRow* row, unsigned int word)
{
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == word)
            return 1;
    }
    return 0;
}

// Stores both words in the first vacant pair of the selected group.
extern "C" int IndexedRowAppendPair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord, unsigned int secondWord)
{
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == 0) {
            row->mPairs[group][index].mFirst = firstWord;
            row->mPairs[group][index].mSecond = secondWord;
            return 1;
        }
    }
    return 0;
}

// Removes the first pair whose first word matches and closes the gap.
extern "C" void IndexedRowRemovePair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord)
{
    int found = 0;
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == firstWord)
            found = 1;
        if (found) {
            if (index == 1) {
                row->mPairs[group][index].mFirst = 0;
                row->mPairs[group][index].mSecond = 0;
            } else {
                row->mPairs[group][index].mFirst = row->mPairs[group][index + 1].mFirst;
                row->mPairs[group][index].mSecond = row->mPairs[group][index + 1].mSecond;
            }
        }
    }
}

// Counts occupied pairs from the front of the selected group.
extern "C" unsigned int IndexedRowCountPairs(const DatabaseIndexedRow* row, unsigned int group)
{
    unsigned int count = 0;
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == 0)
            break;
        ++count;
    }
    return count;
}

// Counts slots that hold a backing word index in the five-byte sequence.
extern "C" unsigned int DatabaseIndexedRowCountSequenceWords(const DatabaseIndexedRow* row)
{
    unsigned int count = 0;
    for (unsigned int position = 0; position < 5; ++position) {
        if (row->mSequence.mIndexes[position] != 0xFF)
            ++count;
    }
    return count;
}

// Reads a sequence slot, including the unused-slot marker.
extern "C" unsigned int DatabaseIndexedRowGetSequenceIndex(const DatabaseIndexedRow* row, unsigned int position)
{
    return row->mSequence.mIndexes[position];
}

// Returns the sequence cursor to the first slot.
extern "C" void DatabaseIndexedRowResetSequenceCursor(DatabaseIndexedRow* row)
{
    row->mSequence.mPosition = 0;
}

// Returns the signed scan bound for the first packed list.
extern "C" int CountDatabaseIndexedRowFirstListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[0].mCount;
}

// Returns the signed scan bound for the second packed list.
extern "C" int CountDatabaseIndexedRowSecondListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[1].mCount;
}

// Returns the signed scan bound for the third packed list.
extern "C" int CountDatabaseIndexedRowThirdListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[2].mCount;
}

// Returns the signed scan bound for the fourth packed list.
extern "C" int CountDatabaseIndexedRowFourthListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[3].mCount;
}

// Stores a backing-word index in the selected section position.
extern "C" void SetDatabaseIndexedRowSectionIndex(DatabaseIndexedRow* row, unsigned int section,
                                                  unsigned int position, unsigned char index)
{
    row->mSections[section].mIndexes[position] = index;
}

// Clears the tag and both sections.
extern "C" void ClearDatabaseLinkRow(DatabaseLinkRow* row)
{
    row->mTag = 0;
    MEM_clear(row->mSections, sizeof(row->mSections));
}

// Appends a section word when a slot is available.
extern "C" void AppendDatabaseLinkSectionWord(DatabaseLinkRow* row, unsigned int section,
                                              unsigned int word)
{
    if (row->mSections[section].mCount < 3) {
        row->mSections[section].mWords[row->mSections[section].mCount] = word;
        ++row->mSections[section].mCount;
    }
}

// Counts the words in the selected section.
extern "C" unsigned int CountDatabaseLinkSectionWords(const DatabaseLinkRow* row, unsigned int section)
{
    return row->mSections[section].mCount;
}

// An absent word returns zero.
extern "C" unsigned int GetDatabaseLinkSectionWord(const DatabaseLinkRow* row, unsigned int section,
                                                    unsigned int index)
{
    unsigned int word = 0;
    if (index < row->mSections[section].mCount)
        word = row->mSections[section].mWords[index];
    return word;
}

// Returns the key associated with the selected section.
extern "C" unsigned int GetDatabaseLinkSectionKey(const DatabaseLinkRow* row, int section)
{
    unsigned int key = 0;
    if (section < 2)
        key = row->mSections[section].mKey;
    return key;
}

// Transfers the section data before the tag.
extern "C" void TransferDatabaseLinkRow(DatabaseLinkRow* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    for (unsigned int section = 0; section < 2; ++section)
        transfer.TransferBytes(cursor, &row->mSections[section], sizeof(row->mSections[section]));
    transfer.TransferBytes(cursor, &row->mTag, sizeof(row->mTag));
}

// An absent row has no section words.
extern "C" unsigned int CountDatabaseLinkRowSectionWords(const DatabaseLinkStore* store, unsigned int row,
                                                         unsigned int section)
{
    unsigned int count = 0;
    if (row < store->mLinkCount)
        count = CountDatabaseLinkSectionWords(&store->mRows[row], section);
    return count;
}

// An absent row or section word returns zero.
extern "C" unsigned int GetDatabaseLinkRowSectionWord(const DatabaseLinkStore* store, unsigned int row,
                                                       unsigned int section, unsigned int index)
{
    unsigned int word = 0;
    if (row < store->mLinkCount)
        word = GetDatabaseLinkSectionWord(&store->mRows[row], section, index);
    return word;
}

// An absent row returns a zero tag.
extern "C" unsigned int GetDatabaseLinkRowTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mLinkCount)
        tag = store->mRows[row].mTag;
    return tag;
}

// Leaves all three caller outputs intact when the row is absent.
extern "C" void ReadDatabaseLinkRowKeysAndTag(const DatabaseLinkStore* store, unsigned int row,
                                              unsigned int* firstWord, unsigned int* secondWord, unsigned short* tag)
{
    if (row < store->mLinkCount) {
        *firstWord = GetDatabaseLinkSectionKey(&store->mRows[row], 0);
        *secondWord = GetDatabaseLinkSectionKey(&store->mRows[row], 1);
        *tag = store->mRows[row].mTag;
    }
}

// Reads a word from the fixed row grid.
extern "C" unsigned int ReadDatabasePayloadRowWord(const DatabasePayloadStore* store, int,
                                                    unsigned int row, unsigned char field)
{
    return store->GetRowArray()->mWords[row][field];
}

// Writes a word in the fixed row grid.
extern "C" void WriteDatabasePayloadRowWord(DatabasePayloadStore* store, int, unsigned int row,
                                            unsigned char field, unsigned int word)
{
    store->GetRowArray()->mWords[row][field] = word;
}

// Extracts the high flag from the packed status word.
extern "C" unsigned int GetDatabasePayloadHighFlag(const DatabasePayloadStore* store, int)
{
    return store->GetRowArray()->mHighFlag;
}

// Sets the first payload row's high flag while preserving its entry count.
extern "C" void SetDatabasePayloadHighFlag(DatabasePayloadStore* store, int, int enabled)
{
    DatabasePayloadRow* row = store->GetRowArray();
    unsigned int highFlag = 0;
    if (enabled != 0)
        highFlag = 1;
    row->mHighFlag = highFlag;
}

// Counts active entries using the packed status word.
extern "C" unsigned int CountDatabasePayloadEntries(const DatabasePayloadStore* store, int)
{
    return store->GetRowArray()->mEntryCount;
}

// Reads the first entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntryFirstWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFirstWord;
}

// Reads the second entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntrySecondWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mSecondWord;
}

// Reads the signed third entry word.
extern "C" int GetDatabasePayloadEntryThirdWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mThirdWord;
}

// Reads the signed fourth entry word.
extern "C" int GetDatabasePayloadEntryFourthWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFourthWord;
}

// Reads the fifth entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntryFifthWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFifthWord;
}

// Adds an entry only while the packed count leaves a free slot.
extern "C" void AppendDatabasePayloadRowEntry(DatabasePayloadRow* row, unsigned int firstWord, unsigned int secondWord,
                                             int thirdWord, unsigned int fifthWord, int fourthWord)
{
    if (row->mEntryCount < 25) {
        row->mEntries[row->mEntryCount].mFirstWord = firstWord;
        row->mEntries[row->mEntryCount].mSecondWord = secondWord;
        row->mEntries[row->mEntryCount].mThirdWord = thirdWord;
        row->mEntries[row->mEntryCount].mFourthWord = fourthWord;
        row->mEntries[row->mEntryCount].mFifthWord = fifthWord;
        ++row->mEntryCount;
    }
}

// Clears the active count and initializes the entry list's default words.
extern "C" void ResetDatabasePayloadRowEntries(DatabasePayloadRow* row)
{
    row->mEntryCount = 0;
    for (unsigned int entry = 0; entry < 25; ++entry) {
        row->mEntries[entry].mFirstWord = 0;
        row->mEntries[entry].mSecondWord = 13;
        row->mEntries[entry].mThirdWord = 0;
        row->mEntries[row->mEntryCount].mFourthWord = 0;
    }
}

// Resets the entry list at the backing row.
extern "C" void ResetDatabasePayloadEntries(DatabasePayloadStore* store, int)
{
    ResetDatabasePayloadRowEntries(store->GetRowArray());
}

// Appends the supplied five words through the bounded row operation.
extern "C" void AppendDatabasePayloadEntry(DatabasePayloadStore* store, int, unsigned int firstWord,
                                            unsigned int secondWord, int thirdWord, unsigned int fifthWord,
                                            int fourthWord)
{
    AppendDatabasePayloadRowEntry(store->GetRowArray(), firstWord, secondWord, thirdWord, fifthWord, fourthWord);
}


extern "C" void fn_8052E504(DatabasePayloadRow* row);

// Starts with an empty word grid and no active entries.
DatabasePayloadRow::DatabasePayloadRow()
    : mHighFlag(0), mEntryCount(0)
{
    fn_8052E504(this);
    ResetDatabasePayloadRowEntries(this);
}

// Allocates the requested capacity and clears its contents through the row API.
DatabasePayloadStore::DatabasePayloadStore(unsigned int capacity)
    : mCapacity(capacity), mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabasePayloadRow[capacity];
    ClearRows();
}

// Releases the array owned by this store.
DatabasePayloadStore::~DatabasePayloadStore()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears all allocated rows while retaining the storage.
void DatabasePayloadStore::ClearRows()
{
    for (unsigned int row = 0; row < mCapacity; ++row)
        ClearRow(row);
}

// Clears both parts of an allocated payload row.
void DatabasePayloadStore::ClearRow(unsigned int row)
{
    if (row < mCapacity) {
        fn_8052E504(&mRows[row]);
        ResetDatabasePayloadRowEntries(&mRows[row]);
    }
}

// Transfers the whole allocated row array through the byte cursor.
void DatabasePayloadStore::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, mRows, mCapacity * sizeof(*mRows));
}

// Computes the checksum over the store's fixed-size control object.
unsigned int DatabaseIndexedRowStore::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// A missing key leaves the original negative index intact.
int DatabaseIndexedRowStore::FindRowIndex(unsigned int key) const
{
    int second = -1;
    int first = -1;
    mLookup->FindValues(first, second, key);
    return first;
}

extern "C" void fn_8053A1D0(DatabaseIndexedRow* row, char*& cursor, DatabaseBufferTransfer& transfer);

// Backing storage belongs to the store; the row itself has no separate release.
DatabaseIndexedRow::~DatabaseIndexedRow()
{
}

// Transfers sections and backing storage before the tail words and pair groups.
void DatabaseIndexedRow::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, mSections, sizeof(mSections));
    fn_8053A1D0(this, cursor, transfer);
    unsigned int index;
    for (index = 0; index < 3; ++index)
        transfer.TransferBytes(cursor, &mTailWords[index], sizeof(mTailWords[index]));
    for (index = 0; index < 2; ++index) {
        transfer.TransferBytes(cursor, &mPairs[0][index], sizeof(mPairs[0][index]));
        transfer.TransferBytes(cursor, &mPairs[1][index], sizeof(mPairs[1][index]));
    }
}

// Releases the owned rows in array destruction order.
DatabaseIndexedRowStore::~DatabaseIndexedRowStore()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Transfers the live count and visits every allocated row with the same cursor.
void DatabaseIndexedRowStore::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mCount, sizeof(mCount));
    for (unsigned int row = 0; row < mCapacity; ++row)
        mRows[row].Transfer(cursor, transfer);
}

// Clears the live rows and lookup while retaining their allocated capacity.
void DatabaseIndexedRowStore::ResetStorage()
{
    mLookup->ResetCount();
    mCount = 0;
    for (unsigned int row = 0; row < mCapacity; ++row)
        ResetDatabaseIndexedRow(mRows + row, 0);
}

// Reuses a mapped row or records the key for a newly occupied slot.
DatabaseIndexedRow* DatabaseIndexedRowStore::GetOrInsertRow(unsigned int key)
{
    int first = -1;
    int second = -1;
    DatabaseIndexedRow* row;
    if (mLookup->FindValues(first, second, key) == 1) {
        row = mRows + first;
    } else {
        mLookup->SetEntry(mCount, mCount, key);
        row = mRows + mCount;
        ++mCount;
    }
    return row;
}

// Resets one existing row, optionally preserving its pair groups.
extern "C" void ResetDatabaseIndexedRowAt(DatabaseIndexedRowStore* rows, int index, int keepPairs)
{
    ResetDatabaseIndexedRow(rows->mRows + index, keepPairs);
}

// Retains a list's byte storage and capacity while removing its active indexes.
static inline void ClearDatabaseIndexedWordList(DatabaseIndexedWordList& list)
{
    MEM_clear(list.mIndexes, list.mCapacity);
    list.mUnknown0C = 0;
    list.mCount = 0;
}

// Restores empty section and sequence slots, leaving pair groups when requested.
extern "C" void ResetDatabaseIndexedRow(DatabaseIndexedRow* row, int keepPairs)
{
    for (unsigned int section = 0; section < 4; ++section) {
        for (unsigned int index = 0; index < 10; ++index)
            row->mSections[section].mIndexes[index] = 0xFF;
        for (unsigned int index = 0; index < 9; ++index)
            row->mSections[section].mMappings[index] = 10;
    }

    DatabaseIndexedSequence& sequence = row->mSequence;
    for (unsigned int index = 0; index < 5; ++index) {
        if (index >= sequence.mCount)
            sequence.mCount = index + 1;
        sequence.mIndexes[index] = 0xFF;
    }
    sequence.mPosition = 0;

    ClearDatabaseIndexedWordList(row->mLists[0]);
    ClearDatabaseIndexedWordList(row->mLists[1]);
    ClearDatabaseIndexedWordList(row->mLists[2]);
    ClearDatabaseIndexedWordList(row->mLists[3]);

    MEM_clear(row->mWords, row->mWordCapacity * sizeof(*row->mWords));
    row->mUnknown00C = 0;
    row->mWordCount = 0;
    IndexedRowClearTailWords(row);
    if (keepPairs == 0)
        ClearDatabaseIndexedRowPairs(row);
}

// Clears both entries in one pair group.
extern "C" void ClearDatabaseIndexedRowPairGroup(DatabaseIndexedRow* row, unsigned int group)
{
    MEM_clear(row->mPairs[group], sizeof(row->mPairs[group]));
}

// Discards both pair groups without resetting the rest of the row.
extern "C" void ClearDatabaseIndexedRowPairs(DatabaseIndexedRow* row)
{
    ClearDatabaseIndexedRowPairGroup(row, 0);
    ClearDatabaseIndexedRowPairGroup(row, 1);
}

// An empty sequence slot has no backing word.
extern "C" unsigned int ReadDatabaseIndexedRowSequenceWord(const DatabaseIndexedRow* row, unsigned int position)
{
    unsigned int index = DatabaseIndexedRowGetSequenceIndex(row, position);
    if (index == 0xFF)
        return 0;
    const unsigned int* word = row->mWords + index;
    return *word;
}

// When the cursor lies in the active range, resolves it to a backing word.
extern "C" unsigned int ReadDatabaseIndexedRowCurrentWord(const DatabaseIndexedRow* row)
{
    const DatabaseIndexedSequence& sequence = row->mSequence;
    unsigned int position = sequence.mPosition;
    if (sequence.mCount > position) {
        unsigned int index = sequence.mIndexes[position];
        if (index != 0xFF) {
            const unsigned int* word = row->mWords + index;
            return *word;
        }
    }
    return 0;
}

// Moves the cursor to the first matching word, leaving it alone on a miss.
extern "C" void SelectDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word)
{
    for (int position = 0; position < static_cast<int>(DatabaseIndexedRowCountSequenceWords(row)); ++position) {
        if (ReadDatabaseIndexedRowSequenceWord(row, position) == word) {
            row->mSequence.mPosition = position;
            return;
        }
    }
}

// Reuses the first empty slot, extending the active range when necessary.
extern "C" void AppendDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word)
{
    unsigned char index = IndexedRowFindBackingWord(row, word);
    DatabaseIndexedSequence& sequence = row->mSequence;
    for (unsigned int position = 0; position < 5; ++position) {
        if (row->mSequence.mIndexes[position] == 0xFF) {
            if (position >= sequence.mCount)
                sequence.mCount = position + 1;
            row->mSequence.mIndexes[position] = index;
            return;
        }
    }
}

// Zero clears the selected slot, which still determines the active range.
extern "C" void SetDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word, unsigned int position)
{
    unsigned char index = word ? IndexedRowFindBackingWord(row, word) : 0xFF;
    DatabaseIndexedSequence& sequence = row->mSequence;
    if (position >= sequence.mCount)
        sequence.mCount = position + 1;
    sequence.mIndexes[position] = index;
}

// Wraps the cursor within the active sequence.
extern "C" void AdvanceDatabaseIndexedRowSequence(DatabaseIndexedRow* row)
{
    DatabaseIndexedSequence& sequence = row->mSequence;
    sequence.mPosition = (sequence.mPosition + 1) % sequence.mCount;
}

// Returns the byte-sized backing index or the empty-slot marker.
extern "C" unsigned int FindDatabaseIndexedRowByteIndex(const DatabaseIndexedRow* row, unsigned int word)
{
    unsigned char count = row->mWordCount;
    for (unsigned char index = 0; index < count; ++index) {
        if (row->mWords[index] == word)
            return index;
    }
    return 0xFF;
}

// Finds the first position whose index selects the requested backing word.
extern "C" int FindDatabaseIndexedRowSequenceWord(const DatabaseIndexedRow* row, unsigned int word)
{
    unsigned int index = FindDatabaseIndexedRowByteIndex(row, word);
    if (index == 0xFF)
        return -1;

    const DatabaseIndexedSequence& sequence = row->mSequence;
    for (unsigned int position = 0; position < sequence.mCount; ++position) {
        if (sequence.mIndexes[position] == index)
            return position;
    }
    return -1;
}

// Starts with an empty tag and two cleared sections.
DatabaseLinkRow::DatabaseLinkRow()
{
    ClearDatabaseLinkRow(this);
}

// Replaces both section keys along with the row tag.
extern "C" void WriteDatabaseLinkRowKeysAndTag(DatabaseLinkRow* row, unsigned int firstWord, unsigned int secondWord,
                                               unsigned short tag)
{
    row->mSections[0].mKey = firstWord;
    row->mSections[1].mKey = secondWord;
    row->mTag = tag;
}

// Returns zero when the first-list row is outside its active range.
extern "C" unsigned int GetDatabaseFirstLinkListFirstWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList + row;
        word = entry->mFirstWord;
    }
    return word;
}

// Searches only the occupied first-list entries.
extern "C" int HasDatabaseFirstLinkListFirstWord(const DatabaseLinkStore* store, unsigned int word)
{
    unsigned int row = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList;
        do {
            if (entry->mFirstWord == word)
                return 1;
            ++row;
            ++entry;
        } while (row < store->mFirstListCount);
    }
    return 0;
}

// Returns zero when the second-list row is outside its active range.
extern "C" unsigned int GetDatabaseSecondLinkListFirstWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mSecondListCount) {
        const DatabaseLinkCompanionRow* entry = store->mSecondList + row;
        word = entry->mFirstWord;
    }
    return word;
}

// Reads the second word of a valid first-list row.
extern "C" unsigned int GetDatabaseFirstLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList + row;
        word = entry->mSecondWord;
    }
    return word;
}

// Reads the tag of a valid first-list row.
extern "C" unsigned int GetDatabaseFirstLinkListTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList + row;
        tag = entry->mTag;
    }
    return tag;
}

// Reads the second word of a valid second-list row.
extern "C" unsigned int GetDatabaseSecondLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mSecondListCount) {
        const DatabaseLinkCompanionRow* entry = store->mSecondList + row;
        word = entry->mSecondWord;
    }
    return word;
}

// Reads the tag of a valid second-list row.
extern "C" unsigned int GetDatabaseSecondLinkListTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mSecondListCount) {
        const DatabaseLinkCompanionRow* entry = store->mSecondList + row;
        tag = entry->mTag;
    }
    return tag;
}

extern const char lbl_805FE19C[];

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable1Index::DatabaseTable1Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable1Index::~DatabaseTable1Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable1StorageIndex::DatabaseTable1StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable1StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable1StorageIndex::~DatabaseTable1StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable2Index::DatabaseTable2Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable2Index::~DatabaseTable2Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable2StorageIndex::DatabaseTable2StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable2StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable2StorageIndex::~DatabaseTable2StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable3Index::DatabaseTable3Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable3Index::~DatabaseTable3Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable3StorageIndex::DatabaseTable3StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable3StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable3StorageIndex::~DatabaseTable3StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable4Index::DatabaseTable4Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable4Index::~DatabaseTable4Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable4StorageIndex::DatabaseTable4StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable4StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable4StorageIndex::~DatabaseTable4StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable1Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 100;
        break;
    case 14:
        bound = 100;
        break;
    case 15:
        bound = 100;
        break;
    case 16:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable1Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    case 14:
        bound = 0;
        break;
    case 15:
        bound = 0;
        break;
    case 16:
        bound = 0;
        break;
    }
    return bound;
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable2Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 100;
        break;
    case 14:
        bound = 100;
        break;
    case 15:
        bound = 100;
        break;
    case 16:
        bound = 100;
        break;
    case 17:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable2Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    case 14:
        bound = 0;
        break;
    case 15:
        bound = 0;
        break;
    case 16:
        bound = 0;
        break;
    case 17:
        bound = 0;
        break;
    }
    return bound;
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable3Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 100;
        break;
    case 11:
        bound = 100;
        break;
    case 12:
        bound = 100;
        break;
    case 13:
        bound = 100;
        break;
    case 14:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable3Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    case 14:
        bound = 0;
        break;
    }
    return bound;
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable4Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 100;
        break;
    case 11:
        bound = 100;
        break;
    case 12:
        bound = 100;
        break;
    case 13:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable4Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    }
    return bound;
}

// Projects the packed date in the first column to its calendar year.
float DatabaseTable1Index::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable1Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.day;
}

// Projects the packed date in the first column to its calendar year.
float DatabaseTable2Index::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable2Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.day;
}

// Projects the packed date in the first column to its calendar year.
float DatabaseTable3Index::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable3Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.day;
}

// Projects the packed date in the first column to its calendar year.
float DatabaseTable4Index::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable4Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.day;
}

// Skips the field and its following spaces when the separator is found.
void SkipDatabaseTextField(const char** text)
{
    FindTokenSeparator(text, 64, ' ');
    while (**text == ' ')
        ++*text;
}

// Leaves the cursor past the current row and its optional newline.
void SkipDatabaseTextRow(const char** text)
{
    unsigned int span = 64;
    SkipTextLine(text, &span);
    if (**text == '\n')
        ++*text;
}

// Scales three signed parts to a fixed total, with the last part taking the rounding remainder.
void ScaleDatabaseParts(int* first, int* second, int* third, int total)
{
    int sum = *first + *second + *third;
    *first = total * *first / sum;
    *second = total * *second / sum;
    *third = total - (*first + *second);
}

// Looks up a backing word through the first list of byte indexes.
extern "C" unsigned int ReadDatabaseIndexedRowFirstListWord(const DatabaseIndexedRow* row, unsigned char position)
{
    const unsigned char* index = position + row->mLists[0].mIndexes;
    const unsigned int* value = *index + row->mWords;
    return *value;
}

// Looks up a backing word through the second list of byte indexes.
extern "C" unsigned int ReadDatabaseIndexedRowSecondListWord(const DatabaseIndexedRow* row, unsigned char position)
{
    const unsigned char* index = position + row->mLists[1].mIndexes;
    const unsigned int* value = *index + row->mWords;
    return *value;
}

// Looks up a backing word through the third list of byte indexes.
extern "C" unsigned int ReadDatabaseIndexedRowThirdListWord(const DatabaseIndexedRow* row, unsigned char position)
{
    const unsigned char* index = position + row->mLists[2].mIndexes;
    const unsigned int* value = *index + row->mWords;
    return *value;
}

// Looks up a backing word through the fourth list of byte indexes.
extern "C" unsigned int ReadDatabaseIndexedRowFourthListWord(const DatabaseIndexedRow* row, unsigned char position)
{
    const unsigned char* index = position + row->mLists[3].mIndexes;
    const unsigned int* value = *index + row->mWords;
    return *value;
}

// Releases the owned record and saved-count arrays.
DatabaseWeightSet::~DatabaseWeightSet()
{
    mContext = 0;
    if (mRecords) {
        delete[] mRecords;
        mRecords = 0;
    }
    if (mSavedValues) {
        delete[] mSavedValues;
        mSavedValues = 0;
    }
}

// Resets the row history and the saved weight counts together.
void DatabaseWeightedRowStore::ResetIndex()
{
    ResetRows();
    ClearSavedValues();
}

// Restores the empty rows and marks the row history empty.
void DatabaseWeightedRowStore::ResetRows()
{
    for (int row = 0; row < 82; ++row) {
        mRows[row].mSortKey = -1;
        mRows[row].mDerivedIndex = 1;
        mRows[row].mAppliedCount = 0;
        mRows[row].mWeightIndex = 16;
    }
    mLastIndex = -1;
}

// Transfers the weighted set, its stored rows, and the last occupied index.
void DatabaseWeightedRowStore::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    DatabaseWeightSet::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, sizeof(mRows));
    transfer.TransferBytes(cursor, &mLastIndex, sizeof(mLastIndex));
}

// Clears the initialized flag and the cached row key.
void DatabaseWeightCollection::ResetState()
{
    mStoredKey = 0;
    mInitialized = 0;
}

// Latches exhaustion once none of the six selections has another index.
void DatabaseWeightCollection::CheckSelectionsExhausted()
{
    if (!mSelectionsExhausted) {
        for (int index = 0; index < 6; ++index) {
            if (GetWeightSelection(index)->GetNextIndex() != -1)
                return;
        }
        mSelectionsExhausted = 1;
    }
}

// Saves the row key associated with the current weighted collection.
void DatabaseWeightCollection::SetStoredKey(int key)
{
    mStoredKey = key;
}

// Rounds a value relative to its origin to the nearest tenth-step index.
int DatabaseQuantizedValues::Quantize(float value, float origin)
{
    float offset = (value - origin) * 10.0f;
    return static_cast<int>(static_cast<float>(floor(offset + 0.5f)));
}

// Restores the distance in tenths from the supplied origin.
float DatabaseQuantizedValues::Expand(int index, float origin)
{
    return origin + index * 0.1f;
}

// Transfers the packed words in their original order.
void DatabaseQuantizedValues::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, mPackedRows, sizeof(mPackedRows));
}

// Transfers each packed value in bank order through the same cursor.
void DatabaseQuantizedValueBank::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    DatabaseQuantizedValues* value = mValues;
    DatabaseQuantizedValues* last = &mValues[24];
    do {
        value->Transfer(cursor, transfer);
        ++value;
    } while (value <= last);
}
