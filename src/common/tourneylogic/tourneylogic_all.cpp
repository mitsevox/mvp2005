// tourneylogic_all.cpp: the offseason, contracts, trades and owner mode as EA built them, one object. The
// file name is ours, and so is the choice of folder: it is the parent of common/tourneylogic/offseason,
// where EA kept audionames.cpp. That file's code is in here, and so is that of EA's
// common/database/components/datalookup.cpp (docs/filemap.md "The remaining game objects").
#include "common/ai/general/fieldpoints.h"
#include "common/animation/randomgenerator.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseemail.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/mvppoints.h"
#include "common/database/freeagents.h"
#include "common/database/happiness.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/database/trademaker.h"
#include "common/database/tradeteam.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/playersort.h"
#include "common/database/playoffs.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/frontend/feingame.h"
#include "common/deleteandclear.h"
#include "common/delimitedtext.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/spline.h"
#include "common/database/databaseindex.h"
#include "common/database/databasepacking.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databasetuningstorage.h"
#include "common/database/databaserows.h"
#include "common/clamp.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/owneritems.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/synctask.h"
#include "realcore/realstd/ustr.h"
#include "common/database/databasedescriptorops.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/gamelib.h"
#include "common/calendar.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/leagues.h"
#include "common/database/staff.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The larger of two numbers.
inline float Max(float a, float b)
{
    return a > b ? a : b;
}

// The smaller of two numbers.
inline float Min(float a, float b)
{
    return a > b ? b : a;
}

// contract.csv has been read.
extern int gIsContractTableLoaded;
extern ContractTable gContractTable;
extern cRandomGenerator gDatabaseRandom;

void SetSwingRatings(unsigned int player);
void ScaleDatabaseParts(int* first, int* second, int* third, int total);

extern const char lbl_805FE454[];
extern const float lbl_805FE458;
extern const float lbl_805FE45C;

// The zones are zero and the percentages even, until hczone.csv is read.
void HotColdZoneTable::Clear()
{
    for (unsigned int split = 0; split < 2; ++split) {
        for (unsigned int bats = 0; bats < 2; ++bats) {
            for (unsigned int tier = 0; tier < 3; ++tier) {
                for (unsigned int zone = 0; zone < 9; ++zone) {
                    mEntries[split][bats][tier].mZones[zone] = 0;
                    mEntries[split][bats][tier].mFields[0] = 33;
                    mEntries[split][bats][tier].mFields[1] = 34;
                    mEntries[split][bats][tier].mFields[2] = 33;
                    mEntries[split][bats][tier].mHomeRuns = 0;
                    mEntries[split][bats][tier].mHits[0] = 33;
                    mEntries[split][bats][tier].mHits[1] = 33;
                    mEntries[split][bats][tier].mHits[2] = 33;
                }
            }
        }
    }
}

// Each line gives the pitcher's hand, the batter's and an L, M or H rating tier, then nine zones and seven
// percentages.
void HotColdZoneTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
                int split;
                if (hand == 'r' || hand == 'R')
                    split = 1;
                else
                    split = 0;
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int bats = 0;
                if (*cursor != 'r' && *cursor != 'R')
                    bats = 1;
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
                    mEntries[split][bats][tier].mZones[zone] = clamped;
                }
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int left = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int center = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int right = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int homeRuns = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int flyBalls = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int lineDrives = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int groundBalls = atoi(cursor);
                mEntries[split][bats][tier].mFields[0] = left;
                mEntries[split][bats][tier].mFields[1] = center;
                mEntries[split][bats][tier].mFields[2] = right;
                mEntries[split][bats][tier].mHomeRuns = homeRuns;
                mEntries[split][bats][tier].mHits[0] = flyBalls;
                mEntries[split][bats][tier].mHits[1] = lineDrives;
                mEntries[split][bats][tier].mHits[2] = groundBalls;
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

// Reads one of the nine zones, stored as 0, 1 or 2, by the hand of the pitcher and the one of the batter. A
// switch hitter counts as one who bats from the pitcher's own side.
int HotColdZoneTable::GetZone(int split, int bats, int rating, int zone) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mZones[zone];
}

// How many percent of the balls go to left field.
int HotColdZoneTable::GetLeftFieldPercent(int split, int bats, int rating) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mFields[0];
}

// How many go to center field.
int HotColdZoneTable::GetCenterFieldPercent(int split, int bats, int rating) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mFields[1];
}

// How many go to right field.
int HotColdZoneTable::GetRightFieldPercent(int split, int bats, int rating) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mFields[2];
}

// How many percent are home runs.
int HotColdZoneTable::GetHomeRunPercent(int split, int bats, int rating) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mHomeRuns;
}

// How many percent are fly balls.
int HotColdZoneTable::GetFlyBallPercent(int split, int bats, int rating) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mHits[0];
}

// How many are line drives.
int HotColdZoneTable::GetLineDrivePercent(int split, int bats, int rating) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mHits[1];
}

// How many are ground balls.
int HotColdZoneTable::GetGroundBallPercent(int split, int bats, int rating) const
{
    int tier = GetRatingTier(rating);
    if (bats > 1) {
        if (split == 1)
            bats = 0;
        else
            bats = 1;
    }
    return mEntries[split][bats][tier].mHits[2];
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
void EthnicityTable::SetRow(unsigned int index, unsigned int ethnicity, unsigned int skinTone,
                            unsigned int face, float value)
{
    mRows[index].mEthnicity = ethnicity;
    mRows[index].mValue = value;
    mRows[index].mSkinTone = skinTone;
    mRows[index].mFace = face;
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
        mRows[index].mSkinTone = 0;
        mRows[index].mFace = 0;
    }
}

// Each line gives two numbers, the odds and a background matched on its first three letters.
void EthnicityTable::LoadFromText(const char* path)
{
    const char* ethnicities[4] = { "african", "latin", "caucasian", "asian" };
    int length = 0;
    int row = 0;
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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
    char* text = (char*)LoadResource(path, 0x100, 6, &length);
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

// Reads contract.csv, the first time it is needed.
void ContractTable::Load(const char* path)
{
    if (!gIsContractTableLoaded) {
        LoadProgressBuffer();
        gIsContractTableLoaded = 1;
        LoadFromText(path);
        ReleaseProgressBuffer();
    }
}

// Ages below 18 use the first row. The last row allowed is for 62, though the table ends at 45.
static inline unsigned int GetContractRow(int age)
{
    unsigned int row = age > 18 ? age - 18 : 0;
    if (row > 44)
        row = 44;
    return row;
}

// Stores the first of three salaries, in steps. Nothing known reads them.
void ContractTable::SetFirstSalary(int age, int stars, int steps)
{
    mEntries[GetContractRow(age)][stars].mSalaries[0] = steps;
}

// Stores the second one.
void ContractTable::SetSecondSalary(int age, int stars, int steps)
{
    mEntries[GetContractRow(age)][stars].mSalaries[1] = steps;
}

// Stores the third one.
void ContractTable::SetThirdSalary(int age, int stars, int steps)
{
    mEntries[GetContractRow(age)][stars].mSalaries[2] = steps;
}

// Stores how many years a player asks for.
void ContractTable::SetYears(int age, int stars, int years)
{
    mEntries[GetContractRow(age)][stars].mYears = years;
}

// Stores the fewest years a player takes.
void ContractTable::SetFewestYears(int age, int stars, int years)
{
    mEntries[GetContractRow(age)][stars].mFewestYears = years;
}

// Stores the most years a player takes.
void ContractTable::SetMostYears(int age, int stars, int years)
{
    mEntries[GetContractRow(age)][stars].mMostYears = years;
}

// How many years a player asks for.
int ContractTable::GetYears(int age, int stars) const
{
    return mEntries[GetContractRow(age)][stars].mYears;
}

// The fewest years a player takes.
int ContractTable::GetFewestYears(int age, int stars) const
{
    return mEntries[GetContractRow(age)][stars].mFewestYears;
}

// The most years a player takes.
int ContractTable::GetMostYears(int age, int stars) const
{
    return mEntries[GetContractRow(age)][stars].mMostYears;
}

// Clears every entry.
void ContractTable::Clear()
{
    for (unsigned int row = 0; row < kNumAges; ++row) {
        for (unsigned int stars = 0; stars < 5; ++stars) {
            mEntries[row][stars].mSalaries[0] = 0;
            mEntries[row][stars].mSalaries[1] = 0;
            mEntries[row][stars].mSalaries[2] = 0;
            mEntries[row][stars].mYears = 0;
            mEntries[row][stars].mFewestYears = 0;
            mEntries[row][stars].mMostYears = 0;
        }
    }
}

// Each line gives an age and a star rating, then three salaries, the years a player asks for and the
// fewest and most that are taken.
void ContractTable::LoadFromText(const char* path)
{
    float base = lbl_8061930C->GetSalaryBase();
    float step = lbl_8061930C->GetSalaryStep();
    int length = 0;
    char* text = (char*)LoadResource(path, 0x100, 7, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int age = atoi(cursor);
            if (age) {
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int stars = atoi(cursor) - 1;
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int first = (int)((atoi(cursor) - base) / step);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int second = (int)((atoi(cursor) - base) / step);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int third = (int)((atoi(cursor) - base) / step);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int years = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int fewestYears = atoi(cursor);
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int mostYears = atoi(cursor);
                SetFirstSalary(age, stars, CLAMP(first, 0, 255));
                SetSecondSalary(age, stars, CLAMP(second, 0, 255));
                SetThirdSalary(age, stars, CLAMP(third, 0, 255));
                SetYears(age, stars, years);
                SetFewestYears(age, stars, fewestYears);
                SetMostYears(age, stars, mostYears);
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 7);
}

// The odds that a club gives a player of an age and star rating a new contract. Ages out of the table
// use its first or last row.
float ResignTable::GetValue(int age, int stars) const
{
    age -= 18;
    if (age < 0)
        age = 0;
    if (age > kNumAges - 1)
        age = kNumAges - 1;
    if (stars < 0)
        stars = 0;
    if (stars > 4)
        stars = 4;
    float value = mValues[age][stars];
    value = MAX(MIN(value, 1.0f), 0.0f);
    return value;
}

// Clears the odds.
void ResignTable::Clear()
{
    for (int row = 0; row < kNumAges; ++row)
        for (int column = 0; column < 5; ++column)
            mValues[row][column] = 0.0f;
}

// Each line gives an age, a star rating and the odds in percent.
void ResignTable::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)LoadResource(path, 0, 0xE, &length);
    char* end = text + length;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        char c = *++cursor;
        while (cursor < end) {
            while (cursor < end && (c < '0' || c > '9') && c != '-')
                c = *++cursor;
            int age = atoi(cursor);
            if (age) {
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int stars = atoi(cursor) - 1;
                if (stars < 0)
                    stars = 0;
                if (stars > 4)
                    stars = 4;
                while (cursor < end && *cursor != ',')
                    ++cursor;
                ++cursor;
                int percent = atoi(cursor);
                unsigned int row = age - 18;
                if (row > kNumAges - 1)
                    row = kNumAges - 1;
                float value = percent * 0.01f;
                value = MAX(MIN(value, 1.0f), 0.0f);
                mValues[row][stars] = value;
            }
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
        }
    }
    ReleaseResourceArchiveBuffer(text, 0xE);
}

// Reads the names from a file.
void cNameList::Load(const char* path)
{
    LoadFromText(path);
}

// Picks a first and a last name at random. Some first names always bring the last name beside them.
void cNameList::PickName(char* first, unsigned int firstSize, char* last, unsigned int lastSize) const
{
    unsigned int firstIndex = mCount ? rand() % mCount : 0;
    unsigned int lastIndex = mCount ? rand() % mCount : 0;
    if (mIsPair[firstIndex] == 1)
        lastIndex = firstIndex;
    CopyName(first, firstSize, firstIndex, last, lastSize, lastIndex);
}

// Copies a first and a last name, cut to the room there is.
void cNameList::CopyName(char* first, unsigned int firstSize, unsigned int firstIndex, char* last,
                         unsigned int lastSize, unsigned int lastIndex) const
{
    if (strlen(mFirstNames[firstIndex]) >= firstSize) {
        strncpy(first, mFirstNames[firstIndex], firstSize - 1);
        first[firstSize - 1] = 0;
    } else {
        strcpy(first, mFirstNames[firstIndex]);
    }
    if (strlen(mLastNames[lastIndex]) >= lastSize) {
        strncpy(last, mLastNames[lastIndex], lastSize - 1);
        last[lastSize - 1] = 0;
    } else {
        strcpy(last, mLastNames[lastIndex]);
    }
}

// Each line gives a first and a last name, and whether the two belong together.
void cNameList::LoadFromText(const char* path)
{
    int length = 0;
    char* text = (char*)LoadResource(path, 0, 6, &length);
    char* end = text + length;
    mCount = 0;
    if (text && length > 0) {
        char* cursor = text;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        ++cursor;
        while (cursor < end) {
            char c = *cursor;
            while ((c < 'a' || c > 'z') && (c < 'A' || c > 'Z'))
                c = *++cursor;
            char* first = cursor;
            while (c != ',' && cursor < end)
                c = *++cursor;
            int firstLength = cursor - first;
            c = *++cursor;
            char* last = cursor;
            while (c != ',' && cursor < end)
                c = *++cursor;
            int lastLength = cursor - last;
            ++cursor;
            int isPair = atoi(cursor);
            while (cursor < end && *cursor != '\n')
                ++cursor;
            ++cursor;
            if (firstLength <= kFirstNameLength) {
                strncpy(mFirstNames[mCount], first, firstLength);
                mFirstNames[mCount][firstLength] = 0;
            } else {
                strncpy(mFirstNames[mCount], first, kFirstNameLength);
                mFirstNames[mCount][kFirstNameLength] = 0;
            }
            if (lastLength <= kLastNameLength) {
                strncpy(mLastNames[mCount], last, lastLength);
                mLastNames[mCount][lastLength] = 0;
            } else {
                strncpy(mLastNames[mCount], last, kLastNameLength);
                mLastNames[mCount][kLastNameLength] = 0;
            }
            if (isPair)
                mIsPair[mCount] = 1;
            else
                mIsPair[mCount] = 0;
            ++mCount;
            if (mCount >= kMaxNames)
                break;
        }
    }
    ReleaseResourceArchiveBuffer(text, 6);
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

// Writes the day the email was sent. It is short enough for any buffer, so the limit is not used.
void DatabaseEmailKind::GetDateText(const DatabaseCompactRow& email, unsigned short* text,
                                    int limit) const
{
    PackedCalendarDate date = GetDayDate(email.mTiming.mDay);
    FormatDate(&date, text, FEDATE_MONTH_AND_DAY);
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
    if (email.mFlags.mReply) {
        textId = GetReplyTextId(part, email);
        if (part == 1) {
            USTR_strcpy(text, lbl_8061977C->GetText(0x1D0A));
            int length = USTR_strlen(lbl_8061977C->GetText(0x1D0A));
            limit -= length;
            text += length;
        }
    } else {
        textId = GetTextId(part, email);
    }
    DatabaseEmailReader reader(email);
    reader.FormatText(lbl_8061977C->GetText(textId), text, limit);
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
        int check = checks[email.mFlags.mKind];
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
        if (!IsSlotAsked(slot)) {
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
        day = lbl_8061930C->GetCurrentDay();
    email->mTiming.mDay = day;
    if (isReply) {
        email->SetReply();
        DatabaseEmailSlot* reply = GetSlot(slot);
        reply->mEmail = *email;
        reply->mEmail.SetReply();
        reply->mReplied = true;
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
        if (kind == email->mFlags.mKind) {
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
    int position = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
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
    return lbl_8061930C->GetPlayerTeam(player) == 0;
}

// Tests whether the player is on one of the four teams of an organization.
int DatabaseEmailKind::IsPlayerOnOrganizationTeam(unsigned int player, unsigned int organization) const
{
    unsigned int current = lbl_8061930C->GetPlayerTeam(player);
    if (current && IsAffiliate(organization, current))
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
    FormatEarnedRunAverage(number, *(const float*)value);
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
    USTR_substitute2(text, lbl_8061977C->GetText(0x1DB0), firstText, lastText);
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
    USTR_substitute2(text, lbl_8061977C->GetText(0x1DB0), firstText, lastText);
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
    unsigned int group = lbl_8061930C->GetOrganization(*value);
    unsigned int team = lbl_8061930C->ReadPayloadIntByKey(0, group);
    lbl_8061930C->ReadLookupTextByKey(1, team, name);
    USTR_frombytes(text, (const unsigned char*)name);
}

// Writes the text for one of nine codes.
static void WriteTextP(unsigned short* text, const int* value)
{
    unsigned int textIds[9] = { 0xE74, 0xE75, 0xE76, 0xE77, 0xE78, 0xE79, 0xE7A, 0xE7B, 0xE7C };
    if ((unsigned int)*value < 9)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
}

// Writes the text for one of four codes.
static void WriteTextLowerP(unsigned short* text, const int* value)
{
    unsigned int textIds[4] = { 0x1DB1, 0x1DB2, 0x1DB3, 0x1DB4 };
    if ((unsigned int)*value < 4)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
}

// Writes the name of one of the four league levels.
static void WriteLevelName(unsigned short* text, unsigned int level)
{
    unsigned int textIds[4] = { 0x3FB7, 0x3FB8, 0x3FB9, 0x5975 };
    if (level < 4)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[level]));
}

// Writes a league level.
static void WriteLevel(unsigned short* text, const int* value)
{
    WriteLevelName(text, *value);
}

// Writes the league level a team plays in.
static void WriteTeamLevel(unsigned short* text, const int* value)
{
    WriteLevelName(text, lbl_8061930C->GetTeamLevel(*value));
}

// Writes the text for one of four codes. The x tag has another wording for the same four.
static void WriteTextX(unsigned short* text, const int* value)
{
    unsigned int textIds[4] = { 0x1DB8, 0x1DB6, 0x1DB7, 0x1DB5 };
    if ((unsigned int)*value < 4)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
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
        USTR_strcpy(text, lbl_8061977C->GetText(textId));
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
        USTR_strcpy(text, lbl_8061977C->GetText(textId));
}

// Writes the other wording of the X tag's four codes.
static void WriteTextLowerX(unsigned short* text, const int* value)
{
    unsigned int textIds[4] = { 0x1DBC, 0x1DBA, 0x1DBB, 0x1DB9 };
    if ((unsigned int)*value < 4)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
}

// Writes one of two wordings.
static void WriteTextM(unsigned short* text, const int* value)
{
    unsigned int textIds[2] = { 0x1DC0, 0x1DC1 };
    USTR_strcpy(text, lbl_8061977C->GetText(textIds[(unsigned int)*value % 2]));
}

// Writes one of three wordings.
static void WriteTextLowerM(unsigned short* text, const int* value)
{
    unsigned int textIds[3] = { 0x1DBD, 0x1DBE, 0x1DBF };
    USTR_strcpy(text, lbl_8061977C->GetText(textIds[(unsigned int)*value % 3]));
}

// Writes the name of an injury.
static void WriteInjury(unsigned short* text, const int* value)
{
    if (*value <= 0x31)
        USTR_strcpy(text, lbl_8061977C->GetText(GetInjuryTextId(*value)));
}

// Writes the text for one of eight codes.
static void WriteTextA(unsigned short* text, const int* value)
{
    unsigned int textIds[8] = { 0x1DC2, 0x1DC3, 0x1DC4, 0x1DC5, 0x1DC6, 0x1DC7, 0x1DC8, 0x1DC9 };
    if ((unsigned int)*value < 8)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
}

// Writes the text for one of three codes.
static void WriteTextB(unsigned short* text, const int* value)
{
    unsigned int textIds[3] = { 0x1DDD, 0x1DDE, 0x1DDF };
    if ((unsigned int)*value < 3)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
}

// Writes the text for one of twelve codes.
static void WriteTextLowerB(unsigned short* text, const int* value)
{
    unsigned int textIds[12] = {
        0x1DE6, 0x1DE7, 0x1DE8, 0x1DE3, 0x1DE4, 0x1DE5, 0x1DE9, 0x1DEA, 0x1DEB, 0x1DEC, 0x1DED, 0x1DEE,
    };
    if ((unsigned int)*value < 12)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
}

// Writes the text for one of three codes.
static void WriteTextF(unsigned short* text, const int* value)
{
    unsigned int textIds[3] = { 0x1DE0, 0x1DE1, 0x1DE2 };
    if ((unsigned int)*value < 3)
        USTR_strcpy(text, lbl_8061977C->GetText(textIds[*value]));
}

// Writes a value kept in thousandths with two decimals, the way an earned run average reads.
static void WriteEarnedRunAverage(unsigned short* text, const int* value)
{
    float scaled = *value * 0.001f;
    char number[8];
    FormatEarnedRunAverage(number, scaled);
    USTR_decodehex(text, (const unsigned char*)number);
}

// Writes a value kept in thousandths with three decimals, the way a batting average reads.
static void WriteBattingAverage(unsigned short* text, const int* value)
{
    float scaled = *value * 0.001f;
    char number[8];
    FormatAverage(number, scaled);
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
    unsigned int group = lbl_8061930C->GetOrganization(*value);
    unsigned int person = lbl_8061930C->ReadPayloadReferenceByKey(4, group);
    lbl_8061930C->ReadTable0TextByKey(0, person, first);
    lbl_8061930C->ReadTable0TextByKey(1, person, last);
    USTR_frombytes(firstText, (const unsigned char*)first);
    USTR_frombytes(lastText, (const unsigned char*)last);
    USTR_substitute2(text, lbl_8061977C->GetText(0x1DB0), firstText, lastText);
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
                    value = mEmail.mFirstWord;
                    break;
                case 'Y':
                    value = mEmail.mSecondWord;
                    break;
                case 'U':
                    value = mEmail.mSecondWord & 0xFFFF;
                    break;
                case 'V':
                    value = (int)mEmail.mSecondWord >> 16;
                    break;
                case 'Z':
                    value = mEmail.mThirdWord;
                    break;
                case 'x':
                    value = mEmail.mFlags.mCodeX;
                    break;
                case 'y':
                    value = mEmail.mFlags.mCodeY;
                    break;
                case 'z':
                    value = mEmail.GetInjury();
                    break;
                case 'u':
                    value = mEmail.mFlags.mCodeU;
                    break;
                case 'v':
                    value = mEmail.mFlags.mCodeV;
                    break;
                default:
                    found = 0;
                    break;
                }
                if (found) {
                    *output = 0;
                    kEmailTags[tag].mWrite(text, &value);
                    AppendText(output, text);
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
    if (!lbl_8061930C->HasAuxiliaryKey(mEmail.mFirstWord))
        return 0;
    return mEmail.mFirstWord;
}

extern cSpline gPlayerRatingSpline;
extern int lbl_80622DC4;
extern int lbl_80622DC8;

// Text with its own storage.
template <int N> struct DatabaseTextBuffer {
    unsigned short* GetText() { return mText; }

    unsigned short mText[N];
};

// Puts the name of the staff member who writes the email before the sender.
static inline void AddStaffName(DatabaseLocaleResources* resources, unsigned int staff, int role,
                                unsigned short* text)
{
    DatabaseTextBuffer<128> line;
    DatabaseTextBuffer<64> name;
    FormatPersonName(name.GetText(), role, staff, FENAME_INITIAL);
    USTR_sprintf(line.GetText(), resources->GetText(0x5C65), name.GetText(), text);
    USTR_strcpy(text, line.GetText());
}

// A random number from zero up to one.
static inline float RandomFraction()
{
    return (rand() % 10000) * 0.0001f;
}

extern "C" {
int strcasecmp(const char* first, const char* second);
}

static int RecoverStamina(int stamina, int fullStamina, int trainer);
static void SignPicks(unsigned int organization, cPlayerDraft* draft, int turn);

// What a free agent without an offer is said to have.
extern int gNoOfferStatus;
extern cContract gNoOfferContract;
extern unsigned int gNoOfferTeam;
// How far down its list a club's choice of a free agent is: 1 to 10, where 0 would be the best player.
extern const char kChoiceRanks[26];

// The free agent a club would like to have, and what the player asks for.
struct cFreeAgentChoice {
    int mIndex;           // 0x00 the place in the list
    int mUnk04;
    unsigned int mPlayer; // 0x08
    cContract mContract;  // 0x0C
};

int ChooseFreeAgent(unsigned int organization, cPickList<int>* players, int rank, cFreeAgentChoice* choice);
int SignOrExtendPlayer(cPlayerDemands* demands, unsigned int player, unsigned int team, float salary,
                       unsigned int years, int role, int isUser, int level);

// EA's short names of the thirty clubs, twice.
extern const char* kOrganizationNames[30];
extern const char* kMajorLeagueNames[30];
// The numbers of the texts with the names of the legends.
extern int kLegendFirstNames[63];
extern int kLegendLastNames[63];
// What each place on a roster asks for in the fantasy draft (an eDraftNeed).
extern const int kRosterNeeds[cDraftRoster::kNumPlaces];
// The field of the organization that keeps each of its goals, and what picks each of them.
extern const int kGoalFields[cTeamGoals::kNumGoals];
// The ratings of the manager go from 0 to the highest one, and the table that gives them has a column for each step
// of the share of games won.
enum { MAX_MANAGER_RATING = 10, NUM_MANAGER_RATING_STEPS = 15 };

// What each rating of the manager stands for: the share that it begins at, the text on the screens, and
// a sum, which grows with the rating and which nothing found yet reads.
struct cManagerRating {
    float mShare;
    int mText;
    int mMoney;
};
extern const cManagerRating kManagerRatings[MAX_MANAGER_RATING + 1];
// What counts for the happiness of the fans: winning, the ballpark and the stars.
extern float gHappinessModifiers[3];
extern int (*kGoalPickers[cTeamGoals::kNumGoals])(int tier, unsigned int seed, int isLong);

// The player whom ChoosePlayer likes best so far.
struct cDraftChoice {
    unsigned int mPlayer;
    int mPotential;
    float mOverall;
};

static void SiftDownByName(cPickList<int>* players, unsigned int root, unsigned int last, int descending);

// Lists every player of the database. The first row is not a player.
void ListAllPlayers(cPickList<int>* players)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountAuxiliaryTableRows();
    for (unsigned int row = 1; row < count; ++row)
        players->Append(manager->FindAuxiliaryKeyByFirstValue(row));
    players->SetFilled();
}

// Lists the players of an organization: the club in the majors and its three farm teams.
void ListOrganizationPlayers(cPickList<int>* players, unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    players->Clear();
    cPlayerList<120> teamPlayers;
    unsigned int majors = manager->ReadPayloadIntByKey(0, organization);
    unsigned int tripleA = manager->ReadPayloadIntByKey(1, organization);
    unsigned int doubleA = manager->ReadPayloadIntByKey(2, organization);
    unsigned int singleA = manager->ReadPayloadIntByKey(3, organization);
    ListTeamPlayers(&teamPlayers, majors);
    players->AppendList(teamPlayers);
    if (tripleA) {
        ListTeamPlayers(&teamPlayers, tripleA);
        players->AppendList(teamPlayers);
    }
    if (doubleA) {
        ListTeamPlayers(&teamPlayers, doubleA);
        players->AppendList(teamPlayers);
    }
    if (singleA) {
        ListTeamPlayers(&teamPlayers, singleA);
        players->AppendList(teamPlayers);
    }
    players->SetFilled();
}

// Lists the players of a team: the roster, then the ones on the two disabled lists.
void ListTeamPlayers(cPickList<int>* players, unsigned int team)
{
    ListRosterPlayers(players, team);
    cPlayerList<40> disabled;
    ListDisabledPlayers(&disabled, team);
    players->AppendList(disabled);
}

// Lists the roster of a team, without the disabled lists.
void ListRosterPlayers(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountTeamPlayers(team);
    for (unsigned int i = 0; i < count; ++i)
        players->Append(manager->GetTeamPlayer(team, i));
    players->SetFilled();
}

// Lists the players on the two disabled lists of a team.
void ListDisabledPlayers(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    for (unsigned int list = 0; list < 2; ++list) {
        cPlayerList<40> listed;
        ListDisabledListPlayers(&listed, team, list);
        unsigned int count = listed.GetCount();
        for (unsigned int i = 0; i < count; ++i)
            players->Append(listed[i]);
    }
}

// Lists the players on one of the two disabled lists of a team.
void ListDisabledListPlayers(cPickList<int>* players, unsigned int team, unsigned int list)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountDisabledPlayers(team, list);
    for (unsigned int i = 0; i < count; ++i)
        players->Append(manager->GetDisabledPlayer(team, list, i));
    players->SetFilled();
}

// Lists the players of an organization's three farm teams.
void ListMinorLeaguePlayers(cPickList<int>* players, unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    players->Clear();
    cPlayerList<120> teamPlayers;
    unsigned int tripleA = manager->ReadPayloadIntByKey(1, organization);
    unsigned int doubleA = manager->ReadPayloadIntByKey(2, organization);
    unsigned int singleA = manager->ReadPayloadIntByKey(3, organization);
    ListTeamPlayers(&teamPlayers, tripleA);
    players->AppendList(teamPlayers);
    ListTeamPlayers(&teamPlayers, doubleA);
    players->AppendList(teamPlayers);
    ListTeamPlayers(&teamPlayers, singleA);
    players->AppendList(teamPlayers);
}

// Lists the players of an organization's three highest teams.
void ListTopLevelPlayers(cPickList<int>* players, unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    players->Clear();
    cPlayerList<120> teamPlayers;
    unsigned int majors = manager->ReadPayloadIntByKey(0, organization);
    unsigned int tripleA = manager->ReadPayloadIntByKey(1, organization);
    unsigned int doubleA = manager->ReadPayloadIntByKey(2, organization);
    ListTeamPlayers(&teamPlayers, majors);
    players->AppendList(teamPlayers);
    ListTeamPlayers(&teamPlayers, tripleA);
    players->AppendList(teamPlayers);
    ListTeamPlayers(&teamPlayers, doubleA);
    players->AppendList(teamPlayers);
}

// Lists the thirty organizations of the majors.
void ListOrganizations(cPickList<int>* organizations)
{
    organizations->Clear();
    for (unsigned int i = 0; i < 30; ++i) {
        unsigned int team = HashTableKey(kOrganizationNames[i]);
        organizations->Append(lbl_8061930C->GetOrganization(team));
    }
    organizations->SetFilled();
}

// Lists the rosters of an organization's four teams, without the disabled lists.
void ListAllRosters(cPickList<int>* players, unsigned int organization)
{
    ListOrganizationRosters(players, organization, 1, 1);
}

// Lists the pitchers, the hitters or both on the rosters of an organization's four teams.
void ListOrganizationRosters(cPickList<int>* players, unsigned int organization, int pitchers, int hitters)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        unsigned int team = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        unsigned int count = manager->CountTeamPlayers(team);
        for (unsigned int i = 0; i < count; ++i) {
            unsigned int player = manager->GetTeamPlayer(team, i);
            int isPitcher = manager->IsPitcher(player);
            if ((pitchers && isPitcher) || (hitters && !isPitcher))
                players->Append(player);
        }
    }
    players->SetFilled();
}

// Lists the players of a team who are not hurt.
void ListHealthyPlayers(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    unsigned int i = 0;
    cPlayerList<120> teamPlayers;
    cPlayerList<40> injured;
    ListTeamPlayers(&teamPlayers, team);
    ListInjuredPlayers(&injured, team);
    for (; i < teamPlayers.GetCount(); ++i) {
        int isInjured = 0;
        for (unsigned int j = 0; j < injured.GetCount(); ++j) {
            if (injured[j] == teamPlayers[i]) {
                isInjured = 1;
                break;
            }
        }
        if (!isInjured)
            players->Append(teamPlayers[i]);
    }
    players->SetFilled();
}

// Orders players by their overall rating.
void SortByOverall(cPickList<int>* players, int descending)
{
    float ratings[MAX_LEAGUE_PLAYERS];
    unsigned int count = players->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        if (i % 64 == 0)
            SYNCTASK_run(0);
        ratings[i] = GetPlayerOverall((*players)[i], 0);
    }
    SortList(players, ratings, descending);
}

// The place of a position in a list that is ordered by position: starting pitchers and relievers
// come after all the others.
int GetPositionOrder(int position)
{
    switch (position) {
    case POSITION_CATCHER:
        return 0;
    case POSITION_FIRST_BASE:
        return 1;
    case POSITION_SECOND_BASE:
        return 2;
    case POSITION_SHORTSTOP:
        return 3;
    case POSITION_THIRD_BASE:
        return 4;
    case POSITION_INFIELD:
        return 5;
    case POSITION_LEFT_FIELD:
        return 6;
    case POSITION_CENTER_FIELD:
        return 7;
    case POSITION_RIGHT_FIELD:
        return 8;
    case POSITION_OUTFIELD:
        return 9;
    case POSITION_UTILITY:
        return 10;
    case POSITION_PITCHER:
        return 11;
    case POSITION_RELIEVER:
        return 12;
    }
    return 13;
}

// Orders players by the position they are rated for.
void SortByPosition(cPickList<int>* players, int descending)
{
    int places[MAX_LEAGUE_PLAYERS];
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = players->GetCount();
    for (unsigned int i = 0; i < count; ++i)
        places[i] = GetPositionOrder(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, (*players)[i]));
    SortList(players, places, descending);
}

// Orders players by last name and then first name. It is a heap sort, but its heap starts at 0 with
// the children of a place at twice the place and the one after, as in a heap that starts at 1.
void SortByName(cPickList<int>* players, int descending)
{
    int count = players->GetCount();
    if (count > 1) {
        for (int i = count / 2 - 1; i >= 0; --i)
            SiftDownByName(players, i, count - 1, descending);
        for (int i = count - 1; i > 0; --i) {
            int first = (*players)[0];
            players->Set(0, (*players)[i]);
            players->Set(i, first);
            SiftDownByName(players, 0, i - 1, descending);
        }
    }
}

// Moves a player down the heap until neither of the two below belongs behind this one in the order
// that is asked for.
static void SiftDownByName(cPickList<int>* players, unsigned int root, unsigned int last,
                           int descending)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    char name[128];
    char childName[128];
    int row;
    int childRow;
    unsigned int child;
    int isDone = 0;
    while (root * 2 <= last && !isDone) {
        if (root * 2 == last) {
            child = root * 2;
        } else {
            row = manager->GetPlayerRow((*players)[root * 2]);
            manager->ReadAuxiliaryTextByRow(PLAYER_LAST_NAME, row, name);
            strcat(name, ",");
            manager->ReadAuxiliaryTextByRow(PLAYER_FIRST_NAME, row, name + strlen(name));
            childRow = manager->GetPlayerRow((*players)[root * 2 + 1]);
            manager->ReadAuxiliaryTextByRow(PLAYER_LAST_NAME, childRow, childName);
            strcat(childName, ",");
            manager->ReadAuxiliaryTextByRow(PLAYER_FIRST_NAME, childRow, childName + strlen(childName));
            int order = strcasecmp(name, childName);
            if ((descending == 1 && order < 0) || (descending == 0 && order > 0))
                child = root * 2;
            else
                child = root * 2 + 1;
        }
        row = manager->GetPlayerRow((*players)[root]);
        manager->ReadAuxiliaryTextByRow(PLAYER_LAST_NAME, row, name);
        strcat(name, ",");
        manager->ReadAuxiliaryTextByRow(PLAYER_FIRST_NAME, row, name + strlen(name));
        childRow = manager->GetPlayerRow((*players)[child]);
        manager->ReadAuxiliaryTextByRow(PLAYER_LAST_NAME, childRow, childName);
        strcat(childName, ",");
        manager->ReadAuxiliaryTextByRow(PLAYER_FIRST_NAME, childRow, childName + strlen(childName));
        int order = strcasecmp(childName, name);
        if ((descending == 1 && order < 0) || (descending == 0 && order > 0)) {
            int player = (*players)[root];
            players->Set(root, (*players)[child]);
            players->Set(child, player);
            root = child;
        } else {
            isDone = 1;
        }
    }
}

// Orders players by the year they were born in.
void SortByBirthYear(cPickList<int>* players, int descending)
{
    int years[MAX_LEAGUE_PLAYERS];
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = players->GetCount();
    for (unsigned int i = 0; i < count; ++i)
        years[i] = int(manager->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_YEAR, (*players)[i]));
    SortList(players, years, descending);
}

// Orders a list by the values that belong to it, and cuts it off after the first count.
void SortByValue(cPickList<int>* list, float* values, int descending, int count)
{
    int order = 0;
    if (descending)
        order = 1;
    SortList(list, values, order);
    for (int i = list->GetCount(); i > count; --i)
        list->Remove(count);
    list->SetFilled();
}

// Lists the pitchers on the rosters of an organization's four teams.
void ListOrganizationPitchers(cPickList<int>* players, unsigned int organization)
{
    ListOrganizationRosters(players, organization, 1, 0);
}

// Lists the pitchers of a team, those on the disabled lists too.
void ListPitchers(cPickList<int>* players, unsigned int team)
{
    ListRosterPitchers(players, team);
    cPlayerList<40> disabled;
    ListDisabledPitchers(&disabled, team);
    for (unsigned int i = 0; i < disabled.GetCount(); ++i)
        players->Append(disabled[i]);
}

// Lists the pitchers on the roster of a team.
void ListRosterPitchers(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountTeamPlayers(team);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        if (manager->IsPitcher(player) == 1)
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the pitchers on the two disabled lists of a team.
void ListDisabledPitchers(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int list = 0; list < 2; ++list) {
        unsigned int count = manager->CountDisabledPlayers(team, list);
        for (unsigned int i = 0; i < count; ++i) {
            unsigned int player = manager->GetDisabledPlayer(team, list, i);
            if (manager->IsPitcher(player) == 1)
                players->Append(player);
        }
    }
    players->SetFilled();
}

// Orders teams by name.
void SortTeamsByName(cPickList<int>* teams, int descending)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = teams->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            char name[128];
            char nextName[128];
            manager->ReadLookupTextByKey(1, (*teams)[j], name);
            manager->ReadLookupTextByKey(1, (*teams)[j + 1], nextName);
            if (descending) {
                if (strcmp(name, nextName) < 0) {
                    int team = (*teams)[j];
                    teams->Set(j, (*teams)[j + 1]);
                    teams->Set(j + 1, team);
                }
            } else if (strcmp(name, nextName) > 0) {
                int team = (*teams)[j];
                teams->Set(j, (*teams)[j + 1]);
                teams->Set(j + 1, team);
            }
        }
    }
}

// Orders teams by city, and the teams of one city by name.
void SortTeamsByCity(cPickList<int>* teams, int descending)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = teams->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            char name[128];
            char nextName[128];
            manager->ReadLookupTextByKey(3, (*teams)[j], name);
            manager->ReadLookupTextByKey(3, (*teams)[j + 1], nextName);
            if (strcmp(name, nextName) == 0) {
                manager->ReadLookupTextByKey(1, (*teams)[j], name);
                manager->ReadLookupTextByKey(1, (*teams)[j + 1], nextName);
            }
            if (descending) {
                if (strcmp(name, nextName) < 0) {
                    int team = (*teams)[j];
                    teams->Set(j, (*teams)[j + 1]);
                    teams->Set(j + 1, team);
                }
            } else if (strcmp(name, nextName) > 0) {
                int team = (*teams)[j];
                teams->Set(j, (*teams)[j + 1]);
                teams->Set(j + 1, team);
            }
        }
    }
}

// Lists the teams of a set (see eTeamSet).
void ListTeams(cPickList<int>* teams, unsigned int set)
{
    teams->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountTeamRows();
    for (unsigned int row = 0; row < count; ++row) {
        unsigned int team = manager->FindLookupKeyBySecondValue(row);
        unsigned int listed = 0;
        int division = manager->ReadLookupIntByKey(1, team);
        if (((set & 0x1) && division == 0)
            || ((set & 0x2) && division == 1)
            || ((set & 0x4) && division == 2)
            || ((set & 0x8) && division == 3)
            || ((set & 0x10) && division == 4)
            || ((set & 0x20) && division == 5)
            || ((set & 0x40) && division == 6)
            || ((set & 0x80) && division == 7)
            || ((set & 0x100) && division == 8)
            || ((set & 0x200) && division == 9)
            || ((set & 0x400) && division == 10)
            || ((set & 0x800) && division == 11)
            || ((set & 0x1000) && division == 12)
            || ((set & 0x2000) && division == 13)
            || ((set & 0x4000) && division == 14)
            || ((set & 0x8000) && division == 15)
            || ((set & 0x10000) && division == 16)
            || ((set & 0x20000) && division == 17)
            || ((set & 0x40000) && division == 18)
            || ((set & 0x80000) && division == 19)
            || ((set & 0x100000) && division == 20)
            || ((set & 0x200000) && division == 21)
            || ((set & 0x400000) && division == 22)
            || ((set & 0x800000) && division == 23)
            || ((set & 0x1000000) && division == 24)
            || ((set & 0x2000000) && division == 25))
            listed = team;
        if (manager->GetTeamLevel(team) == kTeamLevelMajor && (set & (TEAMS_UNK4000000 | TEAMS_UNK8000000))
            && manager->GetOrganization(team) == team) {
            int springLeague = manager->ReadPayloadValueByKey(ORG_SPRING, team);
            if (((set & TEAMS_UNK4000000) && springLeague == 0) || ((set & TEAMS_UNK8000000) && springLeague == 1))
                listed = team;
        }
        if (listed && (set & TEAMS_WITHOUT_UNK4) && manager->ReadLookupIntByKey(4, listed) == 1)
            listed = 0;
        if (listed && (set & TEAMS_WITHOUT_SPECIAL) && IsBonusTeam(listed) == 1)
            listed = 0;
        if (listed && (set & TEAMS_WITHOUT_ALL_STARS) && IsAllStarTeam(listed) == 1)
            listed = 0;
        if (listed)
            teams->Append(listed);
    }
    teams->SetFilled();
}

// Orders teams by one of the numbers in their record, for this season or the last. Teams that are level
// keep their places.
static inline void SortByLookupPair(cPickList<int>& teams, int field, int second, int isDescending)
{
    unsigned int count = teams.GetCount();
    if (count == 0)
        return;
    float value = 0.0f;
    float nextValue = 0.0f;
    ValueComparison compare = isDescending ? IsLess : IsGreater;
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            int team = teams[j];
            int next = teams[j + 1];
            value = manager->ReadLookupPairFloatByKey(field, team, second);
            nextValue = manager->ReadLookupPairFloatByKey(field, next, second);
            if (compare(value, nextValue)) {
                teams.Set(j, next);
                teams.Set(j + 1, team);
            }
        }
    }
}

// Lists the clubs in the order they pick in the yearly draft: the two leagues take turns, each with
// its worst club first, and the American League begins in even years. The last places are changed
// after that, and which ones depends on the league that began.
void ListDraftOrder(cPickList<int>* teams)
{
    teams->Clear();
    teams->SetFilled();
    cDatabaseTableManager* manager = lbl_8061930C;
    cTeamList<40> leagues[2];
    ListTeams(&leagues[0], TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
    ListTeams(&leagues[1], TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
    SortByLookupPair(leagues[0], 5, 1, 0);
    SortByLookupPair(leagues[1], 5, 1, 0);
    PackedCalendarDate date = GetDayDate(manager->GetGameDay(0, kTeamLevelMajor));
    int first = 0;
    int second = 1;
    if (date.year & 1) {
        first = 1;
        second = 0;
    }
    while (leagues[0].GetCount() != 0 || leagues[1].GetCount() != 0) {
        if (leagues[first].GetCount() != 0) {
            teams->Append(leagues[first][0]);
            leagues[first].Remove(0);
        }
        if (leagues[second].GetCount() != 0) {
            teams->Append(leagues[second][0]);
            leagues[second].Remove(0);
        }
    }
    if (first == 1) {
        int last = (*teams)[teams->GetCount() - 1];
        int third = (*teams)[teams->GetCount() - 3];
        teams->Set(teams->GetCount() - 3, (*teams)[teams->GetCount() - 2]);
        teams->Set(teams->GetCount() - 2, last);
        teams->Set(teams->GetCount() - 1, third);
    } else {
        int last = (*teams)[teams->GetCount() - 1];
        int next = (*teams)[teams->GetCount() - 2];
        int fourth = (*teams)[teams->GetCount() - 4];
        teams->Set(teams->GetCount() - 4, (*teams)[teams->GetCount() - 3]);
        teams->Set(teams->GetCount() - 3, next);
        teams->Set(teams->GetCount() - 2, fourth);
        teams->Set(teams->GetCount() - 1, last);
    }
}

// Lists only the club that won the last game of the year, once the playoffs have come to the World
// Series. Games that have the same team on both sides are passed over.
void ListChampion(cPickList<int>* teams, int level)
{
    teams->Clear();
    if (cSeason::Get()->GetPlayoffRound() == 10) {
        int game = lbl_8061930C->CountGames(level) - 1;
        while (game >= 0
               && lbl_8061930C->GetGameTeam(game, TEAM_HOME, level)
                   == lbl_8061930C->GetGameTeam(game, TEAM_AWAY, level))
            --game;
        unsigned int away = lbl_8061930C->GetGameTeam(game, TEAM_AWAY, level);
        unsigned int home = lbl_8061930C->GetGameTeam(game, TEAM_HOME, level);
        if (lbl_8061930C->GetGameRuns(game, TEAM_AWAY, level)
            > lbl_8061930C->GetGameRuns(game, TEAM_HOME, level))
            teams->Append(away);
        else
            teams->Append(home);
        teams->SetFilled();
    }
}

// Lists the two teams of a game, the visitors first. A list that has them already is left alone.
void ListMatchup(cPickList<int>* teams, int home, int away)
{
    if (teams->GetCount() == 0 || away != (*teams)[0] || home != (*teams)[1]) {
        teams->Clear();
        teams->Append(away);
        teams->Append(home);
        teams->SetFilled();
    }
}

// Orders teams by the share of their games they have won this season.
void SortTeamsByWins(cPickList<int>* teams, int descending)
{
    float wins[126];
    cDatabaseTableManager* manager = lbl_8061930C;
    int count = teams->GetCount();
    for (int i = 0; i < count; ++i)
        wins[i] = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, (*teams)[i], 1);
    int order = 0;
    if (descending)
        order = 1;
    SortList(teams, wins, order);
}

// Lists the players on the roster of a team who are rated for a position, first or, when secondToo is
// set, second. An outfielder is anyone rated for one of the three places or for all of them.
void ListPlayersAtPosition(cPickList<int>* players, unsigned int team, int position, int secondToo)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    players->Clear();
    unsigned int count = manager->CountTeamPlayers(team);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        int first = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        int second = secondToo ? manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player) : first;
        if (position == POSITION_OUTFIELD) {
            if (first == POSITION_OUTFIELD || first == POSITION_RIGHT_FIELD || first == POSITION_CENTER_FIELD
                || first == POSITION_LEFT_FIELD || second == POSITION_OUTFIELD || second == POSITION_RIGHT_FIELD
                || second == POSITION_CENTER_FIELD || second == POSITION_LEFT_FIELD)
                players->Append(player);
        } else if (first == position || second == position) {
            players->Append(player);
        }
    }
    players->SetFilled();
}

// Lists the players of a team whose first position is the given one.
void ListTeamPlayersAtPosition(cPickList<int>* players, unsigned int team, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    players->Clear();
    cPlayerList<120> teamPlayers;
    ListTeamPlayers(&teamPlayers, team);
    for (unsigned int i = 0; i < teamPlayers.GetCount(); ++i) {
        unsigned int player = teamPlayers[i];
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) == position)
            players->Append(player);
    }
    players->SetFilled();
}

// Lists those players of another list whose first position is the given one.
void ListPlayersOfPosition(const cPickList<int>* source, cPickList<int>* players, int position)
{
    players->Clear();
    for (unsigned int i = 0; i < source->GetCount(); ++i) {
        unsigned int player = (*source)[i];
        if (lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) == position)
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the players who make room for the new ones of the yearly draft.
void ListDraftPool(cPickList<int>* players)
{
    cDraftPool* pool = new ((cMemHeap*)0x100) cDraftPool(players, lbl_8061930C);
    pool->Fill();
    delete pool;
    players->SetFilled();
}

// Lists the legends that are still in the database. Their names are kept as numbers of texts, and a
// player's key is made from the name.
void ListLegends(cPickList<int>* players)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    DatabaseLocaleResources* resources = lbl_8061977C;
    unsigned int i = 0;
    players->Clear();
    for (; i < 63; ++i) {
        char firstName[100];
        char lastName[100];
        const unsigned short* first = resources->GetText(kLegendFirstNames[i]);
        const unsigned short* last = resources->GetText(kLegendLastNames[i]);
        USTR_strcpyW(firstName, first);
        USTR_strcpyW(lastName, last);
        unsigned int player = HashScopedTableKey(firstName, lastName);
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PHOTO, player) == 1)
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the players without a team. The players of a second list count as if they had one.
void ListFreeAgents(cPickList<int>* players, const cPickList<int>* taken)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountAuxiliaryTableRows();
    unsigned int numTeams = manager->CountTeamRows();
    int isTaken[MAX_LEAGUE_PLAYERS];
    MEM_clear(isTaken, sizeof(isTaken));
    if (taken) {
        for (unsigned int i = 0; i < taken->GetCount(); ++i)
            isTaken[manager->GetPlayerRow((*taken)[i])] = 1;
    }
    cPlayerList<120> teamPlayers;
    for (unsigned int row = 0; row < numTeams; ++row) {
        unsigned int team = manager->FindLookupKeyByFirstValue(row);
        if (!IsSpecialTeam(team)) {
            ListTeamPlayers(&teamPlayers, team);
            for (unsigned int i = 0; i < teamPlayers.GetCount(); ++i)
                isTaken[manager->GetPlayerRow(teamPlayers[i])] = 1;
        }
    }
    for (unsigned int row = 1; row < count; ++row) {
        if (!isTaken[row] && !manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row))
            players->Append(manager->FindAuxiliaryKeyByFirstValue(row));
    }
    players->SetFilled();
}

// Lists the players of a team who are hurt, on the roster or on a disabled list.
void ListInjuredPlayers(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountTeamPlayers(team);
    unsigned int i;
    for (i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        int injury = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
        int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
        if (injury && injury != INJURY_SUSPENDED && days > 0)
            players->Append(player);
    }
    for (i = 0; i < 2; ++i) {
        unsigned int count = manager->CountDisabledPlayers(team, i);
        for (unsigned int j = 0; j < count; ++j) {
            unsigned int player = manager->GetDisabledPlayer(team, i, j);
            int injury = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
            int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
            if (injury && injury != INJURY_SUSPENDED && days > 0)
                players->Append(player);
        }
    }
    players->SetFilled();
}

// Lists the players on the roster of a team who are hurt.
void ListInjuredOnRoster(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountTeamPlayers(team);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        int injury = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
        int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
        if (injury && injury != INJURY_SUSPENDED && days > 0)
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the players on the roster of a team who are suspended.
void ListSuspendedPlayers(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountTeamPlayers(team);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        int injury = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
        int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
        if (injury == INJURY_SUSPENDED && days > 0)
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the hitters of a team who are not in the batting order of one of its lineups.
void ListHittersNotBatting(cPickList<int>* players, unsigned int team, unsigned int lineup)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    int count = manager->CountTeamPlayers(team);
    for (int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        if (!manager->IsBatter(team, player, lineup) && !manager->IsPitcher(player))
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the hitters of a team who have no position in one of its lineups.
void ListHittersOnBench(cPickList<int>* players, unsigned int team, unsigned int lineup)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    int count = manager->CountTeamPlayers(team);
    for (int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        if (!manager->IsFielder(team, player, lineup) && !manager->IsPitcher(player))
            players->Append(player);
    }
    players->SetFilled();
}

// Adds the players that the user has created, all of them or only those without a team.
void AddCreatedPlayers(cPickList<int>* players, int withoutTeam)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int i = 0; i < kNumCreatedPlayers; ++i) {
        unsigned int player = GetCreatedPlayerKey(i);
        if (!manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, player)
            && (!withoutTeam || !manager->GetPlayerTeam(player)))
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the players of a team who have a given potential.
void ListTeamPlayersOfPotential(cPickList<int>* players, int potential, unsigned int team)
{
    players->Clear();
    cPlayerList<120> teamPlayers;
    ListTeamPlayers(&teamPlayers, team);
    ListPlayersOfPotential(players, potential, &teamPlayers);
    players->SetFilled();
}

// Moves the players with a given potential from one list to another until that one is full.
void ListPlayersOfPotential(cPickList<int>* players, int potential, cPickList<int>* source)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int i = source->GetCount() - 1; i >= 0; --i) {
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, (*source)[i]) == potential) {
            players->Append((*source)[i]);
            source->Remove(i);
        }
        if (players->IsFull())
            break;
    }
    players->SetFilled();
}

// Whether a hitter has come to the plate often enough to be ranked by average.
int IsRegularHitter(int player, int statLevel)
{
    return cSeason::Get()->GetAwards()->HasEnoughPlateAppearances(player, statLevel, 1.0f);
}

// Whether a pitcher has pitched enough innings to be ranked by average.
int IsRegularPitcher(int player, int statLevel)
{
    return cSeason::Get()->GetAwards()->HasEnoughInnings(player, statLevel, 1.0f);
}

// Whether a player is a pitcher, a starter or a reliever.
int IsPitcher(unsigned int player)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    return manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) == POSITION_PITCHER
           || manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) == POSITION_RELIEVER;
}

// Lists the players of a team without a job: they have no position in the lineup, do not start and
// are in none of the four groups of the bullpen.
void ListReserves(cPickList<int>* players, unsigned int team, unsigned int lineup)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    players->Clear();
    int count = manager->CountTeamPlayers(team);
    for (int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        if (player && !manager->IsFielder(team, player, lineup)
            && !manager->IsStarter(team, player)
            && !manager->IsLongReliever(team, player)
            && !manager->IsMiddleReliever(team, player)
            && !manager->IsSetupMan(team, player)
            && !manager->IsCloser(team, player))
            players->Append(player);
    }
    players->SetFilled();
}

// Lists the pitchers of a team who neither start nor close.
void ListRelievers(cPickList<int>* players, unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    players->Clear();
    int count = manager->CountTeamPlayers(team);
    for (int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        if (player && manager->IsPitcher(player)
            && !manager->IsStarter(team, player)
            && !manager->IsCloser(team, player))
            players->Append(player);
    }
    players->SetFilled();
}

// Takes the players who are hurt or suspended out of a list, and adds them to another if there is one.
void RemoveInjuredPlayers(cPickList<int>* players, cPickList<int>* removed)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < players->GetCount();) {
        unsigned int player = (*players)[i];
        int injury = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
        int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
        if (injury && days > 0) {
            players->Remove(i);
            if (removed)
                removed->Append(player);
        } else {
            ++i;
        }
    }
}

// Takes the players who are on a team's disabled lists out of a list, and adds them to another if
// there is one.
void RemoveDisabledPlayers(cPickList<int>* players, unsigned int team, cPickList<int>* removed)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < players->GetCount();) {
        unsigned int player = (*players)[i];
        int isListed = 0;
        isListed = (isListed != 0) | (manager->IsDisabledPlayer(team, 0, player) != 0);
        isListed = (isListed != 0) | (manager->IsDisabledPlayer(team, 1, player) != 0);
        if (isListed) {
            players->Remove(i);
            if (removed)
                removed->Append(player);
        } else {
            ++i;
        }
    }
}

// Takes the pitchers out of a list.
void RemovePitchers(cPickList<int>* players)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < players->GetCount();) {
        if (manager->IsPitcher((*players)[i]))
            players->Remove(i);
        else
            ++i;
    }
}

// Takes the hitters out of a list.
void RemoveHitters(cPickList<int>* players)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < players->GetCount();) {
        if (!manager->IsPitcher((*players)[i]))
            players->Remove(i);
        else
            ++i;
    }
}

// Takes the players out of a list who can't play a position. Only the first position of a player is
// looked at: it is passed for the second one too.
void KeepPlayersOfPosition(cPickList<int>* players, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < players->GetCount();) {
        unsigned int player = (*players)[i];
        if (!CanPlayPosition(position, manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player),
                         manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player)))
            players->Remove(i);
        else
            ++i;
    }
}

// Meant to count the players who can play a position, but it does nothing with the answer for each of
// them and returns how many there are in all.
unsigned int CountPlayersOfPosition(cPickList<int>* players, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = players->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = (*players)[i];
        int canPlay = CanPlayPosition(position, manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player),
                                  manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player));
    }
    return count;
}

// Lists the thirty clubs of the majors.
void ListMajorLeagueTeams(cPickList<int>* teams)
{
    teams->Clear();
    for (unsigned int i = 0; i < 30; ++i)
        teams->Append(HashTableKey(kMajorLeagueNames[i]));
    teams->SetFilled();
}

// Lists every player for a fantasy draft and empties the rosters of all teams. Each of their four
// lineups gets its positions back in the order of the places, but for the designated hitter, who has
// the pitcher's place in two of them.
void ReleaseAllPlayers(cPickList<int>* players)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountAuxiliaryTableRows();
    for (unsigned int row = 1; row < count; ++row) {
        if (!manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row))
            players->Append(manager->FindAuxiliaryKeyByFirstValue(row));
    }
    cTeamList<130> teams;
    ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_ALL_LEVELS);
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        unsigned int team = teams[i];
        manager->ClearRoster(team, 0);
        for (int lineup = 0; lineup < 4; ++lineup) {
            for (int place = 0; place < 9; ++place) {
                int position = place;
                if (place == 0 && (lineup == 0 || lineup == 2))
                    position = POSITION_DESIGNATED_HITTER;
                manager->SetBatterPosition(team, lineup, place, position);
            }
        }
    }
    players->SetFilled();
}

// Lists the players on the trade block of a team.
void ListTradeBlock(cPickList<int>* players, unsigned int team)
{
    players->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountTradeBlock(team);
    for (unsigned int i = 0; i < count; ++i)
        players->Append(manager->GetTradeBlockPlayer(team, i));
    players->SetFilled();
}

// The set with the teams of a league.
unsigned int GetLeagueTeams(int league)
{
    switch (league) {
    case 0:
        return TEAMS_AMERICAN_LEAGUE;
    case 1:
        return TEAMS_NATIONAL_LEAGUE;
    case 2:
        return TEAMS_AAA_1;
    case 3:
        return TEAMS_AAA_2;
    case 4:
        return TEAMS_AA_1;
    case 5:
        return TEAMS_AA_2;
    case 6:
        return TEAMS_AA_3;
    case 7:
        return TEAMS_A_1;
    case 8:
        return TEAMS_A_2;
    case 9:
        return TEAMS_A_3;
    }
    return TEAMS_AMERICAN_LEAGUE;
}

// The set with the teams of a level, without the all-star teams.
unsigned int GetLevelTeams(int level)
{
    switch (level) {
    case kTeamLevelMajor:
        return TEAMS_WITHOUT_ALL_STARS | TEAMS_MAJORS;
    case kTeamLevelAAA:
        return TEAMS_WITHOUT_ALL_STARS | TEAMS_AAA;
    case kTeamLevelAA:
        return TEAMS_WITHOUT_ALL_STARS | TEAMS_AA;
    case kTeamLevelA:
        return TEAMS_WITHOUT_ALL_STARS | TEAMS_A;
    }
    return TEAMS_WITHOUT_ALL_STARS | TEAMS_MAJORS;
}

// Puts the team that a club's organization has at a level in place of each club of a list.
void ReplaceByAffiliates(cPickList<int>* teams, int level)
{
    int field = GetLevelTeamField(level);
    for (unsigned int i = 0; i < teams->GetCount(); ++i) {
        unsigned int organization = lbl_8061930C->GetOrganization((*teams)[i]);
        teams->Set(i, lbl_8061930C->ReadPayloadIntByKey(field, organization));
    }
}

// Takes the players out of a list whose contract has no more years to run.
void KeepPlayersUnderContract(cPickList<int>* players)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < players->GetCount();) {
        if (!manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, (*players)[i]))
            players->Remove(i);
        else
            ++i;
    }
}

// Lists the staff of one table. The two famous managers are only in it when the save has them
// unlocked.
void ListStaff(cPickList<int>* staff, int table)
{
    staff->Clear();
    int isFirstUnlocked = 0;
    int isSecondUnlocked = 0;
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountRows(table);
    int first = HashScopedTableKey("Sparky", "Anderson");
    int second = HashScopedTableKey("Tommy", "Lasorda");
    int row = manager->GetSelectedStoredRow();
    if (row != -1) {
        isFirstUnlocked = manager->GetRowTailFlag(row, 0) == 1;
        isSecondUnlocked = manager->GetRowTailFlag(row, 1) == 1;
    }
    for (unsigned int i = GetFirstStaffRow(table) == 1; i < count; ++i) {
        int key = manager->GetRowKey(table, i);
        if (key == first) {
            if (isFirstUnlocked != 1)
                continue;
        } else if (key == second) {
            if (isSecondUnlocked != 1)
                continue;
        }
        staff->Append(key);
    }
    staff->SetFilled();
}

// Lists the staff of one table who work for no organization.
void ListFreeStaff(cPickList<int>* staff, int table)
{
    ListStaff(staff, table);
    int numRoles = CountStaffPositions(table);
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountPayloadRows();
    for (unsigned int row = 0; row < count; ++row) {
        if (manager->ReadPayloadIntByRow(0xE, row)) {
            for (int i = 0; i < numRoles; ++i) {
                int key = manager->ReadPayloadValueByRow(GetStaffField(GetStaffPosition(table, i)), row);
                if (key) {
                    int place = staff->Find(key);
                    if (place != -1)
                        staff->Remove(place);
                }
            }
        }
    }
    staff->SetFilled();
}

// Lists the standard staff of one table: the people the staff generator made up for a dynasty.
void ListDynastyStaff(cPickList<int>* staff, int table)
{
    staff->Clear();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountRows(table);
    for (unsigned int i = GetFirstStaffRow(table) == 1; i < count; ++i) {
        unsigned int key = manager->GetRowKey(table, i);
        if (IsStandardStaff(table, key) == 1)
            staff->Append(key);
    }
    staff->SetFilled();
}

// Meant to list the staff of all five tables. ListStaff clears the list for each of them, so only the
// trainers are left.
void ListAllStaff(cPickList<int>* staff)
{
    staff->Clear();
    for (eStaffTable table = STAFF_TABLE_MANAGERS; table <= STAFF_TABLE_TRAINERS; ++table)
        ListStaff(staff, table);
    staff->SetFilled();
}

// Orders the staff of one table by the sum of their ratings.
void SortStaffByRating(cPickList<int>* staff, int table, int descending)
{
    int values[cPlayerDraft::kMaxStaff];
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = staff->GetCount();
    for (unsigned int i = 0; i < count; ++i)
        values[i] = manager->GetStaffRating(table, (*staff)[i]);
    SortList(staff, values, descending);
    staff->SetFilled();
}

// How many fields of a scout's row are ratings.
int GetNumScoutRatings()
{
    return kNumScoutRatings;
}

// The field of a scout's row that holds one of the ratings.
int GetScoutRatingField(int index)
{
    int fields[kNumScoutRatings] = { 10, 11, 12, 13, 14 };
    return fields[index];
}

static int IsYoung(unsigned int player);
static int RankPlayers(int award, cPickList<int>* teams, int statLevel, int position, int count,
                       cAwardCandidate* candidates, float share, int skipInjured, int numTaken,
                       const cAwardCandidate* taken, cPickList<int>* freeAgents);
static int RankDesignatedHitters(cPickList<int>* teams, int statLevel, int count, cAwardCandidate* candidates,
                                 float share, int numTaken, const cAwardCandidate* taken);
static void AddCandidate(float value, cAwardCandidate* candidates, int count, unsigned int player,
                         unsigned int team);
static int CountCandidates(const cAwardCandidate* candidates, int count);
static float GetNeededAppearances(float innings, float games, float full, float middle, float low);
static float GetBattingScore(unsigned int player, int statLevel, float wins);
static int IsTaken(unsigned int player, int skipInjured, int numTaken, const cAwardCandidate* taken);
static void PickAllStarTeam(int league);
static void PickAtPosition(cPickList<int>* teams, cAwardCandidate* candidates, int count, int position);
static void AddAllStars(unsigned int team, const cAwardCandidate* candidates, int count);
static int PickClosers(cPickList<int>* teams, int statLevel, int count, cAwardCandidate* candidates,
                       float share, int numTaken, const cAwardCandidate* taken);

// Whether a pitcher has enough innings for an award, or a share of them: an inning for each game of
// the team that has played the most, and for a reliever a third of it. Shorter games ask for less.
int cSeasonAwards::HasEnoughInnings(int player, int statLevel, float share)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
        float innings = manager->GetPitchingAverage(PITCHING_INNINGS_PITCHED, player, statLevel);
        float inningLimit = (unsigned int)manager->GetSavedGameOptions()->mInningLimit;
        float games = GetMostGames(statLevel);
        float perGame = 0.0f;
        if (games > 0.0f) {
            if (position == POSITION_PITCHER)
                perGame = innings * 9.0f;
            else
                perGame = innings * 27.0f;
            if (perGame >= share * games * inningLimit)
                return 1;
        }
    }
    return 0;
}

// Whether a hitter has come to the plate often enough for an award, or a share of it. In spring
// training everyone has, once a game has been played.
int cSeasonAwards::HasEnoughPlateAppearances(int player, int statLevel, float share)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    float inningLimit = (unsigned int)manager->GetSavedGameOptions()->mInningLimit;
    float needed = 0.0f;
    float games = GetMostGames(statLevel);
    int isEnough;
    if (games <= 0.0f) {
        isEnough = 0;
    } else if (!cSeason::Get()->IsSpringTraining()) {
        needed = GetNeededAppearances(inningLimit, games, 3.1f, 2.0f, 1.0f);
        float appearances = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, statLevel, ALL_STAT_SPLITS);
        isEnough = appearances >= share * needed;
    } else {
        isEnough = 1;
    }
    return isEnough;
}

// The most games that a team has played at the level of a set of statistics.
float cSeasonAwards::GetMostGames(int statLevel)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cTeamList<130> teams;
    int most = 0;
    int level = GetStatSetLevel(statLevel);
    int isSeason = statLevel != 0;
    unsigned int set = GetLevelTeams(level);
    teams.Clear();
    ListTeams(&teams, set);
    unsigned int count = teams.GetCount();
    teams.Rewind();
    for (unsigned int i = 0; i < count; ++i) {
        int games = int(manager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, teams.GetPicked(), isSeason));
        if (games > most)
            most = games;
        teams.Step();
    }
    return most;
}

// Finds the players for an award and returns the first. Everyone counts when too few have played
// enough. value, if given, takes what the winner is worth.
unsigned int cSeasonAwards::Pick(int award, cPickList<int>* teams, int statLevel, int count, float* value)
{
    MEM_clear(mCandidates, sizeof(mCandidates));
    if (Rank(award, teams, statLevel, count, mCandidates, 1.0f) < count)
        Rank(award, teams, statLevel, count, mCandidates, 0.0f);
    if (value)
        *value = mCandidates[0].mValue;
    return mCandidates[0].mPlayer;
}

// Ranks the players of some teams for an award, one position after the other. A free agent can only
// be most valuable player: for that award the list of teams gets a team 0, which stands for them.
int cSeasonAwards::Rank(int award, cPickList<int>* teams, int statLevel, int count,
                        cAwardCandidate* candidates, float share)
{
    int found = 0;
    switch (award) {
    case AWARD_CY_YOUNG:
    case AWARD_GOLD_GLOVE_P:
    case AWARD_SILVER_SLUGGER_P:
        RankAtPosition(award, teams, statLevel, POSITION_PITCHER, count, candidates, share, 0);
        found = RankAtPosition(award, teams, statLevel, POSITION_RELIEVER, count, candidates, share, 0);
        break;
    case AWARD_RELIEVER:
        found = RankAtPosition(award, teams, statLevel, POSITION_RELIEVER, count, candidates, share, 0);
        break;
    case AWARD_MVP:
    case AWARD_ROOKIE: {
        cPlayerList<MAX_LEAGUE_PLAYERS> players;
        cPickList<int>* freeAgents = 0;
        ListFreeAgents(&players, 0);
        if (award == AWARD_MVP) {
            int i;
            int count = teams->GetCount();
            for (i = 0; i < count; ++i) {
                if ((*teams)[i] == 0)
                    break;
            }
            if (i == count)
                teams->Append(0);
            freeAgents = &players;
        }
        RankAtPosition(award, teams, statLevel, POSITION_PITCHER, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_RELIEVER, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_CATCHER, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_FIRST_BASE, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_SECOND_BASE, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_THIRD_BASE, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_SHORTSTOP, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_LEFT_FIELD, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_CENTER_FIELD, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_RIGHT_FIELD, count, candidates, share, freeAgents);
        RankAtPosition(award, teams, statLevel, POSITION_DESIGNATED_HITTER, count, candidates, share,
                       freeAgents);
        found = RankAtPosition(award, teams, statLevel, POSITION_OUTFIELD, count, candidates, share,
                               freeAgents);
        break;
    }
    case AWARD_SILVER_SLUGGER_DH:
        found = RankAtPosition(award, teams, statLevel, POSITION_DESIGNATED_HITTER, count, candidates, share,
                               0);
        break;
    case AWARD_GOLD_GLOVE_C:
    case AWARD_SILVER_SLUGGER_C:
        found = RankAtPosition(award, teams, statLevel, POSITION_CATCHER, count, candidates, share, 0);
        break;
    case AWARD_GOLD_GLOVE_1B:
    case AWARD_SILVER_SLUGGER_1B:
        found = RankAtPosition(award, teams, statLevel, POSITION_FIRST_BASE, count, candidates, share, 0);
        break;
    case AWARD_GOLD_GLOVE_2B:
    case AWARD_SILVER_SLUGGER_2B:
        found = RankAtPosition(award, teams, statLevel, POSITION_SECOND_BASE, count, candidates, share, 0);
        break;
    case AWARD_GOLD_GLOVE_3B:
    case AWARD_SILVER_SLUGGER_3B:
        found = RankAtPosition(award, teams, statLevel, POSITION_THIRD_BASE, count, candidates, share, 0);
        break;
    case AWARD_GOLD_GLOVE_SS:
    case AWARD_SILVER_SLUGGER_SS:
        found = RankAtPosition(award, teams, statLevel, POSITION_SHORTSTOP, count, candidates, share, 0);
        break;
    case AWARD_GOLD_GLOVE_OF:
    case AWARD_SILVER_SLUGGER_OF:
        RankAtPosition(award, teams, statLevel, POSITION_LEFT_FIELD, count, candidates, share, 0);
        RankAtPosition(award, teams, statLevel, POSITION_CENTER_FIELD, count, candidates, share, 0);
        RankAtPosition(award, teams, statLevel, POSITION_RIGHT_FIELD, count, candidates, share, 0);
        found = RankAtPosition(award, teams, statLevel, POSITION_OUTFIELD, count, candidates, share, 0);
        break;
    }
    return found;
}

// The best pitcher of some teams.
unsigned int cSeasonAwards::PickCyYoung(cPickList<int>* teams, int statLevel, float* value)
{
    return Pick(AWARD_CY_YOUNG, teams, statLevel, 1, value);
}

// Ranks the pitchers of some teams for the Cy Young award.
void cSeasonAwards::RankCyYoung(cPickList<int>* teams, int statLevel, float share, int count,
                                cAwardCandidate* candidates)
{
    Rank(AWARD_CY_YOUNG, teams, statLevel, count, candidates, share);
}

// The best relief pitcher of some teams.
unsigned int cSeasonAwards::PickReliever(cPickList<int>* teams, int statLevel, float* value)
{
    return Pick(AWARD_RELIEVER, teams, statLevel, 1, value);
}

// The most valuable player of some teams.
unsigned int cSeasonAwards::PickMVP(cPickList<int>* teams, int statLevel, float* value)
{
    return Pick(AWARD_MVP, teams, statLevel, 1, value);
}

// Ranks the players of some teams for the most valuable player award.
void cSeasonAwards::RankMVP(cPickList<int>* teams, int statLevel, float share, int count,
                            cAwardCandidate* candidates)
{
    Rank(AWARD_MVP, teams, statLevel, count, candidates, share);
}

// The best rookie of some teams.
unsigned int cSeasonAwards::PickRookie(cPickList<int>* teams, int statLevel, float* value)
{
    return Pick(AWARD_ROOKIE, teams, statLevel, 1, value);
}

// The gold glove winner of a position, or the three among the outfielders.
cAwardCandidate* cSeasonAwards::PickGoldGloves(int award, cPickList<int>* teams, int statLevel, float* value)
{
    int count = award == AWARD_GOLD_GLOVE_OF ? 3 : 1;
    Pick(award, teams, statLevel, count, value);
    return mCandidates;
}

// The silver slugger of a position, or the three among the outfielders. The designated hitter who won
// is left out, so that nobody wins twice. A place more than needed is ranked for that and cleared
// again at the end.
cAwardCandidate* cSeasonAwards::PickSilverSluggers(int award, cPickList<int>* teams, int statLevel,
                                                   float* value)
{
    Pick(AWARD_SILVER_SLUGGER_DH, teams, statLevel, 1, value);
    cAwardCandidate hitter;
    hitter.mPlayer = mCandidates[0].mPlayer;
    int count = award == AWARD_SILVER_SLUGGER_OF ? 4 : 2;
    Pick(award, teams, statLevel, count, value);
    if (award != AWARD_SILVER_SLUGGER_DH) {
        for (int i = 0; i < count - 1; ++i) {
            if (mCandidates[i].mPlayer == hitter.mPlayer) {
                for (int j = i; j < count - 1; ++j) {
                    mCandidates[j].mPlayer = mCandidates[j + 1].mPlayer;
                    mCandidates[j].mValue = mCandidates[j + 1].mValue;
                    mCandidates[j].mTeam = mCandidates[j + 1].mTeam;
                }
                break;
            }
        }
    }
    mCandidates[count - 1].mPlayer = 0;
    return mCandidates;
}

// Picks the most valuable player of the all-star game or of a series that has just ended.
unsigned int cSeasonAwards::PickSeriesMVP(int award)
{
    switch (award) {
    case AWARD_ALL_STAR_GAME:
        return PickAllStarGameMVP();
    case AWARD_NATIONAL_LEAGUE_SERIES:
        return PickNationalLeagueMVP();
    case AWARD_AMERICAN_LEAGUE_SERIES:
        return PickAmericanLeagueMVP();
    case AWARD_WORLD_SERIES:
        return PickWorldSeriesMVP();
    }
    return 0;
}

// The most valuable player who was picked before. Only the all-star game's is kept.
unsigned int cSeasonAwards::GetSeriesMVP(int award)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (award == AWARD_ALL_STAR_GAME)
        return manager->GetStoredScalar(10);
    return 0;
}

// The most valuable player of one team in the playoffs.
unsigned int cSeasonAwards::PickTeamMVP(unsigned int team)
{
    cTeamList<130> teams;
    teams.Clear();
    ListMatchup(&teams, team, team);
    return PickPlayoffMVP(&teams);
}

// Picks the most valuable player of the all-star game from the winners and keeps him in the save.
// best is not cleared first, so what was on the stack can win.
unsigned int cSeasonAwards::PickAllStarGameMVP()
{
    cAwardCandidate best;
    cDatabaseTableManager* manager = lbl_8061930C;
    cBackend* game = lbl_806192E0->mGames[0];
    cInGameTeam* away = game->GetTeam(TEAM_AWAY);
    cInGameTeam* home = game->GetTeam(TEAM_HOME);
    cInGameTeam* team = away->GetRuns() > home->GetRuns() ? away : home;
    unsigned int count = team->mRosterCount;
    unsigned int teamID = team->GetTeamID();
    for (unsigned int i = 0; i < count; ++i) {
        unsigned char row = i;
        unsigned int player = team->mPlayers.mEntries[row].mPlayerID;
        int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        float value = 0.0f;
        if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
            int wins = team->GetPitchingStat(PITCHING_WINS, row, STATS_THIS_GAME);
            int innings = team->GetPitchingStat(PITCHING_INNINGS, row, STATS_THIS_GAME);
            int saves = team->GetPitchingStat(PITCHING_SAVES, row, STATS_THIS_GAME);
            int shutouts = team->GetPitchingStat(PITCHING_SHUTOUTS, row, STATS_THIS_GAME);
            int runs = team->GetPitchingStat(PITCHING_EARNED_RUNS, row, STATS_THIS_GAME);
            int strikeouts = team->GetPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS,
                                                        STATS_THIS_GAME);
            int walks = team->GetPitchingSplitStat(PITCHING_WALKS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
            float hits = team->GetPitchingSplitAverage(PITCHING_HITS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
            value = wins * 15 + innings + strikeouts * 2 + saves * 10 + shutouts * 20 - walks - runs * 2
                    - hits;
        } else {
            int singles = team->GetBattingSplitStat(BATTING_SINGLES, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
            int doubles = team->GetBattingSplitStat(BATTING_DOUBLES, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
            int triples = team->GetBattingSplitStat(BATTING_TRIPLES, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
            int homeRuns = team->GetBattingSplitStat(BATTING_HOME_RUNS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
            int runs = team->GetBattingStat(BATTING_RUNS, row, STATS_THIS_GAME);
            int caught = team->GetBattingStat(BATTING_CAUGHT_STEALING, row, STATS_THIS_GAME);
            int errors = team->GetFieldingStat(FIELDING_ERRORS, row, STATS_THIS_GAME);
            int strikeouts = team->GetBattingSplitStat(BATTING_STRIKEOUTS, row, ALL_STAT_SPLITS,
                                                       STATS_THIS_GAME);
            int runsBattedIn = team->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, row, ALL_STAT_SPLITS,
                                                         STATS_THIS_GAME);
            int walks = team->GetBattingSplitStat(BATTING_WALKS, row, ALL_STAT_SPLITS, STATS_THIS_GAME);
            int steals = team->GetBattingStat(BATTING_STEALS, row, STATS_THIS_GAME);
            value = singles + doubles * 2 + triples * 3 + homeRuns * 4 + walks + runsBattedIn * 3 + steals * 2
                    + runs * 3 - caught - strikeouts - errors * 2;
        }
        AddCandidate(value, &best, 1, player, teamID);
    }
    manager->SetStoredScalar(10, best.mPlayer);
    return manager->GetStoredScalar(10);
}

// The most valuable player of the National League's playoffs.
unsigned int cSeasonAwards::PickNationalLeagueMVP()
{
    cTeamList<130> teams;
    ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
    return PickPlayoffMVP(&teams);
}

// The most valuable player of the American League's playoffs.
unsigned int cSeasonAwards::PickAmericanLeagueMVP()
{
    cTeamList<130> teams;
    ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
    return PickPlayoffMVP(&teams);
}

// The most valuable player of the World Series, from the winners of the game that ended it.
unsigned int cSeasonAwards::PickWorldSeriesMVP()
{
    cBackend* game = lbl_806192E0->mGames[0];
    cInGameTeam* away = game->GetTeam(TEAM_AWAY);
    cInGameTeam* home = game->GetTeam(TEAM_HOME);
    int awayRuns = away->GetRuns();
    int homeRuns = home->GetRuns();
    cTeamList<130> teams;
    cInGameTeam* winner = awayRuns > homeRuns ? away : home;
    unsigned int team = winner->GetTeamID();
    teams.Clear();
    ListMatchup(&teams, team, team);
    return PickPlayoffMVP(&teams);
}

// The most valuable player of some teams by what they did in the playoffs.
unsigned int cSeasonAwards::PickPlayoffMVP(cPickList<int>* teams)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    MEM_clear(mCandidates, sizeof(mCandidates));
    teams->First();
    for (unsigned int i = 0; i < teams->GetCount(); ++i, teams->Step()) {
        unsigned int team = teams->Get();
        if (team != 0) {
            unsigned int count = manager->CountTeamPlayers(team);
            for (unsigned int j = 0; j < count; ++j) {
                int player = manager->GetTeamPlayer(team, j);
                int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
                float value = 0.0f;
                if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
                    int wins = manager->GetPitchingStat(PITCHING_WINS, player, STATS_THIS_YEAR);
                    int innings = manager->GetPitchingStat(PITCHING_INNINGS, player, STATS_THIS_YEAR);
                    int saves = manager->GetPitchingStat(PITCHING_SAVES, player, STATS_THIS_YEAR);
                    int shutouts = manager->GetPitchingStat(PITCHING_SHUTOUTS, player, STATS_THIS_YEAR);
                    int runs = manager->GetPitchingStat(PITCHING_EARNED_RUNS, player, STATS_THIS_YEAR);
                    int strikeouts = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, STATS_THIS_YEAR,
                                                                   ALL_STAT_SPLITS);
                    int walks = manager->GetPitchingSplitStat(PITCHING_WALKS, player, STATS_THIS_YEAR, ALL_STAT_SPLITS);
                    float hits = manager->GetPitchingSplitAverage(PITCHING_HITS, player, STATS_THIS_YEAR,
                                                                  ALL_STAT_SPLITS);
                    value = wins * 15 + innings + strikeouts * 2 + saves * 10 + shutouts * 20 - walks - runs * 2
                            - hits;
                } else {
                    int singles = manager->GetBattingSplitStat(BATTING_SINGLES, player, STATS_THIS_YEAR,
                                                               ALL_STAT_SPLITS);
                    int doubles = manager->GetBattingSplitStat(BATTING_DOUBLES, player, STATS_THIS_YEAR,
                                                               ALL_STAT_SPLITS);
                    int triples = manager->GetBattingSplitStat(BATTING_TRIPLES, player, STATS_THIS_YEAR,
                                                               ALL_STAT_SPLITS);
                    int homeRuns = manager->GetBattingSplitStat(BATTING_HOME_RUNS, player, STATS_THIS_YEAR,
                                                                ALL_STAT_SPLITS);
                    int runs = manager->GetBattingStat(BATTING_RUNS, player, STATS_THIS_YEAR);
                    int caught = manager->GetBattingStat(BATTING_CAUGHT_STEALING, player, STATS_THIS_YEAR);
                    int errors = manager->ReadAuxiliarySlotIntByKey(FIELDING_ERRORS, player, 1);
                    int strikeouts = manager->GetBattingSplitStat(BATTING_STRIKEOUTS, player, STATS_THIS_YEAR,
                                                                  ALL_STAT_SPLITS);
                    int runsBattedIn = manager->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, STATS_THIS_YEAR,
                                                                    ALL_STAT_SPLITS);
                    int walks = manager->GetBattingSplitStat(BATTING_WALKS, player, STATS_THIS_YEAR, ALL_STAT_SPLITS);
                    int steals = manager->GetBattingStat(BATTING_STEALS, player, STATS_THIS_YEAR);
                    value = singles + doubles * 2 + triples * 3 + homeRuns * 4 + walks + runsBattedIn * 3 + steals * 2
                            + runs * 3 - caught - strikeouts - errors * 2;
                }
                AddCandidate(value, mCandidates, 1, player, team);
            }
        }
    }
    return mCandidates[0].mPlayer;
}

// Writes the awards of the user's league into the list of honors, as far as the user's players win
// them. The pitchers' silver slugger is only given in the National League and the designated
// hitters' in the American.
void cSeasonAwards::GiveSeasonAwards()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0));
    int league = lbl_8061930C->ReadLookupIntByKey(0, team);
    cTeamList<130> teams;
    int award;
    if (league == 0)
        ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
    else
        ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
    AddAward(AWARD_CY_YOUNG, PickCyYoung(&teams, 1, 0));
    AddAward(AWARD_RELIEVER, PickReliever(&teams, 1, 0));
    for (award = AWARD_GOLD_GLOVE_P; award <= AWARD_GOLD_GLOVE_OF; ++award) {
        if (award == AWARD_GOLD_GLOVE_OF) {
            cAwardCandidate* winners = PickGoldGloves(award, &teams, 1, 0);
            AddAward(award, winners[0].mPlayer);
            AddAward(award, winners[1].mPlayer);
            AddAward(award, winners[2].mPlayer);
        } else {
            AddAward(award, PickGoldGloves(award, &teams, 1, 0)->mPlayer);
        }
    }
    for (award = AWARD_SILVER_SLUGGER_P; award <= AWARD_SILVER_SLUGGER_OF; ++award) {
        switch (award) {
        case AWARD_SILVER_SLUGGER_P:
            if (league == 1)
                AddAward(award, PickSilverSluggers(award, &teams, 1, 0)->mPlayer);
            break;
        case AWARD_SILVER_SLUGGER_DH:
            if (league == 0)
                AddAward(award, PickSilverSluggers(award, &teams, 1, 0)->mPlayer);
            break;
        case AWARD_SILVER_SLUGGER_OF: {
            cAwardCandidate* winners = PickSilverSluggers(award, &teams, 1, 0);
            AddAward(award, winners[0].mPlayer);
            AddAward(award, winners[1].mPlayer);
            AddAward(award, winners[2].mPlayer);
            break;
        }
        default:
            AddAward(award, PickSilverSluggers(award, &teams, 1, 0)->mPlayer);
            break;
        }
    }
    AddAward(AWARD_ROOKIE, PickRookie(&teams, 1, 0));
    AddAward(AWARD_MVP, PickMVP(&teams, 1, 0));
}

// Writes a division series into the list of honors when the user's club has just won it.
void cSeasonAwards::GiveDivisionTitle()
{
    if (cSeason::Get()->GetPlayoffRound() == 1) {
        cDatabaseTableManager* manager = lbl_8061930C;
        unsigned int team = manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0));
        int wins = int(manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1));
        if (wins == 3)
            AddTitle(HONOR_DIVISION_SERIES, team);
    }
}

// Writes a league championship into the list of honors when the user's club has just won it.
void cSeasonAwards::GiveLeagueTitle()
{
    if (cSeason::Get()->GetPlayoffRound() == 2) {
        cDatabaseTableManager* manager = lbl_8061930C;
        unsigned int team = manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0));
        int wins = int(manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1));
        if (wins == 7)
            AddTitle(HONOR_LEAGUE_SERIES, team);
    }
}

// Writes the World Series and its most valuable player into the list of honors when the user's club
// has just won it.
void cSeasonAwards::GiveWorldTitle()
{
    if (cSeason::Get()->GetPlayoffRound() == 10) {
        cDatabaseTableManager* manager = lbl_8061930C;
        unsigned int team = manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0));
        int wins = int(manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1));
        unsigned int player = PickSeriesMVP(AWARD_WORLD_SERIES);
        if (wins == 11) {
            AddAward(AWARD_WORLD_SERIES, player);
            AddTitle(HONOR_WORLD_SERIES, team);
        }
    }
}

// Writes an award into the user's list of honors, with the year and the player, if the player is one
// of the user's.
void cSeasonAwards::AddAward(int award, unsigned int player)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0));
    if (manager->IsOnTeam(player, team)) {
        int row = manager->GetSelectedStoredRow();
        int year = GetDayDate(cSeason::Get()->GetCurrentDay()).year;
        int kind = HONOR_ENTRY_WORLD_SERIES;
        if (row != -1) {
            if (award >= AWARD_GOLD_GLOVE_P && award <= AWARD_GOLD_GLOVE_OF) {
                kind = HONOR_ENTRY_GOLD_GLOVE;
            } else if (award >= AWARD_SILVER_SLUGGER_P && award <= AWARD_SILVER_SLUGGER_OF) {
                kind = HONOR_ENTRY_SILVER_SLUGGER;
            } else {
                switch (award) {
                case AWARD_MVP:
                    kind = HONOR_ENTRY_MVP;
                    break;
                case AWARD_CY_YOUNG:
                    kind = HONOR_ENTRY_CY_YOUNG;
                    break;
                case AWARD_RELIEVER:
                    kind = HONOR_ENTRY_RELIEVER;
                    break;
                case AWARD_ROOKIE:
                    kind = HONOR_ENTRY_ROOKIE;
                    break;
                case AWARD_ALL_STAR_GAME:
                    kind = HONOR_ENTRY_ALL_STAR_MVP;
                    break;
                case AWARD_WORLD_SERIES:
                    kind = HONOR_ENTRY_WORLD_SERIES_MVP;
                    break;
                }
            }
            manager->AppendRowSectionEntry(row, kind, year, team, player);
        }
    }
}

// Writes a title into the user's list of honors if the user's club won it.
void cSeasonAwards::AddTitle(int title, unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (team == manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0))) {
        int row = manager->GetSelectedStoredRow();
        int year = GetDayDate(cSeason::Get()->GetCurrentDay()).year;
        int kind = HONOR_ENTRY_WORLD_SERIES;
        if (row != -1) {
            switch (title) {
            case HONOR_WORLD_SERIES:
                kind = HONOR_ENTRY_WORLD_SERIES;
                break;
            case HONOR_LEAGUE_SERIES:
                kind = HONOR_ENTRY_LEAGUE_SERIES;
                break;
            case HONOR_DIVISION_SERIES:
                kind = HONOR_ENTRY_DIVISION_SERIES;
                break;
            }
            manager->AppendRowSectionEntry(row, kind, year, team, 0);
        }
    }
}

// Who wins an award in a league. The outfielders' awards have three winners, and place says which.
unsigned int cSeasonAwards::GetWinner(int award, int league, int place)
{
    unsigned int set = league == 0 ? TEAMS_AMERICAN_LEAGUE : TEAMS_NATIONAL_LEAGUE;
    cTeamList<130> teams;
    switch (award) {
    case AWARD_ALL_STAR_GAME:
        return GetSeriesMVP(AWARD_ALL_STAR_GAME);
    case AWARD_WORLD_SERIES:
        return PickWorldSeriesMVP();
    case AWARD_MVP:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickMVP(&teams, 1, 0);
    case AWARD_CY_YOUNG:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickCyYoung(&teams, 1, 0);
    case AWARD_ROOKIE:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickRookie(&teams, 1, 0);
    case AWARD_RELIEVER:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickReliever(&teams, 1, 0);
    case AWARD_SILVER_SLUGGER_P:
    case AWARD_SILVER_SLUGGER_DH:
    case AWARD_SILVER_SLUGGER_C:
    case AWARD_SILVER_SLUGGER_1B:
    case AWARD_SILVER_SLUGGER_2B:
    case AWARD_SILVER_SLUGGER_3B:
    case AWARD_SILVER_SLUGGER_SS:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickSilverSluggers(award, &teams, 1, 0)->mPlayer;
    case AWARD_SILVER_SLUGGER_OF:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickSilverSluggers(AWARD_SILVER_SLUGGER_OF, &teams, 1, 0)[place].mPlayer;
    case AWARD_GOLD_GLOVE_P:
    case AWARD_GOLD_GLOVE_C:
    case AWARD_GOLD_GLOVE_1B:
    case AWARD_GOLD_GLOVE_2B:
    case AWARD_GOLD_GLOVE_3B:
    case AWARD_GOLD_GLOVE_SS:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickGoldGloves(award, &teams, 1, 0)->mPlayer;
    case AWARD_GOLD_GLOVE_OF:
        ListTeams(&teams, TEAMS_IN_LEAGUES | set);
        return PickGoldGloves(AWARD_GOLD_GLOVE_OF, &teams, 1, 0)[place].mPlayer;
    }
    return 0;
}

// Ranks the players of one position for an award. The designated hitters are found by the lineups.
int cSeasonAwards::RankAtPosition(int award, cPickList<int>* teams, int statLevel, int position, int count,
                                  cAwardCandidate* candidates, float share, cPickList<int>* freeAgents)
{
    int found;
    if (award != AWARD_SILVER_SLUGGER_DH)
        found = RankPlayers(award, teams, statLevel, position, count, candidates, share, 0, 0, 0, freeAgents);
    else
        found = RankDesignatedHitters(teams, statLevel, count, candidates, share, 0, 0);
    return found;
}

// Ranks the players of one position for an all-star team. The ones who are hurt or already on it are
// left out.
static int PickAllStars(cPickList<int>* teams, int statLevel, int position, int count,
                        cAwardCandidate* candidates, float share, int numTaken, const cAwardCandidate* taken)
{
    return RankPlayers(AWARD_ALL_STAR_TEAM, teams, statLevel, position, count, candidates, share, 1,
                       numTaken, taken, 0);
}

// Fills the places that are left at a position of an all-star team with healthy players drawn by lot.
static int FillAllStars(cPickList<int>* teams, int statLevel, int position, int count,
                        cAwardCandidate* candidates)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cRandomGenerator random;
    int missing = count;
    for (int i = 0; i < count; ++i) {
        if (candidates[i].mPlayer != 0)
            --missing;
    }
    if (missing == 0)
        return count;
    teams->First();
    random.SetSeed(rand());
    while (missing > 0) {
        cPlayerList<40> players;
        unsigned int turn = random.Random(teams->GetCount(), 0, 0);
        teams->SetPosition(turn);
        ListPlayersAtPosition(&players, teams->Get(), position, 1);
        players.Rewind();
        if (players.GetCount() == 0)
            continue;
        players.SetPosition(random.Random(players.GetCount(), 0, 0));
        unsigned int player = players.GetPicked();
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player) > 0)
            continue;
        int i;
        for (i = 0; i < count; ++i) {
            if (candidates[i].mPlayer == player)
                break;
        }
        if (i == count) {
            candidates[count - missing].mPlayer = player;
            candidates[count - missing].mTeam = teams->Get();
            candidates[count - missing].mValue = 0.0f;
            --missing;
        }
    }
    return CountCandidates(candidates, count);
}

// Picks the two all-star teams and tells the goals of the user's owner.
void PickAllStarTeams()
{
    PickAllStarTeam(0);
    PickAllStarTeam(1);
    cTeamGoals goals(lbl_8061930C->GetLabelRowWord(0), lbl_8061930C);
    goals.OnAllStars();
}

// Picks the all-star team of a league: two players for each position of the infield and two catchers,
// six outfielders, five starters and four relievers, the closers before the others. The injuries
// they had are cleared. The team is managed by the manager of the club with the worst record, which
// the sort puts first.
static void PickAllStarTeam(int league)
{
    cAwardCandidate picks[6];
    cDatabaseTableManager* manager = lbl_8061930C;
    cTeamList<130> teams;
    cPickListOf<int, 250> players;
    switch (league) {
    case 0:
        ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
        break;
    case 1:
        ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
        break;
    }
    teams.Rewind();
    unsigned int team = GetAllStarTeam(league);
    manager->ClearRoster(team, 0);
    PickAtPosition(&teams, picks, 2, POSITION_CATCHER);
    AddAllStars(team, picks, 2);
    PickAtPosition(&teams, picks, 2, POSITION_FIRST_BASE);
    AddAllStars(team, picks, 2);
    PickAtPosition(&teams, picks, 2, POSITION_SECOND_BASE);
    AddAllStars(team, picks, 2);
    PickAtPosition(&teams, picks, 2, POSITION_THIRD_BASE);
    AddAllStars(team, picks, 2);
    PickAtPosition(&teams, picks, 2, POSITION_SHORTSTOP);
    AddAllStars(team, picks, 2);

    MEM_clear(picks, sizeof(picks));
    PickAllStars(&teams, 1, POSITION_LEFT_FIELD, 6, picks, 1.0f, 0, 0);
    PickAllStars(&teams, 1, POSITION_CENTER_FIELD, 6, picks, 1.0f, 0, 0);
    PickAllStars(&teams, 1, POSITION_RIGHT_FIELD, 6, picks, 1.0f, 0, 0);
    int found = PickAllStars(&teams, 1, POSITION_OUTFIELD, 6, picks, 1.0f, 0, 0);
    PickAllStars(&teams, 0, POSITION_LEFT_FIELD, 6 - found, &picks[found], 1.0f, found, picks);
    PickAllStars(&teams, 0, POSITION_CENTER_FIELD, 6 - found, &picks[found], 1.0f, found, picks);
    PickAllStars(&teams, 0, POSITION_RIGHT_FIELD, 6 - found, &picks[found], 1.0f, found, picks);
    found += PickAllStars(&teams, 0, POSITION_OUTFIELD, 6 - found, &picks[found], 1.0f, found, picks);
    while (found < 6) {
        found = FillAllStars(&teams, 1, POSITION_LEFT_FIELD, Min(found + 1, 6), picks);
        found = FillAllStars(&teams, 1, POSITION_CENTER_FIELD, Min(found + 1, 6), picks);
        found = FillAllStars(&teams, 1, POSITION_RIGHT_FIELD, Min(found + 1, 6), picks);
        found = FillAllStars(&teams, 1, POSITION_OUTFIELD, Min(found + 1, 6), picks);
    }
    AddAllStars(team, picks, 6);

    PickAtPosition(&teams, picks, 5, POSITION_PITCHER);
    AddAllStars(team, picks, 5);

    MEM_clear(picks, sizeof(picks));
    found = PickClosers(&teams, 1, 4, picks, 1.0f, 0, 0);
    found += PickClosers(&teams, 0, 4 - found, &picks[found], 1.0f, found, picks);
    found += PickAllStars(&teams, 1, POSITION_RELIEVER, 4 - found, &picks[found], 1.0f, found, picks);
    PickAllStars(&teams, 0, POSITION_RELIEVER, 4 - found, &picks[found], 1.0f, found, picks);
    FillAllStars(&teams, 1, POSITION_RELIEVER, 4, picks);
    AddAllStars(team, picks, 4);

    ListTeamPlayers(&players, team);
    for (unsigned int i = 0; i < players.GetCount(); ++i) {
        unsigned int player = players[i];
        manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player, 0);
        manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player, 0);
    }
    RebuildTeam(team);

    SortTeamsByWins(&teams, 0);
    teams.Rewind();
    unsigned int organization = manager->GetOrganization(team);
    unsigned int first = manager->GetOrganization(teams.GetPicked());
    manager->WritePayloadIntByKey(4, organization, manager->ReadPayloadReferenceByKey(4, first));
}

// Picks the all-stars of a position by this season's statistics, then last season's, then by lot.
static void PickAtPosition(cPickList<int>* teams, cAwardCandidate* candidates, int count, int position)
{
    MEM_clear(candidates, count * sizeof(cAwardCandidate));
    int found = PickAllStars(teams, 1, position, count, candidates, 1.0f, 0, 0);
    PickAllStars(teams, 0, position, count - found, &candidates[found], 1.0f, found, candidates);
    FillAllStars(teams, 1, position, count, candidates);
}

// Puts players on an all-star team.
static void AddAllStars(unsigned int team, const cAwardCandidate* candidates, int count)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int i = 0; i < count; ++i)
        manager->AddTeamPlayer(team, candidates[i].mPlayer);
}

// Ranks the relievers of some teams by saves alone.
static int PickClosers(cPickList<int>* teams, int statLevel, int count, cAwardCandidate* candidates,
                       float share, int numTaken, const cAwardCandidate* taken)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerList<40> players;
    if (count == 0)
        return 0;
    teams->First();
    for (unsigned int i = 0; i < teams->GetCount(); ++i, teams->Step()) {
        unsigned int team = teams->Get();
        players.Clear();
        ListTeamPlayersAtPosition(&players, team, POSITION_RELIEVER);
        players.Rewind();
        for (unsigned int j = 0; j < players.GetCount(); ++j, players.Step()) {
            unsigned int player = players.GetPicked();
            float saves = manager->GetPitchingStat(PITCHING_SAVES, player, statLevel);
            if (!IsTaken(player, 1, numTaken, taken) && saves != 0.0f)
                AddCandidate(saves, candidates, count, player, team);
        }
    }
    return CountCandidates(candidates, count);
}

// Whether a player was not yet thirty on the first of March, for the rookie award.
static int IsYoung(unsigned int player)
{
    int day = cSeason::Get()->GetDay();
    PackedCalendarDate opening;
    opening.day = 1;
    opening.month = 3;
    opening.year = GetDayDate(day).year;
    int birthDay = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, player);
    return GetAgeOnDay(birthDay, GetDayNumber(opening)) <= 29;
}

// Ranks the players of one position for an award or an all-star team, and adds them to the candidates
// in order. A player needs enough innings or plate appearances, or the given share of them, and a
// rookie must be in his first season of more than 15 games as a pitcher or 30 as a hitter. What
// counts is fielding for a gold glove, saves and wins for a reliever, and otherwise a mix of the
// season's statistics, the player's potential and the wins of his team. An all-star pitcher needs all
// the innings whatever the share is, because both sides of the comparison are halved for him. For the
// relievers' award any innings will do.
static int RankPlayers(int award, cPickList<int>* teams, int statLevel, int position, int count,
                       cAwardCandidate* candidates, float share, int skipInjured, int numTaken,
                       const cAwardCandidate* taken, cPickList<int>* freeAgents)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    float inningLimit;
    cPlayerList<MAX_LEAGUE_PLAYERS> players;
    if (count == 0)
        return 0;
    inningLimit = (unsigned int)manager->GetSavedGameOptions()->mInningLimit;
    teams->First();
    for (unsigned int i = 0; i < teams->GetCount(); ++i, teams->Step()) {
        unsigned int team = teams->Get();
        if (team != 0) {
            players.Clear();
            ListTeamPlayersAtPosition(&players, team, position);
            players.Rewind();
        } else if (freeAgents) {
            players.Clear();
            players.AppendList(*freeAgents);
            players.Rewind();
        } else {
            continue;
        }
        for (unsigned int j = 0; j < players.GetCount(); ++j, players.Step()) {
            SYNCTASK_run(0);
            unsigned int player = players.GetPicked();
            float wins;
            float losses;
            float value = 0.0f;
            if (IsTaken(player, skipInjured, numTaken, taken))
                continue;
            if (award == AWARD_ROOKIE && !IsYoung(player))
                continue;
            if (team == 0) {
                wins = 81.0f;
                losses = 81.0f;
            } else {
                int isSeason = statLevel != 0;
                wins = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, isSeason);
                losses = manager->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, isSeason);
            }
            if (award >= AWARD_GOLD_GLOVE_P && award <= AWARD_GOLD_GLOVE_OF) {
                float innings;
                float perGame;
                float fielding;
                float range;
                if (award == AWARD_GOLD_GLOVE_P) {
                    innings = manager->GetPitchingStat(PITCHING_INNINGS, player, statLevel);
                    if (innings == 0.0f)
                        continue;
                    perGame = innings * 9.0f / inningLimit;
                    if (perGame < share * (wins + losses))
                        continue;
                } else {
                    float needed = GetNeededAppearances(inningLimit, wins + losses, 2.0f, 1.5f, 1.0f);
                    float appearances = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, statLevel,
                                                    ALL_STAT_SPLITS);
                    if (appearances < share * needed)
                        continue;
                }
                fielding = manager->ReadAuxiliarySlotFloatByKey(1, player, statLevel);
                range = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_FIELDING, player);
                value = fielding * 1000.0f + (range * 5.0f + 25.0f);
            } else if (award >= AWARD_SILVER_SLUGGER_P && award <= AWARD_SILVER_SLUGGER_OF) {
                float needed;
                float appearances = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, statLevel,
                                                ALL_STAT_SPLITS);
                if (award == AWARD_SILVER_SLUGGER_P)
                    needed = GetNeededAppearances(inningLimit, wins + losses, 0.25f, 0.15f, 0.05f);
                else
                    needed = GetNeededAppearances(inningLimit, wins + losses, 3.1f, 2.0f, 1.0f);
                if (appearances < share * needed)
                    continue;
                value = GetBattingScore(player, statLevel, wins);
            } else if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
                float innings = manager->GetPitchingStat(PITCHING_INNINGS, player, statLevel);
                float perGame = 0.0f;
                if (innings == 0.0f)
                    continue;
                if (award == AWARD_RELIEVER) {
                    perGame = share * (wins + losses);
                } else if (award == AWARD_ROOKIE) {
                    perGame = innings * 18.0f / inningLimit;
                } else if (award == AWARD_ALL_STAR_TEAM) {
                    share = 0.5f;
                    if (position == POSITION_PITCHER)
                        perGame = innings * 4.5f / inningLimit;
                    else
                        perGame = innings * 13.5f / inningLimit;
                } else if (position == POSITION_PITCHER) {
                    perGame = innings * 9.0f / inningLimit;
                } else {
                    perGame = innings * 27.0f / inningLimit;
                }
                if (perGame < share * (wins + losses))
                    continue;
                float won = manager->GetPitchingStat(PITCHING_WINS, player, statLevel);
                float saves = manager->GetPitchingStat(PITCHING_SAVES, player, statLevel);
                if (award == AWARD_ROOKIE) {
                    int careerGames = manager->ReadExtendedTailIntByKey(CAREER_PITCHER_GAMES, player);
                    int games = manager->GetPitchingStat(PITCHING_GAMES, player, statLevel);
                    if (careerGames <= 15 || careerGames - games > 15)
                        continue;
                }
                if (award == AWARD_RELIEVER
                    || (award == AWARD_ALL_STAR_TEAM && position == POSITION_RELIEVER)) {
                    float lost = manager->GetPitchingStat(PITCHING_LOSSES, player, statLevel);
                    float blown = manager->GetPitchingStat(PITCHING_BLOWN_SAVES, player, statLevel);
                    value = won * 2.0f + saves * 3.0f - lost * 2.0f - blown * 2.0f;
                } else {
                    float strikeouts = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, statLevel,
                                                   ALL_STAT_SPLITS);
                    float percentage = manager->GetPitchingAverage(PITCHING_WIN_PERCENTAGE, player, statLevel);
                    float runAverage = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, statLevel);
                    float potential = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
                    value = won * 10.0f + strikeouts / innings * 50.0f + percentage * 100.0f + saves * 3.0f
                            + innings * 0.33333334f - runAverage * 50.0f + potential * 10.0f + wins;
                }
            } else {
                float needed = 0.0f;
                if (award == AWARD_ROOKIE)
                    needed = GetNeededAppearances(inningLimit, wins + losses, 2.0f, 1.5f, 1.0f);
                else if (award == AWARD_ALL_STAR_TEAM)
                    needed = GetNeededAppearances(inningLimit, wins + losses, 1.5f, 1.0f, 0.5f);
                else
                    needed = GetNeededAppearances(inningLimit, wins + losses, 3.1f, 2.0f, 1.0f);
                float appearances = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, statLevel,
                                                ALL_STAT_SPLITS);
                if (appearances < share * needed)
                    continue;
                if (award == AWARD_ROOKIE) {
                    int careerGames = manager->ReadAuxiliaryTailIntByKey(CAREER_GAMES, player);
                    int games = manager->GetBattingStat(BATTING_GAMES, player, statLevel);
                    if (careerGames <= 30 || careerGames - games > 30)
                        continue;
                }
                value = GetBattingScore(player, statLevel, wins);
            }
            AddCandidate(value, candidates, count, player, team);
        }
    }
    return CountCandidates(candidates, count);
}

// Ranks the players who bat for the pitcher in two of the lineups of each team, for the silver
// slugger of the designated hitters.
static int RankDesignatedHitters(cPickList<int>* teams, int statLevel, int count,
                                 cAwardCandidate* candidates, float share, int numTaken,
                                 const cAwardCandidate* taken)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (count == 0)
        return 0;
    float inningLimit = (unsigned int)manager->GetSavedGameOptions()->mInningLimit;
    teams->First();
    for (unsigned int i = 0; i < teams->GetCount(); ++i, teams->Step()) {
        unsigned int team = teams->Get();
        for (unsigned int lineup = 0; lineup < 2; ++lineup) {
            float wins;
            float losses;
            float value;
            unsigned int player = manager->GetFielder(team, lineup != 0 ? 2 : 0, POSITION_DESIGNATED_HITTER);
            value = 0.0f;
            if (IsTaken(player, 0, numTaken, taken))
                continue;
            int isSeason = statLevel != 0;
            wins = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, isSeason);
            losses = manager->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, isSeason);
            float needed;
            float appearances = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, statLevel,
                                            ALL_STAT_SPLITS);
            needed = GetNeededAppearances(inningLimit, wins + losses, 3.1f, 2.0f, 1.0f);
            if (appearances < share * needed)
                continue;
            value = GetBattingScore(player, statLevel, wins);
            AddCandidate(value, candidates, count, player, team);
        }
    }
    return CountCandidates(candidates, count);
}

// Adds a player to the candidates, who stay in order with the best first. The last one drops out.
static void AddCandidate(float value, cAwardCandidate* candidates, int count, unsigned int player,
                         unsigned int team)
{
    for (int i = 0; i < count; ++i) {
        if (candidates[i].mPlayer == 0 || value > candidates[i].mValue) {
            for (int j = count - 1; j > i; --j)
                candidates[j] = candidates[j - 1];
            candidates[i].mPlayer = player;
            candidates[i].mTeam = team;
            candidates[i].mValue = value;
            break;
        }
        if (candidates[i].mPlayer == player)
            break;
    }
}

// How many places among the candidates are filled.
static int CountCandidates(const cAwardCandidate* candidates, int count)
{
    int found = 0;
    for (int i = 0; i < count; ++i) {
        if (candidates[i].mPlayer != 0)
            ++found;
    }
    return found;
}

// How many times a hitter has to come to the plate for a number of games: the first number for each
// game of nine innings, the second for more than three innings, and else the third.
static float GetNeededAppearances(float innings, float games, float full, float middle, float low)
{
    if (innings == 9.0f)
        return full * games;
    if (innings > 3.0f)
        return middle * games;
    return low * games;
}

// What a hitter is worth: his season, his potential and the wins of his team.
static float GetBattingScore(unsigned int player, int statLevel, float wins)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    float runs = manager->GetBattingStat(BATTING_RUNS, player, statLevel);
    float runsBattedIn = manager->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, statLevel, ALL_STAT_SPLITS);
    float onBase = manager->GetBattingAverage(BATTING_ON_BASE, player, statLevel, ALL_STAT_SPLITS);
    float slugging = manager->GetBattingAverage(BATTING_SLUGGING, player, statLevel, ALL_STAT_SPLITS);
    float steals = manager->GetBattingStat(BATTING_STEALS, player, statLevel);
    float potential = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
    return slugging * 100.0f + onBase * 100.0f + runsBattedIn + runs + steals + potential * 10.0f + wins;
}

// Whether a player has been picked before or, for an all-star team, is hurt.
static int IsTaken(unsigned int player, int skipInjured, int numTaken, const cAwardCandidate* taken)
{
    for (int i = 0; i < numTaken; ++i) {
        if (player == taken[i].mPlayer)
            return 1;
    }
    if (skipInjured && lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player) > 0)
        return 1;
    return 0;
}

// Sets the budgets of all the franchises to a tenth more than they pay now.
void SetBudgets()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountPayloadRows();
    for (unsigned int row = 0; row < count; ++row) {
        if (manager->ReadPayloadIntByRow(ORG_IS_FRANCHISE, row))
            SetBudget(manager->GetPayloadRowKey(row));
    }
}

// Gives an organization a tenth more than it pays. The table counts from the lowest salary instead of from
// nothing.
void SetBudget(unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    float budget = manager->GetPayroll(organization) * 1.1f;
    budget -= manager->mSalaryBase;
    manager->WritePayloadValueByKey(ORG_BUDGET, organization, (int)(budget / manager->mMoneyStep));
}

// Changes the budgets of the major league's organizations for the next year, with or without the first user's.
void ChangeBudgets(int withoutUser)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int i = 0;
    unsigned int user = manager->GetLabelRowWord(0);
    cTeamList<130> teams;
    ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_MAJORS);
    unsigned int count = teams.GetCount();
    for (; i < count; ++i) {
        unsigned int organization = manager->GetOrganization(teams[i]);
        if (!withoutUser || organization != user)
            ChangeBudget(organization);
    }
}

// Changes the first user's budget.
int ChangeUserBudget()
{
    return ChangeBudget(lbl_8061930C->GetLabelRowWord(0));
}

// By the club's tier in what it pays and the manager's rating from 0 to 10, in steps of money. 0 is a manager
// without a rating.
extern const int kBudgetChanges[6][11];
// What the organizations that are not the user's get.
extern int gComputerBudgetChange;

// The change is the user's by the manager's rating, and always the same for the others. A budget cannot get below
// 0. Returns the change in steps.
int ChangeBudget(unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int user = manager->GetLabelRowWord(0);
    int rating = GetManagerRating();
    int tier = manager->ReadLookupIntByKey(TEAM_PAYROLL_TIER, manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization));
    int change = kBudgetChanges[tier][rating];
    if (organization == user) {
        if (rating == 0)
            change = 0;
    } else {
        change = gComputerBudgetChange;
    }
    int budget = manager->GetMoneySteps(manager->GetBudget(organization)) + change;
    if (budget < 0)
        budget = 0;
    manager->WritePayloadValueByKey(ORG_BUDGET, organization, budget);
    return change;
}

// Starts over with empty rosters for the clubs that take part.
void cDraftStrategy::Start()
{
    cPickList<int>* turns = cSeason::Get()->GetDraftTurns();
    mNumTeams = turns->GetCount();
    for (unsigned int i = 0; i < mNumTeams; ++i) {
        unsigned int team = (*turns)[i];
        mTeams[i].Start(team);
    }
}

// The player for the club whose turn it is.
unsigned int cDraftStrategy::ChoosePlayer(int unk)
{
    unsigned int team = cSeason::Get()->GetDraft()->mTurns.GetPicked();
    for (unsigned int i = 0; i < mNumTeams; ++i) {
        if (mTeams[i].IsOf(team))
            return mTeams[i].ChoosePlayer(unk);
    }
    return 0;
}

// Starts over with an empty roster for a club.
void cDraftRoster::Start(unsigned int team)
{
    mTeam = team;
    mNumFilled = 0;
    for (int i = 0; i < kNumPlaces; ++i)
        mIsFilled[i] = 0;
}

// Picks the best player who is left for one of the empty places of the roster. When nobody fits the
// place, a pitcher or a hitter as it needs will do, then any hitter, then any pitcher.
unsigned int cDraftRoster::ChoosePlayer(int)
{
    cPlayerDraft* draft = cSeason::Get()->GetDraft();
    cPickList<int>* players = cSeason::Get()->GetDraftPlayers();
    cDatabaseTableManager* manager = lbl_8061930C;
    int round = draft->mRound % cPlayerDraft::kRoundsPerLevel;
    if (mNumFilled < round && mNumFilled == 0)
        FillFromPicks();
    unsigned int best = 0;
    int place = ChoosePlace();
    float bestOverall = 0.0f;
    for (int pass = 0; pass < 4; ++pass) {
        for (unsigned int i = 0; i < players->GetCount(); ++i) {
            if (draft->IsPicked(i))
                continue;
            unsigned int player = (*players)[i];
            if (pass == 0) {
                if (!IsFor(player, place))
                    continue;
            } else if (pass == 1) {
                if (!IsSideFor(player, place))
                    continue;
            } else if (pass == 2) {
                if (manager->IsPitcher(player) == 1)
                    continue;
            } else if (pass == 3) {
                if (manager->IsPitcher(player) == 0)
                    continue;
            }
            float overall = GetPlayerOverall(player, 0);
            if ((best == 0 || overall > bestOverall) && draft->CheckPlayer(player) == 0) {
                best = player;
                bestOverall = overall;
            }
        }
        if (best != 0)
            break;
    }
    mIsFilled[place] = 1;
    ++mNumFilled;
    return best;
}

// Whether a player fits a place of the roster.
int cDraftRoster::IsFor(unsigned int player, int place)
{
    return IsNeeded(player, kRosterNeeds[place]);
}

// Whether a player is on the side that a place needs, pitchers or hitters.
int cDraftRoster::IsSideFor(unsigned int player, int place)
{
    return IsSideNeeded(player, kRosterNeeds[place]);
}

// Whether a player is what a place asks for.
int cDraftRoster::IsNeeded(unsigned int player, int need)
{
    if (!IsSideNeeded(player, need))
        return 0;
    cDatabaseTableManager* manager = lbl_8061930C;
    int isNeeded = 0;
    int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
    switch (need) {
    case DRAFT_NEED_CATCHER:
        isNeeded = position == POSITION_CATCHER;
        break;
    case DRAFT_NEED_FIRST_BASE:
        isNeeded = position == POSITION_FIRST_BASE;
        break;
    case DRAFT_NEED_SECOND_BASE:
        isNeeded = position == POSITION_SECOND_BASE;
        break;
    case DRAFT_NEED_SHORTSTOP:
        isNeeded = position == POSITION_SHORTSTOP;
        break;
    case DRAFT_NEED_THIRD_BASE:
        isNeeded = position == POSITION_THIRD_BASE;
        break;
    case DRAFT_NEED_OUTFIELDER:
        isNeeded = position >= POSITION_LEFT_FIELD && position <= POSITION_RIGHT_FIELD;
        break;
    case DRAFT_NEED_RELIEVER:
        isNeeded = position == POSITION_RELIEVER;
        break;
    case DRAFT_NEED_CORNER_INFIELDER:
        isNeeded = IsNeeded(player, DRAFT_NEED_FIRST_BASE) || IsNeeded(player, DRAFT_NEED_THIRD_BASE);
        break;
    case DRAFT_NEED_MIDDLE_INFIELDER:
        isNeeded = IsNeeded(player, DRAFT_NEED_SECOND_BASE) || IsNeeded(player, DRAFT_NEED_SHORTSTOP);
        break;
    case DRAFT_NEED_HITTER:
        isNeeded = manager->IsPitcher(player) == 0;
        break;
    case DRAFT_NEED_STARTER:
        isNeeded = position == POSITION_PITCHER;
        break;
    case DRAFT_NEED_PITCHER:
        isNeeded = position == POSITION_PITCHER || position == POSITION_RELIEVER;
        break;
    }
    return isNeeded;
}

// Whether a pitcher is asked for and the player is one, or neither.
int cDraftRoster::IsSideNeeded(unsigned int player, int need)
{
    int needsPitcher = need == DRAFT_NEED_STARTER || need == DRAFT_NEED_RELIEVER || need == DRAFT_NEED_PITCHER;
    return needsPitcher == lbl_8061930C->IsPitcher(player);
}

// Picks an empty place of the roster by chance, among those of the regulars first and the others once
// those are full.
int cDraftRoster::ChoosePlace()
{
    int place = 0;
    while (mIsFilled[place])
        ++place;
    int last = place < kNumRegulars ? kNumRegulars - 1 : kNumPlaces - 1;
    const int steps = rand() % 24;
    for (int i = 0; i < steps; ++i) {
        place = (place + 1) % (last + 1);
        while (mIsFilled[place])
            place = (place + 1) % (last + 1);
    }
    return place;
}

// Fills the places of the roster with the players the club has picked so far, the ones who fit first.
void cDraftRoster::FillFromPicks()
{
    cPlayerDraft* draft = cSeason::Get()->GetDraft();
    int isPlaced[kNumRounds];
    for (int i = 0; i < kNumRounds; ++i)
        isPlaced[i] = 0;
    for (int pass = 0; pass < 2; ++pass) {
        for (int round = 0; round < kNumRounds; ++round) {
            if (isPlaced[round])
                continue;
            for (int turn = 0; turn < (int)draft->mTurns.GetCount(); ++turn) {
                if (draft->GetTeam(turn, round) != mTeam)
                    continue;
                unsigned int player = draft->GetPick(turn, round);
                if (player == 0)
                    continue;
                for (int place = 0; place < kNumPlaces; ++place) {
                    if (mIsFilled[place])
                        continue;
                    if ((pass == 0 && IsFor(player, place)) || (pass == 1 && IsSideFor(player, place))) {
                        mIsFilled[place] = 1;
                        isPlaced[round] = 1;
                        ++mNumFilled;
                        break;
                    }
                }
            }
        }
    }
}

// Adds a player as long as there is room. A full list drops its last player and puts the new one in front of the
// first that he beats, from the second place on. Mode 3 is for the first place alone, and no caller asks for it.
// FindMove passes the players from the best down, so nobody beats a full list.
void cTradeCandidates::Insert(int row, float rating, int mode)
{
    unsigned int i = 0;
    if (mRows.GetCount() < mRows.GetCapacity()) {
        if (mode <= 2) {
            mRows.Append(row);
            mRatings.Append(rating);
        } else if (mRows.GetCount() == 0 && mode == 3) {
            mRows.Append(row);
            mRatings.Append(rating);
        }
    } else {
        for (; i < mRows.GetCapacity(); ++i) {
            if (mRatings[i] < rating && ((i > 0 && mode <= 2) || (i == 0 && mode == 3))) {
                mRatings.Remove(mRatings.GetCount() - 1);
                mRows.Remove(mRows.GetCount() - 1);
                mRatings.InsertAt(i, rating);
                mRows.InsertAt(i, row);
                break;
            }
        }
    }
}

// Has no team yet.
cTradeMaker::cTradeMaker()
{
}

// Takes the team that looks for a move, and the day.
void cTradeMaker::SetTeam(unsigned int team, int day)
{
    mDay = day;
    mTeam = team;
}

// The place in the list of the teams where the search for a trade stopped.
int gLastTradeTeam = -1;

// Starts again with the first team.
void ResetTradeSearch()
{
    gLastTradeTeam = -1;
}

// Decides whether the second team of a trade takes it, and why not. A difference in the number of players is made up
// with the value of the first player of a team. EA's mistake: the last test of the ages repeats the first.
int cTradeMaker::Judge(const DatabaseLinkRow* trade)
{
    unsigned int i = 0;
    unsigned int j;
    int verdict = TRADE_ACCEPTED;
    unsigned int team = GetDatabaseLinkSectionKey(trade, 0);
    unsigned int otherTeam = GetDatabaseLinkSectionKey(trade, 1);
    unsigned int count = CountDatabaseLinkSectionWords(trade, 0);
    unsigned int otherCount = CountDatabaseLinkSectionWords(trade, 1);
    int tier = lbl_8061930C->ReadLookupIntByKey(TEAM_PAYROLL_TIER, otherTeam);
    cDatabaseTableManager* manager = lbl_8061930C;
    if (count == 0)
        verdict = TRADE_ONE_SIDED;
    if (otherCount == 0)
        verdict = TRADE_ONE_SIDED;
    if (verdict == TRADE_ACCEPTED) {
        for (i = 0; i < 2; ++i) {
            int side = i != 0;
            unsigned int sideTeam = GetDatabaseLinkSectionKey(trade, side);
            for (j = 0; j < CountDatabaseLinkSectionWords(trade, side); ++j) {
                unsigned int player = GetDatabaseLinkSectionWord(trade, side, j);
                if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player)) {
                    verdict = TRADE_INJURED;
                    break;
                }
                for (unsigned int list = 0; list < NUM_DISABLED_LISTS; ++list) {
                    if (manager->IsDisabledPlayer(sideTeam, list, player)) {
                        verdict = TRADE_DISABLED;
                        break;
                    }
                }
            }
        }
    }
    float salaries = 0.0f;
    float otherSalaries = 0.0f;
    if (verdict == TRADE_ACCEPTED
        && (manager->GetSavedGameOptions()->mUsesBudget == 1 || cFESettings::Get()->IsOwner())) {
        for (i = 0; i < count; ++i) {
            salaries += manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, GetDatabaseLinkSectionWord(trade, 0, i))
                        * manager->GetSalaryStep();
            salaries += manager->GetSalaryBase();
        }
        for (i = 0; i < otherCount; ++i) {
            otherSalaries += manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, GetDatabaseLinkSectionWord(trade, 1, i))
                        * manager->GetSalaryStep();
            otherSalaries += manager->GetSalaryBase();
        }
        unsigned int organization = manager->GetOrganization(team);
        unsigned int otherOrganization = manager->GetOrganization(otherTeam);
        float money = manager->GetMoneyLeft(organization);
        float otherMoney = manager->GetMoneyLeft(otherOrganization);
        if ((!cFESettings::Get()->IsOwner() || manager->GetLabelRowWord(0) != organization)
            && money + otherSalaries - salaries < 0.0f)
            verdict = TRADE_TOO_EXPENSIVE;
        if (otherMoney + salaries - otherSalaries < 0.0f)
            verdict = TRADE_TOO_EXPENSIVE;
    }
    float gain = 0.0f;
    float otherBest = 0.0f;
    float best = 0.0f;
    unsigned int numWanted;
    unsigned int numOffered;
    if (verdict == TRADE_ACCEPTED) {
        float value = 0.0f;
        float otherTotal = 0.0f;
        float total = 0.0f;
        numWanted = CountDatabaseLinkSectionWords(trade, 1);
        numOffered = CountDatabaseLinkSectionWords(trade, 0);
        for (i = 0; i < numWanted; ++i) {
            unsigned int player = GetDatabaseLinkSectionWord(trade, 1, i);
            unsigned int playerTeam = manager->GetPlayerTeam(player);
            cTradeTeam* tradeTeam = cSeason::Get()->GetTradeTeams()->FindTeam(playerTeam);
            value = tradeTeam->GetPlayerValue(tradeTeam->FindPlayer(player), tier);
            if (value > otherBest)
                otherBest = value;
            if (manager->IsOnTradeBlock(playerTeam, player))
                value -= 0.05f;
            otherTotal += value;
        }
        value = 0.0f;
        for (i = 0; i < numOffered; ++i) {
            unsigned int player = GetDatabaseLinkSectionWord(trade, 0, i);
            unsigned int playerTeam = manager->GetPlayerTeam(player);
            cTradeTeam* tradeTeam = cSeason::Get()->GetTradeTeams()->FindTeam(playerTeam);
            value = tradeTeam->GetPlayerValue(tradeTeam->FindPlayer(player), tier);
            if (value > best)
                best = value;
            total += value;
        }
        if (numWanted != numOffered) {
            const float second = 0.8f;
            const float third = 0.55f;
            for (j = 0; j < 2; ++j) {
                int side = j == 0;
                int against = side == 1 ? 0 : 1;
                float* sideTotal = side == 1 ? &otherTotal : &total;
                cTradeTeam* tradeTeam
                    = cSeason::Get()->GetTradeTeams()->FindTeam(GetDatabaseLinkSectionKey(trade, side));
                unsigned int players = CountDatabaseLinkSectionWords(trade, side);
                unsigned int others = CountDatabaseLinkSectionWords(trade, against);
                if (others == 2 && players == 1) {
                    *sideTotal += tradeTeam->GetPlayerValue(0, tier) * second;
                } else if (others == 3) {
                    if (players == 1)
                        *sideTotal += tradeTeam->GetPlayerValue(0, tier) * second
                                      + tradeTeam->GetPlayerValue(0, tier) * third;
                    else if (players == 2)
                        *sideTotal += tradeTeam->GetPlayerValue(0, tier) * third;
                }
            }
        }
        gain = total - otherTotal;
        verdict = TRADE_TOO_LITTLE;
        if (gain > -0.03f)
            verdict = TRADE_ACCEPTED;
    }
    if (verdict == TRADE_ACCEPTED) {
        if ((numWanted > 1 || numOffered > 1) && best + 0.1f < otherBest)
            verdict = TRADE_NO_STAR;
    }
    if (verdict == TRADE_ACCEPTED && manager->GetSavedGameOptions()->mUsesBudget == 1) {
        float saved = otherSalaries - salaries;
        if (saved < 0.0f) {
            float worth = gain * 50000000.0f;
            float cost = saved * saved;
            if (gain < 0.0f)
                worth = 1.0f;
            if (cost <= 62500.0f)
                cost = 2.0f;
            if (worth < cost)
                verdict = TRADE_NOT_WORTH_SALARY;
        }
    }
    if (verdict == TRADE_ACCEPTED) {
        int age = 0;
        float winningPercentage = manager->ReadLookupPairFloatByKey(
            TEAM_RECORD_WIN_PERCENTAGE,
            manager->ReadPayloadIntByKey(ORG_TEAM_MLB,
                                         manager->GetOrganization(GetDatabaseLinkSectionKey(trade, 1))),
            1);
        int players = CountDatabaseLinkSectionWords(trade, 0);
        int otherPlayers = CountDatabaseLinkSectionWords(trade, 1);
        PackedCalendarDate today = GetDayDate(manager->GetGameDay(0, kTeamLevelMajor));
        int year = today.year;
        int k;
        for (k = 0; k < players; ++k) {
            age += year
                   - (unsigned short)manager->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_YEAR,
                                                                      GetDatabaseLinkSectionWord(trade, 0, k));
        }
        age /= players;
        int otherAge = 0;
        for (k = 0; k < otherPlayers; ++k) {
            otherAge += year
                        - (unsigned short)manager->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_YEAR,
                                                                           GetDatabaseLinkSectionWord(trade, 1, k));
        }
        otherAge /= otherPlayers;
        if (age > 33 && winningPercentage < 0.48f && otherAge <= 25)
            verdict = TRADE_WRONG_AGE;
        if (otherAge > 33) {
            if (winningPercentage > 0.52f && age <= 25 && gain < 0.2f)
                verdict = TRADE_WRONG_AGE;
        } else if (otherAge <= 25 && winningPercentage < 0.48f && age > 33) {
            verdict = TRADE_WRONG_AGE;
        }
    }
    if (verdict == TRADE_ACCEPTED) {
        int place;
        unsigned int newTeam = GetDatabaseLinkSectionKey(trade, 1);
        unsigned int players = CountDatabaseLinkSectionWords(trade, 0);
        for (i = 0; i < players; ++i) {
            if (!WouldMakeRoster(newTeam, GetDatabaseLinkSectionWord(trade, 0, i), kTeamLevelAA, &place)) {
                verdict = TRADE_NO_PLACE;
                break;
            }
        }
    }
    if (verdict == TRADE_ACCEPTED) {
        unsigned int user = manager->GetLabelRowWord(0);
        unsigned int organization = manager->GetOrganization(GetDatabaseLinkSectionKey(trade, 0));
        unsigned int otherOrganization = manager->GetOrganization(GetDatabaseLinkSectionKey(trade, 1));
        if (organization != user && otherOrganization != user) {
            int trades = manager->ReadPayloadValueByKey(ORG_CPU_ACCEPTED_TRADES, otherOrganization);
            if (trades <= 2)
                manager->WritePayloadValueByKey(ORG_CPU_ACCEPTED_TRADES, otherOrganization, trades + 1);
        }
    }
    return verdict;
}

// Loads the team and those it may trade with. The second call finds what the first has loaded.
int cTradeMaker::LoadTeams()
{
    cSeason::Get()->GetTradeTeams()->Load(mTeam);
    cSeason::Get()->GetTradeTeams()->FindTeam(mTeam);
    return 1;
}

// A place in a list of a length, at random, or 0 when the list is empty.
static inline unsigned int PickIndex(unsigned int count)
{
    if (count)
        return rand() % count;
    return 0;
}

// One of the first seven positions, at random: not the two for players of several positions.
static inline eTradePosition PickPosition()
{
    return (eTradePosition)(rand() % kNumSinglePositions);
}

// Looks at one position, at random, for a free agent who is better than what the team needs most, and either
// signs one or looks for a trade.
int cTradeMaker::FindMove(cPickList<int>* freeAgents, DatabaseLinkRow* trade, DatabaseLinkCompanionRow* signing,
                          int* isTrade, int onlyFreeAgents)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cTradeTeam* team = cSeason::Get()->GetTradeTeams()->FindTeam(mTeam);
    unsigned int i = 0;
    cTradeCandidates candidates;
    ClearDatabaseLinkRow(trade);
    eTradePosition position = PickPosition();
    unsigned int count = freeAgents->GetCount();
    for (; i < count; ++i) {
        unsigned int player = (*freeAgents)[i];
        unsigned int row = manager->GetPlayerRow(player);
        if (!manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row)
            && GetTradePosition(manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_PRIMARY_POSITION, row)) == position) {
            float overall = GetPlayerOverall(player, 0);
            if (overall > team->mNeeds[0].mStrength)
                candidates.Insert(row, overall, 0);
        }
    }
    unsigned int found = candidates.GetCount();
    unsigned int teams;
    if (onlyFreeAgents)
        teams = 0;
    else
        teams = cSeason::Get()->GetTradeTeams()->GetCount() - 1;
    unsigned int choice = 0;
    if (found) {
        if (manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_STARPOWER, candidates.GetRow(0)) <= 2)
            choice = PickIndex(found + teams);
    } else {
        if (teams == 0)
            return 0;
        choice = PickIndex(teams);
    }
    if (teams + found == 0)
        return 0;
    int isDone;
    if (choice < found) {
        *isTrade = 0;
        isDone = SignFreeAgent(candidates.GetRow(choice), signing);
    } else {
        *isTrade = 1;
        isDone = FindTrade(position, trade);
    }
    return isDone;
}

// Puts the values of a list in a random order.
static void Shuffle(cPickListBase<int>* list)
{
    unsigned int count = list->GetCount();
    if (count > 1) {
        unsigned int left = count;
        for (unsigned int i = 0; i < count; ++i) {
            unsigned int place = PickIndex(left);
            --left;
            list->Swap(left, place);
        }
    }
}

// Looks for players of another team of the same level that the team can get for as many of its own, one to three.
// It takes players from the other's trade block, or else those worth about as much as its own at the position. EA's
// mistakes: after the first team it compares them with the average of the players it wanted from the team before,
// which is 0 divided by 0 when there were none. And it draws the positions of the players it offers and then only
// counts them.
int cTradeMaker::FindTrade(int position, DatabaseLinkRow* trade)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int i;
    unsigned int j;
    unsigned int k;
    int level = manager->GetTeamLevel(mTeam);
    eTradePosition wantedStorage[kMaxTradedPlayers];
    cPickListBase<eTradePosition> wantedPositions(wantedStorage, kMaxTradedPlayers);
    eTradePosition offeredStorage[kMaxTradedPlayers];
    cPickListBase<eTradePosition> offeredPositions(offeredStorage, kMaxTradedPlayers);
    int wantedPlayers[kMaxTradedPlayers];
    cPickListBase<int> wanted(wantedPlayers, kMaxTradedPlayers);
    int offeredPlayers[kMaxTradedPlayers];
    cPickListBase<int> offered(offeredPlayers, kMaxTradedPlayers);
    int isFound = 0;
    unsigned int numPlayers = 1;
    cTradeTeam* team = cSeason::Get()->GetTradeTeams()->FindTeam(mTeam);
    float random = GetRandomFraction();
    if (random < 0.1f)
        numPlayers = 3;
    else if (random < 0.3f)
        numPlayers = 2;
    wantedPositions.Append((eTradePosition)position);
    unsigned int tries = 0;
    for (k = 1; k < numPlayers; ++k) {
        int isNew;
        do {
            isNew = 1;
            eTradePosition next = PickPosition();
            for (j = 0; j < wantedPositions.GetCount(); ++j) {
                if (next == wantedPositions[j]) {
                    isNew = 0;
                    break;
                }
            }
            if (isNew)
                wantedPositions.Append(next);
            ++tries;
            if (tries > 10)
                return 0;
        } while (!isNew);
    }
    float value = team->mStrengths[position];
    for (k = 1; k < cSeason::Get()->GetTradeTeams()->GetCount(); ++k) {
        cTradeTeam* other = cSeason::Get()->GetTradeTeams()->GetTeam(k);
        if (manager->GetTeamLevel(other->GetID()) == level) {
            offeredPositions.Clear();
            for (j = 0; j < numPlayers; ++j) {
                int isNew;
                tries = 0;
                do {
                    isNew = 1;
                    eTradePosition next = (eTradePosition)(rand() % kNumSinglePositions);
                    if (tries > 10)
                        return 0;
                    for (i = 0; i < wantedPositions.GetCount(); ++i) {
                        if (next == wantedPositions[i]) {
                            isNew = 0;
                            break;
                        }
                    }
                    for (i = 0; i < offeredPositions.GetCount(); ++i) {
                        if (next == offeredPositions[i]) {
                            isNew = 0;
                            break;
                        }
                    }
                    if (isNew)
                        offeredPositions.Append(next);
                    else
                        ++tries;
                } while (!isNew);
            }
            unsigned int teamID = team->GetID();
            unsigned int otherID = other->GetID();
            int tier = lbl_8061930C->ReadLookupIntByKey(TEAM_PAYROLL_TIER, teamID);
            float winningPercentage
                = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, teamID, 1);
            float otherWinningPercentage
                = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, otherID, 1);
            wanted.Clear();
            for (i = 0; i < wantedPositions.GetCount(); ++i) {
                int wantedPosition = wantedPositions[i];
                int isAdded = 0;
                unsigned int count = manager->CountTradeBlock(otherID);
                unsigned int first = PickIndex(count);
                for (j = 0; j < count; ++j) {
                    unsigned int player = manager->GetTradeBlockPlayer(otherID, (j + first) % count);
                    if (other->FindPlayer(player) != -1 && wanted.Find(player) == -1 && rand() % 100 < 90) {
                        wanted.Append(player);
                        isAdded = 1;
                        break;
                    }
                }
                if (!isAdded) {
                    for (j = 0; j < other->mPlayerCount; ++j) {
                        if (wanted.Find(other->mPlayers[j].mPlayer) == -1
                            && other->mPlayers[j].mPosition == wantedPosition
                            && other->IsFairMatch(j, tier, value, 0.07f, 0.06f, otherWinningPercentage)) {
                            wanted.Append(other->mPlayers[j].mPlayer);
                            break;
                        }
                    }
                }
            }
            value = 0.0f;
            for (i = 0; i < wanted.GetCount(); ++i)
                value += other->GetPlayerValue(other->FindPlayer(wanted[i]), tier);
            value /= wanted.GetCount();
            offered.Clear();
            for (i = 0; i < offeredPositions.GetCount(); ++i) {
                int isAdded = 0;
                unsigned int id = team->GetID();
                unsigned int count = manager->CountTradeBlock(id);
                unsigned int first = PickIndex(count);
                for (j = 0; j < count; ++j) {
                    unsigned int player = manager->GetTradeBlockPlayer(id, (j + first) % count);
                    int index = team->FindPlayer(player);
                    if (index != -1 && offered.Find(player) == -1 && rand() % 100 < 99
                        && team->IsFairMatch(index, tier, value, 0.06f, 0.07f, winningPercentage)) {
                        offered.Append(player);
                        isAdded = 1;
                        break;
                    }
                }
                if (!isAdded) {
                    for (j = 0; j < team->mPlayerCount; ++j) {
                        if (offered.Find(team->mPlayers[j].mPlayer) == -1
                            && team->IsFairMatch(j, tier, value, 0.06f, 0.07f, winningPercentage)) {
                            offered.Append(team->mPlayers[j].mPlayer);
                            break;
                        }
                    }
                }
            }
            if (wanted.GetCount() == numPlayers && offered.GetCount() == numPlayers) {
                Shuffle(&offered);
                Shuffle(&wanted);
                ClearDatabaseLinkRow(trade);
                WriteDatabaseLinkRowKeysAndTag(trade, mTeam, other->GetID(), mDay);
                for (j = 0; j < wanted.GetCount(); ++j)
                    AppendDatabaseLinkSectionWord(trade, 1, wanted[j]);
                for (j = 0; j < offered.GetCount(); ++j)
                    AppendDatabaseLinkSectionWord(trade, 0, offered[j]);
                int offeredStars = 0;
                for (j = 0; j < offered.GetCount(); ++j)
                    offeredStars += lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, offered[j]);
                int wantedStars = 0;
                for (j = 0; j < wanted.GetCount(); ++j)
                    wantedStars += lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, wanted[j]);
                if (Max(offeredStars - wantedStars, wantedStars - offeredStars) <= 1)
                    isFound = 1;
                if (isFound && IsWaiting(trade))
                    isFound = 0;
            }
            if (isFound)
                break;
        }
    }
    return isFound;
}

// Signs a free agent for what he asks at the least. He goes to the first club of the organization with fewer than
// 25 players, from the majors down, whichever of them looked for him. A team that can not pay him lets its weakest
// player of his kind go first, when it has more than 25. Only one player goes, although there is a list for more.
// EA's mistake: half of the salary it saves is that of the player behind the last one in the list, not of the one
// who goes.
int cTradeMaker::SignFreeAgent(int row, DatabaseLinkCompanionRow* signing)
{
    unsigned int storage[MAX_ROSTER_PLAYERS];
    cPickListBase<unsigned int> released(storage, MAX_ROSTER_PLAYERS);
    cDatabaseTableManager* manager = lbl_8061930C;
    cSeasonData& data = cSeason::Get()->mData;
    cPlayerDemands* demands = data.mPlayerDemands;
    float salary = 0.0f;
    unsigned int years = 0;
    int role;
    unsigned int i = 0;
    int canSign = 1;
    cTradeTeam* team = data.mTradeTeams->FindTeam(mTeam);
    unsigned int player = manager->FindAuxiliaryKeyByFirstValue(row);
    unsigned int teamID = team->GetID();
    signing->mTag = cSeason::Get()->GetCurrentDay();
    signing->mFirstWord = player;
    signing->mSecondWord = teamID;
    int isPitcher = manager->IsPitcher(player);
    if (manager->GetPlayerTeam(player))
        return 0;
    demands->Ask(teamID, player, &salary, &years, &role, 0, 0);
    salary = demands->mLowestSalary;
    cContract contract;
    contract.mSalary = salary;
    contract.mYears = years;
    contract.mRole = role;
    float money = manager->GetMoneyLeft(manager->GetOrganization(teamID));
    float saved = 0.0f;
    if (salary >= money + saved) {
        unsigned int count = team->mPlayerCount;
        do {
            if (count - released.GetCount() <= MAX_ROSTER_PLAYERS) {
                canSign = 0;
                break;
            }
            float lowest = 1.0f;
            int worst = -1;
            for (; i < count; ++i) {
                if (manager->IsPitcher(team->mPlayers[i].mPlayer) == isPitcher) {
                    int isListed = 0;
                    for (unsigned int j = 0; j < released.GetCount(); ++j) {
                        if (released[j] == i) {
                            isListed = 1;
                            break;
                        }
                    }
                    if (!isListed) {
                        float overall = team->mPlayers[i].mRating;
                        if (overall < lowest) {
                            lowest = overall;
                            worst = i;
                        }
                    }
                }
            }
            if (worst != -1) {
                released.Append(worst);
                saved += manager->GetSalary(
                             manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_SALARY, team->mPlayers[i].mRow))
                         * 0.5f;
            } else {
                canSign = 0;
            }
        } while (0);
        if (salary >= money + saved)
            canSign = 0;
    }
    unsigned int count = released.GetCount();
    if (canSign == 1) {
        if (count) {
            for (i = 0; i < count; ++i)
                manager->ReleasePlayer(team->mPlayers[released[i]].mPlayer, 0);
        }
        canSign = 0;
        if (!manager->HasFirstLinkListWord(signing->mFirstWord)) {
            unsigned int organization = manager->GetOrganization(teamID);
            for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
                SYNCTASK_run(0);
                unsigned int club = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
                if (manager->CountTeamPlayers(club) < MAX_ROSTER_PLAYERS) {
                    manager->SignPlayerWithTeam(signing->mFirstWord, club, &contract, &contract, &contract);
                    FixRosters(manager->GetOrganization(teamID));
                    canSign = 1;
                    break;
                }
            }
        }
    }
    return canSign;
}

// Offers other teams the weakest player of each position where the team has enough good ones, and those it can
// not pay for another year. The designated hitter does not count as a position. A team that has nobody to offer puts
// its weakest player on the block in 60 of 100 cases.
void cTradeMaker::FillTradeBlock()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = mTeam;
    manager->ClearTradeBlock(team);
    unsigned int i;
    for (i = 0; i < NUM_LINEUP_POSITIONS; ++i) {
        if (i == POSITION_DESIGNATED_HITTER)
            continue;
        unsigned int player = 0;
        if (FindSpare(i, &player) && !manager->IsOnTradeBlock(team, player)) {
            if (!manager->AddToTradeBlock(team, player))
                return;
            if (cSeason::Get())
                lbl_8061930C->GetEmailInbox()->SendTradeBlockPlayer(player, team);
        }
    }
    if (manager->GetSavedGameOptions()->mUsesBudget == 1) {
        unsigned int count = manager->CountTeamPlayers(team);
        for (i = 0; i < count; ++i) {
            unsigned int player = manager->GetTeamPlayer(team, i);
            if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player) == 1) {
                float overall = GetPlayerOverall(player, 0);
                if (overall >= 0.8f) {
                    unsigned int organization = manager->GetOrganization(team);
                    float salary
                        = manager->GetSalary(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
                    float money = manager->GetMoneyLeft(organization);
                    if (money <= salary * 0.2f && !manager->IsOnTradeBlock(team, player)) {
                        if (!manager->AddToTradeBlock(team, player))
                            return;
                        if (cSeason::Get())
                            lbl_8061930C->GetEmailInbox()->SendTradeBlockPlayer(player, team);
                    }
                }
            }
        }
    }
    if (manager->CountTradeBlock(team) == 0 && rand() % 100 < 60) {
        cPlayerList<40> players;
        ListRosterPlayers(&players, team);
        RemoveInjuredPlayers(&players, 0);
        SortByOverall(&players, 0);
        if (players.GetCount()) {
            unsigned int player = players[0];
            if (manager->AddToTradeBlock(team, player) && cSeason::Get())
                lbl_8061930C->GetEmailInbox()->SendTradeBlockPlayer(player, team);
        }
    }
}

// Finds the weakest player at a position, or the weakest pitcher. Whether the team can do without him: it has three
// good players there or seven good pitchers, or, in the majors, two when even the weakest is a very good one.
int cTradeMaker::FindSpare(int position, unsigned int* player)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = mTeam;
    float good = 1.0f;
    int level = manager->GetTeamLevel(team);
    switch (level) {
    case kTeamLevelMajor:
        good = 0.65f;
        break;
    case kTeamLevelAAA:
        good = 0.5f;
        break;
    case kTeamLevelAA:
        good = 0.35f;
        break;
    case kTeamLevelA:
        good = 0.2f;
        break;
    default:
        good = 0.2f;
        break;
    }
    float lowest = 0.0f;
    int numGood = 0;
    *player = 0;
    unsigned int count = manager->CountTeamPlayers(team);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int next = manager->GetTeamPlayer(team, i);
        if (position == POSITION_PITCHER) {
            if (!manager->IsPitcher(next))
                continue;
        } else {
            int wanted = GetFieldPosition(position);
            int first = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, next);
            int second = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, next);
            if (first != wanted && second != wanted)
                continue;
        }
        float overall = GetPlayerOverall(next, 0);
        if (overall >= good)
            ++numGood;
        if (*player == 0 || overall < lowest) {
            *player = next;
            lowest = overall;
        }
    }
    int needed = position == POSITION_PITCHER ? 7 : 3;
    if (numGood >= needed || (level == kTeamLevelMajor && numGood > 1 && lowest >= 0.85f))
        return 1;
    return 0;
}

// Whether a player is worth about as much as another. A team that loses most of its games keeps the players
// under 25, and one that wins most of them keeps those over 34.
int cTradeTeam::IsFairMatch(int index, int tier, float value, float above, float below,
                            float winningPercentage) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    float worth = GetPlayerValue(index, tier);
    unsigned int player = mPlayers[index].mPlayer;
    if (manager->IsOnTeam(player, mTeam)) {
        PackedCalendarDate today = GetDayDate(manager->GetGameDay(0, kTeamLevelMajor));
        int year = today.year;
        int age = year - (unsigned short)manager->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_YEAR, player);
        if (winningPercentage < 0.5f && age < 25)
            return 0;
        if (winningPercentage > 0.5 && age > 34)
            return 0;
        if (worth - above < value && worth + below > value)
            return 1;
    }
    return 0;
}

// What is wrong with the trade that was checked last.
static unsigned short sTradeProblem[1000];

// Checks a trade against the rules of the league, and gives the text that says what is wrong with it. EA's mistakes:
// the text for too many pitchers says 15, where the rule is 60, and for those of the first side it asks for the
// organization of an organization.
int CheckTrade(const DatabaseLinkRow* trade, int usesBudget, const unsigned short** message)
{
    char name[100];
    unsigned short team[100];
    unsigned short format[24];
    unsigned short number[24];
    cDatabaseTableManager* manager = lbl_8061930C;
    int isAllowed = 0;
    unsigned int firstTeam = GetDatabaseLinkSectionKey(trade, 0);
    unsigned int secondTeam = GetDatabaseLinkSectionKey(trade, 1);
    unsigned int firstOrganization = manager->GetOrganization(firstTeam);
    unsigned int secondOrganization = manager->GetOrganization(secondTeam);
    if (message)
        *message = sTradeProblem;
    switch (CheckTradeRules(trade, usesBudget == 0)) {
    case TRADE_ALLOWED:
        isAllowed = 1;
        break;
    case TRADE_EMPTY:
        USTR_strcpy(sTradeProblem, lbl_8061977C->GetText(0x37C9));
        break;
    case TRADE_FIRST_GIVES_NOBODY:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, firstTeam, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_substitute(sTradeProblem, lbl_8061977C->GetText(0x37F4), team);
        break;
    case TRADE_SECOND_GIVES_NOBODY:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, secondTeam, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_substitute(sTradeProblem, lbl_8061977C->GetText(0x37F4), team);
        break;
    case TRADE_FIRST_HAS_TOO_MANY:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, firstOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, kMaxOrganizationPlayers);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A3F), team, number);
        break;
    case TRADE_SECOND_HAS_TOO_MANY:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, secondOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, kMaxOrganizationPlayers);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A3F), team, number);
        break;
    case TRADE_FIRST_HAS_TOO_FEW:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, firstOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, 85);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A3E), team, number);
        break;
    case TRADE_SECOND_HAS_TOO_FEW:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, secondOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, 85);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A3E), team, number);
        break;
    case TRADE_FIRST_HAS_TOO_FEW_AT_POSITION:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, firstOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, 6);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A40), team, number);
        break;
    case TRADE_SECOND_HAS_TOO_FEW_AT_POSITION:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, secondOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, 6);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A40), team, number);
        break;
    case TRADE_FIRST_HAS_TOO_MANY_PITCHERS:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, manager->GetOrganization(firstOrganization), name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, 15);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A41), team, number);
        break;
    case TRADE_SECOND_HAS_TOO_MANY_PITCHERS:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, secondOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(number, format, 15);
        USTR_substitute2(sTradeProblem, lbl_8061977C->GetText(0x1A41), team, number);
        break;
    case TRADE_FIRST_CANNOT_PAY:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, firstOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_substitute(sTradeProblem, lbl_8061977C->GetText(0x1A4A), team);
        break;
    case TRADE_SECOND_CANNOT_PAY:
        manager->ReadLookupTextByKey(TEAMTEXT_NAME, secondOrganization, name);
        USTR_frombytes(team, (const unsigned char*)name);
        USTR_substitute(sTradeProblem, lbl_8061977C->GetText(0x1A4A), team);
        break;
    }
    return isAllowed;
}

// Whether both teams still have six healthy pitchers and nine healthy hitters after a trade. EA's mistake: for
// the second team it tests the pitchers again in place of the hitters.
static int LeavesEnoughPlayers(const DatabaseLinkRow* trade)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = GetDatabaseLinkSectionKey(trade, 0);
    unsigned int otherTeam = GetDatabaseLinkSectionKey(trade, 1);
    int count = CountDatabaseLinkSectionWords(trade, 0);
    int otherCount = CountDatabaseLinkSectionWords(trade, 1);
    int hurt;
    int pitchers;
    int hitters;
    int otherPitchers;
    int otherHitters;
    manager->CountHealthyPlayers(team, &hurt, &pitchers, &hurt, &hitters);
    manager->CountHealthyPlayers(otherTeam, &hurt, &otherPitchers, &hurt, &otherHitters);
    int i;
    for (i = 0; i < count; ++i) {
        if (manager->IsPitcher(GetDatabaseLinkSectionWord(trade, 0, i))) {
            ++otherPitchers;
            --pitchers;
        } else {
            ++otherHitters;
            --hitters;
        }
    }
    for (i = 0; i < otherCount; ++i) {
        if (manager->IsPitcher(GetDatabaseLinkSectionWord(trade, 1, i))) {
            ++pitchers;
            --otherPitchers;
        } else {
            ++hitters;
            --otherHitters;
        }
    }
    if (pitchers < 6 || otherPitchers < 6 || hitters < 9 || otherPitchers < 9)
        return 0;
    return 1;
}

// What makes the moves of the computer's teams.
static cTradeMaker sTradeMaker;

// Whether the second team takes a trade. Outside a franchise, or with the option off, each trade that leaves both
// teams with enough players is good.
int IsTradeAccepted(const DatabaseLinkRow* trade)
{
    if (!LeavesEnoughPlayers(trade))
        return 0;
    int isJudged = cFESettings::Get()->IsFranchise() && lbl_8061930C->GetSavedGameOptions()->mFairTrades == 1;
    if (isJudged) {
        cSeason::Get()->GetTradeTeams()->Load(GetDatabaseLinkSectionKey(trade, 1));
        return sTradeMaker.Judge(trade) == cTradeMaker::TRADE_ACCEPTED;
    }
    return 1;
}

// Lets the computer's teams look for moves, from the one after the last on, and makes the trades among them.
// It stops at the first trade with a club of the user's, which is an offer to the user.
int FindTradeOffer(DatabaseLinkRow* offer, int unused)
{
    cSeason* season = cSeason::Get();
    cDatabaseTableManager* manager = lbl_8061930C;
    int today = season->GetCurrentDay();
    PackedCalendarDate date = GetDayDate(today);
    PackedCalendarDate lastDate(kTradeDeadline.day, kTradeDeadline.month, date.year);
    int deadline = GetDayNumber(lastDate);
    cTeamList<130> teams;
    DatabaseLinkRow trade;
    DatabaseLinkCompanionRow signing;
    int ticks = TIMER_getticks();
    unsigned int user = manager->GetLabelRowWord(0);
    unsigned int majors = manager->ReadPayloadIntByKey(ORG_TEAM_MLB, user);
    unsigned int tripleA = manager->ReadPayloadIntByKey(ORG_TEAM_AAA, user);
    unsigned int doubleA = manager->ReadPayloadIntByKey(ORG_TEAM_AA, user);
    unsigned int singleA = manager->ReadPayloadIntByKey(ORG_TEAM_A, user);
    ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_ALL_LEVELS);
    float chance = -1.0f;
    if (season->IsRegularSeason()) {
        float part = 1.0f - (float)(deadline - today) / (float)(deadline - manager->GetGameDay(0, kTeamLevelMajor));
        if (part > 1.0f)
            part = 2.0f - part;
        part = CLAMP(part, 0.0f, 1.0f);
        int moves = 10;
        if (cFESettings::Get()->IsOwner())
            moves = 5;
        float most = (float)moves / teams.GetCount();
        chance = most * (part * part * part);
    } else {
        chance = 1.0f / teams.GetCount();
    }
    float blockChance = season->IsSpringTraining() ? 0.0f : chance * 15.0f;
    unsigned int i = 0;
    cPlayerList<3250> freeAgents;
    ListFreeAgents(&freeAgents, 0);
    SortByOverall(&freeAgents, 1);
    for (i = gLastTradeTeam + 1; i < teams.GetCount(); ++i) {
        gLastTradeTeam = i;
        unsigned int team = teams[i];
        if (team != majors && team != tripleA && team != doubleA && team != singleA) {
            float random = 0.0f;
            random = GetRandomFraction();
            if (random < blockChance) {
                sTradeMaker.SetTeam(team, today);
                sTradeMaker.FillTradeBlock();
            }
            int onlyFreeAgents = 0;
            if (manager->GetTeamLevel(team) == kTeamLevelMajor)
                onlyFreeAgents = GetRandomFraction() < 0.1f;
            random = GetRandomFraction();
            if (onlyFreeAgents || random < chance) {
                int isTrade;
                sTradeMaker.SetTeam(team, today);
                if (sTradeMaker.LoadTeams()
                    && sTradeMaker.FindMove(&freeAgents, &trade, &signing, &isTrade, onlyFreeAgents) && isTrade) {
                    if (GetDatabaseLinkSectionKey(&trade, 1) == majors
                        || GetDatabaseLinkSectionKey(&trade, 1) == tripleA
                        || GetDatabaseLinkSectionKey(&trade, 1) == doubleA
                        || GetDatabaseLinkSectionKey(&trade, 1) == singleA) {
                        const unsigned short* message;
                        if (CheckTrade(&trade, lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1, &message)) {
                            *offer = trade;
                            return 1;
                        }
                    } else {
                        const unsigned short* message;
                        if (CheckTrade(&trade, lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1, &message)
                            && IsTradeAccepted(&trade))
                            MakeTrade(&trade);
                    }
                }
                int now = TIMER_getticks();
                if (now != ticks) {
                    SYNCTASK_run(0);
                    ticks = now;
                }
            }
        }
    }
    return 0;
}

// Carries out a trade. In a franchise, the computer's organizations put their rosters in order, and a user's
// new players take open places and those of worse players. The email tells about a trade of two players between two
// of the computer's.
void MakeTrade(const DatabaseLinkRow* trade)
{
    lbl_8061930C->CarryOutTrade(trade);
    if (cFESettings::Get()->IsFranchise() == 1) {
        unsigned int user = lbl_8061930C->GetLabelRowWord(0);
        unsigned int secondOrganization = lbl_8061930C->GetOrganization(GetDatabaseLinkSectionKey(trade, 1));
        unsigned int firstOrganization = lbl_8061930C->GetOrganization(GetDatabaseLinkSectionKey(trade, 0));
        if (secondOrganization != user) {
            FixRosters(secondOrganization);
        } else {
            for (unsigned int i = 0; i < CountDatabaseLinkSectionWords(trade, 0); ++i) {
                unsigned int player = GetDatabaseLinkSectionWord(trade, 0, i);
                AddToLineups(lbl_8061930C->GetPlayerTeam(player), player);
            }
        }
        if (firstOrganization != user) {
            FixRosters(firstOrganization);
        } else {
            for (unsigned int i = 0; i < CountDatabaseLinkSectionWords(trade, 1); ++i) {
                unsigned int player = GetDatabaseLinkSectionWord(trade, 1, i);
                AddToLineups(lbl_8061930C->GetPlayerTeam(player), player);
            }
        }
        if (CountDatabaseLinkSectionWords(trade, 0) == 1 && CountDatabaseLinkSectionWords(trade, 1) == 1
            && secondOrganization != user && firstOrganization != user) {
            unsigned int secondPlayer = GetDatabaseLinkSectionWord(trade, 1, 0);
            unsigned int secondTeam = GetDatabaseLinkSectionKey(trade, 1);
            unsigned int firstPlayer = GetDatabaseLinkSectionWord(trade, 0, 0);
            unsigned int firstTeam = GetDatabaseLinkSectionKey(trade, 0);
            lbl_8061930C->GetEmailInbox()->SendTrade(secondPlayer, secondTeam, firstPlayer, firstTeam);
        }
    } else {
        for (int side = 0; side < 2; ++side) {
            for (unsigned int i = 0; i < CountDatabaseLinkSectionWords(trade, side); ++i) {
                unsigned int player = GetDatabaseLinkSectionWord(trade, side, i);
                AddToLineups(lbl_8061930C->GetPlayerTeam(player), player);
            }
        }
    }
}

// Whether a player of a trade is already in one that waits for its day.
int cTradeMaker::IsWaiting(const DatabaseLinkRow* trade)
{
    for (int side = 0; side < 2; ++side) {
        unsigned int count = CountDatabaseLinkSectionWords(trade, side);
        for (unsigned int i = 0; i < count; ++i) {
            if (IsPlayerWaiting(GetDatabaseLinkSectionWord(trade, side, i)))
                return 1;
        }
    }
    return 0;
}

// Looks for a player in the trades of the database.
int cTradeMaker::IsPlayerWaiting(unsigned int player)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountLinkRows();
    for (unsigned int row = 0; row < count; ++row) {
        for (int side = 0; side < 2; ++side) {
            unsigned int players = manager->CountLinkRowSectionValues(row, side);
            for (unsigned int i = 0; i < players; ++i) {
                if (manager->GetLinkRowSectionValue(row, side, i) == player)
                    return 1;
            }
        }
    }
    return 0;
}

// Starts with the user in neither draft.
cPlayerDraft::cPlayerDraft() : mPickMode(0), mStaffPickMode(0)
{
}

// The club whose turn it is picks a player. Returns 0, or the reason why it can't. In a fantasy draft
// the player joins at once with a contract, and after every 25 rounds the next lower level picks.
int cPlayerDraft::Pick(unsigned int player)
{
    int reason = CheckPlayer(player);
    if (reason != 0)
        return reason;
    int index = mPlayers.Find(player);
    mPicks[index].mPlayer = player;
    mPicks[index].mTeam = mTurns.GetPicked();
    mPicks[index].mRound = mRound;
    mPicks[index].mIsSigned = 0;
    --mPicksLeft;
    if (mIsFantasy == 1) {
        unsigned int team = mTurns.GetPicked();
        cDatabaseTableManager* manager = lbl_8061930C;
        manager->AddTeamPlayer(team, player);
        cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
        float salary;
        unsigned int years;
        int role;
        demands->Ask(team, player, &salary, &years, &role, 1, 1);
        cContract now;
        cContract next;
        cContract wanted;
        next.mSalary = salary;
        next.mYears = years;
        next.mRole = role;
        now.mSalary = manager->GetSalary(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
        now.mYears = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
        now.mRole = role;
        wanted.mSalary = demands->mLowestSalary;
        wanted.mYears = demands->mFewestYears;
        wanted.mRole = demands->mLowestRole;
        lbl_8061930C->SetContractAdjustments(player, &now, &next, &wanted);
    }
    if (mPicksLeft > 0) {
        if (mTurns.GetPosition() == mTurns.GetCount() - 1) {
            ++mRound;
            if (mIsFantasy == 1) {
                if (mRound == kRoundsPerLevel)
                    SetLevel(kTeamLevelAAA);
                else if (mRound == kRoundsPerLevel * 2)
                    SetLevel(kTeamLevelAA);
                else if (mRound == kRoundsPerLevel * 3)
                    SetLevel(kTeamLevelA);
            }
        }
        mTurns.Step();
    }
    return 0;
}

// Signs a player who was picked, for a salary and a number of years. Returns 0 when he agrees.
int cPlayerDraft::Sign(unsigned int player, float salary, int years, int level)
{
    int index = mPlayers.Find(player);
    unsigned int team = mPicks[index].mTeam;
    cDatabaseTableManager* manager = lbl_8061930C;
    cContract contract;
    contract.mSalary = salary;
    contract.mYears = years;
    contract.mRole = manager->IsPitcher(player) ? 14 : 11;
    int result = manager->SignPlayer(player, manager->GetOrganization(team), &contract, &contract, &contract,
                             level);
    if (result == 0)
        mPicks[index].mIsSigned = 1;
    return result;
}

// The player whom the organization of a turn picked in a round, or 0.
unsigned int cPlayerDraft::GetPick(int turn, int round) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int organization = manager->GetOrganization(mTurns[turn]);
    for (unsigned int i = 0; i < mPlayers.GetCount(); ++i) {
        if (mPicks[i].mTeam && manager->GetOrganization(mPicks[i].mTeam) == organization
            && mPicks[i].mRound == round)
            return mPicks[i].mPlayer;
    }
    return 0;
}

// The team that picks at a turn of a round. In a fantasy draft an organization picks for each of its
// four teams in turn, 25 rounds each.
unsigned int cPlayerDraft::GetTeam(int turn, int round) const
{
    if (mIsFantasy == 0)
        return mTurns[turn];
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int organization = manager->GetOrganization(mTurns[turn]);
    if (round < kRoundsPerLevel)
        return manager->ReadPayloadIntByKey(0, organization);
    if (round < kRoundsPerLevel * 2)
        return manager->ReadPayloadIntByKey(1, organization);
    if (round < kRoundsPerLevel * 3)
        return manager->ReadPayloadIntByKey(2, organization);
    if (round < kRoundsPerLevel * 4)
        return manager->ReadPayloadIntByKey(3, organization);
    return 0;
}

// Whether a player of the list has been picked.
int cPlayerDraft::IsPicked(unsigned int index) const
{
    return mPicks[index].mTeam != 0;
}

// Whether the player that was picked at a turn of a round has signed.
int cPlayerDraft::IsPickSigned(int turn, int round) const
{
    unsigned int team = mTurns[turn];
    for (unsigned int i = 0; i < mPlayers.GetCount(); ++i) {
        if (mPicks[i].mTeam == team && mPicks[i].mRound == round)
            return mPicks[i].mIsSigned;
    }
    return 0;
}

// Takes all picks back.
void cPlayerDraft::ClearPicks()
{
    for (unsigned int i = 0; i < kMaxPlayers; ++i) {
        mPicks[i].mPlayer = 0;
        mPicks[i].mTeam = 0;
        mPicks[i].mRound = -1;
    }
    mRound = 0;
}

// Goes back to the first round.
void cPlayerDraft::ClearRound()
{
    mRound = 0;
}

// Picks a player for the club whose turn it is.
void cPlayerDraft::PickForTeam(int unk)
{
    unsigned int player;
    if (mIsFantasy == 1)
        player = mStrategy.ChoosePlayer(unk);
    else
        player = ChoosePlayer();
    Pick(player);
}

// Fills the staff of the user's organization, when the user goes on without doing it: the best who is
// free gets each open job. A contract that has run out is renewed, unless someone better is free.
void cPlayerDraft::FillUserStaff(int)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int organization = manager->GetLabelRowWord(0);
    cPickListOf<int, kMaxStaff> staff;
    eStaffPosition empty[STAFF_POSITION_COUNT];
    eStaffPosition expired[STAFF_POSITION_COUNT];
    int numEmpty = 0;
    int numExpired = 0;
    cStaffDemands* demands = cSeason::Get()->GetStaffDemands();
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        int field = GetStaffField(position);
        int table = GetStaffKind(position);
        unsigned int member = manager->ReadPayloadReferenceByKey(field, organization);
        if (member == 0)
            empty[numEmpty++] = position;
        else if (GetStaffContractYears(table, member) <= 0)
            expired[numExpired++] = position;
    }
    int i;
    cStaffOffer offer;
    for (i = 0; i < numEmpty; ++i) {
        int table = GetStaffKind(empty[i]);
        ListFreeStaff(&staff, table);
        SortStaffByRating(&staff, table, 1);
        demands->Ask(organization, staff[0], empty[i], &offer.mSalary, &offer.mYears, 1);
        manager->HireStaff(staff[0], organization, empty[i], &offer, &offer, &offer);
    }
    for (i = 0; i < numExpired; ++i) {
        int table = GetStaffKind(expired[i]);
        ListFreeStaff(&staff, table);
        SortStaffByRating(&staff, table, 1);
        unsigned int member = manager->ReadPayloadReferenceByKey(GetStaffField(expired[i]), organization);
        if (staff.GetCount() != 0
            && manager->GetStaffRating(table, staff[0]) > manager->GetStaffRating(table, member)) {
            manager->ReleaseStaff(member, organization);
            demands->Ask(organization, staff[0], expired[i], &offer.mSalary, &offer.mYears, 1);
            manager->HireStaff(staff[0], organization, expired[i], &offer, &offer, &offer);
        } else {
            demands->Ask(organization, member, expired[i], &offer.mSalary, &offer.mYears, 1);
            manager->ExtendStaffContract(member, expired[i], &offer, &offer, &offer, organization);
        }
    }
}

// Picks a player for the club whose turn it is in the yearly draft. One of four methods is drawn: the
// one with the most potential or the best one, of all players or only of those who play where the
// club is weak.
unsigned int cPlayerDraft::ChoosePlayer()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPickList<int>* players = &mPlayers;
    unsigned int i = 0;
    unsigned int count = players->GetCount();
    int method = rand() % 4;
    int need = GetWeakestPosition(mTurns.GetPicked());
    cDraftChoice best;
    best.mPlayer = 0;
    best.mPotential = 0;
    best.mOverall = 0.0f;
    players->First();
    for (; i < count; ++i, players->Step()) {
        if (IsPicked(i))
            continue;
        int potential = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, players->Get());
        float overall = GetPlayerOverall(players->Get(), 0);
        int first = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, players->Get());
        int second = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, players->Get());
        if (best.mPlayer == 0)
            best.mPlayer = players->Get();
        switch (method) {
        case 1:
        case 3:
            if (need == POSITION_PITCHER
                && first != POSITION_PITCHER && second != POSITION_PITCHER
                && first != POSITION_RELIEVER && second != POSITION_RELIEVER)
                continue;
            if (need == POSITION_FIRST_BASE
                && first != POSITION_FIRST_BASE && second != POSITION_FIRST_BASE
                && first != POSITION_INFIELD && second != POSITION_INFIELD
                && first != POSITION_UTILITY && second != POSITION_UTILITY)
                continue;
            if (need == POSITION_SECOND_BASE
                && first != POSITION_SECOND_BASE && second != POSITION_SECOND_BASE
                && first != POSITION_INFIELD && second != POSITION_INFIELD
                && first != POSITION_UTILITY && second != POSITION_UTILITY)
                continue;
            if (need == POSITION_THIRD_BASE
                && first != POSITION_THIRD_BASE && second != POSITION_THIRD_BASE
                && first != POSITION_INFIELD && second != POSITION_INFIELD
                && first != POSITION_UTILITY && second != POSITION_UTILITY)
                continue;
            if (need == POSITION_SHORTSTOP
                && first != POSITION_SHORTSTOP && second != POSITION_SHORTSTOP
                && first != POSITION_INFIELD && second != POSITION_INFIELD
                && first != POSITION_UTILITY && second != POSITION_UTILITY)
                continue;
            if (need == POSITION_CATCHER
                && first != POSITION_CATCHER && second != POSITION_CATCHER
                && first != POSITION_INFIELD && second != POSITION_INFIELD
                && first != POSITION_UTILITY && second != POSITION_UTILITY)
                continue;
            if ((need == POSITION_LEFT_FIELD || need == POSITION_CENTER_FIELD || need == POSITION_RIGHT_FIELD)
                && first != POSITION_LEFT_FIELD && second != POSITION_LEFT_FIELD
                && first != POSITION_RIGHT_FIELD && second != POSITION_RIGHT_FIELD
                && first != POSITION_CENTER_FIELD && second != POSITION_CENTER_FIELD
                && first != POSITION_OUTFIELD && second != POSITION_OUTFIELD
                && first != POSITION_UTILITY && second != POSITION_UTILITY)
                continue;
            // falls through
        case 0:
        case 2:
            if (((method == 0 || method == 1) && potential >= best.mPotential)
                || ((method == 2 || method == 3) && overall >= best.mOverall)) {
                best.mPlayer = players->Get();
                best.mPotential = potential;
                best.mOverall = overall;
            }
            break;
        }
    }
    return best.mPlayer;
}

// Why the club whose turn it is can't pick a player: 2 when it has more than 14 pitchers already and
// the player is another one. Only a fantasy draft has a limit. 0 when it can.
int cPlayerDraft::CheckPlayer(unsigned int player) const
{
    if (mIsFantasy) {
        cDatabaseTableManager* manager = lbl_8061930C;
        unsigned int team = mTurns.GetPicked();
        unsigned int i = 0;
        unsigned int numPitchers = 0;
        for (i = 0; i < kMaxPlayers; ++i) {
            if (IsPicked(i) && mPicks[i].mTeam == team && manager->IsPitcher(mPlayers[i]))
                ++numPitchers;
        }
        if (manager->IsPitcher(player) && numPitchers > 14)
            return 2;
    }
    return 0;
}

// Lists the players that are made new: the legends, or those who make room for the yearly draft, for
// which the picks and the clubs' turns are set up too.
void cPlayerDraft::Prepare(int isLegends)
{
    if (isLegends == 1) {
        ListLegends(&mPlayers);
        mIsFantasy = 0;
    } else {
        mIsFantasy = 0;
        ClearPicks();
        ListDraftOrder(&mTurns);
        mTurns.Rewind();
        ListDraftPool(&mPlayers);
        SortByOverall(&mPlayers, 1);
    }
}

// Gives the players of the list new names and abilities. The ones that the user created are taken
// off the list and hidden. Unless onlyReplace is set, players are added until the database is full.
void cPlayerDraft::GeneratePlayers(int onlyReplace, int newPotential)
{
    if (onlyReplace == 0)
        mPlayers.Rewind();
    else
        mPlayers.Rewind();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = mPlayers.GetCount();
    unsigned int created[kNumCreatedPlayers];
    unsigned int i = 0;
    int isPotentialNew = newPotential == 1;
    for (; i < kNumCreatedPlayers; ++i)
        created[i] = GetCreatedPlayerKey(i);
    cPlayerGenerator* generator = new ((cMemHeap*)0x100) cPlayerGenerator;
    for (i = 0; i < count; ++i) {
        if (i % 16 == 0)
            SYNCTASK_run(0);
        unsigned int player = mPlayers[i];
        int isCreated = 0;
        manager->EraseTreeNode(player);
        for (unsigned int j = 0; j < kNumCreatedPlayers; ++j) {
            if (player == created[j]) {
                isCreated = 1;
                break;
            }
        }
        unsigned int team = manager->GetPlayerTeam(player);
        if (team)
            manager->RemoveTeamPlayer(team, player);
        if (!isCreated) {
            generator->Generate(player, isPotentialNew);
        } else {
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, player, 1);
            mPlayers.Remove(i);
            mPlayers.StepBack();
        }
        mPlayers.Step();
    }
    if (onlyReplace == 0) {
        while (manager->CountAuxiliaryTableRows() < kMaxPlayers)
            mPlayers.Append(generator->Generate(0, 1));
        SYNCTASK_run(0);
    }
    delete generator;
    mPicksLeft = mPlayers.GetCount();
    SortByOverall(&mPlayers, 1);
}

// Makes the staff for a new season: for a dynasty one of each kind, who all have the same ratings, and
// for owner mode enough to fill the five tables.
void cPlayerDraft::GenerateStaff(int seasonKind)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cStaffGenerator* generator = new ((cMemHeap*)0x100) cStaffGenerator(manager);
    if (seasonKind == SEASON_DYNASTY) {
        generator->CreateManager(1);
        generator->CreateHittingCoach(1);
        generator->CreatePitchingCoach(1);
        generator->CreateScout(1);
        generator->CreateTrainer(1);
    } else if (seasonKind == SEASON_OWNER) {
        while (manager->CountManagerRows() + manager->CountTable0SecondaryRows() < 80)
            generator->CreateManager(0);
        while (manager->CountTable1SecondaryRows() < 80)
            generator->CreateHittingCoach(0);
        while (manager->CountTable2SecondaryRows() < 80)
            generator->CreatePitchingCoach(0);
        while (manager->CountTable3SecondaryRows() < 120)
            generator->CreateScout(0);
        while (manager->CountTable4SecondaryRows() < 50)
            generator->CreateTrainer(0);
    }
    delete generator;
    manager->ImportPrimaryTableStorage();
    SYNCTASK_run(0);
}

// Starts the fantasy draft of the whole league, in one of three orders.
void cPlayerDraft::StartFantasyDraft(int order, int pickMode)
{
    mPickMode = pickMode;
    mIsFantasy = 1;
    ClearPicks();
    unsigned int i = 0;
    ListMajorLeagueTeams(&mTurns);
    if (order != DRAFT_ORDER_LISTED) {
        if (order == DRAFT_ORDER_RANDOM) {
            for (; i < mTurns.GetCount(); ++i)
                mTurns.Swap(i, mTurns.PickOffset(i) + i);
        } else if (order == DRAFT_ORDER_USERS_FIRST) {
            PutUsersFirst();
        }
    }
    mTurns.Rewind();
    ReleaseAllPlayers(&mPlayers);
    mPicksLeft = mPlayers.GetCount();
    SortByOverall(&mPlayers, 1);
    mStrategy.Start();
    SYNCTASK_run(0);
}

// Starts the draft of the staff, in one of three orders.
void cPlayerDraft::StartStaffDraft(int order, int pickMode)
{
    mIsStaff = 1;
    mStaffPickMode = pickMode;
    ClearRound();
    unsigned int i = 0;
    ListOrganizations(&mStaffTurns);
    if (order != DRAFT_ORDER_LISTED) {
        if (order == DRAFT_ORDER_RANDOM) {
            for (; i < mStaffTurns.GetCount(); ++i)
                mStaffTurns.Swap(i, mStaffTurns.PickOffset(i) + i);
        } else if (order == DRAFT_ORDER_USERS_FIRST) {
            PutUsersFirstForStaff();
        }
    }
    mStaffTurns.Rewind();
    SYNCTASK_run(0);
}

// Fills the staff of every organization for a dynasty, where the staff plays no part.
void cPlayerDraft::AssignDynastyStaff()
{
    unsigned int count = mStaffTurns.GetCount();
    for (eStaffTable table = STAFF_TABLE_MANAGERS; table <= STAFF_TABLE_TRAINERS; ++table) {
        ListDynastyStaff(&mStaff, table);
        mStaff.Rewind();
        int numRoles = CountStaffPositions(table);
        for (int i = 0; i < numRoles; ++i) {
            int field = GetStaffField(GetStaffPosition(table, i));
            for (unsigned int turn = 0; turn < count; ++turn)
                AssignStaff(field);
        }
    }
}

// Has the organizations fill their staff, one job after the other. For each job they take turns and
// get the best who is left.
void cPlayerDraft::DraftStaff()
{
    unsigned int count = mStaffTurns.GetCount();
    for (eStaffTable table = STAFF_TABLE_MANAGERS; table <= STAFF_TABLE_TRAINERS; ++table) {
        ListFreeStaff(&mStaff, table);
        SortStaffByRating(&mStaff, table, 1);
        mStaff.Rewind();
        int numRoles = CountStaffPositions(table);
        for (int i = 0; i < numRoles; ++i) {
            int field = GetStaffField(GetStaffPosition(table, i));
            mStaffTurns.Rewind();
            for (unsigned int turn = 0; turn < count; ++turn)
                PickStaff(field);
        }
    }
}

// Gives a job of the organization whose turn it is to the staff made up for the dynasty, or three
// years to the one who has it.
int cPlayerDraft::AssignStaff(int field)
{
    unsigned int member = mStaff.GetPicked();
    unsigned int current = lbl_8061930C->ReadPayloadReferenceByKey(field, mStaffTurns.GetPicked());
    int result;
    if (current == 0) {
        result = SignStaff(field, member);
    } else {
        SetStaffContractYears(GetStaffKind(GetFieldStaffPosition(field)), current, 3);
        result = 0;
    }
    mStaffTurns.Step();
    return result;
}

// Fills a job of the organization whose turn it is with the best who is left. The one who has the job
// already gets a new contract.
int cPlayerDraft::PickStaff(int field)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int member = mStaff.GetPicked();
    unsigned int current = manager->ReadPayloadReferenceByKey(field, mStaffTurns.GetPicked());
    int result;
    if (current == 0) {
        result = SignStaff(field, member);
        if (result == 0)
            mStaff.Step();
    } else {
        cStaffOffer offer;
        int position = GetFieldStaffPosition(field);
        int table = GetStaffKind(position);
        cSeason::Get()->GetStaffDemands()->Ask(mStaffTurns.GetPicked(), current, position, &offer.mSalary,
                                               &offer.mYears, 0);
        SetStaffSalarySteps(table, current, manager->GetStaffSalarySteps(offer.mSalary));
        SetStaffContractYears(table, current, offer.mYears);
        result = 0;
    }
    mStaffTurns.Step();
    return result;
}

// Signs a member of the staff for a job, for what he asks.
int cPlayerDraft::SignStaff(int field, unsigned int member)
{
    if (mIsStaff == 1) {
        cDatabaseTableManager* manager = lbl_8061930C;
        cStaffOffer offer;
        int position = GetFieldStaffPosition(field);
        cSeason::Get()->GetStaffDemands()->Ask(mStaffTurns.GetPicked(), member, position, &offer.mSalary,
                                               &offer.mYears, 0);
        int code = manager->GetStaffSalarySteps(offer.mSalary);
        int table = GetStaffKind(position);
        SetStaffSalarySteps(table, member, code);
        SetStaffContractYears(table, member, offer.mYears);
        manager->WritePayloadIntByKey(field, mStaffTurns.GetPicked(), member);
    }
    return 0;
}

// Starts the yearly draft.
void cPlayerDraft::Start()
{
    ClearPicks();
    SetOrder();
    mPicksLeft = mPlayers.GetCount();
}

// Has the teams of another level pick, for the next 25 rounds of a fantasy draft.
void cPlayerDraft::SetLevel(int level)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int field = GetLevelTeamField(level);
    for (unsigned int i = 0; i < mTurns.GetCount(); ++i)
        mTurns.Set(i, manager->ReadPayloadIntByKey(field, manager->GetOrganization(mTurns[i])));
    mStrategy.Start();
}

// Whether it is a user's turn. In a fantasy draft the user may leave the lower levels to the game.
int cPlayerDraft::IsUserTurn() const
{
    unsigned int team = mTurns.GetPicked();
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int organization = manager->GetOrganization(team);
    unsigned int level = manager->GetTeamLevel(team);
    if (mIsFantasy == 1) {
        switch (mPickMode) {
        case 1:
            if (level != kTeamLevelMajor)
                return 0;
            break;
        case 2:
            if (level > kTeamLevelAAA)
                return 0;
            break;
        case 3:
            if (level > kTeamLevelAA)
                return 0;
            break;
        case 4:
            break;
        default:
            return 0;
        }
    }
    for (unsigned int user = 0; user < manager->CountLabelRows(); ++user) {
        if (manager->GetLabelRowWord(user) == organization)
            return 1;
    }
    return 0;
}

// Has the users' clubs pick first.
void cPlayerDraft::PutUsersFirst()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int user = 0; user < manager->CountLabelRows(); ++user) {
        unsigned int organization = manager->GetLabelRowWord(user);
        for (unsigned int i = user + 1; i < mTurns.GetCount(); ++i) {
            if (manager->GetOrganization(mTurns[i]) == organization) {
                mTurns.Swap(user, i);
                break;
            }
        }
    }
}

// Has the users' organizations pick their staff first.
void cPlayerDraft::PutUsersFirstForStaff()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int user = 0; user < manager->CountLabelRows(); ++user) {
        unsigned int organization = manager->GetLabelRowWord(user);
        for (unsigned int i = user + 1; i < mStaffTurns.GetCount(); ++i) {
            if (mStaffTurns[i] == organization) {
                mStaffTurns.Swap(user, i);
                break;
            }
        }
    }
}

// Sets the turns of the yearly draft: the two leagues take turns, each with its worst club first, and
// the National League begins in even years. The last places are changed after that, and which ones
// depends on the league that began. The strengths are last season's.
void cPlayerDraft::SetOrder()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cTeamList<130> leagues[2];
    unsigned int teams[126][2];
    int order[126];
    ListTeams(&leagues[0], TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
    ListTeams(&leagues[1], TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
    int numTeams = leagues[0].GetCount() + leagues[1].GetCount();
    unsigned int league;
    unsigned int i;
    for (league = 0; league < 2; ++league) {
        for (i = 0; i < leagues[league].GetCount(); ++i)
            teams[i][league] = leagues[league][i];
        for (i = 0; i < leagues[league].GetCount() - 1; ++i) {
            for (unsigned int j = i + 1; j < leagues[league].GetCount(); ++j) {
                float value = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, teams[i][league], 0);
                float other = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, teams[j][league], 0);
                if (other < value) {
                    unsigned int team = teams[i][league];
                    teams[i][league] = teams[j][league];
                    teams[j][league] = team;
                }
            }
        }
    }
    PackedCalendarDate date = GetDayDate(manager->GetGameDay(0, kTeamLevelMajor));
    int isNationalFirst;
    if ((date.year & 1) == 0) {
        isNationalFirst = 1;
        league = 1;
    } else {
        isNationalFirst = 0;
        league = 0;
    }
    int next[2];
    int left[2];
    next[0] = 0;
    next[1] = 0;
    left[0] = leagues[0].GetCount();
    left[1] = leagues[1].GetCount();
    for (i = 0; i < numTeams; ++i) {
        order[i] = teams[next[league]][league];
        ++next[league];
        --left[league];
        unsigned int other = league == 0;
        if (left[other] > 0)
            league = other;
    }
    if (isNationalFirst) {
        int team = order[27];
        order[27] = order[28];
        order[28] = order[29];
        order[29] = team;
    } else {
        int last = order[29];
        int team = order[26];
        order[26] = order[27];
        order[27] = order[28];
        order[28] = team;
        order[29] = last;
    }
    ListMajorLeagueTeams(&mTurns);
    for (int turn = 0; turn < numTeams; ++turn)
        mTurns.Set(turn, order[turn]);
}

// Starts with no offer.
cFreeAgentOffer::cFreeAgentOffer()
{
    Clear();
}

// Takes a club's offer when it is a higher salary, or when the club changes its own offer.
void cFreeAgentOffer::Improve(unsigned int team, unsigned int player, int round, const cContract& contract)
{
    if (mContract.mSalary < contract.mSalary || team == mTeam) {
        mTeam = team;
        mPlayer = player;
        mContract = contract;
        mRound = round;
        mStatus = OFFER_OPEN;
    }
}

// Says what has become of the offer.
void cFreeAgentOffer::SetStatus(int status)
{
    mStatus = status;
}

// Keeps what the user has offered, for the menus.
void cFreeAgentOffer::SetUserContract(const cContract& contract)
{
    mUserContract = contract;
}

// Forgets the offer. What the user offered stays.
void cFreeAgentOffer::Clear()
{
    mPlayer = 0;
    mContract.mSalary = 0.0f;
    mContract.mRole = 0;
    mContract.mYears = 0;
    mTeam = 0;
    mRound = 0;
    mStatus = OFFER_OPEN;
}

// Starts without offers.
cFreeAgentOffers::cFreeAgentOffers()
{
    Clear();
}

// Forgets all the offers and ends the round.
void cFreeAgentOffers::Clear()
{
    for (int i = 0; i < kMaxOffers; ++i)
        mOffers[i].Clear();
    mCount = 0;
    mRound.Clear();
}

// Takes an offer out of the list and closes the gap.
void cFreeAgentOffers::RemoveOffer(int index)
{
    if (index < mCount) {
        int last = mCount - 1;
        int i;
        for (i = index; i < last; ++i)
            mOffers[i] = mOffers[i + 1];
        mOffers[i].Clear();
        --mCount;
    }
}

// Takes out all the offers with a status.
void cFreeAgentOffers::RemoveOffers(int status)
{
    for (int i = mCount - 1; i >= 0; --i) {
        if (mOffers[i].GetStatus() == status)
            RemoveOffer(i);
    }
}

// The place of a player's offer in the list, or -1.
int cFreeAgentOffers::FindOffer(unsigned int player) const
{
    for (int i = 0; i < kMaxOffers; ++i) {
        if (mOffers[i].GetPlayer() == player)
            return i;
    }
    return -1;
}

// Makes a player an offer and returns its place in the list. A full list loses the offers that were
// accepted, or else those that are closed, or else the first one.
int cFreeAgentOffers::AddOffer(unsigned int team, unsigned int player, const cContract& contract, int round,
                               int isUser)
{
    if (mCount == kMaxOffers) {
        RemoveOffers(OFFER_ACCEPTED);
        if (mCount == kMaxOffers) {
            RemoveOffers(OFFER_CLOSED);
            if (mCount == kMaxOffers)
                RemoveOffer(0);
        }
    }
    int index = FindOffer(player);
    if (index == -1)
        index = mCount++;
    mOffers[index].Improve(team, player, round, contract);
    if (isUser)
        mOffers[index].SetUserContract(contract);
    return index;
}

// Takes back what an organization offered a player. The list keeps the offer when it is another
// club's by now.
void cFreeAgentOffers::WithdrawOffer(unsigned int player, unsigned int organization)
{
    int index = FindOffer(player);
    if (index != -1) {
        cContract none;
        none.mSalary = 0.0f;
        none.mYears = 0;
        mOffers[index].SetUserContract(none);
        if (organization == GetTeam(index))
            RemoveOffer(index);
    }
}

// Whether a player has an offer.
int cFreeAgentOffers::HasOffer(unsigned int player) const
{
    return FindOffer(player) != -1;
}

// What has become of a player's offer.
const int& cFreeAgentOffers::GetPlayerStatus(unsigned int player) const
{
    int index = FindOffer(player);
    if (index != -1)
        return mOffers[index].GetStatus();
    return gNoOfferStatus;
}

// The contract that a player is offered.
const cContract& cFreeAgentOffers::GetPlayerContract(unsigned int player) const
{
    int index = FindOffer(player);
    if (index != -1)
        return mOffers[index].GetContract();
    return gNoOfferContract;
}

// The team that has made a player's offer, or 0.
unsigned int cFreeAgentOffers::GetPlayerTeam(unsigned int player) const
{
    int index = FindOffer(player);
    if (index != -1)
        return mOffers[index].GetTeam();
    return gNoOfferTeam;
}

// The team that has made an offer.
unsigned int cFreeAgentOffers::GetTeam(int index) const
{
    return mOffers[index].GetTeam();
}

// The player who has an offer.
unsigned int cFreeAgentOffers::GetPlayer(int index) const
{
    return mOffers[index].GetPlayer();
}

// What has become of an offer.
const int& cFreeAgentOffers::GetStatus(int index) const
{
    return mOffers[index].GetStatus();
}

// The contract that is offered.
const cContract& cFreeAgentOffers::GetContract(int index) const
{
    return mOffers[index].GetContract();
}

// What the user offered the player last.
const cContract& cFreeAgentOffers::GetUserContract(int index) const
{
    return mOffers[index].GetUserContract();
}

// The round an offer was made in.
const int& cFreeAgentOffers::GetRound(int index) const
{
    return mOffers[index].GetRound();
}

// Starts a round of offers.
void cFreeAgentOffers::StartRound(int round)
{
    mRound.Start(round);
    mRound.mPlayers.Clear();
}

// Plays the next stage of the round. First the players answer. An offer from this round waits, an older
// one is the likelier to get its answer the more rounds it has waited, and in the last round every one
// does. Then the clubs of the computer each look at a player, five times. A club acts only on a player who
// has an offer from another club. While that one is open it tries to outbid it half of the time, as far
// as its money goes. When it is over the club signs the player for the least he takes.
void cFreeAgentOffers::Update()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
    int round = mRound.GetRound();
    cPlayerList<3250>* players = &mRound.mPlayers;
    switch (mRound.mStage) {
    case STAGE_ANSWER: {
        int count = mCount;
        bool hasAnswers = false;
        for (int i = 0; i < count; ++i) {
            if (GetStatus(i) != OFFER_OPEN)
                continue;
            int waitChance = (64 >> (round - GetRound(i))) + 15;
            if (round == kLastRound)
                waitChance = 0;
            if (rand() % 64 >= waitChance) {
                cContract contract = GetContract(i);
                unsigned int team = GetTeam(i);
                unsigned int player = GetPlayer(i);
                float markup = 0.0f;
                float salary;
                unsigned int years;
                int role;
                demands->Ask(team, player, &salary, &years, &role, 1, 0);
                if (demands->IsAcceptable(player, team, contract.mSalary, contract.mYears, contract.mRole, markup)
                    && SignOrExtendPlayer(demands, player, team, contract.mSalary, contract.mYears,
                                          contract.mRole, 0, 0) == 0) {
                    mOffers[i].SetStatus(manager->GetOrganization(team) == manager->GetLabelRowWord(0)
                                             ? OFFER_ACCEPTED
                                             : OFFER_CLOSED);
                    hasAnswers |= true;
                } else {
                    mOffers[i].SetStatus(OFFER_CLOSED);
                    hasAnswers |= true;
                }
            }
        }
        mRound.SetHasAnswers(hasAnswers);
        mRound.mPlayers.Clear();
        ListFreeAgents(&mRound.mPlayers, 0);
        break;
    }
    case STAGE_OFFER:
    case STAGE_OFFER + 1:
    case STAGE_OFFER + 2:
    case STAGE_OFFER + 3:
    case STAGE_LAST_OFFER: {
        unsigned int numOrganizations = manager->CountPayloadRows();
        unsigned int numUsers = manager->CountLabelRows();
        for (unsigned int row = 0; row < numOrganizations; ++row) {
            SYNCTASK_run(0);
            if (!manager->ReadPayloadIntByRow(ORG_IS_FRANCHISE, row))
                continue;
            unsigned int organization = manager->GetPayloadRowKey(row);
            unsigned int team = manager->ReadPayloadReferenceByRow(ORG_TEAM_MLB, row);
            int isUser = 0;
            for (unsigned int i = 0; i < numUsers; ++i) {
                if (organization == manager->GetLabelRowWord(i)) {
                    isUser = 1;
                    break;
                }
            }
            if (isUser)
                continue;
            cFreeAgentChoice choice;
            if (!ChooseFreeAgent(organization, players, kChoiceRanks[rand() % 26], &choice))
                continue;
            float salary;
            unsigned int years;
            int role;
            demands->Ask(team, choice.mPlayer, &salary, &years, &role, 1, 0);
            int hasOffer = HasOffer(choice.mPlayer);
            if (hasOffer && GetPlayerStatus(choice.mPlayer) == OFFER_OPEN
                && GetTeam(FindOffer(choice.mPlayer)) != team) {
                if (rand() % 4 & 1) {
                    float moneyLeft = manager->GetMoneyLeft(organization);
                    if (salary <= GetPlayerContract(choice.mPlayer).mSalary) {
                        choice.mContract = GetPlayerContract(choice.mPlayer);
                        float raised = choice.mContract.mSalary + rand() % 3 * manager->GetSalaryBase();
                        if (raised > salary * 2.5f)
                            raised = salary * 2.5f;
                        choice.mContract.mSalary = raised;
                        if (choice.mContract.mSalary > manager->GetMaximumSalary())
                            choice.mContract.mSalary = manager->GetMaximumSalary();
                    } else {
                        choice.mContract.mSalary = salary;
                    }
                    float lowest = demands->mLowestSalary;
                    if (choice.mContract.mSalary < lowest)
                        choice.mContract.mSalary = lowest;
                    if (choice.mContract.mSalary < moneyLeft)
                        AddOffer(team, choice.mPlayer, choice.mContract, round, 0);
                }
            } else if (hasOffer && GetTeam(FindOffer(choice.mPlayer)) != team) {
                if (demands->IsAcceptable(choice.mPlayer, team, demands->mLowestSalary, demands->mFewestYears,
                                          demands->mLowestRole, 0.0f)
                    && SignOrExtendPlayer(demands, choice.mPlayer, team, demands->mLowestSalary,
                                          demands->mFewestYears, demands->mLowestRole, 0, 0) == 0)
                    players->Remove(choice.mIndex);
            }
        }
        break;
    }
    case STAGE_DONE:
        break;
    }
    ++mRound.mStage;
}

// Signs a player for a team: a free agent gets a new contract, and one who has a team has his own
// extended. The menus go through the season. Returns 0 when it is done.
int SignOrExtendPlayer(cPlayerDemands* demands, unsigned int player, unsigned int team, float salary,
                       unsigned int years, int role, int isUser, int level)
{
    cContract contract;
    cContract demand;
    cContract lowest;
    contract.mSalary = salary;
    contract.mYears = years;
    contract.mRole = role;
    demand.mSalary = demands->mSalary;
    demand.mYears = demands->mYears;
    demand.mRole = demands->mRole;
    lowest.mSalary = demands->mLowestSalary;
    lowest.mYears = demands->mFewestYears;
    lowest.mRole = demands->mLowestRole;
    if (isUser)
        return cSeason::Get()->SignPlayer(player, contract.mSalary, years, level);
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int organization = manager->GetOrganization(team);
    return manager->GetPlayerTeam(player)
               ? manager->ExtendContract(player, &contract, &demand, &lowest)
               : manager->SignPlayer(player, organization, &contract, &demand, &lowest, level);
}

// Where a pitch breaks to, in eight directions: 0 is up and 4 down, 1 to 3 go to one side, and 5 to 7 to
// the other, that of a right-hander's slider. Curves and screwballs get one of three by chance.
int ChooseBreakDirection(int throws, int pitch)
{
    int direction;
    int turn;
    switch (pitch) {
    case PITCH_CURVE:
        direction = 2;
        if (throws == HAND_RIGHT)
            direction = 4;
        turn = rand() % 3;
        direction += turn;
        break;
    case PITCH_SCREWBALL:
        direction = 4;
        if (throws == HAND_RIGHT)
            direction = 2;
        turn = rand() % 3;
        direction += turn;
        break;
    case PITCH_SLIDER:
        direction = 2;
        if (throws == HAND_RIGHT)
            direction = 6;
        break;
    case PITCH_CHANGEUP:
    case PITCH_KNUCKLE:
    case PITCH_SINKER:
    case PITCH_SPLITFINGER:
        direction = 4;
        break;
    case PITCH_TWOSEAM:
        direction = 3;
        if (throws == HAND_RIGHT)
            direction = 5;
        break;
    case PITCH_CUTTER:
        direction = 1;
        if (throws == HAND_RIGHT)
            direction = 7;
        break;
    default:
        direction = 0;
        break;
    }
    return direction;
}

// Reads the tables from the disc.
cPlayerGenTables::cPlayerGenTables()
{
    mNames.Load("names.csv");
    mPower.Fill("power.csv");
    mContact.Fill("contact.csv");
    mBaserunning.Fill("baserun.csv");
    mFielding.Fill("fielding.csv");
    mMovement.Fill("movement.csv");
    mStamina.Fill("stamina.csv");
    mControl.Fill("control.csv");
    mBunting.Fill("buntgen.csv");
    mHitterTendencies.Fill("hittend.csv");
    mPickoff.Fill("pickoff.csv");
    mPlatePitching.Fill("platepit.csv");
    mDurability.Fill("durable.csv");
    mPlateDiscipline.Fill("discipli.csv");
    mEthnicities.Fill("ethnic.csv");
    mHairStyles.Fill("hair.csv");
    mHeights.Fill("height.csv");
    mWeights.Fill("weight.csv");
    mBodyTypes.Fill("body.csv");
    mSecondaryPositions.Fill("secpos.csv");
    mFastballSpeeds.Fill("4sfbvel.csv");
    mKnuckleballSpeeds.Fill("knuckle.csv");
    mHotColdZones.Fill("hczone.csv");
    mPositions.Fill("star.csv");
}

// Marks every pitch as one that the pitcher does not throw yet.
inline void cPlayerGenerator::ClearPitches()
{
    for (unsigned int i = 0; i < kNumPitches; ++i)
        mPitches[i].mIsUsed = 0;
}

// Sets how common each pitch is, in percent.
cPlayerGenerator::cPlayerGenerator()
{
    ClearPitches();
    mPitches[PITCHTYPE_NONE].mOdds = 100.0f;
    mPitches[PITCH_CHANGEUP].mOdds = 80.0f;
    mPitches[PITCH_CURVE].mOdds = 90.0f;
    mPitches[PITCH_KNUCKLE].mOdds = 5.0f;
    mPitches[PITCH_SCREWBALL].mOdds = 5.0f;
    mPitches[PITCH_SINKER].mOdds = 30.0f;
    mPitches[PITCH_SLIDER].mOdds = 50.0f;
    mPitches[PITCH_SPLITFINGER].mOdds = 50.0f;
    mPitches[PITCH_TWOSEAM].mOdds = 95.0f;
    mPitches[PITCH_CUTTER].mOdds = 10.0f;
    mPitches[PITCH_CIRCLECHANGE].mOdds = 5.0f;
    mPitches[PITCH_FORKBALL].mOdds = 5.0f;
    mPitches[PITCH_KNUCKLECURVE].mOdds = 5.0f;
    mPitches[PITCH_PALMBALL].mOdds = 5.0f;
    mPitches[PITCH_SLURVE].mOdds = 5.0f;
}

// The lowest rating of each step of five.
const unsigned char kRatingSteps[20] = {
    0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95
};

// Makes a player: draws everything from the tables, and writes it to the rows of the player or to those
// of a new one. The stars are kept unless new ones are asked for, and a pitcher stays one.
unsigned int cPlayerGenerator::Generate(unsigned int player, int newPotential)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int key = player;
    unsigned int i;
    int position = POSITION_FIRST_BASE;
    int secondary;
    int stars = 0;
    float roll;
    float roll2;
    if (newPotential == 1 || key == 0) {
        // The position is drawn only after this, so everyone's stars come from the row of the first basemen.
        roll = GetRandomFraction();
        roll2 = 0.0f;
        for (i = 0; i < 5; ++i) {
            roll2 += mPositions.GetValue(position, i);
            if (roll < roll2) {
                stars = i;
                break;
            }
        }
    } else {
        stars = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, key);
    }
    if (player == 0) {
        int tries = 0;
        do {
            roll2 = GetRandomFraction();
            ++tries;
            roll = 0.0f;
            for (i = 0; i < NUM_RATED_POSITIONS; ++i) {
                roll += mPositions.GetRowValue(i);
                if (roll2 < roll) {
                    position = i;
                    break;
                }
            }
            if (tries > 10) {
                position = POSITION_FIRST_BASE;
                break;
            }
        } while (manager->CountExtendedTableRows() >= kMaxPitchers
                 && (position == POSITION_PITCHER || position == POSITION_RELIEVER));
        roll2 = GetRandomFraction();
        secondary = mSecondaryPositions.PickPosition(position, roll2);
    } else {
        position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        secondary = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player);
        if (position != POSITION_PITCHER && position != POSITION_RELIEVER) {
            do {
                roll2 = GetRandomFraction();
                roll = 0.0f;
                for (i = 0; i < NUM_RATED_POSITIONS; ++i) {
                    roll += mPositions.GetRowValue(i);
                    if (roll2 < roll) {
                        position = i;
                        break;
                    }
                }
            } while (position == POSITION_PITCHER || position == POSITION_RELIEVER);
            roll2 = GetRandomFraction();
            secondary = mSecondaryPositions.PickPosition(position, roll2);
        } else {
            secondary = position == POSITION_PITCHER ? POSITION_RELIEVER : POSITION_PITCHER;
        }
    }
    ClearPitches();

    char firstName[128];
    char lastName[128];
    mNames.PickName(firstName, sizeof(firstName), lastName, sizeof(lastName));
    if (player == 0)
        key = manager->AddPlayer(firstName, lastName, position, secondary);
    manager->ClearPlayerRow(key);
    if (manager->HasExtendedKey(key) == true)
        manager->ClearPitcherRow(key);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, key, position);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, key, secondary);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, key, stars);
    manager->WriteAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, key, firstName);
    manager->WriteAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, key, lastName);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_AUDIOID, key, cSeason::Get()->GetAudioID(lastName));
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PHOTO, key, 2);

    // Nobody gets 42, which the league has retired.
    int number;
    do {
        roll2 = GetRandomFraction();
        number = CLAMP((int)(roll2 * 99.0f), 0, 99);
    } while (number == 42);
    roll2 = GetRandomFraction();
    int ditty = CLAMP((int)(roll2 * 6.0f), 0, 6);
    int throws = HAND_RIGHT;
    if (position == POSITION_FIRST_BASE || position == POSITION_LEFT_FIELD || position == POSITION_CENTER_FIELD
        || position == POSITION_RIGHT_FIELD || position == POSITION_PITCHER || position == POSITION_RELIEVER) {
        roll = GetRandomFraction();
        if (roll < 0.35f)
            throws = HAND_LEFT;
    }
    roll = GetRandomFraction();
    int bats = roll > 0.4f ? HAND_RIGHT : roll > 0.1f ? HAND_LEFT : HAND_BOTH;
    roll = GetRandomFraction();
    unsigned int age = 18 + rand() % 3;
    roll = GetRandomFraction();
    int extraDays = rand() % 365;
    int days = (int)(age * 365.25f) + extraDays;
    int birthday = manager->GetGameDay(0, 0) - days;
    roll = GetRandomFraction();
    unsigned int row = mHeights.PickRow(roll);
    int height = mHeights.GetInches(row);
    int build = mHeights.GetBuild(row);
    roll = GetRandomFraction();
    int weight = mWeights.GetPounds(build, mWeights.PickRow(build, roll)) + rand() % 9;
    int bodyType = mBodyTypes.GetBodyType(weight, height);
    int boneProfile;
    if (bodyType == 0)
        boneProfile = 25 + rand() % 1;
    else if (bodyType == 1)
        boneProfile = 27 + rand() % 7;
    else
        boneProfile = 35 + rand() % 2;
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BONEPROFILE, key, boneProfile);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_JERSEYNUM, key, number);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, key, birthday);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_HEIGHT, key, height - 48);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_WEIGHT, key, weight - 100);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BODYTYPE, key, bodyType);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATS, key, bats);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_THROWS, key, throws);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_DITTY, key, ditty);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, key, 0);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SALARY, key, 0);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, key, 0);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, key, 0);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, key, 0);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_ENERGYLEVEL, key,
                                    manager->GetAuxiliaryFieldMaximum(PLAYERATTRIB_ENERGYLEVEL));
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PLAYEDTODAY, key, 0);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, key, rand() % 4);

    // The equipment and the face.
    int catcherMask = GetRandomFraction() >= 0.5f;
    int battingGloves = GetRandomFraction() < 0.9f;
    int socks = GetRandomFraction() >= 0.9f;
    int gloveColour = rand() % 4;
    int batColour = rand() % 8;
    int shinGuard = GetRandomFraction() >= 0.5f;
    int elbowGuard = GetRandomFraction() >= 0.5f;
    roll = GetRandomFraction();
    int wristBand = roll < 0.5f ? 2 : roll < 0.75f ? 1 : 0;
    roll = GetRandomFraction();
    int facialHair = 0;
    if (roll < 0.5f)
        facialHair = 0;
    else if (roll < 0.53f)
        facialHair = 1;
    else if (roll < 0.56f)
        facialHair = 2;
    else if (roll < 0.59f)
        facialHair = 3;
    else if (roll < 0.62f)
        facialHair = 4;
    else if (roll < 0.65f)
        facialHair = 5;
    else if (roll < 0.9f)
        facialHair = 6;
    else if (roll < 0.95f)
        facialHair = 7;
    else
        facialHair = 8;
    int hairColour = 0;
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_CATCHERMASK, key, catcherMask);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATGLOVE, key, battingGloves);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SOCKS, key, socks);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_FIELDGLOVECOLOUR, key, gloveColour);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATCOLOUR, key, batColour);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SHINGUARD, key, shinGuard);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_ELBOWGUARD, key, elbowGuard);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_WRISTBAND, key, wristBand);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_FACIALHAIR, key, facialHair);
    roll = GetRandomFraction();
    row = mEthnicities.PickRow(roll);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SKIN_TONE, key, mEthnicities.GetSkinTone(row));
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_FACE, key, mEthnicities.GetFace(row) + 901);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_FACE2004STYLE, key, 0);
    roll = GetRandomFraction();
    int ethnicity = mEthnicities.GetEthnicity(row);
    if (ethnicity == 1) {
        if (roll < 0.1f)
            hairColour = 4;
        else if (roll < 0.4f)
            hairColour = 5;
    } else if (ethnicity == 2) {
        if (roll < 0.05f)
            hairColour = 1;
        else if (roll < 0.15f)
            hairColour = 2;
        else if (roll < 0.2f)
            hairColour = 3;
        else if (roll < 0.6f)
            hairColour = 4;
        else if (roll < 0.9f)
            hairColour = 5;
    }
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_HAIRCOLOUR, key, hairColour);
    roll = GetRandomFraction();
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_HAIRSTYLE, key, mHairStyles.PickStyle(ethnicity, roll));
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SWINGTYPE, key, rand() % 2);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BATTINGSTANCE, key, rand() % 4);

    // The abilities. The odds of the bunts go by the power. Bunts, pickoffs and breaks are stored as a
    // quarter of the rating less nine.
    int speed = PickRatingAtPosition(stars, position, &mBaserunning);
    int throwStrength = PickSmallRating(stars, position, &mFielding);
    int throwAccuracy = PickSmallRating(stars, position, &mFielding);
    int fielding = PickSmallRating(stars, position, &mFielding);
    int range = PickSmallRating(stars, position, &mFielding);
    int durability = PickSmallRating(stars, position, &mFielding);
    int discipline = PickSmallRating(stars, position, &mContact);
    int stealing = PickSmallRating(stars, position, &mBaserunning);
    int baserunning = PickSmallRating(stars, position, &mBaserunning);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SPEED, key, speed);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_THROWSTRENGTH, key, throwStrength);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_THROWACCURACY, key, throwAccuracy);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_FIELDING, key, fielding);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_RANGE, key, range);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_DURABILITY, key, durability);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PLATEDISCIPLINE, key, discipline);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_STEALING_AGGRESSIVE, key, stealing);
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BASERUNNING, key, baserunning);
    int power = PickRatingAtPosition(stars, position, &mPower);
    int contact = PickRatingAtPosition(stars, position, &mContact);
    int column = 2;
    if (power < 59)
        column = 0;
    else if (power < 79)
        column = 1;
    roll = GetRandomFraction();
    unsigned int step = mBunting.PickBucket(column, roll);
    int extra = rand() % 5;
    int bunting = kRatingSteps[step] + extra;
    bunting = bunting / 4 - 9;
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_BUNTING, key, bunting);
    if (bats == HAND_RIGHT) {
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, key, SPLIT_RIGHT, contact);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, key, SPLIT_RIGHT, power);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, key, SPLIT_LEFT,
                                                 (int)CLAMP((float)(contact - 10), 36.0f, 100.0f));
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, key, SPLIT_LEFT,
                                                 (int)CLAMP((float)(power - 10), 36.0f, 100.0f));
    } else if (bats == HAND_LEFT) {
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, key, SPLIT_LEFT, contact);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, key, SPLIT_LEFT, power);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, key, SPLIT_RIGHT,
                                                 (int)CLAMP((float)(contact - 10), 36.0f, 100.0f));
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, key, SPLIT_RIGHT,
                                                 (int)CLAMP((float)(power - 10), 36.0f, 100.0f));
    } else {
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, key, SPLIT_LEFT, contact);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, key, SPLIT_LEFT, power);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, key, SPLIT_RIGHT, contact);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, key, SPLIT_RIGHT, power);
    }
    // All the zones but the last one.
    for (i = 0; i < 8; ++i) {
        int column = LRATTRIB_HIT_UL + i;
        for (unsigned int split = 0; split < NUM_STAT_SPLITS; ++split) {
            int zone = mHotColdZones.GetZone(split, bats, contact, i);
            manager->WriteAuxiliarySecondaryIntByKey(column, key, split, zone);
        }
    }
    for (i = 0; i < NUM_STAT_SPLITS; ++i) {
        int homeRuns = mHotColdZones.GetHomeRunPercent(i, bats, contact);
        int center = mHotColdZones.GetCenterFieldPercent(i, bats, contact);
        int left = mHotColdZones.GetLeftFieldPercent(i, bats, contact);
        int right = mHotColdZones.GetRightFieldPercent(i, bats, contact);
        int flyBalls = mHotColdZones.GetFlyBallPercent(i, bats, contact);
        int lineDrives = mHotColdZones.GetLineDrivePercent(i, bats, contact);
        int groundBalls = mHotColdZones.GetGroundBallPercent(i, bats, contact);
        ScaleDatabaseParts(&left, &right, &center, 100);
        ScaleDatabaseParts(&flyBalls, &lineDrives, &groundBalls, 100);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_LF_PCT, key, i, left);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CF_PCT, key, i, center);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_RF_PCT, key, i, right);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_HR_PCT, key, i, homeRuns);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_FB_PCT, key, i, flyBalls);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_LD_PCT, key, i, lineDrives);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_GB_PCT, key, i, groundBalls);
    }
    SetSwingRatings(key);

    if (manager->HasExtendedKey(key)) {
        int group = position == POSITION_PITCHER ? RATING_GROUP_STARTER_PITCHES : RATING_GROUP_RELIEVER_PITCHES;
        int stamina = PickRating(stars, group, &mStamina);
        int pickoff = PickRating(stars, RATING_GROUP_PITCHER, &mFielding);
        pickoff = pickoff / 4 - 9;
        manager->WriteExtendedIntByKey(PITCHATTRIB_STAMINA, key, stamina);
        manager->WriteExtendedIntByKey(PITCHATTRIB_CURRENT_STAMINA_NL, key, stamina);
        manager->WriteExtendedIntByKey(PITCHATTRIB_PICKOFF, key, pickoff);
        int delivery = 1;
        roll = GetRandomFraction();
        if (throws == HAND_RIGHT) {
            if (roll < 0.2f)
                delivery = 0;
            else if (roll < 0.3f)
                delivery = 2;
            else if (roll < 0.35f)
                delivery = 3;
        } else {
            if (roll < 0.05f)
                delivery = 0;
            else if (roll < 0.35f)
                delivery = 2;
            else if (roll < 0.4f)
                delivery = 3;
        }
        manager->WriteExtendedIntByKey(PITCHATTRIB_PITCHER_DELIVERY, key, delivery);
        unsigned int numPitches = 2;
        roll = GetRandomFraction();
        if (position == POSITION_PITCHER) {
            if (roll < 0.05f)
                numPitches = 2;
            else if (roll < 0.5f)
                numPitches = 3;
            else if (roll < 0.85f)
                numPitches = 4;
            else
                numPitches = 5;
        } else {
            if (roll < 0.35f)
                numPitches = 2;
            else if (roll < 0.85f)
                numPitches = 3;
            else
                numPitches = 4;
        }
        int movement = PickRating(stars, group, &mMovement);
        int direction = ChooseBreakDirection(throws, PITCHTYPE_NONE);
        int control = PickRating(stars, group, &mControl);
        movement = movement / 4 - 9;
        roll = GetRandomFraction();
        int velocity = mFastballSpeeds.PickSpeed(stars, roll);
        manager->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_MOVEMENT, key, movement);
        manager->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_DESCRIPTION, key, direction);
        manager->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_CONTROL, key, control);
        manager->WriteExtendedIntByKey(PITCHATTRIB_FASTBALL_VELOCITY, key, velocity);
        mPitches[PITCHTYPE_NONE].mIsUsed = 1;
        if (numPitches > 1) {
            int pitch = PickPitch();
            int movement = PickRating(stars, group, &mMovement);
            int direction = ChooseBreakDirection(throws, pitch);
            int control = PickRating(stars, group, &mControl);
            int velocity = PickPitchSpeed(pitch, stars);
            movement = movement / 4 - 9;
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_TYPE, key, pitch);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_MOVEMENT, key, movement);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_DESCRIPTION, key, direction);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_CONTROL, key, control);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_VELOCITY, key, velocity);
        } else {
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH2_MOVEMENT, key, 0);
        }
        if (numPitches > 2) {
            int pitch = PickPitch();
            int movement = PickRating(stars, group, &mMovement);
            int direction = ChooseBreakDirection(throws, pitch);
            int control = PickRating(stars, group, &mControl);
            int velocity = PickPitchSpeed(pitch, stars);
            movement = movement / 4 - 9;
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_TYPE, key, pitch);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_MOVEMENT, key, movement);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_DESCRIPTION, key, direction);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_CONTROL, key, control);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH3_VELOCITY, key, velocity);
        }
        if (numPitches > 3) {
            int pitch = PickPitch();
            int movement = PickRating(stars, group, &mMovement);
            int direction = ChooseBreakDirection(throws, pitch);
            int control = PickRating(stars, group, &mControl);
            int velocity = PickPitchSpeed(pitch, stars);
            movement = movement / 4 - 9;
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_TYPE, key, pitch);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_MOVEMENT, key, movement);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_DESCRIPTION, key, direction);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_CONTROL, key, control);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH4_VELOCITY, key, velocity);
        }
        if (numPitches > 4) {
            int pitch = PickPitch();
            int movement = PickRating(stars, group, &mMovement);
            int direction = ChooseBreakDirection(throws, pitch);
            int control = PickRating(stars, group, &mControl);
            int velocity = PickPitchSpeed(pitch, stars);
            movement = movement / 4 - 9;
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_TYPE, key, pitch);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_MOVEMENT, key, movement);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_DESCRIPTION, key, direction);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_CONTROL, key, control);
            manager->WriteExtendedIntByKey(PITCHATTRIB_PITCH5_VELOCITY, key, velocity);
        }
    }
    manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_OFFERCOUNT, key, 0);
    return key;
}

// Draws a rating from a table of odds, by the stars of the player and a group of positions.
int cPlayerGenerator::PickRating(int stars, int group, const RatingDistributionTable* table)
{
    float roll = GetRandomFraction();
    unsigned int step = table->PickBucket(stars, group, roll);
    int extra = rand() % 5;
    return kRatingSteps[step] + extra;
}

// The same for a position: the tables put those that are alike together.
int cPlayerGenerator::PickRatingAtPosition(int stars, int position, const RatingDistributionTable* table)
{
    int group = RATING_GROUP_OTHER;
    if (position == POSITION_THIRD_BASE || position == POSITION_CATCHER)
        group = RATING_GROUP_THIRD_BASE_CATCHER;
    else if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
        group = RATING_GROUP_PITCHER;
    else if (position == POSITION_LEFT_FIELD)
        group = RATING_GROUP_LEFT_FIELD;
    else if (position == POSITION_FIRST_BASE)
        group = RATING_GROUP_FIRST_BASE;
    else if (position == POSITION_RIGHT_FIELD)
        group = RATING_GROUP_RIGHT_FIELD;
    return PickRating(stars, group, table);
}

// The same for the ratings that go up to 15.
int cPlayerGenerator::PickSmallRating(int stars, int position, const RatingDistributionTable* table)
{
    float rating = PickRatingAtPosition(stars, position, table);
    return (int)(rating * 0.16f);
}

// The odds of all the pitches that the pitcher does not throw yet.
float cPlayerGenerator::GetOddsLeft()
{
    float odds = 0.0f;
    for (unsigned int i = 0; i < kNumPitches; ++i) {
        if (!mPitches[i].mIsUsed)
            odds += mPitches[i].mOdds;
    }
    return odds;
}

// Draws the speed of a pitch, in miles an hour: a fastball's, less a few for eight of the others. The
// knuckleball has a table of its own. The circle change, forkball, knuckle curve, palmball and slurve keep
// the speed of a fastball.
int cPlayerGenerator::PickPitchSpeed(int pitch, int stars)
{
    float roll = GetRandomFraction();
    int speed = mFastballSpeeds.PickSpeed(stars, roll);
    switch (pitch) {
    case PITCH_CHANGEUP:
    case PITCH_CURVE:
        speed -= 10 + rand() % 7;
        break;
    case PITCH_KNUCKLE:
        speed = mKnuckleballSpeeds.PickSpeed(roll);
        break;
    case PITCH_SCREWBALL:
    case PITCH_SLIDER:
    case PITCH_SPLITFINGER:
        speed -= 7 + rand() % 3;
        break;
    case PITCH_SINKER:
    case PITCH_CUTTER:
        speed -= 5 + rand() % 3;
        break;
    case PITCH_TWOSEAM:
        speed -= 3 + rand() % 3;
        break;
    }
    return speed;
}

// Draws one more pitch for the pitcher by the odds, and marks it. When the draw finds none it is the last
// one that is left.
int cPlayerGenerator::PickPitch()
{
    int pitch = PITCH_CHANGEUP;
    float roll = GetRandomFraction();
    float sum = 0.0f;
    float total = GetOddsLeft();
    unsigned int i;
    for (i = PITCH_CHANGEUP; i < kNumPitches; ++i) {
        if (!mPitches[i].mIsUsed) {
            sum += mPitches[i].mOdds / total;
            if (roll < sum) {
                pitch = i;
                mPitches[i].mIsUsed = 1;
                break;
            }
        }
    }
    if (i >= kNumPitches) {
        for (int j = PITCH_SLURVE; j > 0; --j) {
            if (!mPitches[j].mIsUsed) {
                pitch = j;
                mPitches[j].mIsUsed = 1;
                break;
            }
        }
    }
    return pitch;
}

// Ages count from the year of the game's day.
cStaffGenerator::cStaffGenerator(cDatabaseTableManager* manager)
{
    mYear = 0;
    mManager = manager;
    int day = manager->GetGameDay(0, 0);
    mYear = GetDayDate(day).year;
}

// Adds a made-up manager to the database.
void cStaffGenerator::CreateManager(int isForDynasty)
{
    cStoredStaff row;
    MakeManager(&row);
    switch (isForDynasty) {
    case 0:
        break;
    case 1:
        SetManagerRatings(&row);
        break;
    }
    mManager->InsertTable0StorageRow(row.mKey, (const DatabaseCompactIndexRow*)&row);
}

// Adds a made-up hitting coach to the database.
void cStaffGenerator::CreateHittingCoach(int isForDynasty)
{
    cStoredStaff row;
    MakeHittingCoach(&row);
    switch (isForDynasty) {
    case 0:
        break;
    case 1:
        SetHittingCoachRatings(&row);
        break;
    }
    mManager->InsertTable1StorageRow(row.mKey, &row);
}

// Adds a made-up pitching coach to the database.
void cStaffGenerator::CreatePitchingCoach(int isForDynasty)
{
    cStoredStaff row;
    MakePitchingCoach(&row);
    switch (isForDynasty) {
    case 0:
        break;
    case 1:
        SetPitchingCoachRatings(&row);
        break;
    }
    mManager->InsertTable2StorageRow(row.mKey, &row);
}

// Adds a made-up scout to the database.
void cStaffGenerator::CreateScout(int isForDynasty)
{
    cStoredStaff row;
    MakeScout(&row);
    switch (isForDynasty) {
    case 0:
        break;
    case 1:
        SetScoutRatings(&row);
        break;
    }
    mManager->InsertTable3StorageRow(row.mKey, &row);
}

// Adds a made-up trainer to the database.
void cStaffGenerator::CreateTrainer(int isForDynasty)
{
    cStoredStaff row;
    MakeTrainer(&row);
    switch (isForDynasty) {
    case 0:
        break;
    case 1:
        SetTrainerRatings(&row);
        break;
    }
    mManager->InsertTable4StorageRow(row.mKey, &row);
}

// Fills in the row of a manager: 40 to 54 years old, and without a contract.
void cStaffGenerator::MakeManager(cStoredStaff* row)
{
    MEM_clear(row, sizeof(*row));
    FillWithRandomBytes(row, sizeof(*row));
    row->mBirthYear = ChooseBirthYear(40, 55);
    row->mSalary = GetManagerSalary(row);
    row->mContractYears = 0;
    row->mIsRealLife = 0;
}

// Fills in the row of a hitting coach: 35 to 54 years old, and without a contract.
void cStaffGenerator::MakeHittingCoach(cStoredStaff* row)
{
    MEM_clear(row, sizeof(*row));
    FillWithRandomBytes(row, sizeof(*row));
    row->mBirthYear = ChooseBirthYear(35, 55);
    row->mSalary = GetHittingCoachSalary(row);
    row->mContractYears = 0;
    row->mIsRealLife = 0;
}

// Fills in the row of a pitching coach: 35 to 54 years old, and without a contract.
void cStaffGenerator::MakePitchingCoach(cStoredStaff* row)
{
    MEM_clear(row, sizeof(*row));
    FillWithRandomBytes(row, sizeof(*row));
    row->mBirthYear = ChooseBirthYear(35, 55);
    row->mSalary = GetPitchingCoachSalary(row);
    row->mContractYears = 0;
    row->mIsRealLife = 0;
}

// Fills in the row of a scout: 35 to 54 years old, and without a contract.
void cStaffGenerator::MakeScout(cStoredStaff* row)
{
    MEM_clear(row, sizeof(*row));
    FillWithRandomBytes(row, sizeof(*row));
    row->mBirthYear = ChooseBirthYear(35, 55);
    row->mSalary = GetScoutSalary(row);
    row->mContractYears = 0;
    row->mIsRealLife = 0;
}

// Fills in the row of a trainer: 35 to 54 years old, and without a contract.
void cStaffGenerator::MakeTrainer(cStoredStaff* row)
{
    MEM_clear(row, sizeof(*row));
    FillWithRandomBytes(row, sizeof(*row));
    row->mBirthYear = ChooseBirthYear(35, 55);
    row->mSalary = GetTrainerSalary(row);
    row->mContractYears = 0;
    row->mIsRealLife = 0;
}

// Gives a manager the ratings of a dynasty.
void cStaffGenerator::SetManagerRatings(cStoredStaff* row)
{
    row->mIsRealLife = 1;
    row->mRating = kDynastyRating;
    row->mCoach.mSecond = kDynastyRating;
    row->mCoach.mThird = kDynastyRating;
    row->mCoach.mFourth = kDynastyRating;
}

// Gives a hitting coach the ratings of a dynasty. The fourth one stays random.
void cStaffGenerator::SetHittingCoachRatings(cStoredStaff* row)
{
    row->mIsRealLife = 1;
    row->mRating = kDynastyRating;
    row->mCoach.mSecond = kDynastyRating;
    row->mCoach.mThird = kDynastyRating;
}

// Gives a pitching coach the ratings of a dynasty.
void cStaffGenerator::SetPitchingCoachRatings(cStoredStaff* row)
{
    row->mIsRealLife = 1;
    row->mRating = kDynastyRating;
    row->mPitchingCoach.mSecond = kDynastyRating;
    row->mPitchingCoach.mThird = kDynastyRating;
    row->mPitchingCoach.mFourth = kDynastyRating;
    row->mPitchingCoach.mFifth = kDynastyRating;
}

// Gives a scout the ratings of a dynasty.
void cStaffGenerator::SetScoutRatings(cStoredStaff* row)
{
    row->mIsRealLife = 1;
    row->mRating = kDynastyRating;
    row->mScout.mSecond = kDynastyRating;
    row->mScout.mThird = kDynastyRating;
    row->mScout.mFourth = kDynastyRating;
    row->mScout.mFifth = kDynastyRating;
}

// Gives a trainer the ratings of a dynasty.
void cStaffGenerator::SetTrainerRatings(cStoredStaff* row)
{
    row->mIsRealLife = 1;
    row->mRating = kDynastyRating;
}

// Fills a row with random bytes.
void cStaffGenerator::FillWithRandomBytes(void* row, int size)
{
    unsigned char* bytes = (unsigned char*)row;
    for (int i = 0; i < size; ++i) {
        float roll = GetRandomFraction();
        *bytes = (unsigned int)(roll * 256.0f);
        ++bytes;
    }
}

// Picks an age from the youngest to one below the oldest and returns the year of birth as the database
// stores it.
int cStaffGenerator::ChooseBirthYear(int youngest, int oldest)
{
    float roll = GetRandomFraction();
    int age = youngest + (int)(roll * (oldest - youngest));
    int year = mYear - age - GetDayDate(1).year;
    return CLAMP(year, 0, 255);
}

// What a manager earns, in steps.
int cStaffGenerator::GetManagerSalary(const cStoredStaff* row)
{
    return ChooseSalary((row->mRating + row->mCoach.mSecond + row->mCoach.mThird + row->mCoach.mFourth) / 4, 1, 20);
}

// What a hitting coach earns, in steps.
int cStaffGenerator::GetHittingCoachSalary(const cStoredStaff* row)
{
    return ChooseSalary((row->mRating + row->mCoach.mSecond + row->mCoach.mThird) / 3, 1, 10);
}

// What a pitching coach earns, in steps.
int cStaffGenerator::GetPitchingCoachSalary(const cStoredStaff* row)
{
    return ChooseSalary((row->mRating + row->mPitchingCoach.mSecond + row->mPitchingCoach.mThird
                         + row->mPitchingCoach.mFourth + row->mPitchingCoach.mFifth) / 5, 1, 10);
}

// What a scout earns, in steps.
int cStaffGenerator::GetScoutSalary(const cStoredStaff* row)
{
    return ChooseSalary((row->mRating + row->mScout.mSecond + row->mScout.mThird + row->mScout.mFourth
                         + row->mScout.mFifth) / 5, 0, 4);
}

// What a trainer earns, in steps.
int cStaffGenerator::GetTrainerSalary(const cStoredStaff* row)
{
    return ChooseSalary(row->mRating, 0, 2);
}

// A salary between the lowest and the highest by a rating, which is first moved by a random number from
// -16 to 15.
int cStaffGenerator::ChooseSalary(int rating, int lowest, int highest)
{
    int change = (int)(GetRandomFraction() * 2.0f * 16.0f) - 16;
    int moved = rating + change;
    int value = CLAMP(moved, 0, 127);
    return lowest + value * (highest - lowest) / 127;
}

// The day's moves are over until Start.
cRosterMoves::cRosterMoves()
    : mStage(ROSTER_MOVES_STAGE_OVER), mResult(ROSTER_MOVES_DONE), mTradeOffers(0), mRecovery(0)
{
    mTradeOffers = new ((cMemHeap*)0) cTradeOffers;
    if (!mRecovery)
        mRecovery = new ((cMemHeap*)0) cPlayerRecovery;
}

// Deletes the two parts.
cRosterMoves::~cRosterMoves()
{
    DELETE_AND_CLEAR(mTradeOffers);
    DELETE_AND_CLEAR(mRecovery);
}

// Begins a new day.
void cRosterMoves::Start()
{
    mStage = ROSTER_MOVES_STAGE_TRADES;
    mResult = ROSTER_MOVES_DONE;
    mTradeOffers->Start();
    mRecovery->Start();
}

// Goes on with the day. Stops when there is something to tell the user.
int cRosterMoves::Update()
{
    mResult = ROSTER_MOVES_RUNNING;
    switch (mStage) {
    case ROSTER_MOVES_STAGE_TRADES:
        mTradeOffers->Update();
        if (mTradeOffers->GetState() == cTradeOffers::kNoOffer)
            ++mStage;
        else if (mTradeOffers->GetState() == cTradeOffers::kOfferWaiting)
            mResult = ROSTER_MOVES_TRADE_OFFER;
        break;
    case ROSTER_MOVES_STAGE_RECOVERY: {
        int i = 0;
        do {
            if (i % 512 == 0)
                SYNCTASK_run(0);
            ++i;
            mRecovery->Update();
        } while (mRecovery->mResult == RECOVERY_NONE);
        switch (mRecovery->mResult) {
        case RECOVERY_OVER:
            ++mStage;
            break;
        case RECOVERY_OTHER_HEALED:
            FixRosters(mRecovery->mTeam);
            break;
        case RECOVERY_USER_HEALED:
            mResult = ROSTER_MOVES_PLAYER_HEALED;
            break;
        }
        break;
    }
    case ROSTER_MOVES_STAGE_DISABLED_LISTS:
        if (ActivateDisabledPlayers(0, 1))
            mResult = ROSTER_MOVES_STAY_OVER;
        else
            ++mStage;
        break;
    case ROSTER_MOVES_STAGE_OVER:
        mResult = ROSTER_MOVES_DONE;
        break;
    default:
        mResult = ROSTER_MOVES_DONE;
        break;
    }
    return mResult;
}

// The user's player who is fit again.
unsigned int cRosterMoves::GetHealedPlayer() const
{
    return mRecovery->mPlayer;
}

// The injury he had.
int cRosterMoves::GetHealedInjury() const
{
    return mRecovery->mInjury;
}

// Brings back the players who have been on a disabled list long enough, in the user's clubs, in the others or in
// both. In the clubs that are left alone the last such player is noted, and the result is 1. FixRosters is given
// the organization here, where the other callers give it a club.
int cRosterMoves::ActivateDisabledPlayers(int forUser, int forOthers)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cTeamList<130> teams;
    int isWaiting = 0;
    ListTeams(&teams, TEAMS_ALL_LEVELS);
    int today = cSeason::Get()->GetCurrentDay();
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        unsigned int team = teams[i];
        for (unsigned int list = 0; list < NUM_DISABLED_LISTS; ++list) {
            unsigned int count = manager->CountDisabledPlayers(team, list);
            for (unsigned int place = 0; place < count; ++place) {
                unsigned int player = manager->GetDisabledPlayer(team, list, place);
                if (manager->GetDisabledDaysLeft(team, list, player, today) <= 0) {
                    unsigned int user = manager->GetLabelRowWord(0);
                    unsigned int major = manager->ReadPayloadIntByKey(ORG_TEAM_MLB, user);
                    unsigned int tripleA = manager->ReadPayloadIntByKey(ORG_TEAM_AAA, user);
                    unsigned int doubleA = manager->ReadPayloadIntByKey(ORG_TEAM_AA, user);
                    unsigned int singleA = manager->ReadPayloadIntByKey(ORG_TEAM_A, user);
                    int isUser = team == major || team == tripleA || team == doubleA || team == singleA;
                    if ((isUser && forUser) || (!isUser && forOthers)) {
                        unsigned int organization = lbl_8061930C->GetOrganization(team);
                        ActivatePlayers(organization, lbl_8061930C->GetTeamLevel(team));
                        FixRosters(organization);
                        break;
                    }
                    mListedPlayer = player;
                    isWaiting = 1;
                    mListedTeam = team;
                    mDisabledList = list;
                }
            }
        }
    }
    return isWaiting;
}

// The goals of the club of an organization.
cTeamGoals::cTeamGoals(unsigned int organization, cDatabaseTableManager* manager)
    : mOrganization(organization), mManager(manager)
{
}

// Starts the goals over, the three long ones too unless keepLong is set.
void cTeamGoals::Reset(int keepLong)
{
    for (unsigned int slot = keepLong ? kNumLongGoals : 0; slot < kNumGoals; ++slot)
        mManager->WritePayloadValueByKey(kGoalFields[slot], mOrganization, 0);
}

// Counts one more towards a goal.
void cTeamGoals::AddOne(int slot)
{
    if (slot != -1) {
        int field = kGoalFields[slot];
        int progress = mManager->ReadPayloadValueByKey(field, mOrganization);
        mManager->WritePayloadValueByKey(field, mOrganization, progress + 1);
    }
}

// Sets how far a goal has come.
void cTeamGoals::SetProgress(int slot, int progress)
{
    if (slot != -1)
        mManager->WritePayloadValueByKey(kGoalFields[slot], mOrganization, progress);
}

// How far a goal has come. What the club is doing right now counts too for the playoffs, while they
// are on, and for the series against its rivals.
int cTeamGoals::GetProgress(int slot, int goal)
{
    int now = 0;
    if ((goal == TEAM_GOAL_WORLD_SERIES || goal == TEAM_GOAL_CHAMPIONSHIP_SERIES
         || goal == TEAM_GOAL_DIVISION_SERIES || goal == TEAM_GOAL_PLAYOFFS || goal == TEAM_GOAL_RIVAL_SERIES)
        && ((!cSeason::Get()->IsOffseason() && !cSeason::Get()->IsRegularSeason())
            || goal == TEAM_GOAL_RIVAL_SERIES))
        now = int(Measure(slot, goal));
    if (slot != -1) {
        return mManager->ReadPayloadValueByKey(kGoalFields[slot], mOrganization) + now;
    }
    return 0;
}

// The place of a goal among the club's eight, or -1.
int cTeamGoals::FindGoal(int goal)
{
    for (int i = 0; i < kNumGoals; ++i) {
        if (GetGoal(i) == goal)
            return i;
    }
    return -1;
}

// Whether a goal has been reached.
int cTeamGoals::IsReached(int slot)
{
    int goal = GetGoal(slot);
    int progress = GetProgress(slot, goal);
    cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
    if (tunables)
        return tunables->IsReached(goal, progress);
    return 0;
}

// Whether the club is on its way to a goal. The goals for the most valuable player are only judged by
// what has been counted before.
int cTeamGoals::IsOnCourse(int slot, int margin)
{
    int goal = GetGoal(slot);
    float value = 0.0f;
    if (goal != TEAM_GOAL_MVP && goal != TEAM_GOAL_TOP_MVP)
        value = Measure(slot, goal);
    int progress = GetProgress(slot, goal);
    cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
    return tunables ? tunables->IsOnCourse(goal, value, progress, margin) : 0;
}

// The team that a goal is for: the club, or one of its farm teams.
unsigned int cTeamGoals::GetTeam(int slot)
{
    int field = GetLevelTeamField(GetLevel(slot));
    return mManager->ReadPayloadIntByKey(field, mOrganization);
}

// What the team has done for a goal this season. For the goals that ask for a number it is that
// number, with what has been counted before for some of them; for the others it is 1 when the team
// has done it, or 100 for a pitcher who is up for the Cy Young award. The candidates for the two
// awards are not cleared first, so what was on the stack can count as a player.
float cTeamGoals::Measure(int slot, int goal)
{
    unsigned int team = GetTeam(slot);
    int league = mManager->ReadLookupIntByKey(0, team);
    int level = GetLeagueLevel(league);
    cPlayerList<MAX_LEAGUE_PLAYERS> players;
    cTeamList<130> teams;
    int target = GetTarget(goal);
    cSeason* season = cSeason::Get();
    int isRegular = season->IsRegularSeason();
    int isOver = isRegular ? season->IsRegularSeasonOver() : 0;
    int isOffseason = season->IsOffseason();
    int thisSeason = GetLevelStatSet(level, 1);
    if (!isRegular && !season->IsSpringTraining() && level == 0 && thisSeason == 1)
        thisSeason = 0;
    switch (goal) {
    case TEAM_GOAL_FORTY_FORTY: {
        ListTeamPlayers(&players, team);
        int count = players.GetCount();
        players.Rewind();
        for (int i = 0; i < count; ++i) {
            int player = players.GetPicked();
            int homeRuns = mManager->GetBattingSplitStat(BATTING_HOME_RUNS, player, thisSeason, ALL_STAT_SPLITS);
            int steals = mManager->GetBattingStat(BATTING_STEALS, player, thisSeason);
            if (homeRuns >= 40 && steals >= 40)
                return 1.0f;
            players.Step();
        }
        return 0.0f;
    }
    case TEAM_GOAL_WINNING_PITCHERS: {
        ListPitchers(&players, team);
        int pitchers = 0;
        int count = players.GetCount();
        players.Rewind();
        for (int i = 0; i < count; ++i) {
            if (mManager->GetPitchingStat(PITCHING_WINS, players.GetPicked(), thisSeason) >= target)
                ++pitchers;
            players.Step();
        }
        return pitchers;
    }
    case TEAM_GOAL_EARNED_RUN_AVERAGE:
        return mManager->GetTeamEarnedRunAverage(team, thisSeason);
    case TEAM_GOAL_CY_YOUNG: {
        switch (league) {
        case 0:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
            break;
        case 1:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
            break;
        }
        unsigned int player = cSeason::Get()->GetAwards()->PickCyYoung(&teams, thisSeason, 0);
        return mManager->IsOnTeam(player, team) ? 1.0f : 0.0f;
    }
    case TEAM_GOAL_TOP_CY_YOUNG: {
        switch (league) {
        case 0:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
            break;
        case 1:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
            break;
        }
        cAwardCandidate candidates[20];
        cSeason::Get()->GetAwards()->RankCyYoung(&teams, thisSeason, 1.0f, 20, candidates);
        int count = GetTarget(goal);
        for (int i = 0; i < count; ++i) {
            if (mManager->IsOnTeam(candidates[i].mPlayer, team))
                return 100.0f;
        }
        return 0.0f;
    }
    case TEAM_GOAL_MVP: {
        if (isOffseason) {
            ListChampion(&teams, kTeamLevelMajor);
        } else {
            switch (league) {
            case 0:
                ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
                break;
            case 1:
                ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
                break;
            }
        }
        teams.Rewind();
        unsigned int player = cSeason::Get()->GetAwards()->PickMVP(&teams, thisSeason, 0);
        return mManager->IsOnTeam(player, team) ? 1.0f : 0.0f;
    }
    case TEAM_GOAL_TOP_MVP: {
        switch (league) {
        case 0:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
            break;
        case 1:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
            break;
        }
        cAwardCandidate candidates[20];
        cSeason::Get()->GetAwards()->RankMVP(&teams, thisSeason, 1.0f, 20, candidates);
        int count = GetTarget(goal);
        for (int i = 0; i < count; ++i) {
            if (mManager->IsOnTeam(candidates[i].mPlayer, team))
                return 1.0f;
        }
        return 0.0f;
    }
    case TEAM_GOAL_ALL_STARS: {
        players.Rewind();
        cPickListOf<int, 250> americans;
        ListTeamPlayers(&americans, HashTableKey(gAmericanLeagueName));
        cPickListOf<int, 250> nationals;
        ListTeamPlayers(&nationals, HashTableKey(gNationalLeagueName));
        players.AppendList(americans);
        players.AppendList(nationals);
        int allStars = 0;
        int count = players.GetCount();
        for (int i = 0; i < count; ++i) {
            if (mManager->IsOnTeam(players[i], team))
                ++allStars;
        }
        return allStars;
    }
    case TEAM_GOAL_GOLD_GLOVES: {
        cSeasonAwards* awards = cSeason::Get()->GetAwards();
        float count = 0.0f;
        switch (league) {
        case 0:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
            break;
        case 1:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
            break;
        }
        for (int award = AWARD_GOLD_GLOVE_P; award < AWARD_GOLD_GLOVE_OF; ++award) {
            unsigned int player = awards->PickGoldGloves(award, &teams, thisSeason, 0)->mPlayer;
            count += mManager->IsOnTeam(player, team) ? 1.0f : 0.0f;
        }
        cAwardCandidate* outfielders = awards->PickGoldGloves(AWARD_GOLD_GLOVE_OF, &teams, thisSeason, 0);
        for (int i = 0; i < 4; ++i)
            count += mManager->IsOnTeam(outfielders[i].mPlayer, team) ? 1.0f : 0.0f;
        return count;
    }
    case TEAM_GOAL_BATTING_CROWN:
        if (isRegular)
            return mManager->IsOnTeam(FindLeader(CATEGORY_AVERAGE, team), team) ? 1.0f : 0.0f;
        return 0.0f;
    case TEAM_GOAL_SILVER_SLUGGERS: {
        cSeasonAwards* awards = cSeason::Get()->GetAwards();
        float count = 0.0f;
        switch (league) {
        case 0:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
            break;
        case 1:
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
            break;
        }
        for (int award = AWARD_SILVER_SLUGGER_P; award < AWARD_SILVER_SLUGGER_OF; ++award) {
            unsigned int player = awards->PickSilverSluggers(award, &teams, thisSeason, 0)->mPlayer;
            count += mManager->IsOnTeam(player, team) ? 1.0f : 0.0f;
        }
        cAwardCandidate* outfielders = awards->PickSilverSluggers(AWARD_SILVER_SLUGGER_OF, &teams,
                                                                  thisSeason, 0);
        for (int i = 0; i < 4; ++i)
            count += mManager->IsOnTeam(outfielders[i].mPlayer, team) ? 1.0f : 0.0f;
        return count;
    }
    case TEAM_GOAL_WIN_PERCENTAGE: {
        int year = thisSeason != 0;
        int wins = GetProgress(slot, goal);
        if (isRegular && !isOver)
            wins += int(mManager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, year));
        int games = mManager->ReadPayloadValueByKey(15, team) % 3 * 162;
        games += int(mManager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, team, year));
        return games ? float(wins) / float(games) : 0.0f;
    }
    case TEAM_GOAL_BATTING_AVERAGE:
        return mManager->GetTeamBattingAverage(team, thisSeason);
    case TEAM_GOAL_RIVAL_SERIES: {
        int series = 0;
        if (isRegular && !isOver)
            series = CountRivalSeriesWon(team);
        return series;
    }
    case TEAM_GOAL_HOME_RUNS: {
        int count = GetProgress(slot, goal);
        if (isRegular && !isOver)
            count += mManager->GetTeamHomeRuns(team, thisSeason);
        return count;
    }
    case TEAM_GOAL_MOST_COMPLETE_GAMES:
        return mManager->IsOnTeam(FindLeader(CATEGORY_COMPLETE_GAMES, team), team) ? 1.0f : 0.0f;
    case TEAM_GOAL_MOST_SHUTOUTS:
        return mManager->IsOnTeam(FindLeader(CATEGORY_SHUTOUTS, team), team) ? 1.0f : 0.0f;
    case TEAM_GOAL_MOST_HOME_RUNS:
        return mManager->IsOnTeam(FindLeader(CATEGORY_HOME_RUNS, team), team) ? 1.0f : 0.0f;
    case TEAM_GOAL_MOST_STEALS:
        return mManager->IsOnTeam(FindLeader(CATEGORY_STEALS, team), team) ? 1.0f : 0.0f;
    case TEAM_GOAL_MOST_SAVES:
        return mManager->IsOnTeam(FindLeader(CATEGORY_SAVES, team), team) ? 1.0f : 0.0f;
    case TEAM_GOAL_MOST_STRIKEOUTS:
        return mManager->IsOnTeam(FindLeader(CATEGORY_STRIKEOUTS, team), team) ? 1.0f : 0.0f;
    case TEAM_GOAL_SLUGGING: {
        ListTeamPlayers(&players, team);
        int count = players.GetCount();
        players.Rewind();
        float total = 0.0f;
        float hitters = 0.0f;
        for (int i = 0; i < count; ++i) {
            int player = players.GetPicked();
            float slugging = mManager->GetBattingAverage(BATTING_SLUGGING, player, thisSeason, ALL_STAT_SPLITS);
            if (mManager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, thisSeason, ALL_STAT_SPLITS) > 30) {
                total += slugging;
                hitters += 1.0f;
            }
            players.Step();
        }
        return hitters > 0.0f ? total / hitters : 0.0f;
    }
    case TEAM_GOAL_HOME_WINS: {
        int wins = GetProgress(slot, goal);
        if (isRegular && !isOver)
            wins += CountHomeWins(team);
        return wins;
    }
    case TEAM_GOAL_ROAD_WINS: {
        int wins = GetProgress(slot, goal);
        if (isRegular && !isOver)
            wins += CountRoadWins(team);
        return wins;
    }
    case TEAM_GOAL_HOME_RUN_HITTERS: {
        ListTeamPlayers(&players, team);
        int hitters = 0;
        int count = players.GetCount();
        players.Rewind();
        for (int i = 0; i < count; ++i) {
            if (mManager->GetBattingSplitStat(BATTING_HOME_RUNS, players.GetPicked(), thisSeason,
                            ALL_STAT_SPLITS) >= target)
                ++hitters;
            players.Step();
        }
        return hitters;
    }
    case TEAM_GOAL_MOST_RUNS:
        return LeadsLeague(team, kLeadRuns) ? 1.0f : 0.0f;
    case TEAM_GOAL_FEWEST_RUNS_ALLOWED:
        return LeadsLeague(team, kLeadFewestRunsAllowed) ? 1.0f : 0.0f;
    case TEAM_GOAL_WINS: {
        int year = thisSeason != 0;
        int wins = GetProgress(slot, goal);
        if (isRegular && !isOver)
            wins += int(mManager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, year));
        return wins;
    }
    case TEAM_GOAL_WORLD_SERIES:
        if (cSeason::Get()->IsPlayoffs() && cSeason::Get()->GetPlayoffRound() == 10
            && int(mManager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1)) > 10)
            return 1.0f;
        return 0.0f;
    case TEAM_GOAL_CHAMPIONSHIP_SERIES:
        if (cSeason::Get()->IsPlayoffs() && cSeason::Get()->GetPlayoffRound() > 1
            && int(mManager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1)) > 6)
            return 1.0f;
        return 0.0f;
    case TEAM_GOAL_DIVISION_SERIES:
        if (cSeason::Get()->IsPlayoffs() && cSeason::Get()->GetPlayoffRound() > 0
            && int(mManager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1)) > 2)
            return 1.0f;
        return 0.0f;
    case TEAM_GOAL_PLAYOFFS:
        if (cSeason::Get()->IsPlayoffs() && cSeason::Get()->GetPlayoffRound() > 0
            && mManager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, team, 1) > 0.0f)
            return 1.0f;
        return 0.0f;
    }
    return 0.0f;
}

// Whether a goal is reached with what the team has done this season.
int cTeamGoals::IsReachedNow(int slot)
{
    cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
    int goal = GetGoal(slot);
    return tunables ? tunables->GetPart(goal, Measure(slot, goal)) >= 1.0f : 0;
}

// How the players are ranked in a category.
enum eRankKind {
    RANK_BATTING_TOTAL,
    RANK_BATTING_SPLIT,
    RANK_BATTING_AVERAGE,
    RANK_PITCHING_TOTAL,
    RANK_PITCHING_SPLIT,
    RANK_PITCHING_AVERAGE
};

struct LeaderCategory {
    int mField;
    int mKind;
    int mDescending;
};

// The player who leads the level of a team in a category, or one of the team's if there is a tie. The
// two averages only count for players with enough playing time.
unsigned int cTeamGoals::FindLeader(int category, unsigned int team)
{
    LeaderCategory categories[NUM_CATEGORIES] = {
        { BATTING_HOME_RUNS, RANK_BATTING_SPLIT, 1 },
        { BATTING_STEALS, RANK_BATTING_TOTAL, 1 },
        { BATTING_RUNS_BATTED_IN, RANK_BATTING_SPLIT, 1 },
        { BATTING_AVERAGE, RANK_BATTING_AVERAGE, 1 },
        { BATTING_HITS, RANK_BATTING_AVERAGE, 1 },
        { BATTING_DOUBLES, RANK_BATTING_SPLIT, 1 },
        { PITCHING_STRIKEOUTS, RANK_PITCHING_SPLIT, 1 },
        { PITCHING_WINS, RANK_PITCHING_TOTAL, 1 },
        { PITCHING_SAVES, RANK_PITCHING_TOTAL, 1 },
        { PITCHING_EARNED_RUN_AVERAGE, RANK_PITCHING_AVERAGE, 0 },
        { PITCHING_COMPLETE_GAMES, RANK_PITCHING_TOTAL, 1 },
        { PITCHING_SHUTOUTS, RANK_PITCHING_TOTAL, 1 },
    };
    cDatabaseTableManager* manager = lbl_8061930C;
    float bestAverage = -1.0f;
    float bestEarnedRunAverage = 999.0f;
    int best = -1;
    unsigned int leader = 0;
    int level = manager->GetTeamLevel(team);
    int thisSeason = GetLevelStatSet(level, 1);
    cTeamList<130> teams;
    ListTeams(&teams, GetLevelTeams(level));
    int teamIDs[40];
    int teamCount = teams.GetCount();
    for (int i = 0; i < teamCount; ++i)
        teamIDs[i] = teams[i];
    cPlayerList<MAX_LEAGUE_PLAYERS> players;
    float values[MAX_LEAGUE_PLAYERS];
    switch (categories[category].mKind) {
    case RANK_BATTING_TOTAL:
        SortByBattingTotal(manager, players, values, teamIDs, teamCount, categories[category].mField,
                           thisSeason, 0, categories[category].mDescending);
        break;
    case RANK_BATTING_SPLIT:
        SortByBattingSplit(manager, players, values, teamIDs, teamCount, categories[category].mField,
                           thisSeason, 0, categories[category].mDescending);
        break;
    case RANK_BATTING_AVERAGE:
        SortByBattingAverage(manager, players, values, teamIDs, teamCount, categories[category].mField,
                             thisSeason, 0, categories[category].mDescending);
        break;
    case RANK_PITCHING_TOTAL:
        SortByPitchingTotal(manager, players, values, teamIDs, teamCount, categories[category].mField,
                            thisSeason, 0, categories[category].mDescending);
        break;
    case RANK_PITCHING_SPLIT:
        SortByPitchingSplit(manager, players, values, teamIDs, teamCount, categories[category].mField,
                            thisSeason, 0, categories[category].mDescending);
        break;
    case RANK_PITCHING_AVERAGE:
        SortByPitchingAverage(manager, players, values, teamIDs, teamCount, categories[category].mField,
                              thisSeason, 0, categories[category].mDescending);
        break;
    }
    players.Rewind();
    int count = players.GetCount();
    for (int i = 0; i < count; ++i) {
        int player = players.GetPicked();
        switch (category) {
        case CATEGORY_AVERAGE: {
            float average = manager->GetBattingAverage(BATTING_AVERAGE, player, thisSeason, ALL_STAT_SPLITS);
            if (average > bestAverage || (average == bestAverage && manager->IsOnTeam(player, team))) {
                if (cSeason::Get()->GetAwards()->HasEnoughPlateAppearances(player, thisSeason, 1.0f)) {
                    bestAverage = average;
                    leader = player;
                }
            }
            break;
        }
        case CATEGORY_EARNED_RUN_AVERAGE: {
            float average = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, thisSeason);
            if (average < bestEarnedRunAverage
                || (average == bestEarnedRunAverage && manager->IsOnTeam(player, team))) {
                if (cSeason::Get()->GetAwards()->HasEnoughInnings(player, thisSeason, 1.0f)) {
                    bestEarnedRunAverage = average;
                    leader = player;
                }
            }
            break;
        }
        default: {
            int value;
            switch (categories[category].mKind) {
            case RANK_BATTING_TOTAL:
                value = manager->GetBattingStat(categories[category].mField, player, thisSeason);
                break;
            case RANK_BATTING_SPLIT:
                value = manager->GetBattingSplitStat(categories[category].mField, player, thisSeason, ALL_STAT_SPLITS);
                break;
            case RANK_BATTING_AVERAGE:
                value = int(manager->GetBattingAverage(categories[category].mField, player, thisSeason,
                                        ALL_STAT_SPLITS));
                break;
            case RANK_PITCHING_TOTAL:
                value = manager->GetPitchingStat(categories[category].mField, player, thisSeason);
                break;
            case RANK_PITCHING_SPLIT:
                value = manager->GetPitchingSplitStat(categories[category].mField, player, thisSeason, ALL_STAT_SPLITS);
                break;
            case RANK_PITCHING_AVERAGE:
                value = int(manager->GetPitchingAverage(categories[category].mField, player, thisSeason));
                break;
            default:
                value = -2;
                break;
            }
            if (value > best || (value == best && manager->IsOnTeam(player, team))) {
                best = value;
                leader = player;
            }
            break;
        }
        }
        players.Step();
    }
    return leader;
}

// Adds the series won against the rivals to the goal at the end of the regular season.
void cTeamGoals::SaveRivalSeries()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        int slot = FindGoal(TEAM_GOAL_RIVAL_SERIES);
        if (slot != -1) {
            int series = CountRivalSeriesWon(mManager->ReadPayloadIntByKey(0, mOrganization));
            series += GetProgress(slot, TEAM_GOAL_RIVAL_SERIES);
            SetProgress(slot, series);
        }
    }
}

// Adds the season's wins to the two goals that count them.
void cTeamGoals::SaveWins()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        unsigned int team = mManager->ReadPayloadIntByKey(0, mOrganization);
        int wins = int(mManager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1));
        int slot = FindGoal(TEAM_GOAL_WINS);
        if (slot != -1)
            SetProgress(slot, wins + GetProgress(slot, TEAM_GOAL_WINS));
        slot = FindGoal(TEAM_GOAL_WIN_PERCENTAGE);
        if (slot != -1)
            SetProgress(slot, wins + GetProgress(slot, TEAM_GOAL_WINS));
    }
}

// Adds the club's home runs to the goal.
void cTeamGoals::SaveHomeRuns()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        int slot = FindGoal(TEAM_GOAL_HOME_RUNS);
        if (slot != -1) {
            int field = GetLevelTeamField(kTeamLevelMajor);
            unsigned int team = mManager->ReadPayloadIntByKey(field, mOrganization);
            int thisSeason = GetLevelStatSet(kTeamLevelMajor, 1);
            int homeRuns = mManager->GetTeamHomeRuns(team, thisSeason);
            homeRuns += GetProgress(slot, TEAM_GOAL_HOME_RUNS);
            SetProgress(slot, homeRuns);
        }
    }
}

// Adds what the team has done to a goal.
void cTeamGoals::SaveGoal(int goal)
{
    if (!cSeason::Get()->IsSpringTraining()) {
        int slot = FindGoal(goal);
        if (slot != -1)
            SetProgress(slot, int(Measure(slot, goal)) + GetProgress(slot, goal));
    }
}

// Adds the wins at home to the goal.
void cTeamGoals::SaveHomeWins()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        int slot = FindGoal(TEAM_GOAL_HOME_WINS);
        if (slot != -1) {
            int wins = CountHomeWins(mManager->ReadPayloadIntByKey(0, mOrganization));
            wins += GetProgress(slot, TEAM_GOAL_HOME_WINS);
            SetProgress(slot, wins);
        }
    }
}

// Adds the wins on the road to the goal.
void cTeamGoals::SaveRoadWins()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        int slot = FindGoal(TEAM_GOAL_ROAD_WINS);
        if (slot != -1) {
            int wins = CountRoadWins(mManager->ReadPayloadIntByKey(0, mOrganization));
            wins += GetProgress(slot, TEAM_GOAL_ROAD_WINS);
            SetProgress(slot, wins);
        }
    }
}

// Looks at the goals that can be reached in any game, but EA marks none of them so.
void cTeamGoals::OnGame()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        for (int i = 0; i < kNumGoals; ++i) {
            cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
            if (tunables && tunables->IsAfterGame(GetGoal(i)) && IsReachedNow(i))
                AddOne(i);
        }
    }
}

// Looks at the goals that are settled at the end of the regular season, and gives the season's awards
// first. The goals that run over several years get this one's numbers.
void cTeamGoals::OnRegularSeasonOver()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        cSeason::Get()->GetAwards()->GiveSeasonAwards();
        for (int i = 0; i < kNumGoals; ++i) {
            cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
            int goal = GetGoal(i);
            if (tunables && tunables->IsAfterRegularSeason(goal) && IsReachedNow(i))
                AddOne(i);
        }
        SaveRivalSeries();
        SaveWins();
        SaveHomeRuns();
        SaveHomeWins();
        SaveRoadWins();
        SaveGoal(TEAM_GOAL_MVP);
        SaveGoal(TEAM_GOAL_CY_YOUNG);
        SaveGoal(TEAM_GOAL_GOLD_GLOVES);
        SaveGoal(TEAM_GOAL_SILVER_SLUGGERS);
    }
}

// Looks at the goals that can be reached in a game of the regular season.
void cTeamGoals::OnRegularSeasonGame()
{
    if (!cSeason::Get()->IsSpringTraining()) {
        for (int i = 0; i < kNumGoals; ++i) {
            cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
            if (tunables && tunables->IsAfterRegularSeasonGame(GetGoal(i)) && IsReachedNow(i))
                AddOne(i);
        }
    }
}

// Looks at the goals that are settled in the playoffs.
void cTeamGoals::OnPlayoffsOver()
{
    for (int i = 0; i < kNumGoals; ++i) {
        cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
        if (tunables && tunables->IsAfterPlayoffs(GetGoal(i)) && IsReachedNow(i))
            AddOne(i);
    }
}

// Counts the all-stars for the goal that asks for them.
void cTeamGoals::OnAllStars()
{
    for (int i = 0; i < kNumGoals; ++i) {
        cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
        int goal = GetGoal(i);
        if (tunables && tunables->IsAtAllStars(goal))
            SetProgress(i, int(Measure(i, goal)) + GetProgress(i, goal));
    }
}

// Picks a goal of the first group by a number: a long one from the Cy Young award to the World Series,
// or one for this season from the forty-forty player to the earned run average.
int cTeamGoals::PickFromFirstGroup(int tier, unsigned int seed, int isLong)
{
    int first = TEAM_GOAL_FORTY_FORTY;
    if (isLong)
        first = TEAM_GOAL_CY_YOUNG;
    int count = isLong ? 7 : 6;
    return first + seed % count;
}

// Picks a goal of the second group by a number: a long one from the rivals to the wins on the road, or
// one for this season from the batting average to the slugging average.
int cTeamGoals::PickFromSecondGroup(int tier, unsigned int seed, int isLong)
{
    int first = isLong ? TEAM_GOAL_RIVAL_SERIES : TEAM_GOAL_BATTING_AVERAGE;
    int count = isLong ? 4 : 6;
    return first + seed % count;
}

// Picks a goal of the third group by a number: a long one from the division series to the wins, or one
// for this season from the home run hitters to the fewest runs allowed.
int cTeamGoals::PickFromThirdGroup(int tier, unsigned int seed, int isLong)
{
    int first = isLong ? TEAM_GOAL_DIVISION_SERIES : TEAM_GOAL_HOME_RUN_HITTERS;
    return first + seed % 4;
}

// Whether a goal is for the AAA team. The fourth one is.
int cTeamGoals::IsTripleA(int slot)
{
    return slot == 3;
}

// Whether a goal is for the AA team. The fifth one is.
int cTeamGoals::IsDoubleA(int slot)
{
    return slot == 4;
}

// Whether a goal is for the A team. None is.
int cTeamGoals::IsSingleA(int slot)
{
    return 0;
}

// The level of the team that a goal is for.
int cTeamGoals::GetLevel(int slot)
{
    if (IsTripleA(slot) == 1)
        return kTeamLevelAAA;
    if (IsDoubleA(slot) == 1)
        return kTeamLevelAA;
    if (IsSingleA(slot) == 1)
        return kTeamLevelA;
    return kTeamLevelMajor;
}

// Whether a goal is for a farm team.
int cTeamGoals::IsMinors(int slot)
{
    return IsTripleA(slot) || IsDoubleA(slot) || IsSingleA(slot);
}

// Whether a goal is one of the three that have three seasons.
int cTeamGoals::IsLong(int slot)
{
    return slot < kNumLongGoals;
}

// The goal at one of the eight places. The goals are not kept: they are made again from the club and
// the number of seasons played, all up to the one asked for, so that none comes twice. After 50
// tries the next one is taken as it is.
int cTeamGoals::GetGoal(int slot)
{
    int salt = 0;
    int tier = GetTier();
    unsigned int tries = 0;
    int i = 0;
    int goals[kNumGoals];
    int set = mManager->ReadPayloadValueByKey(15, mOrganization);
    int key = GetGoalSeed(mOrganization) * 0xFEEDBEEF;
    cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(tier);
    while (i < kNumGoals) {
        int seed;
        if (i < kNumLongGoals)
            seed = key * ((set + 3) / 3 * 3 + 1);
        else
            seed = key * (set + 1);
        seed >>= i + 1;
        int goal = kGoalPickers[i](tier, seed + salt, IsLong(i));
        if (tries > 50)
            return goal;
        int other;
        for (other = i - 1; other >= 0; --other) {
            if (goals[other] == goal)
                break;
        }
        if (other < 0) {
            if (i == slot) {
                if (IsMinors(i) || !tunables || tunables->IsUsed(goal))
                    return goal;
            } else {
                goals[i++] = goal;
            }
        }
        ++tries;
        ++salt;
    }
    return -1;
}

// The club's tier by payroll, which decides how much the owner asks for.
int cTeamGoals::GetTier()
{
    return mManager->ReadPayloadValueByKey(16, mOrganization);
}

// Writes a goal out for the menus.
void cTeamGoals::GetText(int slot, unsigned short* text)
{
    cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
    if (tunables) {
        int goal = GetGoal(slot);
        tunables->GetText(goal, text, GetLevel(slot));
    }
}

// Writes out how far the club has come with a goal.
void cTeamGoals::GetProgressText(int slot, unsigned short* text)
{
    cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
    if (tunables) {
        int goal = GetGoal(slot);
        tunables->GetProgressText(goal, Measure(slot, goal), GetProgress(slot, goal), text);
    }
}

float GetStarPower(unsigned int team);
static float GetRaceHappiness(unsigned int team, float happiness);
static int GetPitcherRole(int isStarter, int starts, unsigned int team, int games, int innings, float saveShare);

// How happy the fans of the user's club are, from 0 to 1.
float gFanHappiness = 0.0f;
// While this is on, the fans are as happy as gForcedFanHappiness says.
int gIsFanHappinessForced = 0;
float gForcedFanHappiness = 0.5f;

// The most that each part can add to the happiness of a player, by his personality. One who has not
// played enough yet, or whose club has not, gets less.
float gHappinessWeights[NUM_PERSONALITIES][NUM_HAPPINESS_PARTS] = {
    { 0.3f, 0.05f, 0.3f, 0.35f },
    { 0.3f, 0.15f, 0.3f, 0.25f },
    { 0.25f, 0.3f, 0.25f, 0.2f },
    { 0.25f, 0.4f, 0.2f, 0.15f },
};
// The same for the first 14 games of the club, for every personality: they give way to the others with
// each game.
float gFirstHappinessWeights[NUM_HAPPINESS_PARTS] = { 0.2f, 0.2f, 0.2f, 0.4f };

// The shares of games won that the steps begin at.
float gWinningSteps[NUM_WINNING_STEPS] = { 0.6f, 0.55f, 0.5f, 0.475f, 0.425f, 0.375f, 0.0f };

// While the first is on, the part of the club is worked out once and kept with the club it is for.
int gIsTeamHappinessKept = 0;
unsigned int gKeptTeam = 0;
float gKeptTeamHappiness = 0.0f;

// The stars of the user's club when they were last saved (GetStarPower).
extern float gSavedStarPower;

// How much one of a player's numbers counts for how he feels about his play, and how far from what he
// expects of himself, as a share of it, it is good or bad.
struct cOwnMark {
    float mWeight;
    float mSpread;
};

// What counts for a hitter, for a starter, for the pitcher who saves games and for any other reliever.
static const cOwnMark kHitterMarks[4] = {
    { 0.65f, 0.04f }, // batting average
    { 0.0f, 0.15f },  // runs batted in
    { 0.25f, 0.1f },  // home runs
    { 0.1f, 0.1f },   // steals
};
static const cOwnMark kStarterMarks[3] = {
    { 0.4f, 0.2f },  // wins
    { 0.4f, 0.15f }, // earned run average
    { 0.2f, 0.1f },  // strikeouts
};
static const cOwnMark kCloserMarks[3] = {
    { 0.6f, 0.3f },  // saves
    { 0.4f, 0.15f }, // earned run average
    { 0.2f, 0.1f },  // strikeouts
};
static const cOwnMark kRelieverMarks[2] = {
    { 0.6f, 0.25f }, // earned run average
    { 0.4f, 0.15f }, // strikeouts
};

// What the role that a player was promised in his contract adds, from the worst against what he asked for
// to the best (SetContractAdjustments).
static const unsigned char kPromiseHappiness[5] = { 0, 1, 2, 3, 4 };

// What the role adds: two or more below the promise, one below, as promised, one above and more.
static const unsigned char kRoleHappiness[5] = { 0, 8, 13, 18, 24 };

// The same for the salary and for the years.
static const unsigned char kSalaryHappiness[3] = { 0, 9, 17 };
static const unsigned char kYearsHappiness[3] = { 0, 2, 4 };

// What the last game adds, by how much the fans cared about it: lost, won.
static const unsigned char kLastGameHappiness[3][2] = { { 4, 6 }, { 2, 8 }, { 0, 10 } };

// What the club's record adds, for each sixth of the league by how strong the club should be.
static const unsigned char kRecordHappiness[cTeamRanking::kNumTiers][NUM_WINNING_STEPS] = {
    { 12, 8, 4, 2, 0, 0, 0 },
    { 13, 11, 8, 4, 2, 0, 0 },
    { 14, 12, 10, 9, 6, 3, 0 },
    { 15, 14, 12, 10, 9, 6, 0 },
    { 15, 14, 12, 10, 9, 9, 0 },
    { 15, 14, 13, 11, 9, 8, 0 },
};

// How content the fans are with what the club wins, for each sixth of the league by what it pays: those
// of a club that pays little are content with less. In twentieths.
static const unsigned char kWinningHappiness[cTeamRanking::kNumTiers][NUM_WINNING_STEPS] = {
    { 16, 12, 8, 4, 0, 0, 0 },
    { 18, 16, 12, 8, 4, 0, 0 },
    { 18, 17, 16, 12, 8, 4, 0 },
    { 19, 18, 17, 16, 12, 8, 4 },
    { 19, 18, 17, 16, 15, 12, 8 },
    { 20, 19, 18, 17, 16, 15, 8 },
};

// The plate appearances in each game of the club that the roles of the hitters begin at.
static const float kHitterRoleSteps[NUM_HITTER_ROLES] = { 4.2f, 3.5f, 2.65f, 1.35f };

// What the roles of the pitchers take, by how many times 20 games the club has played: the starts of the
// best starter, the starts that make a starter and a spot starter of a pitcher outside the rotation, and
// the innings of a reliever.
static const unsigned char kPitcherRoleSteps[4][9] = {
    { 1, 4, 8, 12, 16, 20, 24, 28, 32 },
    { 1, 3, 7, 10, 13, 17, 20, 23, 27 },
    { 1, 1, 3, 5, 7, 9, 11, 13, 15 },
    { 1, 7, 16, 25, 34, 43, 52, 60, 68 },
};

// How much a part of his happiness counts for a player. His own numbers count less until he has been in 4
// games as a pitcher or has 50 plate appearances, the minors included. The other parts count as
// gFirstHappinessWeights says at first, and as his personality says after 15 games of the club.
static float GetPartWeight(unsigned int player, int personality, int part, int games)
{
    if (part == HAPPINESS_OWN) {
        int set = cSeason::Get()->IsRegularSeason() ? STATS_THIS_YEAR : STATS_LAST_YEAR;
        cDatabaseTableManager* manager = lbl_8061930C;
        int played;
        int enough;
        if (manager->IsPitcher(player)) {
            enough = 4;
            played = manager->GetPitchingStat(PITCHING_GAMES, player, set);
            played += manager->GetPitchingStat(PITCHING_GAMES, player, STATS_AAA);
            played += manager->GetPitchingStat(PITCHING_GAMES, player, STATS_AA);
            played += manager->GetPitchingStat(PITCHING_GAMES, player, STATS_A);
        } else {
            enough = 50;
            played = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, set, ALL_STAT_SPLITS);
            played += manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, STATS_AAA, ALL_STAT_SPLITS);
            played += manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, STATS_AA, ALL_STAT_SPLITS);
            played += manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, STATS_A, ALL_STAT_SPLITS);
        }
        if (played < enough) {
            float share = (float)played / (float)enough;
            return gHappinessWeights[personality][part] * share;
        }
    } else if (games < 15) {
        const float game = 1.0f / 15.0f;
        float early = (float)(15 - games) * game;
        float late = (float)games * game;
        float first = gFirstHappinessWeights[part] * early;
        float second = gHappinessWeights[personality][part] * late;
        return first + second;
    }
    return gHappinessWeights[personality][part];
}

// 0 to 24 for a number: above the first two limits, below the last, below the one before it, or between.
inline int GetMark(int value, int great, int good, int poor, int bad)
{
    if (value > great)
        return 24;
    if (value > good)
        return 15;
    if (value < bad)
        return 0;
    if (value < poor)
        return 9;
    return 12;
}

// The same for an average.
inline int GetMark(float value, float great, float good, float poor, float bad)
{
    if (value > great)
        return 24;
    if (value > good)
        return 15;
    if (value < bad)
        return 0;
    if (value < poor)
        return 9;
    return 12;
}

// How a player feels about his own numbers, 0 to 24, or up to 28.8 for one who saves games, because the
// weights of his numbers add up to 1.2. Each number is held against what he should have by now. A pitcher
// should do as well as last year: his earned run average and his strikeouts count, and by his real role his
// saves or his wins. The two roles for relief are those of the majors, so every pitcher of the minors is
// judged by his wins. Last year's saves, wins and strikeouts count by the part of the season played, and when
// that comes to less than 1, as it also does early in the season, he should have 10 saves or wins or 100
// strikeouts. Without an average last year it is 4.2. A hitter should do what his ratings say: home runs by
// power, average by contact and steals by speed. His runs batted in are held against last year's, but they
// count for nothing. EA's mistake: the limits of the earned run average are on the wrong side. Any average
// below what it should be plus the spread gets all 24, and any other gets 0. Also, saves, wins and the batting
// average never get the 9, because the limit for it is the one for 0.
static float GetOwnHappiness(unsigned int player, unsigned int team, int games, int set)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int seasonGames = 162;
    float played = (float)games / (float)seasonGames;
    float happiness = 0.0f;
    if (manager->IsPitcher(player)) {
        int starts = manager->GetPitchingStat(PITCHING_STARTS, player, set);
        int innings = manager->GetPitchingStat(PITCHING_INNINGS, player, set);
        int saves = manager->GetPitchingStat(PITCHING_SAVES, player, set);
        int blownSaves = manager->GetPitchingStat(PITCHING_BLOWN_SAVES, player, set);
        float saveShare = ((float)saves + (float)blownSaves) / (float)games;
        int role = GetPitcherRole(manager->IsStarter(team, player), starts, team, games, innings, saveShare);
        if (role == PITCHER_ROLE_CLOSER) {
            int saves = manager->GetPitchingStat(PITCHING_SAVES, player, set);
            int expected = (int)(manager->GetPitchingStat(PITCHING_SAVES, player, STATS_LAST_YEAR) * played);
            expected = expected ? expected : 10;
            int spread = (int)(expected * kCloserMarks[0].mSpread);
            int badSaves = expected - spread * 2;
            int poorSaves = expected - spread * 2;
            int goodSaves = expected + spread / 2;
            int greatSaves = expected + spread;
            int strikeouts = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, ALL_STAT_SPLITS);
            int expectedStrikeouts = (int)(manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, STATS_LAST_YEAR, ALL_STAT_SPLITS) * played);
            expectedStrikeouts = expectedStrikeouts ? expectedStrikeouts : 100;
            int strikeoutSpread = (int)(expectedStrikeouts * kCloserMarks[2].mSpread);
            int badStrikeouts = expectedStrikeouts - strikeoutSpread * 2;
            int poorStrikeouts = expectedStrikeouts - strikeoutSpread / 2;
            int goodStrikeouts = expectedStrikeouts + strikeoutSpread / 2;
            int greatStrikeouts = expectedStrikeouts + strikeoutSpread;
            float average = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
            float expectedAverage = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, STATS_LAST_YEAR);
            expectedAverage = expectedAverage == 0.0f ? 4.2f : expectedAverage;
            float averageSpread = expectedAverage * kCloserMarks[1].mSpread;
            float badAverage = expectedAverage - averageSpread * 2.0f;
            float poorAverage = expectedAverage - averageSpread * 0.5f;
            float goodAverage = expectedAverage + averageSpread * 0.5f;
            float greatAverage = expectedAverage + averageSpread;
            happiness += GetMark(saves, greatSaves, goodSaves, poorSaves, badSaves) * kCloserMarks[0].mWeight;
            happiness += GetMark(strikeouts, greatStrikeouts, goodStrikeouts, poorStrikeouts, badStrikeouts) * kCloserMarks[2].mWeight;
            happiness += GetMark(-average, -greatAverage, -goodAverage, -poorAverage, -badAverage) * kCloserMarks[1].mWeight;
        } else if (role == PITCHER_ROLE_RELIEVER) {
            int strikeouts = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, ALL_STAT_SPLITS);
            int expected = (int)(manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, STATS_LAST_YEAR, ALL_STAT_SPLITS) * played);
            expected = expected ? expected : 100;
            int spread = (int)(expected * kRelieverMarks[1].mSpread);
            int badStrikeouts = expected - spread * 2;
            int poorStrikeouts = expected - spread / 2;
            int goodStrikeouts = expected + spread / 2;
            int greatStrikeouts = expected + spread;
            float average = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
            float expectedAverage = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, STATS_LAST_YEAR);
            expectedAverage = expectedAverage == 0.0f ? 4.2f : expectedAverage;
            float averageSpread = expectedAverage * kRelieverMarks[0].mSpread;
            float badAverage = expectedAverage - averageSpread * 2.0f;
            float poorAverage = expectedAverage - averageSpread * 0.5f;
            float goodAverage = expectedAverage + averageSpread * 0.5f;
            float greatAverage = expectedAverage + averageSpread;
            happiness += GetMark(strikeouts, greatStrikeouts, goodStrikeouts, poorStrikeouts, badStrikeouts) * kRelieverMarks[1].mWeight;
            happiness += GetMark(-average, -greatAverage, -goodAverage, -poorAverage, -badAverage) * kRelieverMarks[0].mWeight;
        } else {
            int wins = manager->GetPitchingStat(PITCHING_WINS, player, set);
            int expected = (int)(manager->GetPitchingStat(PITCHING_WINS, player, STATS_LAST_YEAR) * played);
            expected = expected ? expected : 10;
            int spread = (int)(expected * kStarterMarks[0].mSpread);
            int badWins = expected - spread * 2;
            int poorWins = expected - spread * 2;
            int goodWins = expected + spread / 2;
            int greatWins = expected + spread;
            int strikeouts = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, ALL_STAT_SPLITS);
            int expectedStrikeouts = (int)(manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, STATS_LAST_YEAR, ALL_STAT_SPLITS) * played);
            expectedStrikeouts = expectedStrikeouts ? expectedStrikeouts : 100;
            int strikeoutSpread = (int)(expectedStrikeouts * kStarterMarks[2].mSpread);
            int badStrikeouts = expectedStrikeouts - strikeoutSpread * 2;
            int poorStrikeouts = expectedStrikeouts - strikeoutSpread / 2;
            int goodStrikeouts = expectedStrikeouts + strikeoutSpread / 2;
            int greatStrikeouts = expectedStrikeouts + strikeoutSpread;
            float average = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
            float expectedAverage = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, STATS_LAST_YEAR);
            expectedAverage = expectedAverage == 0.0f ? 4.2f : expectedAverage;
            float averageSpread = expectedAverage * kStarterMarks[1].mSpread;
            float badAverage = expectedAverage - averageSpread * 2.0f;
            float poorAverage = expectedAverage - averageSpread * 0.5f;
            float goodAverage = expectedAverage + averageSpread * 0.5f;
            float greatAverage = expectedAverage + averageSpread;
            happiness += GetMark(wins, greatWins, goodWins, poorWins, badWins) * kStarterMarks[0].mWeight;
            happiness += GetMark(strikeouts, greatStrikeouts, goodStrikeouts, poorStrikeouts, badStrikeouts) * kStarterMarks[2].mWeight;
            happiness += GetMark(-average, -greatAverage, -goodAverage, -poorAverage, -badAverage) * kStarterMarks[1].mWeight;
        }
    } else {
        float contact = (manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, 0)
                         + manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, 1)) / 2 * 0.01f;
        float power = (manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, 0)
                       + manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, 1)) / 2 * 0.01f;
        float speed = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SPEED, player) * 0.01f;
        int hits = (int)manager->GetBattingAverage(BATTING_HITS, player, set, ALL_STAT_SPLITS);
        int homeRuns = manager->GetBattingSplitStat(BATTING_HOME_RUNS, player, set, ALL_STAT_SPLITS);
        int expectedHomeRuns = (int)((-0.162687f + 0.4585953f * power) * hits);
        int homeRunSpread = (int)(expectedHomeRuns * kHitterMarks[2].mSpread);
        int badHomeRuns = expectedHomeRuns - homeRunSpread * 2;
        int poorHomeRuns = expectedHomeRuns - homeRunSpread / 2;
        int goodHomeRuns = expectedHomeRuns + homeRunSpread / 2;
        int greatHomeRuns = expectedHomeRuns + homeRunSpread;
        int runsBattedIn = manager->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, set, ALL_STAT_SPLITS);
        int expectedRuns = (int)(manager->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, STATS_LAST_YEAR, ALL_STAT_SPLITS) * played);
        int runSpread = (int)(expectedRuns * kHitterMarks[1].mSpread);
        int badRunsBattedIn = expectedRuns - runSpread * 2;
        int poorRunsBattedIn = expectedRuns - runSpread / 2;
        int goodRunsBattedIn = expectedRuns + runSpread / 2;
        int greatRunsBattedIn = expectedRuns + runSpread;
        float average = manager->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS);
        float expectedAverage = 0.0395314f + 0.2857735f * contact;
        float averageSpread = expectedAverage * kHitterMarks[0].mSpread;
        float badAverage = expectedAverage - averageSpread * 2.0f;
        float poorAverage = expectedAverage - averageSpread * 2.0f;
        float goodAverage = expectedAverage + averageSpread * 0.5f;
        float greatAverage = expectedAverage + averageSpread;
        int extraBases = (int)manager->GetBattingAverage(BATTING_TOTAL_BASES, player, set, ALL_STAT_SPLITS) - hits;
        int timesOnFirst = hits - extraBases / 4;
        timesOnFirst += (int)manager->GetBattingAverage(BATTING_WALKS_DRAWN, player, set, ALL_STAT_SPLITS);
        int steals = manager->GetBattingStat(BATTING_STEALS, player, set);
        int expectedSteals = (int)((-0.055534f + 0.2547736f * speed * speed) * timesOnFirst);
        int stealSpread = (int)(expectedSteals * kHitterMarks[3].mSpread);
        int badSteals = expectedSteals - stealSpread * 2;
        int poorSteals = expectedSteals - stealSpread / 2;
        int goodSteals = expectedSteals + stealSpread / 2;
        int greatSteals = expectedSteals + stealSpread;
        happiness += GetMark(homeRuns, greatHomeRuns, goodHomeRuns, poorHomeRuns, badHomeRuns) * kHitterMarks[2].mWeight;
        happiness += GetMark(runsBattedIn, greatRunsBattedIn, goodRunsBattedIn, poorRunsBattedIn, badRunsBattedIn) * kHitterMarks[1].mWeight;
        happiness += GetMark(average, greatAverage, goodAverage, poorAverage, badAverage) * kHitterMarks[0].mWeight;
        happiness += GetMark(steals, greatSteals, goodSteals, poorSteals, badSteals) * kHitterMarks[3].mWeight;
    }
    return happiness;
}

// The step of a club's record of last year, or of this one in the regular season.
static int GetTeamWinningStep(unsigned int team)
{
    float winning = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, team, cSeason::Get()->IsRegularSeason());
    int step;
    for (step = 0; step < NUM_WINNING_STEPS; ++step) {
        if (winning >= gWinningSteps[step])
            break;
    }
    return step;
}

// How content the fans are with what the club wins, 0 to 1. Last year counts less and less, and not at all
// after a third of the season. In the first year last year's record is what a club that pays as much
// should win.
static float GetWinningHappiness(unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int user = manager->GetLabelRowWord(0);
    cSeason* season = cSeason::Get();
    cSeasonCalendar* calendar = season->mCalendar;
    float now = 0.0f;
    float before = 0.0f;
    int year = manager->ReadPayloadValueByKey(ORG_NUMYEARSIN, user);
    unsigned int major = manager->ReadPayloadIntByKey(ORG_TEAM_MLB, manager->GetOrganization(team));
    float played = season->IsRegularSeason()
                       ? (float)(season->GetCurrentDay() - calendar->GetFirstDay())
                             / (float)(calendar->GetLastDay() - calendar->GetFirstDay())
                       : 1.0f;
    float weight = Min(played * 3.0f, 1.0f);
    cTeamRanking ranking(TEAMS_MAJORS);
    ranking.SortByPayroll();
    int tier = ranking.GetTier(major);
    now = (unsigned int)kWinningHappiness[tier][GetTeamWinningStep(major)] * 0.05f;
    float winning = 0.0f;
    if (year == 0)
        winning = gWinningSteps[tier] - 0.005f;
    else
        winning = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, team, 0);
    int step;
    for (step = 0; step < NUM_WINNING_STEPS; ++step) {
        if (winning >= gWinningSteps[step])
            break;
    }
    before = (unsigned int)kWinningHappiness[tier][step] * 0.05f;
    now = Min(before * (1.0f - weight) + now * weight, 1.0f);
    return now;
}

// How happy the players are with the club, 0 to 25, or 13 for the first 14 games. A club of the minors
// gets the 8 of a game won.
static float GetClubHappiness(unsigned int team, int games, int isThisYear)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (gIsTeamHappinessKept && team == gKeptTeam)
        return gKeptTeamHappiness;
    if (games > 14) {
        unsigned int organization = manager->GetOrganization(team);
        int tier = manager->ReadLookupIntByKey(TEAM_STRENGTH_TIER, manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization));
        float winning = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, team, isThisYear);
        int step;
        for (step = 0; step < NUM_WINNING_STEPS; ++step) {
            if (winning > gWinningSteps[step])
                break;
        }
        int interest = 0;
        int hasWon = manager->GetSavedGameOptions()->mHasUserWon;
        if (manager->GetTeamLevel(team) == kTeamLevelMajor) {
            int fanInterest = manager->GetSavedGameOptions()->mFanInterest;
            if (fanInterest > 6)
                interest = 2;
            else if (fanInterest > 3)
                interest = 1;
        } else {
            interest = 1;
            hasWon = 1;
        }
        int happiness = kLastGameHappiness[interest][hasWon != 0] + kRecordHappiness[tier][step];
        gKeptTeamHappiness = happiness;
    } else {
        gKeptTeamHappiness = 13.0f;
    }
    gKeptTeam = team;
    return gKeptTeamHappiness;
}

// The role that a hitter really has. One who bats less than the last step has the first role of the next
// level down, but in the club's first 20 games he has the best one of his own level.
static int GetHitterRole(int plateAppearances, unsigned int team, int games)
{
    int role = 0;
    switch (lbl_8061930C->GetTeamLevel(team)) {
    case kTeamLevelMajor:
        break;
    case kTeamLevelAAA:
        role = NUM_HITTER_ROLES;
        break;
    case kTeamLevelAA:
        role = NUM_HITTER_ROLES * 2;
        break;
    case kTeamLevelA:
        role = NUM_HITTER_ROLES * 3;
        break;
    }
    float perGame = 5.0f;
    if (games)
        perGame = (float)plateAppearances / (float)games;
    int i;
    for (i = 0; i < NUM_HITTER_ROLES; ++i) {
        if (perGame > kHitterRoleSteps[i]) {
            role += i;
            break;
        }
    }
    if (i == NUM_HITTER_ROLES && games > 20)
        role += NUM_HITTER_ROLES;
    return role;
}

// The role that a pitcher really has, by his starts, his share of games with a chance to save them and his
// innings. A starter is never less than the second. A reliever with too few innings gets the first or the
// second role of the next level down.
static int GetPitcherRole(int isStarter, int starts, unsigned int team, int games, int innings, float saveShare)
{
    int step = games / 20;
    int role = 0;
    switch (lbl_8061930C->GetTeamLevel(team)) {
    case kTeamLevelMajor:
        break;
    case kTeamLevelAAA:
        role = NUM_PITCHER_ROLES;
        break;
    case kTeamLevelAA:
        role = NUM_PITCHER_ROLES * 2;
        break;
    case kTeamLevelA:
        role = NUM_PITCHER_ROLES * 3;
        break;
    }
    if (isStarter) {
        if (starts < kPitcherRoleSteps[0][step])
            role += PITCHER_ROLE_STARTER;
    } else if (starts >= kPitcherRoleSteps[1][step]) {
        role += PITCHER_ROLE_STARTER;
    } else if (starts >= kPitcherRoleSteps[2][step]) {
        role += PITCHER_ROLE_SPOT_STARTER;
    } else if (saveShare >= 0.2f) {
        role += PITCHER_ROLE_CLOSER;
    } else {
        role += PITCHER_ROLE_RELIEVER;
        if (innings <= kPitcherRoleSteps[3][step]) {
            if (innings > kPitcherRoleSteps[3][step] / 2)
                role += 1;
            else
                role += 2;
        }
    }
    return role;
}

// How happy a player is with how much he plays, 0 to 24. Nobody minds in the first 14 games, and the two
// best roles of the majors are always good enough.
static float GetRoleHappiness(unsigned int player, unsigned int team, int games, int set)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (games < 15)
        return kRoleHappiness[2];
    int happiness;
    int difference;
    if (manager->IsPitcher(player)) {
        int starts = manager->GetPitchingStat(PITCHING_STARTS, player, set);
        int innings = manager->GetPitchingStat(PITCHING_INNINGS, player, set);
        int saves = manager->GetPitchingStat(PITCHING_SAVES, player, set);
        int blownSaves = manager->GetPitchingStat(PITCHING_BLOWN_SAVES, player, set);
        float saveShare = ((float)saves + (float)blownSaves) / (float)games;
        int promised = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, player);
        int role = GetPitcherRole(manager->IsStarter(team, player), starts, team, games, innings, saveShare);
        difference = promised - role;
        if (role == PITCHER_ROLE_ACE || role == PITCHER_ROLE_STARTER) {
            happiness = kRoleHappiness[4];
            return happiness;
        }
    } else {
        int plateAppearances = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, set, ALL_STAT_SPLITS);
        int promised = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, player);
        int role = GetHitterRole(plateAppearances, team, games);
        difference = promised - role;
        if (role == HITTER_ROLE_EVERY_DAY || role == HITTER_ROLE_REGULAR) {
            happiness = kRoleHappiness[4];
            return happiness;
        }
    }
    switch (difference) {
    case 1:
        happiness = kRoleHappiness[3];
        break;
    case 0:
        happiness = kRoleHappiness[2];
        break;
    case -1:
        happiness = kRoleHappiness[1];
        break;
    default:
        if (difference > 1)
            happiness = kRoleHappiness[4];
        else
            happiness = kRoleHappiness[0];
        break;
    }
    return happiness;
}

// How happy a player is with his contract, 0 to 25.
static float GetContractHappiness(unsigned int player)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int happiness = kSalaryHappiness[manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACTVALUEADJ, player)];
    happiness += kYearsHappiness[manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACTYEARADJ, player)];
    happiness += kPromiseHappiness[manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACTROLEADJ, player)];
    return happiness;
}

// The four functions for the debug menu. This one reads how much a part counts for a personality.
float GetHappinessWeight(int personality, int part)
{
    return gHappinessWeights[personality][part];
}

// Changes how much a part counts for a personality.
void SetHappinessWeight(int personality, int part, float weight)
{
    gHappinessWeights[personality][part] = weight;
}

// Where a step of the share of games won begins.
float GetWinningStep(int step)
{
    return gWinningSteps[step];
}

// Moves where a step begins.
void SetWinningStep(int step, float winning)
{
    gWinningSteps[step] = winning;
}

// Moves the happiness of the fans and the stars it began with between the season and a saved game.
void TransferFanHappiness(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &gFanHappiness, sizeof(gFanHappiness));
    transfer.TransferBytes(cursor, &gSavedStarPower, sizeof(gSavedStarPower));
}

// Three things count, as much as the finance tuning says: what the club wins, the ballpark, and whether
// the club has more stars than it had when they were saved. A close race near the end of the season adds
// up to a fifth.
float GetFanHappiness(unsigned int team, int isUpdate)
{
    if (!gIsFanHappinessForced) {
        float happiness = 0.0f;
        if (cSeason::Get()->mKind == SEASON_OWNER && isUpdate) {
            cDatabaseTableManager* manager = lbl_8061930C;
            float stars = GetStarPower(team);
            stars = (stars - gSavedStarPower) / gSavedStarPower;
            stars += 0.5f;
            stars = MAX(MIN(stars, 1.0f), 0.0f);
            happiness = gHappinessModifiers[0] * GetWinningHappiness(team)
                        + gHappinessModifiers[1] * manager->GetOwnerFinances()->GetBallparkRating()
                        + gHappinessModifiers[2] * stars;
            happiness += GetRaceHappiness(team, happiness) * 0.2f;
            happiness = Max(Min(happiness, 1.0f), 0.0f);
            gFanHappiness = happiness;
        }
        return gFanHappiness;
    }
    return gForcedFanHappiness;
}

// What the race adds to the happiness of the fans, 0 to 1. In the second half of the season it grows to the
// end, and a club loses a tenth of it for each game it is behind the first of its division or the wild card,
// whichever is nearer. The playoffs count in full. Fans who are very happy already get nothing, and
// fans who are more than half happy get less.
static float GetRaceHappiness(unsigned int team, float happiness)
{
    float race = 0.0f;
    cSeason* season = cSeason::Get();
    if (season->IsRegularSeason()) {
        cSeasonCalendar* calendar = season->mCalendar;
        float played = (float)(season->GetCurrentDay() - calendar->GetFirstDay())
                       / (float)(calendar->GetLastDay() - calendar->GetFirstDay());
        if (played > 0.5f) {
            int division = lbl_8061930C->ReadLookupIntByKey(TEAM_DIVISION, team);
            int league = GetDivisionLeague(division);
            cStandings* standings = season->GetMajorLeagueStandings();
            if (team == (*standings->GetDivision(division))[0].mTeam || team == (*standings->GetWildCardRace(league))[0].mTeam) {
                race = 1.0f;
            } else {
                int place = standings->GetDivision(division)->FindTeam(team);
                float gamesBehind = (*standings->GetDivision(division))[place].mGamesBehind;
                unsigned int leader = (*standings->GetWildCardRace(league))[0].mTeam;
                float leaderWins = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, leader, 1);
                float leaderLosses = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, leader, 1);
                float wins = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1);
                float losses = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, 1);
                float wildCardGamesBehind = ((leaderWins - leaderLosses) - (wins - losses)) * 0.5f;
                float nearest = MIN(wildCardGamesBehind, gamesBehind);
                float share = 1.0f - nearest * 0.1f;
                race = Max(Min(share, 1.0f), 0.0f);
            }
            race = race * (played - 0.5f) * 2.0f;
        }
    } else if (season->IsPlayoffs()) {
        race = 1.0f;
    }
    if (happiness > 0.8f)
        race = 0.0f;
    else if (happiness >= 0.5f)
        race = (0.8f - happiness) * race / 0.3f;
    race = Max(Min(race, 1.0f), 0.0f);
    return race;
}

// Keeps the stars of the club, for GetFanHappiness to compare with.
void SaveStarPower(unsigned int team)
{
    gSavedStarPower = GetStarPower(team);
}

// 3 over 0.8, 2 over 0.6, 1 over 0.4 and 0 otherwise.
int GetHappinessTier(float happiness)
{
    int tier = 0;
    if (happiness > 0.8f)
        tier = 3;
    else if (happiness > 0.6f)
        tier = 2;
    else if (happiness > 0.4f)
        tier = 1;
    return tier;
}

// The part of the role also moves his own part and the club's: a player who cannot play as promised gets
// as little as half of them. The sum is taken as a share of the most he could have. On the trade block
// an unhappy player gains 15 and a happy one loses them. In spring training everybody has 70. A player
// without a club has 50.
float GetPlayerHappiness(unsigned int player, float* own, float* team, float* role, float* contract)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int club = manager->GetPlayerTeam(player);
    if (!club)
        return 50.0f;
    float ownPart, teamPart, rolePart, contractPart;
    own = own ? own : &ownPart;
    team = team ? team : &teamPart;
    role = role ? role : &rolePart;
    contract = contract ? contract : &contractPart;
    int isThisYear = 1;
    int level = manager->GetTeamLevel(club);
    int set = GetLevelStatSet(level, 1);
    if (!cSeason::Get()->IsRegularSeason()) {
        if (level == kTeamLevelMajor)
            set = STATS_LAST_YEAR;
        isThisYear = 0;
    }
    int games = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, club, isThisYear);
    int personality = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player);
    float ownWeight = GetPartWeight(player, personality, HAPPINESS_OWN, games);
    float teamWeight = GetPartWeight(player, personality, HAPPINESS_TEAM, games);
    float roleWeight = GetPartWeight(player, personality, HAPPINESS_ROLE, games);
    float contractWeight = GetPartWeight(player, personality, HAPPINESS_CONTRACT, games);
    float mostOwn = ownWeight * 25.0f;
    float mostTeam = teamWeight * 25.0f;
    float mostRole = roleWeight * 25.0f;
    float mostContract = contractWeight * 25.0f;
    float most = mostOwn + mostTeam + mostRole + mostContract;
    *own = GetOwnHappiness(player, club, games, set) * ownWeight;
    *team = GetClubHappiness(club, games, isThisYear) * teamWeight;
    *role = GetRoleHappiness(player, club, games, set) * roleWeight;
    *contract = GetContractHappiness(player) * contractWeight;
    float share = *role / mostRole * 0.5f + 0.5f;
    *own *= share;
    *team *= share;
    float sum = *own + *team + *role + *contract;
    float happiness = sum / most * 100.0f;
    if (lbl_8061930C->IsOnTradeBlock(club, player)) {
        if (happiness < 50.0f)
            happiness += 15.0f;
        else
            happiness -= 15.0f;
    }
    happiness = Max(Min(happiness, 100.0f), 0.0f);
    if (cSeason::Get()->IsSpringTraining()) {
        const float springShare = 0.7f;
        *own = mostOwn * springShare;
        *team = mostTeam * springShare;
        *role = mostRole * springShare;
        return 70.0f;
    }
    return happiness;
}

// Weighs each player by the square of his stars, one to five. 70 in spring training.
float GetTeamChemistry(unsigned int team)
{
    if (cSeason::Get()->IsSpringTraining() || !team)
        return 70.0f;
    cDatabaseTableManager* manager = lbl_8061930C;
    float chemistry = 0.0f;
    int sum = 0;
    int i;
    KeepTeamHappiness(1);
    int count = manager->CountTeamPlayers(team);
    for (i = 0; i < count; ++i) {
        int stars = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, manager->GetTeamPlayer(team, i)) + 1;
        sum += stars * stars;
    }
    for (i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        float happiness = GetPlayerHappiness(player, 0, 0, 0, 0);
        int stars = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player) + 1;
        chemistry += (float)(stars * stars) / (float)sum * happiness;
    }
    KeepTeamHappiness(0);
    return chemistry;
}

// The four parts of a player who has played enough add up to 25 at most.
float GetMostHappiness(unsigned int player, int personality, int part, int games)
{
    return GetPartWeight(player, personality, part, games) * 25.0f;
}

// Forgets the club that was kept before.
void KeepTeamHappiness(int isOn)
{
    gIsTeamHappinessKept = isOn;
    gKeptTeam = 0;
}

// Last season's outside the regular season, and 0 for a player without a club.
int CountClubGames(unsigned int player)
{
    int isThisYear = 1;
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = manager->GetPlayerTeam(player);
    if (!cSeason::Get()->IsRegularSeason())
        isThisYear = 0;
    if (!team)
        return 0;
    return (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, team, isThisYear);
}

// The role depends on the player's rating, with a little for his stars, against the best rating of the
// club's level: 100, 72, 60 or 50. A starter gets one of the first three roles, any other pitcher
// the last. The personality is drawn. The contract is what he has already, held against what he would ask
// for.
void SetFirstRoles()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
    cPlayerDraft* draft = cSeason::Get()->GetDraft();
    demands->ClearSingleASalaries();
    cTeamList<130> teams;
    ListTeams(&teams, TEAMS_ALL);
    for (unsigned int i = 0; i < teams.GetCount(); ++i) {
        SYNCTASK_run(0);
        unsigned int team = teams[i];
        int level = manager->GetTeamLevel(team);
        cPickListOf<int, 250> players;
        ListTeamPlayers(&players, team);
        for (unsigned int j = 0; j < players.GetCount(); ++j) {
            unsigned int player = players[j];
            float rating = GetOverallRating(GetPlayerOverall(player, 0));
            rating += manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player) * 0.025f;
            float best = 0.0f;
            switch (level) {
            case kTeamLevelMajor:
                best = 1.0f;
                break;
            case kTeamLevelAAA:
                best = 0.72f;
                break;
            case kTeamLevelAA:
                best = 0.6f;
                break;
            case kTeamLevelA:
                best = 0.5f;
                break;
            }
            int role;
            if (manager->IsPitcher(player) == 1) {
                int isStarter;
                if (draft && draft->mIsFantasy == 1)
                    isStarter = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) == POSITION_PITCHER;
                else
                    isStarter = manager->IsStarter(team, player);
                if (isStarter) {
                    if (rating >= best * 0.9f)
                        role = PITCHER_ROLE_ACE;
                    else if (rating >= best * 0.8f)
                        role = PITCHER_ROLE_STARTER;
                    else
                        role = PITCHER_ROLE_SPOT_STARTER;
                } else {
                    role = PITCHER_ROLE_RELIEVER;
                }
                switch (level) {
                case kTeamLevelMajor:
                    break;
                case kTeamLevelAAA:
                    role += NUM_PITCHER_ROLES;
                    break;
                case kTeamLevelAA:
                    role += NUM_PITCHER_ROLES * 2;
                    break;
                case kTeamLevelA:
                    role += NUM_PITCHER_ROLES * 3;
                    break;
                }
            } else {
                if (rating >= best * 0.9f)
                    role = HITTER_ROLE_EVERY_DAY;
                else if (rating >= best * 0.8f)
                    role = HITTER_ROLE_REGULAR;
                else if (rating >= best * 0.7f)
                    role = HITTER_ROLE_PLATOON;
                else
                    role = HITTER_ROLE_BENCH;
                switch (level) {
                case kTeamLevelMajor:
                    break;
                case kTeamLevelAAA:
                    role += NUM_HITTER_ROLES;
                    break;
                case kTeamLevelAA:
                    role += NUM_HITTER_ROLES * 2;
                    break;
                case kTeamLevelA:
                    role += NUM_HITTER_ROLES * 3;
                    break;
                }
            }
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, player, role);
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player, rand() % NUM_PERSONALITIES);
            float salary;
            unsigned int years;
            int askedRole;
            demands->Ask(team, player, &salary, &years, &askedRole, 0, 1);
            cContract contract;
            contract.mSalary = manager->GetSalary(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
            contract.mYears = MAX(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player), 1);
            contract.mRole = role;
            cContract demand;
            demand.mSalary = demands->mSalary;
            demand.mYears = demands->mYears;
            demand.mRole = demands->mRole;
            cContract lowest;
            lowest.mSalary = demands->mLowestSalary;
            lowest.mYears = demands->mFewestYears;
            lowest.mRole = demands->mLowestRole;
            manager->SetContractAdjustments(player, &contract, &demand, &lowest);
        }
    }
}

// The parts, in the order that IsUnhappy compares them.
static const int kHappinessParts[NUM_HAPPINESS_PARTS] = { HAPPINESS_OWN, HAPPINESS_TEAM, HAPPINESS_ROLE, HAPPINESS_CONTRACT };

// Unhappy is under 40. The part to blame is the one that gives the smallest share of what it could.
int IsUnhappy(unsigned int player, int personality, int* part)
{
    float parts[NUM_HAPPINESS_PARTS] = { 0.0f };
    float happiness = GetPlayerHappiness(player, &parts[HAPPINESS_OWN], &parts[HAPPINESS_TEAM],
                                         &parts[HAPPINESS_ROLE], &parts[HAPPINESS_CONTRACT]);
    if (happiness < 40.0f) {
        float lowest = 99999.9f;
        float share = 0.0f;
        int games = CountClubGames(player);
        for (int i = 0; i < NUM_HAPPINESS_PARTS; ++i) {
            share = parts[i] / GetMostHappiness(player, personality, kHappinessParts[i], games);
            if (share < lowest) {
                lowest = share;
                *part = i;
            }
        }
        return 1;
    }
    return 0;
}

// The rating for a share of 0 to 1, by steps of 0.05 from 0.49 to 0.94.
static int GetShareRating(float share)
{
    const float steps[MAX_MANAGER_RATING] = { 0.94f, 0.89f, 0.84f, 0.79f, 0.74f, 0.69f, 0.64f, 0.59f, 0.54f, 0.49f };
    for (int i = 0; i < MAX_MANAGER_RATING; ++i) {
        if (share > steps[i])
            return MAX_MANAGER_RATING - i;
    }
    return 0;
}

// The shares of games won that the columns of the table of ratings begin at, and the one of them that
// each sixth of the league by strength is held to in the first year.
static const float kManagerRatingSteps[NUM_MANAGER_RATING_STEPS] = { 0.648f, 0.623f, 0.598f, 0.574f, 0.549f, 0.524f, 0.5f, 0.475f,
                                       0.45f, 0.425f, 0.401f, 0.376f, 0.351f, 0.327f, 0.0f };
static const signed char kFirstYearSteps[cTeamRanking::kNumTiers] = { 2, 4, 5, 6, 7, 9 };
static const int kRatings[cTeamRanking::kNumTiers][NUM_MANAGER_RATING_STEPS] = {
    { 6, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 7, 6, 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0 },
    { 7, 6, 6, 5, 4, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0 },
    { 8, 7, 6, 6, 5, 4, 4, 3, 2, 1, 0, 0, 0, 0, 0 },
    { 8, 8, 7, 7, 6, 6, 5, 4, 4, 3, 2, 1, 0, 0, 0 },
    { 9, 8, 8, 7, 7, 6, 6, 5, 5, 4, 4, 3, 2, 1, 0 },
};

// The rating comes from the share of games won and from how strong the club should be. Last year counts less
// and less, and not at all after about six tenths of the season. Each goal of the owner that is reached,
// or that a long one is on course for after a third of the season, adds to it. Outside the
// regular season more than 6 games won are worth a 6 at least, and more than 10 an 8.
int GetManagerRating()
{
    if (cFESettings::Get()->mIsManagerShareForced)
        return GetShareRating(cFESettings::Get()->mForcedManagerShare);
    cDatabaseTableManager* manager = lbl_8061930C;
    cSeason* season = cSeason::Get();
    unsigned int user = manager->GetLabelRowWord(0);
    cSeasonCalendar* calendar = season->mCalendar;
    int isRegularSeason = season->IsRegularSeason();
    float played = season->IsRegularSeason()
                       ? (float)(season->GetCurrentDay() - calendar->GetFirstDay())
                             / (float)(calendar->GetLastDay() - calendar->GetFirstDay())
                       : 1.0f;
    int year = manager->ReadPayloadValueByKey(ORG_NUMYEARSIN, user);
    unsigned int team = manager->ReadPayloadIntByKey(ORG_TEAM_MLB, user);
    int tier = manager->ReadLookupIntByKey(TEAM_STRENGTH_TIER, team);
    float weight = Min(played * 1.7f, 1.0f);
    int isThisYear = 0;
    if (isRegularSeason)
        isThisYear = 1;
    float now = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, team, isThisYear);
    float before;
    if (year == 0)
        before = kManagerRatingSteps[kFirstYearSteps[tier]] + 0.005f;
    else
        before = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, team, 0);
    float winning = Min(before * (1.0f - weight) + now * weight, 1.0f);
    int step;
    for (step = 0; step < NUM_MANAGER_RATING_STEPS; ++step) {
        if (winning >= kManagerRatingSteps[step])
            break;
    }
    int rating = step != NUM_MANAGER_RATING_STEPS ? kRatings[tier][step] : 0;
    cTeamGoals goals(lbl_8061930C->GetLabelRowWord(0), lbl_8061930C);
    const float points[cTeamGoals::kNumGoals] = { 1.0f, 0.5f, 0.5f, 0.4f, 0.4f, 0.5f, 0.4f, 0.4f };
    float sum = 0.0f;
    int slot;
    for (slot = 0; slot < cTeamGoals::kNumLongGoals; ++slot) {
        if (played > 0.333f) {
            if (goals.IsOnCourse(slot, year % 3))
                sum += points[slot];
        } else if (goals.IsReached(slot)) {
            sum += points[slot];
        }
    }
    for (; slot < cTeamGoals::kNumGoals; ++slot) {
        if (goals.IsReached(slot))
            sum += points[slot];
    }
    rating = Min(rating + (int)sum, MAX_MANAGER_RATING);
    if (!isRegularSeason) {
        int wins = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1);
        if (wins > 10)
            rating = Max(8, rating);
        else if (wins > 6)
            rating = Max(6, rating);
    }
    return rating;
}

// The text that the screens show for a rating.
int GetManagerRatingText(int rating)
{
    return kManagerRatings[rating].mText;
}

// The same for the rating that the manager has now.
int GetManagerRatingText()
{
    return GetManagerRatingText(GetManagerRating());
}

// Reads the odds that a club keeps its players.
cOffseasonTeam::cOffseasonTeam()
{
    mResignOdds.Load("database\\resign.csv");
}

// Takes the players that a club has on a day.
void cOffseasonTeam::Load(unsigned int team, int day)
{
    mToday = day;
    cTradeTeam::Load(team, day, 1);
}

// Gives the players whose contracts are over new ones, or releases them, the ones with the most stars
// first. The odds are by age and stars. When the game has budgets, the club has to have the salary and two
// million more. With nobody left on the team only the money counts.
void cOffseasonTeam::ResignPlayers()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = mPlayerCount;
    unsigned int organization = manager->GetOrganization(mTeam);
    cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
    for (unsigned int stars = 4; stars < 5; --stars) {
        for (unsigned int i = 0; i < count; ++i) {
            int row = mPlayers[i].mRow;
            if (manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_STARPOWER, row) != stars)
                continue;
            if (manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_CONTRACT_LENGTH, row) != 0)
                continue;
            const float reserve = 2000000.0f;
            float money = manager->GetMoneyLeft(organization) - reserve;
            int age = (unsigned int)(mToday - manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_BIRTHDAY, row)) / 365;
            float roll = GetRandomFraction();
            unsigned int player = mPlayers[i].mPlayer;
            float odds = mResignOdds.GetValue(age, stars);
            if (manager->CountTeamPlayers(mTeam) == 0)
                odds = 1.0f;
            float salary;
            unsigned int years;
            int role;
            demands->Ask(mTeam, player, &salary, &years, &role, 0, 0);
            salary = demands->mSalary;
            int canPay = manager->GetSavedGameOptions()->mUsesBudget ? salary <= money : 1;
            if (canPay && roll < odds) {
                manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_SALARY, row, manager->GetSalarySteps(salary));
                manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_CONTRACT_LENGTH, row, years);
            } else {
                manager->ReleasePlayer(mPlayers[i].mPlayer, 0);
            }
        }
    }
}

// The offseason has no draft and nobody to sign yet.
cOffseason::cOffseason()
    : mProgress(0),
      mPlayerGenerator(0),
      mDraft(0),
      mTeam(0),
      mStage(OFFSEASON_PREPARE),
      mOrganization(0),
      mHasListedPlayers(0),
      mBidders(kAllBidders),
      mUserPasses(0)
{
}

// Deletes what is left.
cOffseason::~cOffseason()
{
    Delete();
}

// Empties the user's email and makes what the offseason works with.
void cOffseason::Create()
{
    lbl_8061930C->GetEmailInbox()->Clear();
    if (!mPlayerGenerator)
        mPlayerGenerator = new ((cMemHeap*)0x100) cPlayerGenerator;
    if (!mDraft)
        mDraft = new ((cMemHeap*)0x100) cPlayerDraft;
    if (!mTeam)
        mTeam = new ((cMemHeap*)0x100) cOffseasonTeam;
}

// Has the next Update begin the offseason.
void cOffseason::Start()
{
    mStage = OFFSEASON_START;
}

// Prepares the signing of the free agents, once: lists them, best first, and works out how much money and
// how many places each club has.
void cOffseason::ListPlayers(int withUser)
{
    if (mHasListedPlayers)
        return;
    lbl_8061930C->ClearLinkRows();
    cDatabaseTableManager* manager = lbl_8061930C;
    float reserve = manager->mSalaryBase * 15.0f;
    ListFreeAgents(&mPlayers, 0);
    unsigned int user = manager->GetLabelRowWord(0);
    for (int i = 0; i < kNumClubs; ++i) {
        unsigned int organization = manager->GetPayloadRowKey(i);
        if (organization == user && !withUser) {
            mMoney[i] = 0.0f;
            mOpenPlaces[i] = 0;
        } else {
            mMoney[i] = manager->GetMoneyLeft(organization) - reserve;
            cPickListOf<int, 250> players;
            ListOrganizationPlayers(&players, organization);
            mOpenPlaces[i] = kMaxOrganizationPlayers - players.GetCount();
        }
    }
    SortByOverall(&mPlayers, 1);
    mBidders = kAllBidders;
    if (mUserPasses) {
        cDatabaseTableManager* manager = lbl_8061930C;
        unsigned int user = manager->GetLabelRowWord(0);
        for (int i = 0; i < kNumClubs; ++i) {
            if (manager->GetPayloadRowKey(i) == user) {
                mBidders &= ~(1 << i);
                break;
            }
        }
    }
    mHasListedPlayers = 1;
}

// Leaves the user's club out of the signing.
void cOffseason::PassOnFreeAgents()
{
    mUserPasses = 1;
}

// Takes up to 50 turns. In each a club is drawn at random, the same one again perhaps, and signs the best free
// agent it can pay who would find a place. EA's mistake: the cases for the pitchers have no breaks, so every
// one of them is promised a reliever's role.
void cOffseason::SignFreeAgents()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int turn = 0; turn < 50; ++turn) {
        int club = (int)(GetRandomFraction() * kNumClubs);
        if (mBidders & (1 << club)) {
            int count = Min((int)mPlayers.GetCount(), 200);
            int i;
            for (i = 0; i < count; ++i) {
                if (i % 32 == 0)
                    SYNCTASK_run(0);
                unsigned int player = mPlayers[i];
                float salary = manager->GetSalary(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
                if (mMoney[club] > salary) {
                    unsigned int organization = manager->GetPayloadRowKey(club);
                    int place;
                    if (WouldMakeRoster(organization, player, 0, &place)) {
                        cContract contract;
                        contract.mSalary = salary;
                        contract.mYears = 3;
                        if (manager->IsPitcher(player)) {
                            switch (place) {
                            case 8:
                            case 9:
                                contract.mRole = PITCHER_ROLE_ACE;
                            case 10:
                            case 11:
                            case 12:
                                contract.mRole = PITCHER_ROLE_STARTER;
                            case 13:
                            case 14:
                            case 15:
                            case 16:
                            default:
                                contract.mRole = PITCHER_ROLE_RELIEVER;
                            }
                        } else {
                            contract.mRole = place <= 16 ? HITTER_ROLE_REGULAR : HITTER_ROLE_BENCH;
                        }
                        cContract signedContract = contract;
                        cContract lowest = contract;
                        manager->SignPlayer(player, organization, &contract, &signedContract, &lowest, 0);
                        mMoney[club] -= salary;
                        --mOpenPlaces[club];
                        mPlayers.Remove(i);
                        --i;
                        break;
                    }
                }
            }
            if (i == count)
                mMoney[club] = 0.0f;
        }
        if (mMoney[club] < manager->mSalaryBase || mOpenPlaces[club] <= 0)
            mBidders &= ~(1 << club);
        if (!mBidders)
            break;
    }
}

// Puts the clubs of the organizations in order with the free agents who are left.
void cOffseason::FillRosters(int withUser)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int user = manager->GetLabelRowWord(0);
    for (int i = 0; i < kNumClubs; ++i) {
        unsigned int organization = manager->GetPayloadRowKey(i);
        unsigned int team = manager->ReadPayloadReferenceByRow(ORG_TEAM_MLB, i);
        if (organization != user || withUser)
            FixRosters(team, &mPlayers);
    }
}

// The points of ability that a player wins or loses by a minigame of spring training. A score over the
// limit gives one for each time the limit fits in what is above it, and a score of three quarters of the limit
// or less costs two, of half of it or less four. With what the player has already, it stays from -4 to 5.
int cOffseason::GetMiniGameReward(unsigned int player, int miniGame, int hand, int score) const
{
    int limit = miniGame == MINIGAME_PITCHING ? 6000 : 15000;
    int points = 0;
    switch (miniGame) {
    case MINIGAME_UNK6:
    case MINIGAME_BATTING:
    case MINIGAME_PITCHING:
        if (score > limit)
            points = (score - limit) / limit;
        else if (score <= limit * 3 / 4) {
            if (score > limit / 2)
                points = -2;
            else
                points = -4;
        }
        break;
    }
    return CLAMP(points, -4 - GetMiniGamePoints(player, miniGame, hand), 5 - GetMiniGamePoints(player, miniGame, hand));
}

// Deletes what the offseason works with.
void cOffseason::Delete()
{
    DELETE_AND_CLEAR(mProgress);
    DELETE_AND_CLEAR(mPlayerGenerator);
    DELETE_AND_CLEAR(mDraft);
    DELETE_AND_CLEAR(mTeam);
}

// The players of the draft.
cPickList<int>* cOffseason::GetDraftPlayers()
{
    return &mDraft->mPlayers;
}

// The clubs, in the order they pick.
cPickList<int>* cOffseason::GetDraftTurns()
{
    return &mDraft->mTurns;
}

// The organizations, in the order they pick their staff.
cPickList<int>* cOffseason::GetStaffDraftTurns()
{
    return &mDraft->mStaffTurns;
}

// Goes on with the offseason. Each call does one stage, one pick of the draft, one lot of signings or one
// organization.
void cOffseason::Update()
{
    switch (mStage) {
    case OFFSEASON_START: {
        ProgressPlayers();
        cDatabaseTableManager* manager = lbl_8061930C;
        manager->ResetPlayerConditions(RESET_FRESHNESS);
        manager->ResetPitcherEnergy(1);
        ChooseProspects();
        lbl_8061930C->ClearSecondaryRows();
        mStage = OFFSEASON_DONE;
        break;
    }
    case OFFSEASON_PREPARE:
        mDraft->Prepare(0);
        ++mStage;
        break;
    case OFFSEASON_RETIREMENTS:
        ResetPlayers();
        mDraft->GeneratePlayers(1, 0);
        mDraft->Start();
        ++mStage;
        ClearOfferCounts();
        ClearTradeBlocks();
        break;
    case OFFSEASON_DRAFT_ORDER:
        mStage = OFFSEASON_DRAFT;
        break;
    case OFFSEASON_DRAFT:
        if (!mDraft->IsDone())
            Draft();
        if (mDraft->IsDone()) {
            if (mDraft->mIsFantasy == 1) {
                SetBudgets();
                cSeason::Get()->FillRosters();
                cDatabaseTableManager* manager = lbl_8061930C;
                unsigned int user = manager->GetLabelRowWord(0);
                for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level)
                    SignTeamPlayers(manager, manager->ReadPayloadIntByKey(GetLevelTeamField(level), user));
            }
            ++mStage;
        }
        break;
    case OFFSEASON_DRAFT_DONE:
        if (mDraft->mIsFantasy == 1) {
            mStage = OFFSEASON_DONE;
        } else {
            mStage = OFFSEASON_CONTRACTS;
            AdvanceContracts();
        }
        break;
    case OFFSEASON_CONTRACTS:
        lbl_8061930C->ResetRotations();
        ChangeBudgets(1);
        SignDraftedPlayers(ORGANIZATIONS_WITHOUT_USERS);
        ResignPlayers(ORGANIZATIONS_WITHOUT_USERS);
        Unk8055440C();
        ++mStage;
        break;
    case OFFSEASON_FREE_AGENTS:
        Unk8055440C();
        ListPlayers(0);
        SignFreeAgents();
        if (!mBidders) {
            FillRosters(0);
            mOrganization = 0;
            ++mStage;
            if (cFESettings::Get()->IsDynasty())
                ++mStage;
        }
        break;
    case OFFSEASON_STAFF:
        mStage = OFFSEASON_ROSTERS;
        break;
    case OFFSEASON_ROSTERS:
        if (mOrganization < lbl_8061930C->CountPayloadRows()) {
            if (lbl_8061930C->ReadPayloadIntByRow(ORG_IS_FRANCHISE, mOrganization)) {
                unsigned int organization = lbl_8061930C->GetPayloadRowKey(mOrganization);
                if (organization != lbl_8061930C->GetLabelRowWord(0)) {
                    SYNCTASK_run(0);
                    DividePlayers(organization, 0, 1);
                }
            }
            ++mOrganization;
        } else {
            ++mStage;
        }
        break;
    case OFFSEASON_DONE:
        break;
    }
}

// Goes straight to the draft, for a league that begins with one.
void cOffseason::StartWithDraft()
{
    ResetPlayers();
    SetBudgets();
    mStage = OFFSEASON_DRAFT;
}

// Starts the draft of the whole league.
void cOffseason::StartFantasyDraft(int order, int pickMode)
{
    mDraft->StartFantasyDraft(order, pickMode);
}

// Starts the draft of the staff.
void cOffseason::StartStaffDraft(int order, int pickMode)
{
    mDraft->StartStaffDraft(order, pickMode);
}

// Gives every organization of a dynasty its staff.
void cOffseason::AssignDynastyStaff()
{
    mDraft->AssignDynastyStaff();
}

// Has the organizations pick their staff.
void cOffseason::DraftStaff()
{
    mDraft->DraftStaff();
}

// Signs the players that the clubs have drafted: for the organizations that are nobody's, for those of the
// users, or for all of them.
void cOffseason::SignDraftedPlayers(int which)
{
    unsigned int turn = 0;
    cPlayerDraft* draft = mDraft;
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = draft->mTurns.GetCount();
    for (turn = 0; turn < count; ++turn) {
        if (turn % 16 == 0)
            SYNCTASK_run(0);
        unsigned int organization = manager->GetOrganization(draft->mTurns[turn]);
        int isIncluded = 1;
        if (which == ORGANIZATIONS_WITHOUT_USERS) {
            for (unsigned int i = 0; i < manager->CountLabelRows(); ++i) {
                if (manager->GetLabelRowWord(i) == organization) {
                    isIncluded = 0;
                    break;
                }
            }
        } else if (which == ORGANIZATIONS_OF_USERS) {
            isIncluded = 0;
            for (unsigned int i = 0; i < manager->CountLabelRows(); ++i) {
                if (manager->GetLabelRowWord(i) == organization) {
                    isIncluded = 1;
                    break;
                }
            }
        }
        if (isIncluded == 1)
            SignPicks(organization, mDraft, turn);
    }
}

// Does nothing.
void cOffseason::Unk8055440C()
{
}

// Settles the contracts that are over, for the same organizations as SignDraftedPlayers.
void cOffseason::ResignPlayers(int which)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountPayloadRows();
    int today = manager->GetCurrentDay();
    for (unsigned int row = 0; row < count; ++row) {
        SYNCTASK_run(0);
        if (manager->ReadPayloadIntByRow(ORG_IS_FRANCHISE, row)) {
            unsigned int organization = manager->GetPayloadRowKey(row);
            int isIncluded = 1;
            if (which == ORGANIZATIONS_WITHOUT_USERS) {
                for (unsigned int i = 0; i < manager->CountLabelRows(); ++i) {
                    if (organization == manager->GetLabelRowWord(i)) {
                        isIncluded = 0;
                        break;
                    }
                }
            } else if (which == ORGANIZATIONS_OF_USERS) {
                isIncluded = 0;
                for (unsigned int i = 0; i < manager->CountLabelRows(); ++i) {
                    if (organization == manager->GetLabelRowWord(i)) {
                        isIncluded = 1;
                        break;
                    }
                }
            }
            if (isIncluded == 1)
                ResignOrganization(organization, today);
        }
    }
}

// Settles them for the four clubs of an organization.
void cOffseason::ResignOrganization(unsigned int organization, int today)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int major = manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    unsigned int tripleA = manager->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
    unsigned int doubleA = manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
    unsigned int singleA = manager->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    mTeam->Load(major, today);
    mTeam->ResignPlayers();
    mTeam->Load(tripleA, today);
    mTeam->ResignPlayers();
    mTeam->Load(doubleA, today);
    mTeam->ResignPlayers();
    mTeam->Load(singleA, today);
    mTeam->ResignPlayers();
}

// What a rating of the staff adds to the odds that a player gets better, in percent.
static inline int GetStaffEffect(int rating)
{
    if (rating < 40)
        return -20;
    if (rating <= 60)
        return -10;
    if (rating <= 70)
        return 0;
    if (rating <= 90)
        return 10;
    return 20;
}

// Fills in what an organization's staff does for its players, with the major league club or in the minors. A
// job that is open leaves its numbers as they are.
static void GetStaffEffects(cDatabaseTableManager* manager, cStaffEffects* effects, unsigned int organization,
                            int isMinors)
{
    unsigned int member = manager->ReadPayloadReferenceByKey(
        isMinors ? ORG_MINORS_HITTINGCOACH_NL : ORG_MLB_HITTINGCOACH_NL, organization);
    if (member) {
        effects->mPower = GetStaffEffect(manager->ReadTable1IntByKey(HITTINGCOACH_POWER, member));
        effects->mContact = GetStaffEffect(manager->ReadTable1IntByKey(HITTINGCOACH_CONTACT, member));
        effects->mBunting = GetStaffEffect(manager->ReadTable1IntByKey(HITTINGCOACH_BUNTING, member));
        effects->mDiscipline = GetStaffEffect(manager->ReadTable1IntByKey(HITTINGCOACH_DISCIPLINE, member));
    }
    member = manager->ReadPayloadReferenceByKey(
        isMinors ? ORG_MINORS_PITCHINGCOACH_NL : ORG_MLB_PITCHINGCOACH_NL, organization);
    if (member) {
        effects->mUnk10 = GetStaffEffect(manager->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_2, member));
        effects->mControl = GetStaffEffect(manager->ReadTable2IntByKey(PITCHINGCOACH_CONTROL, member));
        effects->mUnk18 = GetStaffEffect(manager->ReadTable2IntByKey(PITCHINGCOACH_CONTACT, member));
        effects->mUnk1C = GetStaffEffect(manager->ReadTable2IntByKey(PITCHINGCOACH_BUNTING, member));
        effects->mUnk20 = GetStaffEffect(manager->ReadTable2IntByKey(PITCHINGCOACH_BUNTING_3, member));
    }
    member = manager->ReadPayloadReferenceByKey(ORG_TRAINER_NL, organization);
    if (member) {
        effects->mDurability = GetStaffEffect(manager->ReadTable4IntByKey(TRAINER_DURABILITY, member));
        effects->mArmStrength = GetStaffEffect(manager->ReadTable4IntByKey(TRAINER_ARMSTRENGTH, member));
        effects->mLegStrength = GetStaffEffect(manager->ReadTable4IntByKey(TRAINER_LEGSTRENGTH, member));
    }
    member = manager->ReadPayloadReferenceByKey(
        isMinors ? ORG_MINORS_MANAGER : ORG_MLB_MANAGER, organization);
    if (member) {
        effects->mBaserunning = GetStaffEffect(manager->ReadTable0IntByKey(MANAGER_BASERUNNING, member));
        effects->mFielding = GetStaffEffect(manager->ReadTable0IntByKey(MANAGER_FIELDING, member));
    }
}

// Changes every player's abilities for the next year. The user's players also have the help of their staff,
// and those who hardly played are more likely to get worse: a hitter by 20 percent without a plate appearance,
// and by less for each one up to 30. EA's mistake: the pitchers' number is the wrong way round. It is minus
// the innings, so 19 innings cost 19 percent and none cost nothing. What the players won in the minigames of
// spring training is added at the end.
void cOffseason::ProgressPlayers()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (!mProgress)
        mProgress = new ((cMemHeap*)0x100) cPlayerProgress;
    cStaffEffects effects;
    memset(&effects, 0, sizeof(effects));
    int i;
    unsigned int user = manager->GetLabelRowWord(0);
    cPickListOf<int, 250> userPlayers;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        cPickListOf<int, 250> players;
        unsigned int team = manager->ReadPayloadIntByKey(GetLevelTeamField(level), user);
        players.Clear();
        ListTeamPlayers(&players, team);
        memset(&effects, 0, sizeof(effects));
        GetStaffEffects(manager, &effects, user, level != kTeamLevelMajor);
        int count = players.GetCount();
        for (i = 0; i < count; ++i) {
            unsigned int player = players.GetPicked();
            int shift = 0;
            if (manager->IsPitcher(player)) {
                int innings = manager->GetPitchingStat(PITCHING_INNINGS, player, STATS_THIS_YEAR);
                if (innings < 20)
                    shift = (int)(-1.0f * innings);
            } else {
                int plateAppearances =
                    manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, STATS_THIS_YEAR, ALL_STAT_SPLITS);
                if (plateAppearances < 30)
                    shift = -20 - (int)(plateAppearances * (-20.0f / 30.0f));
            }
            fn_80556FB4(mProgress, player, &effects, shift);
            players.Step();
        }
        userPlayers.AppendList(players);
    }
    int count = manager->CountAuxiliaryTableRows();
    for (i = 1; i < count; ++i) {
        if (!manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, i)) {
            unsigned int player = manager->GetAuxiliaryGroupRowKey(i, 1);
            if (userPlayers.Find(player) == -1)
                fn_80556FB4(mProgress, player, 0, 0);
        }
        manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_TOOINJURED, i, 0);
    }
    DELETE_AND_CLEAR(mProgress);
    int numEntries = manager->CountPayloadEntries(user);
    for (i = 0; i < numEntries; ++i) {
        unsigned int player = manager->GetPayloadEntryFirstWord(user, i);
        int miniGame = manager->GetPayloadEntrySecondWord(user, i);
        int points = manager->GetPayloadEntryFourthWord(user, i);
        switch (miniGame) {
        case MINIGAME_UNK6:
        case MINIGAME_BATTING: {
            int side = manager->GetPayloadEntryFifthWord(user, i) == 1 ? 0 : 1;
            manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, side,
                manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, side) + points);
            manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, side,
                manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, side) + points);
            break;
        }
        case MINIGAME_PITCHING: {
            int fields[5] = { PITCHATTRIB_FASTBALL_CONTROL, PITCHATTRIB_PITCH2_CONTROL, PITCHATTRIB_PITCH3_CONTROL,
                              PITCHATTRIB_PITCH4_CONTROL, PITCHATTRIB_PITCH5_CONTROL };
            for (int j = 0; j < 5; ++j) {
                int control = manager->ReadExtendedIntByKey(fields[j], player);
                manager->WriteExtendedIntByKey(fields[j], player, control + points);
            }
            break;
        }
        }
    }
}

// Takes a year off every contract, the players' and those of the user's staff.
void cOffseason::AdvanceContracts()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountAuxiliaryTableRows();
    unsigned int row = 0;
    int years = 0;
    for (row = 0; row < count; ++row) {
        if (row % 256 == 0)
            SYNCTASK_run(0);
        years = manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_CONTRACT_LENGTH, row);
        manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_CONTRACT_LENGTH, row, years > 1 ? years - 1 : 0);
    }
    unsigned int user = manager->GetLabelRowWord(0);
    for (eStaffPosition position = STAFF_MLB_MANAGER; position <= STAFF_TRAINER; ++position) {
        int field = GetStaffField(position);
        int kind = GetStaffKind(position);
        unsigned int member = manager->ReadPayloadReferenceByKey(field, user);
        if (member) {
            years = GetStaffContractYears(kind, member);
            if (years > 0)
                SetStaffContractYears(kind, member, years - 1);
        }
    }
}

// Forgets how many offers each player has had.
void cOffseason::ClearOfferCounts()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int count = manager->CountAuxiliaryTableRows();
    for (unsigned int row = 1; row < count; ++row)
        manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_OFFERCOUNT, row, 0);
}

// Takes everybody off the trade blocks of the clubs in the leagues.
void cOffseason::ClearTradeBlocks()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cTeamList<130> teams;
    ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_ALL_LEVELS);
    int count = teams.GetCount();
    for (int i = 0; i < count; ++i) {
        SYNCTASK_run(0);
        manager->ClearTradeBlock(teams[i]);
    }
}

// Heals and rests all the players, and takes them off the disabled lists.
void cOffseason::ResetPlayers()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    manager->ResetPlayerConditions(RESET_FRESHNESS | RESET_INJURIES);
    manager->ResetPitcherEnergy(1);
    manager->ClearLinkRows();
    unsigned int count = manager->CountTeamRows();
    for (unsigned int row = 0; row < count; ++row) {
        unsigned int team = manager->FindLookupKeyByFirstValue(row);
        for (unsigned int list = 0; list < NUM_DISABLED_LISTS; ++list) {
            while (manager->CountDisabledPlayers(team, list))
                ActivatePlayer(team, list, 0);
        }
    }
}

// Lets the club whose turn it is pick, when it is not a user's.
void cOffseason::Draft()
{
    if (!mDraft->IsUserTurn())
        mDraft->PickForTeam(0);
}

// Brings the number of top prospects back to 100. A player stays one as long as he can be one; others take the
// free places, drawn at random from those with the most stars.
void cOffseason::ChooseProspects()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int numProspects = 0;
    cPlayerList<3250> players;
    cPlayerList<120> best;
    cPlayerList<120> good;
    ListAllPlayers(&players);
    players.Rewind();
    PackedCalendarDate opening;
    int day = cSeason::Get()->GetDay();
    opening.day = 1;
    opening.month = 3;
    opening.year = GetDayDate(day).year;
    day = GetDayNumber(opening);
    for (unsigned int i = 0; i < players.GetCount(); ++i) {
        unsigned int player = players.GetPicked();
        int canBeProspect = CanBeProspect(player, day);
        int isProspect = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_TOPPROSPECT, player);
        if (!canBeProspect) {
            if (isProspect)
                manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_TOPPROSPECT, player, 0);
        } else if (!isProspect) {
            int stars = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
            if (stars == 4 && !best.IsFull())
                best.Append(player);
            else if (stars == 3)
                good.Append(player);
        } else {
            ++numProspects;
        }
        players.Step();
    }
    int numOpen = 100 - numProspects;
    for (int i = 0; i < numOpen; ++i) {
        if (best.GetCount()) {
            unsigned int place = rand() % best.GetCount();
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_TOPPROSPECT, best[place], 1);
            best.Remove(place);
        } else if (good.GetCount()) {
            unsigned int place = rand() % good.GetCount();
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_TOPPROSPECT, good[place], 1);
            good.Remove(place);
        } else {
            break;
        }
    }
}

// Whether a player can be a top prospect: four or five stars, under 30, and with little experience in the
// majors: up to 14 games for a pitcher, up to 29 for the others.
int cOffseason::CanBeProspect(unsigned int player, int today) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int stars = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
    if (stars != 3 && stars != 4)
        return 0;
    if (GetAgeOnDay(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, player), today) > 29)
        return 0;
    int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
        if (manager->ReadExtendedTailIntByKey(CAREER_PITCHER_GAMES, player) > 14)
            return 0;
    } else {
        if (manager->ReadAuxiliaryTailIntByKey(CAREER_GAMES, player) > 29)
            return 0;
    }
    return 1;
}

// The first round that a level's clubs play.
int GetFirstPlayoffRound(int level)
{
    switch (level) {
    case kTeamLevelMajor:
    case kTeamLevelA:
        return PLAYOFF_ROUND_DIVISION;
    case kTeamLevelAAA:
    case kTeamLevelAA:
        return PLAYOFF_ROUND_LEAGUE;
    }
    return PLAYOFF_ROUND_UNKNOWN;
}

// The schedule has the first game of every series of a round first, and then their other games as they
// come. A game belongs to the series that one of its clubs plays in.
int ListPlayoffSeries(int round, cPlayoffSeries* series, int count, int level)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int numSeries = GetNumPlayoffSeries(round, level);
    int i;
    int firstGame = 0;
    int lastGame = 0;
    for (i = 0; i < count; ++i)
        series[i].Reset();
    switch (round) {
    case PLAYOFF_ROUND_DIVISION:
        firstGame = 0;
        lastGame = CountPlayoffGames(PLAYOFF_ROUND_DIVISION, level);
        break;
    case PLAYOFF_ROUND_LEAGUE:
        firstGame = CountPlayoffGames(PLAYOFF_ROUND_DIVISION, level);
        lastGame = firstGame + CountPlayoffGames(PLAYOFF_ROUND_LEAGUE, level);
        break;
    case PLAYOFF_ROUND_FINAL:
        firstGame = CountPlayoffGames(PLAYOFF_ROUND_DIVISION, level);
        firstGame += CountPlayoffGames(PLAYOFF_ROUND_LEAGUE, level);
        lastGame = manager->CountGames(level);
        break;
    }
    eLeague league = LEAGUE_AMERICAN;
    eLeague lastLeague = LEAGUE_NATIONAL;
    GetLevelLeagues(level, &league, &lastLeague);
    int numLeagueSeries = GetNumLeagueSeries(round);
    if (level == kTeamLevelMajor && numLeagueSeries > 1)
        numLeagueSeries /= 2;
    for (int first = 0; first < numSeries;) {
        for (int j = 0; j < numLeagueSeries; ++j)
            series[first + j].SetUp(league, round);
        first += numLeagueSeries;
        ++league;
    }
    unsigned int teams[kMaxPlayoffSeries];
    int game = firstGame;
    for (i = 0; i < numSeries; ++i, ++game) {
        series[i].AddGame(game);
        teams[i] = series[i].GetHomeTeam();
    }
    for (; game < lastGame; ++game) {
        unsigned int home = manager->GetGameTeam(game, TEAM_HOME, level);
        unsigned int away = manager->GetGameTeam(game, TEAM_AWAY, level);
        for (i = 0; i < numSeries; ++i) {
            if (home == teams[i] || away == teams[i]) {
                series[i].AddGame(game);
                break;
            }
        }
    }
    return numSeries;
}

// Looks at the clubs that play each series of the round.
int FindPlayoffSeries(cPlayoffSeries* series, int* index, int round, unsigned int team)
{
    *index = 0;
    cPlayoffSeries all[kMaxPlayoffSeries];
    int count = ListPlayoffSeries(round, all, kMaxPlayoffSeries, lbl_8061930C->GetTeamLevel(team));
    for (int i = 0; i < count; ++i) {
        if (all[i].GetHomeTeam() == team || all[i].GetAwayTeam() == team) {
            *series = all[i];
            *index = i;
            return 1;
        }
    }
    return 0;
}

// The most games that a level can play in a round.
int CountPlayoffGames(int round, int level)
{
    int count = 0;
    switch (level) {
    case kTeamLevelMajor:
        count = GetNumPlayoffSeries(round, level) * GetPlayoffSeriesLength(round, LEAGUE_AMERICAN);
        break;
    case kTeamLevelAAA:
    case kTeamLevelAA:
    case kTeamLevelA: {
        eLeague league = LEAGUE_AMERICAN;
        eLeague lastLeague = LEAGUE_NATIONAL;
        GetLevelLeagues(level, &league, &lastLeague);
        for (; league <= lastLeague; ++league)
            count += GetNumLeagueSeries(round) * GetPlayoffSeriesLength(round, league);
        break;
    }
    default:
        count = 0;
        break;
    }
    return count;
}

// The series of a round in one league, or in both leagues of the majors.
int GetNumLeagueSeries(int round)
{
    switch (round) {
    case PLAYOFF_ROUND_DIVISION:
        return 4;
    case PLAYOFF_ROUND_LEAGUE:
        return 2;
    case PLAYOFF_ROUND_FINAL:
        return 1;
    }
    return 0;
}

// The series of a round, for each level.
extern const int kNumDivisionSeries[4];
extern const int kNumLeagueSeries[4];
extern const int kNumFinalSeries[4];
// The most games of a series of each round, for each league.
extern const int kDivisionSeriesLengths[10];
extern const int kLeagueSeriesLengths[10];
extern const int kFinalSeriesLengths[10];

// The series that all the clubs of a level play in a round.
int GetNumPlayoffSeries(int round, int level)
{
    switch (round) {
    case PLAYOFF_ROUND_DIVISION:
        return kNumDivisionSeries[level];
    case PLAYOFF_ROUND_LEAGUE:
        return kNumLeagueSeries[level];
    case PLAYOFF_ROUND_FINAL:
        return kNumFinalSeries[level];
    }
    return 0;
}

// The most games that a series of the round can have.
int GetPlayoffSeriesLength(int round, int league)
{
    switch (round) {
    case PLAYOFF_ROUND_DIVISION:
        return kDivisionSeriesLengths[league];
    case PLAYOFF_ROUND_LEAGUE:
        return kLeagueSeriesLengths[league];
    case PLAYOFF_ROUND_FINAL:
        return kFinalSeriesLengths[league];
    }
    return 0;
}

// The round is over when all its series are, and the games of the next round are not on the schedule yet.
int IsPlayoffRoundOver(int level)
{
    int round = GetPlayoffRound(level);
    if (round >= PLAYOFF_ROUND_DIVISION && round <= PLAYOFF_ROUND_FINAL) {
        cPlayoffSeries series[kMaxPlayoffSeries];
        int count = ListPlayoffSeries(round, series, kMaxPlayoffSeries, level);
        for (int i = 0; i < count; ++i) {
            if (!series[i].IsOver())
                return 0;
        }
        if (round <= PLAYOFF_ROUND_LEAGUE) {
            int numPlanned = 0;
            int numGames = lbl_8061930C->CountGames(level);
            switch (round + 1) {
            case PLAYOFF_ROUND_LEAGUE:
                numPlanned = CountPlayoffGames(PLAYOFF_ROUND_DIVISION, level);
                break;
            case PLAYOFF_ROUND_FINAL:
                numPlanned = CountPlayoffGames(PLAYOFF_ROUND_DIVISION, level);
                numPlanned += CountPlayoffGames(PLAYOFF_ROUND_LEAGUE, level);
                break;
            }
            if (numGames > numPlanned)
                return 0;
        }
        return 1;
    }
    return 0;
}

// What is decided for a club, an eDivisionRace. In the playoffs a series that it has won counts as clinched, and
// a series lost or no game left as eliminated. In the regular season the standings of its division say it.
int GetPlayoffStatus(unsigned int team, int level)
{
    unsigned int club = GetAffiliate(team, level);
    int round = GetPlayoffRound(level);
    if (round > PLAYOFF_ROUND_FINAL)
        round = PLAYOFF_ROUND_FINAL;
    if (round > PLAYOFF_ROUND_NONE) {
        cPlayoffSeries series[kMaxPlayoffSeries];
        int count = ListPlayoffSeries(round, series, kMaxPlayoffSeries, level);
        unsigned int loser = 0;
        for (int i = 0; i < count; ++i) {
            if (series[i].IsOver()) {
                if (series[i].GetWinner(&loser) == club)
                    return RACE_CLINCHED;
                if (loser == club)
                    return RACE_ELIMINATED;
            }
        }
        int game = lbl_8061930C->GetNextGame(level);
        return cSeason::Get()->mCalendar->FindGame(game, kSearchForward, kGameNotPlayed, level, club, kOpponentAny,
                                                   NUM_TEAM_SIDES, 0, kNoDivision) == kNoGame
                   ? RACE_ELIMINATED
                   : RACE_OPEN;
    }
    cStandings* standings = cSeason::Get()->GetStandings(level);
    int division = lbl_8061930C->ReadLookupIntByKey(TEAM_DIVISION, club);
    if (HasLeagueHalves(GetDivisionLeague(division)) == 1) {
        int status = RACE_ELIMINATED;
        switch (level) {
        case kTeamLevelAA:
            status = standings->GetStatus(division, club);
            if (status == RACE_ELIMINATED)
                status = ((cSplitSeasonStandings*)standings)->GetSecondHalfStatus(division, club);
            break;
        case kTeamLevelA:
            status = standings->GetStatus(division, club);
            if (status == RACE_ELIMINATED)
                status = ((cSplitSeasonStandings*)standings)->GetSecondHalfStatus(division, club);
            break;
        }
        return status;
    }
    return standings->GetStatus(division, club);
}

// Asks only when the playoffs are over.
int IsWorldChampion(unsigned int organization)
{
    if (GetPlayoffRound(kTeamLevelMajor) == PLAYOFF_ROUND_OVER) {
        cPlayoffSeries series;
        ListPlayoffSeries(PLAYOFF_ROUND_FINAL, &series, 1, kTeamLevelMajor);
        unsigned int loser = 0;
        if (series.GetWinner(&loser) == lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization))
            return 1;
    }
    return 0;
}

// A series without games.
cPlayoffSeries::cPlayoffSeries() : mLeague(LEAGUE_AMERICAN), mRound(PLAYOFF_ROUND_LEAGUE), mNumGames(0)
{
    Reset();
}

// Forgets the games.
void cPlayoffSeries::Reset()
{
    mLeague = LEAGUE_AMERICAN;
    mNumGames = 0;
    mRound = PLAYOFF_ROUND_LEAGUE;
    for (int i = 0; i < kMaxGames; ++i)
        mGames[i] = kNoGame;
}

// The club at home in the first game.
unsigned int cPlayoffSeries::GetHomeTeam() const
{
    int game = mGames[0];
    int level = GetLeagueLevel(mLeague);
    return lbl_8061930C->GetGameTeam(game, TEAM_HOME, level);
}

// Its opponent.
unsigned int cPlayoffSeries::GetAwayTeam() const
{
    int game = mGames[0];
    int level = GetLeagueLevel(mLeague);
    return lbl_8061930C->GetGameTeam(game, TEAM_AWAY, level);
}

// The club that has won the most games. When both have won as many, it is the visitor of the first game.
unsigned int cPlayoffSeries::GetWinner(unsigned int* loser) const
{
    int home = 0;
    int away = 0;
    CountWins(&home, &away);
    if (home > away) {
        *loser = GetAwayTeam();
        return GetHomeTeam();
    }
    *loser = GetHomeTeam();
    return GetAwayTeam();
}

// A series ends when a club has won more than half of the games it can have.
int cPlayoffSeries::IsOver() const
{
    int length = GetPlayoffSeriesLength(mRound, mLeague);
    int home = 0;
    int away = 0;
    CountWins(&home, &away);
    return home > length / 2 || away > length / 2;
}

// The games each club has won so far. The clubs change places in the course of a series, so each game's winner is
// compared with the visitor of the first one.
void cPlayoffSeries::CountWins(int* home, int* away) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int homeTeam = 0;
    unsigned int team = GetAwayTeam();
    *home = 0;
    *away = 0;
    for (int i = 0; i < mNumGames; ++i) {
        int game = mGames[i];
        int level = GetLeagueLevel(mLeague);
        if (!manager->IsGamePlayed(game, level))
            return;
        int awayRuns = manager->GetGameRuns(game, TEAM_AWAY, level);
        int homeRuns = manager->GetGameRuns(game, TEAM_HOME, level);
        unsigned int awayTeam = manager->GetGameTeam(game, TEAM_AWAY, level);
        homeTeam = manager->GetGameTeam(game, TEAM_HOME, level);
        if (awayRuns > homeRuns) {
            if (awayTeam == team)
                ++*away;
            else
                ++*home;
        } else if (homeRuns > awayRuns) {
            if (homeTeam == team)
                ++*away;
            else
                ++*home;
        }
    }
}

// Adds a game of the schedule.
void cPlayoffSeries::AddGame(int game)
{
    mGames[mNumGames] = game;
    ++mNumGames;
}

// Reads the odds that a rating goes up, goes down or stays. The file has a line for each age, from 18 to 45, one
// block of them for each number of stars, and the lines begin with the age and the stars.
void cProgressTable::LoadAdjust(const char* path)
{
    unsigned int remaining = 0;
    char* text = (char*)LoadResource(path, 0x100, 7, (int*)&remaining);
    const char* cursor = text;
    const char* token;
    ReadDelimitedToken(&cursor, &token, &remaining, '\n');
    for (int stars = 0; stars < kNumStars; ++stars) {
        for (int age = 0; age < kNumAges; ++age) {
            int fileAge;
            int fileStars;
            ReadDelimitedIntInRange(&cursor, &remaining, &fileAge, kFirstAge, kFirstAge + kNumAges - 1, ',');
            ReadDelimitedIntInRange(&cursor, &remaining, &fileStars, 1, kNumStars, ',');
            for (int i = 0; i < NUM_PROGRESS; ++i) {
                float value;
                ReadDelimitedFloat(&cursor, &remaining, &value, i == NUM_PROGRESS - 1 ? '\n' : ',');
                mAdjust[age][stars][i] = value;
            }
        }
    }
    ReleaseResourceArchiveBuffer(text, 7);
}

// Reads the odds of the sizes of a change, from a file for each direction. After two lines of titles comes a line
// for each age, which has three numbers for each group of ratings.
void cProgressTable::LoadChanges(const char* increases, const char* decreases)
{
    struct File {
        const char* mPath;
        float (*mTable)[kNumRatingGroups][kNumSizes];
    };
    float value;
    File files[2] = { { increases, mIncreases }, { decreases, mDecreases } };
    for (int i = 0; i < 2; ++i) {
        unsigned int remaining = 0;
        char* text = (char*)LoadResource(files[i].mPath, 0x100, 7, (int*)&remaining);
        const char* cursor = text;
        const char* token;
        ReadDelimitedToken(&cursor, &token, &remaining, '\n');
        ReadDelimitedToken(&cursor, &token, &remaining, '\n');
        for (int age = 0; age < kNumAges; ++age) {
            int fileAge;
            ReadDelimitedIntInRange(&cursor, &remaining, &fileAge, kFirstAge, kFirstAge + kNumAges - 1, ',');
            for (int group = 0; group < kNumRatingGroups; ++group) {
                for (int size = 0; size < kNumSizes; ++size) {
                    ReadDelimitedFloat(&cursor, &remaining, &value,
                                       size == kNumSizes - 1 && group == kNumRatingGroups - 1 ? '\n' : ',');
                    files[i].mTable[age][group][size] = value;
                }
            }
        }
        ReleaseResourceArchiveBuffer(text, 7);
    }
}

// The ratings are in groups of 20 points, and the last one begins above 79.
const float* cProgressTable::GetSizes(float rating, int age, int progress) const
{
    int group;
    if (rating > 79.0f)
        group = 3;
    else if (rating > 59.0f)
        group = 2;
    else if (rating > 39.0f)
        group = 1;
    else
        group = 0;
    switch (progress) {
    case PROGRESS_UP:
        return mIncreases[age][group];
    case PROGRESS_DOWN:
        return mDecreases[age][group];
    }
    return 0;
}

// Draws the direction of the change first and then its size. A rating that stays still goes up
// by a point one time in three.
// EA's mistake: the help is turned around when the place in the order is 1, not when the rating goes down, and
// the place cannot be 1 here. So help makes a drop bigger too.
float cProgressTable::Change(float rating, int age, int stars, int shift, int sizeShift) const
{
    int row = Min(age - kFirstAge, kNumAges - 1);
    int order[NUM_PROGRESS] = { PROGRESS_DOWN, PROGRESS_NONE, PROGRESS_UP };
    float roll = GetRandomFraction() + shift * 0.01f;
    if (roll < 0.0f)
        roll = 0.0f;
    float sum = 0.0f;
    int i;
    for (i = 0; i < NUM_PROGRESS; ++i) {
        sum += mAdjust[row][stars][order[i]];
        if (roll < sum)
            break;
    }
    if (i == NUM_PROGRESS || order[i] == PROGRESS_NONE)
        return rating + (int)(GetRandomFraction() * 3.0f - 1.0f);
    const float* sizes = GetSizes(rating, row, order[i]);
    int help = i == PROGRESS_DOWN ? -sizeShift : sizeShift;
    roll = GetRandomFraction() + help * 0.01f;
    sum = 0.0f;
    int size;
    for (size = 0; size < kNumSizes; ++size) {
        sum += sizes[size];
        if (roll < sum)
            break;
    }
    if (size == kNumSizes)
        size = 0;
    int change = (int)(mStep * GetRandomFraction()) + mStep * size;
    if (order[i] == PROGRESS_DOWN)
        change = -change;
    else
        change += stars / 2;
    return rating + change;
}

// Reads the tables, one for the hitters and one for the pitchers.
cPlayerProgress::cPlayerProgress() : mHitters(0), mPitchers(0)
{
    LoadProgressBuffer();
    if (!mHitters)
        mHitters = new ((cMemHeap*)0x100) cProgressTable;
    mHitters->LoadAdjust("progbadj.csv");
    mHitters->LoadChanges("progbinc.csv", "progbdec.csv");
    mHitters->mStep = 5;
    if (!mPitchers)
        mPitchers = new ((cMemHeap*)0x100) cProgressTable;
    mPitchers->LoadAdjust("progpadj.csv");
    mPitchers->LoadChanges("progpinc.csv", "progpdec.csv");
    mPitchers->mStep = 3;
    ReleaseProgressBuffer();
}

// Deletes the tables.
cPlayerProgress::~cPlayerProgress()
{
    DELETE_AND_CLEAR(mHitters);
    DELETE_AND_CLEAR(mPitchers);
}

// The slowest and the fastest that each pitch is thrown, in miles per hour.
struct cPitchSpeeds {
    signed char mSlowest;
    signed char mFastest;
};
extern const cPitchSpeeds kPitchSpeeds[PITCH_FASTBALL];

// Only the six slow kinds of pitch change, by twice the change the other way, so a pitcher whose fastball
// gets faster throws them slower. Every pitch is then held to the limits of its kind, and all but the fastball to
// two miles per hour less than the fastball.
static void ChangePitchSpeed(cDatabaseTableManager* manager, int typeField, int speedField, unsigned int player,
                             int change)
{
    int speed = manager->ReadExtendedIntByKey(speedField, player);
    int pitch;
    if (typeField != NUM_PITCH_ATTRIBS)
        pitch = manager->ReadExtendedIntByKey(typeField, player);
    else
        pitch = PITCHTYPE_NONE;
    switch (pitch) {
    case PITCH_CHANGEUP:
    case PITCH_CURVE:
    case PITCH_KNUCKLE:
    case PITCH_CIRCLECHANGE:
    case PITCH_KNUCKLECURVE:
    case PITCH_PALMBALL:
        speed += change * -2;
        break;
    }
    int fastball = manager->ReadExtendedIntByKey(PITCHATTRIB_FASTBALL_VELOCITY, player);
    speed = CLAMP(speed, kPitchSpeeds[pitch].mSlowest, kPitchSpeeds[pitch].mFastest);
    if (pitch != PITCHTYPE_NONE)
        speed = CLAMP(speed, kPitchSpeeds[pitch].mSlowest, fastball - 2);
    manager->WriteExtendedIntByKey(speedField, player, speed);
}

// The whole number nearest to a value that is not negative.
static inline unsigned int RoundToNearest(const float& value)
{
    return (unsigned int)(value + 0.5f);
}

// How a batter swings, by the kind of pitch: the better his discipline, the less he chases and misses and
// the more he takes. It is the same against both hands.
void SetSwingRatings(unsigned int player)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int discipline = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PLATEDISCIPLINE, player);
    unsigned int chaseFastball = RoundToNearest(discipline * -0.6f + 14.0f);
    unsigned int chaseSlowBreak = RoundToNearest(discipline * -0.6f + 12.0f);
    unsigned int chaseHardBreak = RoundToNearest(discipline * (-2.0f / 3.0f) + 10.0f);
    unsigned int takeFastball = RoundToNearest(discipline * 0.6f + 6.0f);
    unsigned int takeSlowBreak = RoundToNearest(discipline * (11.0f / 15.0f) + 4.0f);
    unsigned int takeHardBreak = RoundToNearest(discipline * 0.6f + 2.0f);
    unsigned int missFastball = RoundToNearest(discipline * -0.6f + 10.0f);
    unsigned int missSlowBreak = RoundToNearest(discipline * (-2.0f / 3.0f) + 12.0f);
    unsigned int missHardBreak = RoundToNearest(discipline * -0.6f + 15.0f);
    for (unsigned int split = 0; split < NUM_STAT_SPLITS; ++split) {
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASEFB, player, split, chaseFastball);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASESLOWBREAK, player, split, chaseSlowBreak);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_CHASEHARDBREAK, player, split, chaseHardBreak);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKEFB, player, split, takeFastball);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKESLOWBREAK, player, split, takeSlowBreak);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_TAKEHARDBREAK, player, split, takeHardBreak);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSFB, player, split, missFastball);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSSLOWBREAK, player, split, missSlowBreak);
        manager->WriteAuxiliarySecondaryIntByKey(LRATTRIB_MISSHARDBREAK, player, split, missHardBreak);
    }
}

// Nobody is left to go through until Start.
cPlayerRecovery::cPlayerRecovery() : mResult(RECOVERY_OVER)
{
}

// Frees nothing.
cPlayerRecovery::~cPlayerRecovery()
{
}

// Begins with the first player of the table.
void cPlayerRecovery::Start()
{
    mRow = 0;
    mNumRows = lbl_8061930C->CountAuxiliaryTableRows();
    mUser = lbl_8061930C->GetLabelRowWord(0);
}

// Gives one player a day. His injury gets a day shorter, unless it lasts a year or he is suspended. What he did
// today costs him energy, and a player who rested wins energy back. A pitcher's stamina comes back too, the faster
// the better the club's trainer is.
int cPlayerRecovery::Update()
{
    mResult = RECOVERY_NONE;
    if (mRow >= mNumRows) {
        mResult = RECOVERY_OVER;
        return RECOVERY_OVER;
    }
    cDatabaseTableManager* manager = lbl_8061930C;
    int injury = manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_INJURYTYPE, mRow);
    int days = manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, mRow);
    if (injury && injury != INJURY_SUSPENDED && days > 0 && days <= 364)
        --days;
    if (injury) {
        if (days <= 0) {
            manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, mRow, 0);
            manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYTYPE, mRow, 0);
            unsigned int player = manager->FindAuxiliaryKeyByFirstValue(mRow);
            unsigned int team = manager->GetPlayerTeam(player);
            if (team) {
                unsigned int major = manager->ReadPayloadIntByKey(ORG_TEAM_MLB, mUser);
                unsigned int tripleA = manager->ReadPayloadIntByKey(ORG_TEAM_AAA, mUser);
                unsigned int doubleA = manager->ReadPayloadIntByKey(ORG_TEAM_AA, mUser);
                unsigned int singleA = manager->ReadPayloadIntByKey(ORG_TEAM_A, mUser);
                mPlayer = player;
                mTeam = team;
                mLevel = GetLeagueLevel(manager->ReadLookupIntByKey(TEAM_LEAGUE, team));
                mInjury = injury;
                if (team == major || team == tripleA || team == doubleA || team == singleA)
                    mResult = RECOVERY_USER_HEALED;
                else
                    mResult = RECOVERY_OTHER_HEALED;
            }
        } else {
            manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, mRow, days);
        }
    }
    float effort = manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_PLAYEDTODAY, mRow) / 16.0f;
    int energy = manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_ENERGYLEVEL, mRow);
    if (effort < 1.0f) {
        float gain = (1.0f - effort) * 30.0f;
        energy += (int)(gain + 0.5f);
    } else {
        float loss = (effort - 1.0f) * 2.0f;
        energy -= (int)(loss + 0.5f);
    }
    manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_ENERGYLEVEL, mRow, energy);
    manager->WriteAuxiliaryIntByRow(PLAYERATTRIB_PLAYEDTODAY, mRow, 0);
    unsigned int player = manager->FindAuxiliaryKeyByFirstValue(mRow);
    if (manager->HasExtendedKey(player) == 1) {
        unsigned int row = manager->FindExtendedRowOrDefault(player);
        int stamina = manager->ReadExtendedIntByRow(PITCHATTRIB_CURRENT_STAMINA_NL, row);
        int fullStamina = manager->ReadExtendedIntByRow(PITCHATTRIB_STAMINA, row);
        if (stamina < fullStamina) {
            int recovery = 70;
            unsigned int team = manager->GetPlayerTeam(player);
            if (team)
                recovery = manager->ReadTable4IntByKey(TRAINER_RECOVERY,
                    manager->ReadPayloadReferenceByKey(ORG_TRAINER_NL, manager->GetOrganization(team)));
            manager->WriteExtendedIntByRow(PITCHATTRIB_CURRENT_STAMINA_NL, row,
                                           RecoverStamina(stamina, fullStamina, recovery));
        }
    }
    ++mRow;
    return mResult;
}

// A pitcher wins back ten points a day and 15 percent of his full stamina, and by luck some more with a trainer
// who is better than 70: fewer points than a sixth of what the trainer has above that.
static int RecoverStamina(int stamina, int fullStamina, int trainer)
{
    int luck = 0;
    if (trainer > 70) {
        const float range = 30.0f;
        float above = trainer - 70.0f;
        float share = above / range;
        float most = share * 5.0f;
        if ((int)most > 0)
            luck = rand() % (int)most;
    }
    int bonus = luck + 10;
    int gain = (int)(fullStamina * 0.15f) + bonus;
    return CLAMP(stamina + gain, 0, fullStamina);
}

// Orders keys of teams.
static int CompareTeamKeys(const void* first, const void* second)
{
    return *(const unsigned int*)first - *(const unsigned int*)second;
}

// A team by its place in the list, with one of its strengths.
struct cTeamStrength {
    int mTeam;
    float mValue;
};

// Orders teams with the strongest first.
static int CompareStrongest(const void* first, const void* second)
{
    const cTeamStrength* a = (const cTeamStrength*)first;
    const cTeamStrength* b = (const cTeamStrength*)second;
    if (b->mValue < a->mValue)
        return -1;
    if (b->mValue > a->mValue)
        return 1;
    return 0;
}

// Orders teams with the lowest number first.
static int CompareLowest(const void* first, const void* second)
{
    const cTeamStrength* a = (const cTeamStrength*)first;
    const cTeamStrength* b = (const cTeamStrength*)second;
    if (b->mValue > a->mValue)
        return -1;
    if (b->mValue < a->mValue)
        return 1;
    return 0;
}

// Ranks the teams by each strength, and overall by the sum of the ranks, where batting and pitching count
// four times.
void DatabaseTeamRatings::Rank()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cTeamStrength* batting = new ((cMemHeap*)0x100) cTeamStrength[mTeamCount];
    cTeamStrength* pitching = new ((cMemHeap*)0x100) cTeamStrength[mTeamCount];
    cTeamStrength* fielding = new ((cMemHeap*)0x100) cTeamStrength[mTeamCount];
    cTeamStrength* running = new ((cMemHeap*)0x100) cTeamStrength[mTeamCount];
    cTeamStrength* overall = new ((cMemHeap*)0x100) cTeamStrength[mTeamCount];
    int i;
    for (i = 0; i < mTeamCount; ++i) {
        unsigned int team = mTeams[i];
        batting[i].mTeam = i;
        pitching[i].mTeam = i;
        fielding[i].mTeam = i;
        running[i].mTeam = i;
        manager->GetTeamStrengths(team, &batting[i].mValue, &pitching[i].mValue, &fielding[i].mValue,
                                  &running[i].mValue);
        overall[i].mValue = 0.0f;
    }
    qsort(batting, mTeamCount, sizeof(cTeamStrength), CompareStrongest);
    qsort(pitching, mTeamCount, sizeof(cTeamStrength), CompareStrongest);
    qsort(fielding, mTeamCount, sizeof(cTeamStrength), CompareStrongest);
    qsort(running, mTeamCount, sizeof(cTeamStrength), CompareStrongest);
    for (i = 0; i < mTeamCount; ++i) {
        mRanks[batting[i].mTeam].mBatting = i + 1;
        overall[batting[i].mTeam].mTeam = batting[i].mTeam;
        overall[batting[i].mTeam].mValue += (i + 1) * 4;
        mRanks[pitching[i].mTeam].mPitching = i + 1;
        overall[pitching[i].mTeam].mTeam = pitching[i].mTeam;
        overall[pitching[i].mTeam].mValue += (i + 1) * 4;
        mRanks[fielding[i].mTeam].mFielding = i + 1;
        overall[fielding[i].mTeam].mTeam = fielding[i].mTeam;
        overall[fielding[i].mTeam].mValue += i + 1;
        mRanks[running[i].mTeam].mRunning = i + 1;
        overall[running[i].mTeam].mTeam = running[i].mTeam;
        overall[running[i].mTeam].mValue += i + 1;
    }
    qsort(overall, mTeamCount, sizeof(cTeamStrength), CompareLowest);
    for (i = 0; i < mTeamCount; ++i)
        mRanks[overall[i].mTeam].mOverall = i + 1;
    DELETE_AND_CLEAR(overall);
    DELETE_AND_CLEAR(running);
    DELETE_AND_CLEAR(fielding);
    DELETE_AND_CLEAR(pitching);
    DELETE_AND_CLEAR(batting);
}

// Ranks the teams of a level, those of its leagues only.
void DatabaseTeamRatings::Load(int level)
{
    unsigned int set = GetLevelTeams(level) | TEAMS_IN_LEAGUES;
    cTeamList<130> teams;
    ListTeams(&teams, set);
    int count = teams.GetCount();
    teams.Rewind();
    for (int i = 0; i < count; ++i) {
        mTeams[i] = teams.GetPicked();
        teams.Step();
    }
    mTeamCount = count;
    qsort(mTeams, count, sizeof(mTeams[0]), CompareTeamKeys);
    Rank();
}

// The place of a team in the list, or -1.
int DatabaseTeamRatings::FindTeam(unsigned int team) const
{
    const unsigned int* found = (const unsigned int*)bsearch(&team, mTeams, mTeamCount, sizeof(mTeams[0]), CompareTeamKeys);
    if (!found)
        return -1;
    return ((const char*)found - (const char*)mTeams) / sizeof(mTeams[0]);
}

// A team's rank at each strength, 1 for the best and 0 for a team that is not in the list.
int DatabaseTeamRatings::GetBattingRank(unsigned int team) const
{
    int index = FindTeam(team);
    return index != -1 ? mRanks[index].mBatting : 0;
}

int DatabaseTeamRatings::GetPitchingRank(unsigned int team) const
{
    int index = FindTeam(team);
    return index != -1 ? mRanks[index].mPitching : 0;
}

int DatabaseTeamRatings::GetFieldingRank(unsigned int team) const
{
    int index = FindTeam(team);
    return index != -1 ? mRanks[index].mFielding : 0;
}

int DatabaseTeamRatings::GetRunningRank(unsigned int team) const
{
    int index = FindTeam(team);
    return index != -1 ? mRanks[index].mRunning : 0;
}

int DatabaseTeamRatings::GetOverallRank(unsigned int team) const
{
    int index = FindTeam(team);
    return index != -1 ? mRanks[index].mOverall : 0;
}

// The rivals of each club, by their places in the list of names.
extern const int kTeamRivals[NUM_TEAMS][3];

// Turns the list of rivals into keys.
cTeamRivals::cTeamRivals(cDatabaseTableManager* database)
{
    for (int i = 0; i < NUM_TEAMS; ++i) {
        mTeams[i].mTeam = HashTableKey(sTeamNames[i]);
        for (int j = 0; j < kNumRivals; ++j)
            mTeams[i].mRivals[j] = HashTableKey(sTeamNames[kTeamRivals[i][j]]);
    }
}

// One of the three rivals of a team, or 0.
unsigned int cTeamRivals::GetRival(unsigned int team, unsigned int rival) const
{
    if (rival < kNumRivals) {
        for (int i = 0; i < NUM_TEAMS; ++i) {
            if (mTeams[i].mTeam == team)
                return mTeams[i].mRivals[rival];
        }
    }
    return 0;
}

// The same for a team by its place in the list of names.
unsigned int cTeamRivals::GetRivalAt(int index, unsigned int rival) const
{
    if (rival < kNumRivals && index < NUM_TEAMS)
        return mTeams[index].mRivals[rival];
    return 0;
}

// Whether the opponent is one of the team's rivals.
int cTeamRivals::IsRival(unsigned int team, unsigned int opponent) const
{
    for (int i = 0; i < NUM_TEAMS; ++i) {
        if (mTeams[i].mTeam == team) {
            for (int j = 0; j < kNumRivals; ++j) {
                if (mTeams[i].mRivals[j] == opponent)
                    return 1;
            }
            break;
        }
    }
    return 0;
}

// Reads what the choice needs: the odds, the overalls and the free agents.
cDraftPool::cDraftPool(cPickList<int>* players, cDatabaseTableManager* manager)
{
    mNumRows = 0;
    mDay = 0;
    mPlayers = players;
    mManager = manager;
    mFreeAgents = 0;
    mNumPitchers = 0;
    mNumPlayers = 0;
    mNumHitters = 0;
    mNumRows = mManager->CountAuxiliaryTableRows();
    mDay = mManager->GetGameDay(0, 0);
    LoadOdds();
    RankPlayers();
    MEM_clear(mIsTaken, sizeof(mIsTaken));
    if (!mFreeAgents)
        mFreeAgents = new ((cMemHeap*)0x100) cPlayerList<3250>;
    ListFreeAgents(mFreeAgents, 0);
}

// Lets go of the list of free agents.
cDraftPool::~cDraftPool()
{
    DELETE_AND_CLEAR(mFreeAgents);
}

// Takes players out of the database by the odds: free agents, the clubs' players from the majors down, and
// then anybody else until 300 have gone. In that last step only old players still go once there are 300, or
// more than 60 pitchers. After it the worse half of the free agents is tried again, as if 24 years older.
void cDraftPool::Fill()
{
    mPlayers->Clear();
    mNumPlayers = 0;
    mNumPitchers = 0;
    mNumHitters = 0;
    unsigned int i = 0;
    cTeamList<130> teams;
    cPlayerList<3250> players;
    unsigned int sets[4] = {TEAMS_MAJORS, TEAMS_AAA, TEAMS_AA, TEAMS_A};
    int extraYears[4] = {0, 6, 10, 14};
    if (mNumPlayers < kMaxPlayers)
        TakeFrom(mFreeAgents, 5);
    for (; i < 4; ++i) {
        ListTeams(&teams, sets[i]);
        for (unsigned int j = 0; j < teams.GetCount(); ++j) {
            ListTeamPlayers(&players, teams[j]);
            TakeFrom(&players, extraYears[i]);
        }
    }
    int isOldOnly = 0;
    if (mNumPlayers >= kMaxPlayers)
        isOldOnly = 1;
    for (unsigned int row = 1; row < mNumRows; ++row) {
        if (mIsTaken[row] || mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row))
            continue;
        int isPitcher = 0;
        int position = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_PRIMARY_POSITION, row);
        if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
            isPitcher = 1;
        if (isPitcher && mNumPitchers > kMaxPitchers)
            isOldOnly = 1;
        if (IsLeaving(row, 5, isOldOnly)) {
            unsigned int player = mManager->FindAuxiliaryKeyByFirstValue(row);
            mPlayers->Append(player);
            mIsTaken[row] = 1;
            if (isPitcher)
                ++mNumPitchers;
            else
                ++mNumHitters;
            mNumPlayers = mNumHitters + mNumPitchers;
            mManager->EraseTreeNode(player);
            if (mNumPlayers >= kMaxPlayers)
                break;
        }
    }
    SortByOverall(mFreeAgents, 0);
    cPlayerList<3250> worst;
    unsigned int half = mFreeAgents->GetCount() / 2;
    for (i = 0; i < half; ++i)
        worst.Append((*mFreeAgents)[i]);
    TakeFrom(&worst, 24);
}

// Reads the odds of leaving from retire.csv: a line for each age, a column for each number of stars.
void cDraftPool::LoadOdds()
{
    unsigned int stars = 0;
    int length = 0;
    unsigned int row = 0;
    char* text = (char*)LoadResource("retire.csv", 0x100, 6, &length);
    char* end = text + length;
    char* cursor = text;
    while (*cursor != '\n' && cursor < end)
        ++cursor;
    ++cursor;
    while ((*cursor < '0' || *cursor > '9') && cursor < end)
        ++cursor;
    while (cursor < end) {
        for (stars = 0; stars < 5; ++stars) {
            while (*cursor != ',')
                ++cursor;
            ++cursor;
            float odds = atoi(cursor) * 0.01f;
            mOdds[row][stars] = odds;
        }
        ++row;
        while (*cursor != '\n' && cursor < end)
            ++cursor;
        while ((*cursor < '0' || *cursor > '9') && cursor < end)
            ++cursor;
    }
    ReleaseResourceArchiveBuffer(text, 7);
}

// Works out every player's overall, and the best and the worst one of each age and position.
void cDraftPool::RankPlayers()
{
    unsigned int row;
    for (row = 0; row < kNumAges; ++row) {
        for (unsigned int position = 0; position < NUM_RATED_POSITIONS; ++position) {
            mBest[row][position] = 0.0f;
            mWorst[row][position] = 1.0f;
        }
    }
    for (row = 1; row < mNumRows; ++row) {
        unsigned int days = mDay - mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_BIRTHDAY, row);
        unsigned int age = days / 365 - kFirstAge;
        mOveralls[row] = GetPlayerOverall(mManager->FindAuxiliaryKeyByFirstValue(row), 0);
        if (age < kNumAges) {
            int position = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_PRIMARY_POSITION, row);
            if (mOveralls[row] < mWorst[age][position])
                mWorst[age][position] = mOveralls[row];
            if (mOveralls[row] > mBest[age][position])
                mBest[age][position] = mOveralls[row];
        }
    }
}

// Goes through a list and takes those who leave. The extra years make them older than they are.
void cDraftPool::TakeFrom(const cPickList<int>* players, int extraYears)
{
    for (unsigned int i = 0; i < players->GetCount(); ++i) {
        unsigned int player = (*players)[i];
        int row = mManager->GetPlayerRow(player);
        int isHidden = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_HIDDEN, row);
        if (mIsTaken[row] || isHidden)
            continue;
        int position = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_PRIMARY_POSITION, row);
        int isPitcher = position == POSITION_PITCHER || position == POSITION_RELIEVER;
        int isOldOnly = isPitcher && mNumPitchers > kMaxPitchers;
        if (IsLeaving(row, extraYears, isOldOnly)) {
            mPlayers->Append(player);
            mIsTaken[row] = 1;
            if (isPitcher)
                ++mNumPitchers;
            else
                ++mNumHitters;
            mManager->EraseTreeNode(player);
            mNumPlayers = mNumPitchers + mNumHitters;
        }
    }
}

// Whether a player leaves. When only the old ones do, he has to be over 40, with a chance of a fifth for
// each year more. Otherwise nobody goes below 24 and everybody from 45. In between the odds are those for
// his age and stars, or one in two with a long injury, and the better he is among those of his age and
// position the lower they get.
int cDraftPool::IsLeaving(int row, int extraYears, int isOldOnly)
{
    int age = (unsigned int)(mDay - mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_BIRTHDAY, row)) / 365;
    if (isOldOnly) {
        if (age < 40)
            return 0;
        float odds = (age - 40) * 0.2f;
        float roll = GetRandomFraction();
        return roll < odds;
    }
    int years = age + extraYears;
    if (years < kFirstAge)
        return 0;
    if (years >= kLastAge)
        return 1;
    int injury = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_INJURYTYPE, row);
    int duration = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_INJURYDURATION, row);
    int isInjured = injury && duration > 100;
    int place = years - kFirstAge;
    int stars = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_STARPOWER, row);
    float odds = 0.0f;
    int position = mManager->ReadAuxiliaryIntByRow(PLAYERATTRIB_PRIMARY_POSITION, row);
    place = Min(place, kNumAges - 1);
    if (isInjured)
        odds = 0.5f;
    else if (years >= kFirstAge)
        odds = mOdds[place][stars];
    else
        odds = 0.0f;
    float roll = GetRandomFraction();
    float worst = mWorst[place][position];
    float best = mBest[place][position];
    float range = best - worst;
    float share = range > 0.0f ? (mOveralls[row] - worst) / range : 1.0f;
    odds *= 1.0f - share;
    return roll < odds;
}

// Whether a player is hurt or suspended.
static inline bool IsInjured(const cDatabaseTableManager* manager, unsigned int player)
{
    return manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player) != 0;
}

// Whether every position of a team's four lineups has somebody. The two lineups without the designated hitter
// don't need one.
static int HasFullLineups(unsigned int team)
{
    const int lineups[NUM_TEAM_LINEUPS] = { LINEUP_DH_VS_RIGHT, LINEUP_VS_RIGHT, LINEUP_DH_VS_LEFT, LINEUP_VS_LEFT };
    for (int i = 0; i < NUM_TEAM_LINEUPS; ++i) {
        for (PlayerPosition position = POSITION_PITCHER; position <= POSITION_DESIGNATED_HITTER; ++position) {
            if (lbl_8061930C->GetFielderIndex(team, lineups[i], position) == NO_ROSTER_INDEX
                && (position != POSITION_DESIGNATED_HITTER || lineups[i] == LINEUP_DH_VS_LEFT
                    || lineups[i] == LINEUP_DH_VS_RIGHT))
                return 0;
        }
    }
    return 1;
}

// The place in a list of the first healthy reliever, or else of the first healthy starting pitcher, or -1.
static int FindHealthyReliever(cDatabaseTableManager* manager, const cPickList<int>* players)
{
    int count = players->GetCount();
    for (int i = 0; i < count; ++i) {
        unsigned int player = (*players)[i];
        int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        bool isInjured = IsInjured(manager, player);
        if (position == POSITION_RELIEVER && !isInjured)
            return i;
    }
    for (int i = 0; i < count; ++i) {
        unsigned int player = (*players)[i];
        int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        bool isInjured = IsInjured(manager, player);
        if (position == POSITION_PITCHER && !isInjured)
            return i;
    }
    return -1;
}

// Orders pitchers by one of the ratings that only pitchers have.
static inline void SortByPitcherRating(cPickList<int>& players, int field, int isDescending)
{
    unsigned int count = players.GetCount();
    if (count == 0)
        return;
    float value = 0.0f;
    float nextValue = 0.0f;
    ValueComparison compare = isDescending ? IsLess : IsGreater;
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            int player = players[j];
            int next = players[j + 1];
            value = manager->ReadExtendedIntByKey(field, player);
            nextValue = manager->ReadExtendedIntByKey(field, next);
            if (compare(value, nextValue)) {
                players.Set(j, next);
                players.Set(j + 1, player);
            }
        }
    }
}

// Gives the pitchers of a team who don't start a job in the bullpen. The best reliever closes and the next one sets
// up. Of the others, the one with the most stamina is a long reliever and the one with the least a middle reliever,
// in turn, until there are three and four of them. Nobody who is hurt gets a job.
static void SetBullpen(cDatabaseTableManager* manager, unsigned int team, const unsigned int* relievers,
                       int numRelievers, const unsigned int* bench, int numBench)
{
    cPlayerList<40> pitchers;
    int i;
    for (i = 0; i < numRelievers; ++i) {
        if (relievers[i])
            pitchers.Append(relievers[i]);
    }
    for (i = 0; i < numBench; ++i) {
        if (bench[i] && manager->IsPitcher(bench[i]))
            pitchers.Append(bench[i]);
    }
    SortByOverall(&pitchers, 1);
    int index = FindHealthyReliever(manager, &pitchers);
    if (index != -1) {
        manager->SetCloser(team, 0, pitchers[index]);
        pitchers.Remove(index);
    }
    index = FindHealthyReliever(manager, &pitchers);
    if (index != -1) {
        manager->SetSetupMan(team, 0, pitchers[index]);
        pitchers.Remove(index);
    }
    SortByPitcherRating(pitchers, PITCHATTRIB_STAMINA, 1);
    bool isLong = true;
    int numLong = 0;
    int numMiddle = 0;
    while (pitchers.GetCount()) {
        index = 0;
        if (isLong && numLong < NUM_LONG_RELIEVERS) {
            unsigned int player = pitchers[index];
            if (!IsInjured(manager, player)) {
                manager->SetLongReliever(team, numLong, player);
                ++numLong;
            }
        } else if (numMiddle < NUM_MIDDLE_RELIEVERS) {
            index = pitchers.GetCount() - 1;
            if (!IsInjured(manager, pitchers[index])) {
                manager->SetMiddleReliever(team, numMiddle, pitchers[index]);
                ++numMiddle;
            }
        }
        pitchers.Remove(index);
        isLong = !isLong;
    }
}

// What the batting order goes by. The ratings against right-handed pitchers count twice.
struct cBatterRating {
    float mPower;   // 0x0
    float mContact; // 0x4
    float mSpeed;   // 0x8
    int mPosition;  // 0xC
};

// Fills a rating in for a batter, who stands at that position.
static void RateBatter(cDatabaseTableManager* manager, unsigned int player, unsigned int, int position,
                       cBatterRating* rating)
{
    rating->mPower = manager->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_POWER, player, SPLIT_RIGHT) * 2.0f
        + manager->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_POWER, player, SPLIT_LEFT);
    rating->mContact = manager->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_CONTACT, player, SPLIT_RIGHT) * 2.0f
        + manager->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_CONTACT, player, SPLIT_LEFT);
    rating->mSpeed = manager->GetAuxiliaryNormalizedFieldByKey(PLAYERATTRIB_SPEED, player);
    rating->mPosition = position;
}

// Chooses the designated hitter of the two lineups that have one from the players on the bench. For the user it is
// the first in the ranking for the position who is there. Otherwise it is somebody whose second position it is, or
// else the best by power and contact.
static void SetDesignatedHitters(cDatabaseTableManager* manager, unsigned int team, const unsigned int* bench,
                                 int numBench, int isUser)
{
    unsigned int ranked = 0;
    if (isUser) {
        unsigned int organization = manager->GetOrganization(team);
        for (int rank = 0; rank < NUM_POSITION_RANKS; ++rank) {
            unsigned int player = manager->ReadPayloadRowWord(organization, POSITION_DESIGNATED_HITTER, rank);
            if (player) {
                for (int i = 0; i < numBench; ++i) {
                    if (bench[i] == player) {
                        ranked = player;
                        break;
                    }
                }
                if (ranked)
                    break;
            }
        }
    }
    for (int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup) {
        unsigned int hitter = ranked;
        if (lineup == LINEUP_VS_RIGHT || lineup == LINEUP_VS_LEFT)
            continue;
        int i;
        if (!hitter) {
            for (i = 0; i < numBench; ++i) {
                if (bench[i]
                    && manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, bench[i])
                        == POSITION_DESIGNATED_HITTER) {
                    hitter = bench[i];
                    break;
                }
            }
            if (!hitter) {
                float best = 0.0f;
                for (i = 0; i < numBench; ++i) {
                    if (bench[i]) {
                        cBatterRating rating;
                        RateBatter(manager, bench[i], lineup, POSITION_DESIGNATED_HITTER, &rating);
                        float value = rating.mPower + rating.mContact;
                        if (value > best || !hitter) {
                            best = value;
                            hitter = bench[i];
                        }
                    }
                }
            }
        }
        manager->SetFielder(team, lineup, POSITION_DESIGNATED_HITTER, hitter);
    }
}

// Makes the four batting orders of a team. The best batter by power and contact bats third, then the one with the
// most power fourth, then the best two by contact and speed first and second. The others follow by power. A pitcher
// comes last.
static void SetBattingOrders(cDatabaseTableManager* manager, unsigned int team)
{
    for (unsigned int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup) {
        cBatterRating batters[NUM_LINEUP_SPOTS];
        cBatterRating rating;
        unsigned int i;
        for (i = 0; i < NUM_LINEUP_SPOTS; ++i) {
            int position = i;
            if (position == POSITION_PITCHER && (lineup == LINEUP_DH_VS_RIGHT || lineup == LINEUP_DH_VS_LEFT))
                position = POSITION_DESIGNATED_HITTER;
            unsigned int player = manager->GetFielder(team, lineup, position);
            RateBatter(manager, player, lineup, position, &batters[i]);
        }
        unsigned int best = 0;
        for (i = 0; i < NUM_LINEUP_SPOTS; ++i) {
            if (batters[i].mPosition != POSITION_PITCHER) {
                float value = batters[i].mPower + batters[i].mContact;
                float bestValue = batters[best].mPower + batters[best].mContact;
                if (batters[best].mPosition == POSITION_PITCHER || value > bestValue)
                    best = i;
            }
        }
        rating = batters[2];
        batters[2] = batters[best];
        batters[best] = rating;
        best = 0;
        for (i = 0; i < NUM_LINEUP_SPOTS; ++i) {
            if (batters[i].mPosition != POSITION_PITCHER && i != 2) {
                float value = batters[i].mPower;
                float bestValue = batters[best].mPower;
                if (batters[best].mPosition == POSITION_PITCHER || value > bestValue)
                    best = i;
            }
        }
        rating = batters[3];
        batters[3] = batters[best];
        batters[best] = rating;
        best = 0;
        for (i = 0; i < NUM_LINEUP_SPOTS; ++i) {
            if (batters[i].mPosition != POSITION_PITCHER && (i != 2 && i != 3)) {
                float value = batters[i].mContact + batters[i].mSpeed;
                float bestValue = batters[best].mContact + batters[best].mSpeed;
                if (batters[best].mPosition == POSITION_PITCHER || value > bestValue)
                    best = i;
            }
        }
        rating = batters[0];
        batters[0] = batters[best];
        batters[best] = rating;
        best = 1;
        for (i = 0; i < NUM_LINEUP_SPOTS; ++i) {
            if (batters[i].mPosition != POSITION_PITCHER && (i != 2 && i != 3) && i != 0) {
                float value = batters[i].mContact + batters[i].mSpeed;
                float bestValue = batters[best].mContact + batters[best].mSpeed;
                if (batters[best].mPosition == POSITION_PITCHER || value > bestValue)
                    best = i;
            }
        }
        rating = batters[1];
        batters[1] = batters[best];
        batters[best] = rating;
        for (i = 4; i < NUM_LINEUP_SPOTS; ++i) {
            for (unsigned int j = i + 1; j < NUM_LINEUP_SPOTS; ++j) {
                if ((batters[i].mPower < batters[j].mPower && batters[j].mPosition != POSITION_PITCHER)
                    || batters[i].mPosition == POSITION_PITCHER) {
                    rating = batters[i];
                    batters[i] = batters[j];
                    batters[j] = rating;
                }
            }
        }
        for (i = 0; i < NUM_LINEUP_SPOTS; ++i)
            manager->SetBatterPosition(team, lineup, i, batters[i].mPosition);
    }
}

// The next four say who will do for the places on the bench that are filled first. This one is for the catcher.
static int IsCatcher(int position)
{
    return position == POSITION_CATCHER;
}

// For the infielder. A utility player will do too.
static int IsInfielder(int position)
{
    switch (position) {
    case POSITION_FIRST_BASE:
    case POSITION_SECOND_BASE:
    case POSITION_THIRD_BASE:
    case POSITION_SHORTSTOP:
    case POSITION_INFIELD:
    case POSITION_UTILITY:
        return 1;
    }
    return 0;
}

// For the outfielder. A utility player will do too.
static int IsOutfielder(int position)
{
    switch (position) {
    case POSITION_LEFT_FIELD:
    case POSITION_CENTER_FIELD:
    case POSITION_RIGHT_FIELD:
    case POSITION_OUTFIELD:
    case POSITION_UTILITY:
        return 1;
    }
    return 0;
}

// For the reliever.
static int IsReliever(int position)
{
    return position == POSITION_RELIEVER;
}

// Whether a position is another one or one of those that it covers: the infield, the outfield or, for a utility
// player, both. The catcher belongs to none of them.
static int IsInGroup(int position, int group)
{
    switch (group) {
    case POSITION_PITCHER:
    case POSITION_CATCHER:
    case POSITION_FIRST_BASE:
    case POSITION_SECOND_BASE:
    case POSITION_THIRD_BASE:
    case POSITION_SHORTSTOP:
    case POSITION_LEFT_FIELD:
    case POSITION_CENTER_FIELD:
    case POSITION_RIGHT_FIELD:
    case POSITION_DESIGNATED_HITTER:
    case POSITION_RELIEVER:
        return position == group;
    case POSITION_OUTFIELD:
        return position == POSITION_OUTFIELD || position == POSITION_LEFT_FIELD || position == POSITION_CENTER_FIELD
            || position == POSITION_RIGHT_FIELD;
    case POSITION_INFIELD:
        return position == POSITION_INFIELD || position == POSITION_FIRST_BASE || position == POSITION_SECOND_BASE
            || position == POSITION_THIRD_BASE || position == POSITION_SHORTSTOP;
    case POSITION_UTILITY:
        return IsInGroup(position, POSITION_INFIELD) || IsInGroup(position, POSITION_OUTFIELD);
    }
    return 0;
}

// The positions that a team has to fill, from the pitchers to right field.
enum { NUM_FILLED_POSITIONS = 9 };
static int sFilledPositions[NUM_FILLED_POSITIONS] = {
    POSITION_PITCHER, POSITION_CATCHER, POSITION_FIRST_BASE, POSITION_SECOND_BASE, POSITION_THIRD_BASE,
    POSITION_SHORTSTOP, POSITION_LEFT_FIELD, POSITION_CENTER_FIELD, POSITION_RIGHT_FIELD
};

// Moves the players that are missing from the free agents to the list. For each position it takes the first healthy
// ones whose first position it is. EA's mistake: the pass for the second positions goes on where the first one stopped,
// at the end of the free agents, so it takes nobody. Then it takes any hitters and any pitchers, hurt or not, as many
// as are still missing. To the hitters it adds the number that the list was short of 25 at the start, or of fewer when
// some places stay open.
static void AddFreeAgents(cDatabaseTableManager* manager, cPickList<int>* players, int* missing,
                          cPickList<int>* freeAgents, int openPlaces)
{
    int morePitchers = 0;
    int places = MAX_ROSTER_PLAYERS - openPlaces;
    int moreHitters = places - players->GetCount();
    if (moreHitters < 0)
        moreHitters = 0;
    const int fields[2] = { PLAYERATTRIB_PRIMARY_POSITION, PLAYERATTRIB_SECONDARY_POSITION };
    for (int i = 0; i < NUM_FILLED_POSITIONS; ++i) {
        int count = freeAgents->GetCount();
        int j = 0;
        for (int k = 0; k < 2; ++k) {
            while (missing[i] > 0 && j < count) {
                unsigned int player = (*freeAgents)[j];
                int position = manager->ReadAuxiliaryIntByKey(fields[k], player);
                if (!IsInjured(manager, player) && IsInGroup(position, sFilledPositions[i])) {
                    players->Append(player);
                    freeAgents->Remove(j);
                    --count;
                    --missing[i];
                } else {
                    ++j;
                }
            }
        }
        if (j == count && missing[i] > 0) {
            if (i == POSITION_PITCHER)
                morePitchers += missing[i];
            else
                moreHitters += missing[i];
        }
    }
    int count = freeAgents->GetCount();
    int i = 0;
    while (moreHitters > 0 && i < count) {
        unsigned int player = (*freeAgents)[i];
        if (!manager->IsPitcher(player)) {
            players->Append(player);
            freeAgents->Remove(i);
            --count;
            --moreHitters;
        } else {
            ++i;
        }
    }
    count = freeAgents->GetCount();
    i = 0;
    while (morePitchers > 0 && i < count) {
        unsigned int player = (*freeAgents)[i];
        if (manager->IsPitcher(player)) {
            players->Append(player);
            freeAgents->Remove(i);
            --count;
            --morePitchers;
        } else {
            ++i;
        }
    }
}

// Outside the offseason it always does so. In the offseason it does so for a fantasy draft and in the two stages that
// sign the free agents and fill the rosters.
void SignTeamPlayers(cDatabaseTableManager* manager, unsigned int team)
{
    if (cSeason::Get()->IsOffseason() && !cSeason::Get()->IsFantasyDraft()) {
        int stage = cSeason::Get()->GetOffseasonStage();
        if (stage != OFFSEASON_FREE_AGENTS && stage != OFFSEASON_ROSTERS)
            return;
    }
    cPickListOf<int, 250> players;
    ListTeamPlayers(&players, team);
    unsigned int count = players.GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        unsigned int player = players[i];
        if (!manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player)) {
            cContract contract;
            int role;
            cSeason::Get()->GetPlayerDemands()->Ask(team, player, &contract.mSalary, &contract.mYears, &role, 1, 0);
            contract.mRole = role;
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player, manager->GetSalarySteps(contract.mSalary));
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player, contract.mYears);
            manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, player, contract.mRole);
            manager->SetContractAdjustments(player, &contract, &contract, &contract);
        }
    }
}

// Ends the contracts of the players that no team took.
static void EndContracts(cDatabaseTableManager* manager, const cPickList<int>* players)
{
    unsigned int count = players->GetCount();
    for (unsigned int i = 0; i < count; ++i)
        manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, (*players)[i], 0);
}

// How many pitchers and catchers a team needs. One is enough for the other positions.
enum { NUM_TEAM_PITCHERS = 10, NUM_TEAM_CATCHERS = 2 };

// Counts the players that a number of teams lack: ten pitchers, two catchers and one player for each other position
// apiece, less the healthy players of the list by their own positions. Returns how many there are in all.
static int CountMissingPlayers(cDatabaseTableManager* manager, const cPickList<int>* players, int numTeams,
                               int* missing)
{
    missing[POSITION_PITCHER] = numTeams * NUM_TEAM_PITCHERS;
    missing[POSITION_CATCHER] = numTeams * NUM_TEAM_CATCHERS;
    missing[POSITION_FIRST_BASE] = numTeams;
    missing[POSITION_SECOND_BASE] = numTeams;
    missing[POSITION_THIRD_BASE] = numTeams;
    missing[POSITION_SHORTSTOP] = numTeams;
    missing[POSITION_LEFT_FIELD] = numTeams;
    missing[POSITION_CENTER_FIELD] = numTeams;
    missing[POSITION_RIGHT_FIELD] = numTeams;
    int counts[NUM_RATED_POSITIONS];
    memset(counts, 0, sizeof(counts));
    int i;
    int count = players->GetCount();
    for (i = 0; i < count; ++i) {
        unsigned int player = (*players)[i];
        bool isInjured = IsInjured(manager, player);
        if (player && !isInjured)
            ++counts[manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player)];
    }
    int sum = 0;
    for (i = 0; i < NUM_FILLED_POSITIONS; ++i) {
        missing[i] -= counts[sFilledPositions[i]];
        if (i == POSITION_PITCHER)
            missing[i] -= counts[POSITION_RELIEVER];
        if (missing[i] <= 0)
            missing[i] = 0;
        sum += missing[i];
    }
    return sum;
}

// Closes the gaps that the players leave who were taken out of a list.
static void RemoveGaps(cPickList<int>* players)
{
    int index;
    while ((index = players->Find(0)) != -1)
        players->Remove(index);
}

// The players that are picked for a team, in this order.
enum { NUM_PICKED_FIELDERS = 8, NUM_PICKED_RELIEVERS = 5, NUM_PICKED_RESERVES = 7 };

// Puts the players that were picked in a team: the fielders in all four lineups, the starters in the rotation, and
// the relievers and the bench in the bullpen and at designated hitter.
static void PlacePicks(cDatabaseTableManager* manager, cPickList<int>* picks, unsigned int team, int isUser)
{
    int i;
    int lineup;
    picks->First();
    for (i = 0; i < NUM_PICKED_FIELDERS; ++i) {
        unsigned int player = picks->Get();
        manager->AddTeamPlayer(team, player);
        for (lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup)
            manager->SetFielder(team, lineup, i + 1, player);
        picks->Step();
    }
    unsigned int ace = picks->Get();
    for (i = 0; i < NUM_ROTATION_PLACES; ++i) {
        unsigned int player = picks->Get();
        manager->AddTeamPlayer(team, player);
        manager->SetStarter(team, player, i);
        picks->Step();
    }
    unsigned int relievers[NUM_PICKED_RELIEVERS];
    for (i = 0; i < NUM_PICKED_RELIEVERS; ++i) {
        relievers[i] = picks->Get();
        if (relievers[i])
            manager->AddTeamPlayer(team, relievers[i]);
        picks->Step();
    }
    cPlayerList<40> reserves;
    for (i = 0; i < NUM_PICKED_RESERVES; ++i) {
        unsigned int player = picks->Get();
        if (player) {
            reserves.Append(player);
            manager->AddTeamPlayer(team, player);
        }
        picks->Step();
    }
    int count = reserves.GetCount();
    if (count > 0)
        SortByOverall(&reserves, 1);
    unsigned int bench[NUM_PICKED_RESERVES];
    for (i = 0; i < count; ++i)
        bench[i] = reserves[i];
    for (; i < NUM_PICKED_RESERVES; ++i)
        bench[i] = 0;
    SetBullpen(manager, team, relievers, NUM_PICKED_RELIEVERS, bench, NUM_PICKED_RESERVES);
    SetDesignatedHitters(manager, team, bench, NUM_PICKED_RESERVES, isUser);
    SetBattingOrders(manager, team);
    for (lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup)
        manager->SetFielder(team, lineup, POSITION_PITCHER, ace);
}

// What a player is picked for.
enum { PICK_NONE, PICK_STARTER, PICK_RELIEVER, PICK_FIELDER, PICK_DESIGNATED_HITTER };

// The places on the bench: the first four are for a catcher, an infielder, an outfielder and a reliever, and the next
// one is for the designated hitter.
enum { NUM_TESTED_RESERVES = 4, RESERVE_DESIGNATED_HITTER = 4 };

// Whether somebody of a position will do for one of the first four.
typedef int (*PositionTest)(int position);

// Picks 25 players for a team, the best first, from a list that is ordered by overall, and takes them out of it.
// Places that nobody can fill get 0. depths, for the user's clubs, says how far each position's ranking has been used,
// from one club to the next.
static void PickPlayers(cDatabaseTableManager* manager, cPickList<int>* players, unsigned int team, int openPlaces,
                        int* depths, cPickList<int>* picks)
{
    int count = players->GetCount();
    int i;
    int j;
    int k;
    unsigned int fielders[NUM_PICKED_FIELDERS];
    for (i = 0; i < NUM_PICKED_FIELDERS; ++i)
        fielders[i] = 0;
    unsigned int designatedHitter = 0;
    unsigned int starters[NUM_ROTATION_PLACES];
    for (i = 0; i < NUM_ROTATION_PLACES; ++i)
        starters[i] = 0;
    unsigned int relievers[NUM_PICKED_RELIEVERS];
    for (i = 0; i < NUM_PICKED_RELIEVERS; ++i)
        relievers[i] = 0;
    int numFielders = 0;
    int numStarters = 0;
    int numRelievers = 0;
    // The user's own rankings come first.
    if (depths) {
        unsigned int organization = manager->GetOrganization(team);
        for (PlayerPosition position = POSITION_CATCHER; position <= POSITION_DESIGNATED_HITTER; ++position) {
            while (depths[position] < NUM_POSITION_RANKS) {
                unsigned int player = manager->ReadPayloadRowWord(organization, position, depths[position]);
                ++depths[position];
                if (player) {
                    bool isInjured = IsInjured(manager, player);
                    int index = players->Find(player);
                    if (index != -1 && !isInjured) {
                        if (position != POSITION_DESIGNATED_HITTER) {
                            fielders[position - 1] = player;
                            ++numFielders;
                        } else {
                            designatedHitter = player;
                        }
                        players->Set(index, 0);
                        break;
                    }
                }
            }
        }
    }
    // Then everybody gets a job at his first position, or else at his second, while one is open. A second position of
    // designated hitter comes before the first. Only relievers and the designated hitter get a job when they are hurt.
    for (i = 0; i < count; ++i) {
        unsigned int player = (*players)[i];
        if (!player)
            continue;
        int positions[2] = { manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player),
                             manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player) };
        if (positions[1] == POSITION_DESIGNATED_HITTER) {
            int position = positions[0];
            positions[0] = positions[1];
            positions[1] = position;
        }
        int job = PICK_NONE;
        bool isInjured = IsInjured(manager, player);
        for (j = 0; j < 2 && job == PICK_NONE; ++j) {
            switch (positions[j]) {
            case POSITION_PITCHER:
                if (numStarters < NUM_ROTATION_PLACES && !isInjured) {
                    starters[numStarters] = player;
                    job = PICK_STARTER;
                }
                break;
            case POSITION_RELIEVER:
                if (numRelievers < NUM_PICKED_RELIEVERS) {
                    relievers[numRelievers] = player;
                    job = PICK_RELIEVER;
                }
                break;
            case POSITION_CATCHER:
            case POSITION_FIRST_BASE:
            case POSITION_SECOND_BASE:
            case POSITION_THIRD_BASE:
            case POSITION_SHORTSTOP:
            case POSITION_LEFT_FIELD:
            case POSITION_CENTER_FIELD:
            case POSITION_RIGHT_FIELD:
                if (numFielders < NUM_PICKED_FIELDERS && !isInjured && !fielders[positions[j] - 1]) {
                    fielders[positions[j] - 1] = player;
                    job = PICK_FIELDER;
                }
                break;
            case POSITION_OUTFIELD:
                if (numFielders < NUM_PICKED_FIELDERS && !isInjured) {
                    const int places[3] = { POSITION_RIGHT_FIELD - 1, POSITION_LEFT_FIELD - 1,
                                            POSITION_CENTER_FIELD - 1 };
                    for (k = 0; k < 3; ++k) {
                        if (!fielders[places[k]]) {
                            fielders[places[k]] = player;
                            job = PICK_FIELDER;
                            break;
                        }
                    }
                }
                break;
            case POSITION_INFIELD:
                if (numFielders < NUM_PICKED_FIELDERS && !isInjured) {
                    const int places[4] = { POSITION_SHORTSTOP - 1, POSITION_SECOND_BASE - 1, POSITION_THIRD_BASE - 1,
                                            POSITION_FIRST_BASE - 1 };
                    for (k = 0; k < 4; ++k) {
                        if (!fielders[places[k]]) {
                            fielders[places[k]] = player;
                            job = PICK_FIELDER;
                            break;
                        }
                    }
                }
                break;
            case POSITION_UTILITY:
                if (numFielders < NUM_PICKED_FIELDERS && !isInjured) {
                    const int places[7] = { POSITION_SHORTSTOP - 1,   POSITION_SECOND_BASE - 1, POSITION_THIRD_BASE - 1,
                                            POSITION_LEFT_FIELD - 1,  POSITION_RIGHT_FIELD - 1, POSITION_FIRST_BASE - 1,
                                            POSITION_CENTER_FIELD - 1 };
                    for (k = 0; k < 7; ++k) {
                        if (!fielders[places[k]]) {
                            fielders[places[k]] = player;
                            job = PICK_FIELDER;
                            break;
                        }
                    }
                }
                break;
            case POSITION_DESIGNATED_HITTER:
                if (!designatedHitter) {
                    designatedHitter = player;
                    players->Set(i, 0);
                    job = PICK_DESIGNATED_HITTER;
                }
                break;
            }
            if (job != PICK_NONE) {
                switch (job) {
                case PICK_STARTER:
                    ++numStarters;
                    break;
                case PICK_RELIEVER:
                    ++numRelievers;
                    break;
                case PICK_FIELDER:
                    ++numFielders;
                    break;
                }
                players->Set(i, 0);
            }
        }
        if (numFielders == NUM_PICKED_FIELDERS && numStarters == NUM_ROTATION_PLACES
            && numRelievers == NUM_PICKED_RELIEVERS)
            break;
    }
    // A position that is still open goes to the best healthy hitter who is left, whatever he plays.
    for (j = 0; j < NUM_PICKED_FIELDERS; ++j) {
        if (!fielders[j]) {
            for (i = 0; i < count; ++i) {
                unsigned int player = (*players)[i];
                if (!IsInjured(manager, player) && player && !manager->IsPitcher(player)) {
                    fielders[j] = player;
                    players->Set(i, 0);
                    break;
                }
            }
        }
    }
    // An open place in the rotation goes to the last reliever that was picked, and then to any healthy pitcher.
    for (j = 0; j < NUM_ROTATION_PLACES; ++j) {
        if (!starters[j]) {
            for (i = NUM_PICKED_RELIEVERS - 1; i >= 0; --i) {
                if (relievers[i]) {
                    starters[j] = relievers[i];
                    relievers[i] = 0;
                    break;
                }
            }
        }
    }
    for (j = 0; j < NUM_ROTATION_PLACES; ++j) {
        if (!starters[j]) {
            for (i = 0; i < count; ++i) {
                unsigned int player = (*players)[i];
                if (!IsInjured(manager, player) && player && manager->IsPitcher(player)) {
                    starters[j] = player;
                    players->Set(i, 0);
                    break;
                }
            }
        }
    }
    // The first four places on the bench: the user's rankings again, and then the best of the list, even when he is
    // hurt.
    int numInjured = 0;
    unsigned int reserves[NUM_PICKED_RESERVES];
    for (j = 0; j < NUM_PICKED_RESERVES; ++j)
        reserves[j] = 0;
    PositionTest tests[NUM_TESTED_RESERVES] = { IsCatcher, IsInfielder, IsOutfielder, IsReliever };
    if (depths) {
        unsigned int organization = manager->GetOrganization(team);
        for (int test = 0; test < NUM_TESTED_RESERVES; ++test) {
            for (int position = POSITION_CATCHER; position <= POSITION_DESIGNATED_HITTER; ++position) {
                if (tests[test] && tests[test](position)) {
                    for (;;) {
                        if (depths[position] >= NUM_POSITION_RANKS)
                            break;
                        unsigned int player = manager->ReadPayloadRowWord(organization, position, depths[position]);
                        ++depths[position];
                        if (player) {
                            bool isInjured = IsInjured(manager, player);
                            int index = players->Find(player);
                            if (index != -1 && !isInjured) {
                                reserves[test] = player;
                                players->Set(index, 0);
                                tests[test] = 0;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    for (j = 0; j < NUM_TESTED_RESERVES; ++j) {
        for (i = 0; i < count; ++i) {
            unsigned int player = (*players)[i];
            if (player) {
                const int positions[2] = { manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player),
                                           manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player) };
                for (k = 0; k < 2; ++k) {
                    if (tests[j] && tests[j](positions[k])) {
                        if (IsInjured(manager, player))
                            ++numInjured;
                        reserves[j] = player;
                        players->Set(i, 0);
                        i = count;
                        break;
                    }
                }
            }
        }
    }
    reserves[RESERVE_DESIGNATED_HITTER] = designatedHitter;
    // The rest of the bench. Each one who is hurt takes up one of the places that were to stay open, and at most half
    // of the three free places go to pitchers.
    int numOpen = openPlaces - numInjured;
    if (numOpen < 0)
        numOpen = 0;
    int numFree = NUM_PICKED_RESERVES - NUM_TESTED_RESERVES - numOpen;
    int numPitchers = 0;
    for (j = 0; j < NUM_PICKED_RESERVES - numOpen; ++j) {
        if (!reserves[j]) {
            for (i = 0; i < count; ++i) {
                unsigned int player = (*players)[i];
                if (player) {
                    bool isInjured = IsInjured(manager, player);
                    int isPitcher = manager->IsPitcher(player);
                    if (!isInjured && (numPitchers < numFree / 2 || !isPitcher)) {
                        reserves[j] = player;
                        if (isPitcher)
                            ++numPitchers;
                        players->Set(i, 0);
                        break;
                    }
                }
            }
        }
    }
    // The healthy ones come before the ones who are hurt.
    unsigned int bench[NUM_PICKED_RESERVES];
    i = 0;
    for (j = 0; j < NUM_PICKED_RESERVES; ++j) {
        bool isInjured = IsInjured(manager, reserves[j]);
        if (reserves[j] && !isInjured)
            bench[i++] = reserves[j];
    }
    for (j = 0; j < NUM_PICKED_RESERVES; ++j) {
        bool isInjured = IsInjured(manager, reserves[j]);
        if (reserves[j] && isInjured)
            bench[i++] = reserves[j];
    }
    for (; i < NUM_PICKED_RESERVES; ++i)
        bench[i] = 0;
    for (i = 0; i < NUM_PICKED_FIELDERS; ++i)
        picks->Append(fielders[i]);
    for (i = 0; i < NUM_ROTATION_PLACES; ++i)
        picks->Append(starters[i]);
    for (i = 0; i < NUM_PICKED_RELIEVERS; ++i)
        picks->Append(relievers[i]);
    for (i = 0; i < NUM_PICKED_RESERVES; ++i)
        picks->Append(bench[i]);
    RemoveGaps(players);
}

// Puts the starters of a team in the order they had before, as far as they are still in the rotation. The new ones
// go into the open places, beginning with the place of the pitcher who starts next, and that place keeps the turn.
static void RestoreRotation(cDatabaseTableManager* manager, unsigned int team, const unsigned int* starters,
                            unsigned int nextStarter)
{
    int i;
    int j;
    unsigned int newStarters[NUM_ROTATION_PLACES];
    for (i = 0; i < NUM_ROTATION_PLACES; ++i)
        newStarters[i] = manager->GetStarter(team, i);
    unsigned int rotation[NUM_ROTATION_PLACES];
    memcpy(rotation, starters, sizeof(rotation));
    for (i = 0; i < NUM_ROTATION_PLACES; ++i) {
        for (j = 0; j < NUM_ROTATION_PLACES; ++j) {
            if (rotation[i] == newStarters[j])
                break;
        }
        if (j == NUM_ROTATION_PLACES)
            rotation[i] = 0;
    }
    for (i = 0; i < NUM_ROTATION_PLACES; ++i) {
        if (rotation[i]) {
            for (j = 0; j < NUM_ROTATION_PLACES; ++j) {
                if (rotation[i] == newStarters[j])
                    newStarters[j] = 0;
            }
        }
    }
    int next;
    for (next = 0; next < NUM_ROTATION_PLACES; ++next) {
        if (starters[next] == nextStarter)
            break;
    }
    for (i = 0; i < NUM_ROTATION_PLACES; ++i) {
        int place = i + next;
        place %= NUM_ROTATION_PLACES;
        if (!rotation[place]) {
            for (j = 0; j < NUM_ROTATION_PLACES; ++j) {
                if (newStarters[j]) {
                    rotation[place] = newStarters[j];
                    newStarters[j] = 0;
                    break;
                }
            }
        }
    }
    for (i = 0; i < NUM_ROTATION_PLACES; ++i)
        manager->SetStarter(team, rotation[i], i);
    if (next >= 0 && next < NUM_ROTATION_PLACES)
        manager->SetNextStarter(team, rotation[next]);
}

// Fills a team with the best players for it, first from a list and then from the free agents, and takes them out of
// the list. The list has to do for numTeams teams, this one and those below it, and openPlaces of the 25 places
// stay open. The order of the rotation and the trade block are kept, as far as their players are still in the
// team.
static void FillTeam(cDatabaseTableManager* manager, unsigned int team, cPickList<int>* players, int numTeams,
                     int openPlaces, cPickList<int>* freeAgents, int* depths)
{
    unsigned int tradeBlock[3];
    int missing[9];
    unsigned int starters[NUM_ROTATION_PLACES];
    unsigned int i;
    unsigned int numBlocked = manager->CountTradeBlock(team);
    for (i = 0; i < numBlocked; ++i)
        tradeBlock[i] = manager->GetTradeBlockPlayer(team, i);
    memset(missing, 0, sizeof(missing));
    unsigned int numStarters = manager->CountStarters(team);
    for (i = 0; i < numStarters; ++i)
        starters[i] = manager->GetStarter(team, i);
    for (; i < NUM_ROTATION_PLACES; ++i)
        starters[i] = 0;
    unsigned int nextStarter = manager->GetNextStarter(team);
    manager->ClearRoster(team, 1);
    CountMissingPlayers(manager, players, numTeams, missing);
    AddFreeAgents(manager, players, missing, freeAgents, openPlaces);
    SortByOverall(players, 1);
    cPickListOf<int, 250> picks;
    PickPlayers(manager, players, team, openPlaces, depths, &picks);
    PlacePicks(manager, &picks, team, depths != 0);
    RestoreRotation(manager, team, starters, nextStarter);
    manager->ClearTradeBlock(team);
    for (i = 0; i < numBlocked; ++i) {
        unsigned int player = tradeBlock[i];
        if (manager->IsOnTeam(player, team))
            manager->AddToTradeBlock(team, player);
    }
}

// Lists the free agents of the whole league for it.
int FixRosters(unsigned int team)
{
    cPlayerList<3250> freeAgents;
    ListFreeAgents(&freeAgents, 0);
    return FixRosters(team, &freeAgents);
}

// All the players of those clubs go into one list, and each club in turn takes the best for it. The players who are
// left are free agents again. When the options have a budget and the organization is over it, its players get the
// lowest salary, the last club first, until the money is enough. The answer is always 0.
int FixRosters(unsigned int team, cPickList<int>* freeAgents)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int organization = manager->GetOrganization(team);
    manager->DropLostPlayers(organization);
    RemoveInjuredPlayers(freeAgents, 0);
    SortByOverall(freeAgents, 0);
    unsigned int teams[kTeamLevelCount] = {
        manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_AAA, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_A, organization)
    };
    const int openPlaces[kTeamLevelCount] = { 0, 1, 2, 2 };
    cPickListOf<int, 250> players;
    int first;
    int level;
    for (first = 0; first < kTeamLevelCount; ++first) {
        if (team == teams[first])
            break;
    }
    DisableInjuredPlayers(organization, first);
    for (level = first; level < kTeamLevelCount; ++level) {
        cPlayerList<120> teamPlayers;
        ListRosterPlayers(&teamPlayers, teams[level]);
        players.AppendList(teamPlayers);
    }
    unsigned int user = manager->CountLabelRows() ? manager->GetLabelRowWord(0) : 0;
    for (level = first; level < kTeamLevelCount; ++level)
        RemoveDisabledPlayers(&players, teams[level], 0);
    int userDepths[10];
    memset(userDepths, 0, sizeof(userDepths));
    int* depths = 0;
    if (organization == user && first == 0)
        depths = userDepths;
    if (depths)
        manager->DropLostPlayers(organization);
    for (level = first; level < kTeamLevelCount; ++level) {
        FillTeam(manager, teams[level], &players, kTeamLevelCount - level, openPlaces[level], freeAgents, depths);
        SignTeamPlayers(manager, teams[level]);
    }
    EndContracts(manager, &players);
    freeAgents->AppendList(players);
    if (manager->GetSavedGameOptions()->mUsesBudget == 1) {
        float moneyLeft = manager->GetMoneyLeft(organization);
        for (int level = kTeamLevelA; moneyLeft <= 0.0f && level >= 0; --level) {
            int count = manager->CountTeamPlayers(teams[level]);
            const float salary = level ? manager->GetSalaryBase() : 300000.0f;
            while (moneyLeft <= 0.0f && count > 0) {
                --count;
                unsigned int player = manager->GetTeamPlayer(teams[level], count);
                manager->WriteAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player, manager->GetSalarySteps(salary));
                moneyLeft = manager->GetMoneyLeft(organization);
            }
        }
    }
    if (cSeason::Get()->mKind == SEASON_OWNER && organization == user)
        manager->GetOwnerFinances()->UpdatePayroll();
    return 0;
}

// The clubs of the organization are filled again on paper, with the player among the others, and place is where the
// player comes out, or -1. A level has 25 places.
int WouldMakeRoster(unsigned int team, unsigned int player, int level, int* place)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int organization = manager->GetOrganization(team);
    unsigned int user = manager->CountLabelRows() ? manager->GetLabelRowWord(0) : 0;
    cPickListOf<int, 250> players;
    unsigned int teams[kTeamLevelCount] = {
        manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_AAA, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_A, organization)
    };
    int i;
    for (i = 0; i < kTeamLevelCount; ++i) {
        cPlayerList<120> teamPlayers;
        ListRosterPlayers(&teamPlayers, teams[i]);
        players.AppendList(teamPlayers);
    }
    players.Append(player);
    SortByOverall(&players, 1);
    int userDepths[10];
    int* depths = 0;
    memset(userDepths, 0, sizeof(userDepths));
    if (organization == user)
        depths = userDepths;
    if (depths)
        manager->DropLostPlayers(organization);
    cPickListOf<int, 250> picks;
    for (i = 0; i < kTeamLevelCount; ++i) {
        cPlayerList<120> teamPicks;
        PickPlayers(manager, &players, teams[i], 0, depths, &teamPicks);
        picks.AppendList(teamPicks);
    }
    *place = picks.Find(player);
    if (*place == -1)
        return 0;
    return *place < (level + 1) * MAX_ROSTER_PLAYERS;
}

// The team keeps its players, and nobody else comes in.
void RebuildTeam(unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerList<120> players;
    ListTeamPlayers(&players, team);
    unsigned int count = players.GetCount();
    for (unsigned int i = 0; i < count; ++i)
        manager->RemoveTeamPlayer(team, players[i]);
    cPlayerList<40> freeAgents;
    freeAgents.Clear();
    FillTeam(manager, team, &players, 1, 0, &freeAgents, 0);
}

static unsigned int FindByPosition(const cPickList<int>* players, int position);
static unsigned int FindBySecondPosition(const cPickList<int>* players, int position);
static unsigned int FindByGroup(const cPickList<int>* players, int position);
static unsigned int FindByNextPosition(const cPickList<int>* players, int position);
static unsigned int FindByAnyMeans(const cPickList<int>* players, int position);
static unsigned int TakeFirst(const cPickList<int>* players);

// Each round asks for less than the one before.
unsigned int FindReplacement(const cPickList<int>* players, int position, int round)
{
    switch (round) {
    case 0:
        return FindByPosition(players, position);
    case 1:
        return FindBySecondPosition(players, position);
    case 2:
        return FindByGroup(players, position);
    case 3:
        return FindByNextPosition(players, position);
    case 4:
        return FindByAnyMeans(players, position);
    case 5:
        return TakeFirst(players);
    }
    return 0;
}

// The first player whose own position it is.
static unsigned int FindByPosition(const cPickList<int>* players, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int wanted = GetFieldPosition(position);
    for (unsigned int i = 0; i < players->GetCount(); ++i) {
        unsigned int player = (*players)[i];
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) == wanted)
            return player;
    }
    return 0;
}

// The first player whose second position it is.
static unsigned int FindBySecondPosition(const cPickList<int>* players, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int wanted = GetFieldPosition(position);
    for (unsigned int i = 0; i < players->GetCount(); ++i) {
        unsigned int player = (*players)[i];
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player) == wanted)
            return player;
    }
    return 0;
}

// The first player whose second position is close: any infield position or a utility player for the catcher and the
// infield, one of the other two outfield positions for left and right field, and right field for center field.
static unsigned int FindByGroup(const cPickList<int>* players, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int wanted;
    int alsoWanted;
    if (position >= POSITION_CATCHER && position <= POSITION_SHORTSTOP) {
        wanted = POSITION_INFIELD;
        alsoWanted = POSITION_UTILITY;
    } else if (position == POSITION_LEFT_FIELD) {
        wanted = POSITION_RIGHT_FIELD;
        alsoWanted = POSITION_CENTER_FIELD;
    } else if (position == POSITION_CENTER_FIELD) {
        wanted = POSITION_RIGHT_FIELD;
        alsoWanted = POSITION_RIGHT_FIELD;
    } else if (position == POSITION_RIGHT_FIELD) {
        wanted = POSITION_LEFT_FIELD;
        alsoWanted = POSITION_CENTER_FIELD;
    } else {
        return 0;
    }
    for (unsigned int i = 0; i < players->GetCount(); ++i) {
        unsigned int player = (*players)[i];
        int second = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player);
        if (second == wanted || second == alsoWanted)
            return player;
    }
    return 0;
}

// The first player with a position next to it. In the outfield only the second position counts: a utility player for
// the corners, a left fielder for center field.
static unsigned int FindByNextPosition(const cPickList<int>* players, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (position >= POSITION_CATCHER && position <= POSITION_SHORTSTOP) {
        int wanted;
        int alsoWanted;
        switch (position) {
        case POSITION_CATCHER:
            wanted = POSITION_THIRD_BASE;
            alsoWanted = POSITION_THIRD_BASE;
            break;
        case POSITION_FIRST_BASE:
            wanted = POSITION_THIRD_BASE;
            alsoWanted = POSITION_THIRD_BASE;
            break;
        case POSITION_SECOND_BASE:
            wanted = POSITION_SHORTSTOP;
            alsoWanted = POSITION_THIRD_BASE;
            break;
        case POSITION_THIRD_BASE:
            wanted = POSITION_SECOND_BASE;
            alsoWanted = POSITION_SHORTSTOP;
            break;
        case POSITION_SHORTSTOP:
            wanted = POSITION_SECOND_BASE;
            alsoWanted = POSITION_THIRD_BASE;
            break;
        default:
            return 0;
        }
        for (unsigned int i = 0; i < players->GetCount(); ++i) {
            unsigned int player = (*players)[i];
            int first = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
            int second = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player);
            if (first == wanted || first == alsoWanted || second == wanted || second == alsoWanted)
                return player;
        }
    } else if (position >= POSITION_LEFT_FIELD && position <= POSITION_RIGHT_FIELD) {
        int wanted;
        switch (position) {
        case POSITION_LEFT_FIELD:
            wanted = POSITION_UTILITY;
            break;
        case POSITION_CENTER_FIELD:
            wanted = POSITION_LEFT_FIELD;
            break;
        case POSITION_RIGHT_FIELD:
            wanted = POSITION_UTILITY;
            break;
        default:
            return 0;
        }
        for (unsigned int i = 0; i < players->GetCount(); ++i) {
            unsigned int player = (*players)[i];
            if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player) == wanted)
                return player;
        }
        return 0;
    }
    return 0;
}

// The first player who will do: an outfielder at first base, one who throws right-handed in the rest of the infield
// and behind the plate, a utility player in center field, and anybody in the corners of the outfield.
static unsigned int FindByAnyMeans(const cPickList<int>* players, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (position == POSITION_FIRST_BASE) {
        for (unsigned int i = 0; i < players->GetCount(); ++i) {
            unsigned int player = (*players)[i];
            int first = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
            int second = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player);
            if (first == POSITION_LEFT_FIELD || first == POSITION_CENTER_FIELD || first == POSITION_RIGHT_FIELD
                || second == POSITION_LEFT_FIELD || second == POSITION_CENTER_FIELD || second == POSITION_RIGHT_FIELD)
                return player;
        }
    } else if (position == POSITION_SECOND_BASE || position == POSITION_SHORTSTOP || position == POSITION_THIRD_BASE
               || position == POSITION_CATCHER) {
        for (unsigned int i = 0; i < players->GetCount(); ++i) {
            unsigned int player = (*players)[i];
            if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_THROWS, player) == HAND_RIGHT)
                return player;
        }
    } else if (position == POSITION_LEFT_FIELD || position == POSITION_RIGHT_FIELD) {
        return (*players)[0];
    } else if (position == POSITION_CENTER_FIELD) {
        for (unsigned int i = 0; i < players->GetCount(); ++i) {
            unsigned int player = (*players)[i];
            if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player) == POSITION_UTILITY)
                return player;
        }
        return 0;
    }
    return 0;
}

// The first player, whatever he plays.
static unsigned int TakeFirst(const cPickList<int>* players)
{
    return (*players)[0];
}

// The same number, and the catcher's for anything that is not in the field.
int GetFieldPosition(int position)
{
    switch (position) {
    case POSITION_CATCHER:
        return POSITION_CATCHER;
    case POSITION_FIRST_BASE:
        return POSITION_FIRST_BASE;
    case POSITION_SECOND_BASE:
        return POSITION_SECOND_BASE;
    case POSITION_THIRD_BASE:
        return POSITION_THIRD_BASE;
    case POSITION_SHORTSTOP:
        return POSITION_SHORTSTOP;
    case POSITION_LEFT_FIELD:
        return POSITION_LEFT_FIELD;
    case POSITION_CENTER_FIELD:
        return POSITION_CENTER_FIELD;
    case POSITION_RIGHT_FIELD:
        return POSITION_RIGHT_FIELD;
    }
    return POSITION_CATCHER;
}

// The first player whose second position is designated hitter.
unsigned int FindDesignatedHitter(unsigned int, const cPickList<int>* players)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < players->GetCount(); ++i) {
        unsigned int player = (*players)[i];
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player) == POSITION_DESIGNATED_HITTER)
            return player;
    }
    return 0;
}

// By power and contact, where the ratings against right-handed pitchers count twice.
unsigned int FindBestHitter(unsigned int, const cPickList<int>* players)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int best = 0;
    int bestRating = 0;
    for (unsigned int i = 0; i < players->GetCount(); ++i) {
        unsigned int player = (*players)[i];
        int power = (manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_LEFT) * 2
                     + manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_RIGHT) * 4) / 6;
        int contact = (manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_LEFT) * 2
                       + manager->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_RIGHT) * 4) / 6;
        int rating = power + contact;
        if (!best || rating > bestRating) {
            best = player;
            bestRating = rating;
        }
    }
    return best;
}

// Signs the players that an organization picked in a place of the order, for what they ask of its major league
// club, and sends them to Double-A.
static void SignPicks(unsigned int organization, cPlayerDraft* draft, int turn)
{
    cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
    unsigned int count = draft->mRound;
    for (unsigned int round = 0; round < count; ++round) {
        unsigned int player = draft->GetPick(turn, round);
        if (!draft->IsPickSigned(turn, round)) {
            float salary = 0.0f;
            unsigned int years = 0;
            int role;
            demands->Ask(lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization), player, &salary, &years, &role,
                         1, 0);
            draft->Sign(player, salary, years, kTeamLevelAA);
        }
    }
}

// The next player takes the place of one who leaves, so the count only goes up when a player stays. A suspended
// player is left alone.
void DisableInjuredPlayers(unsigned int organization, int firstLevel)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (DatabaseTeamLevel level = (DatabaseTeamLevel)firstLevel; level <= kTeamLevelA; ++level) {
        unsigned int team = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        unsigned int i = 0;
        while (i < manager->CountTeamPlayers(team)) {
            unsigned int player = manager->GetTeamPlayer(team, i);
            int injury = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
            if (injury && injury != INJURY_SUSPENDED) {
                if (!DisablePlayer(team, player))
                    ++i;
            } else
                ++i;
        }
    }
}

// An injury of 15 to 39 days takes a player to the first list and a longer one to the second. Each has room for
// two. Whether he went.
int DisablePlayer(unsigned int team, unsigned int player)
{
    int isDisabled = 0;
    cDatabaseTableManager* manager = lbl_8061930C;
    int today = cSeason::Get()->GetCurrentDay();
    int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
    if (days >= 15) {
        if (days < 40) {
            if (manager->CountDisabledPlayers(team, DISABLED_LIST_15_DAYS) < 2) {
                isDisabled = 1;
                manager->RemoveTeamPlayer(team, player);
                manager->AddDisabledPlayer(team, DISABLED_LIST_15_DAYS, player, today);
            }
        } else {
            if (manager->CountDisabledPlayers(team, DISABLED_LIST_60_DAYS) < 2) {
                isDisabled = 1;
                manager->RemoveTeamPlayer(team, player);
                manager->AddDisabledPlayer(team, DISABLED_LIST_60_DAYS, player, today);
            }
        }
    }
    return isDisabled;
}

// Looks through a list again after each player who comes back.
void ActivatePlayers(unsigned int organization, int firstLevel)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (DatabaseTeamLevel level = (DatabaseTeamLevel)firstLevel; level <= kTeamLevelA; ++level) {
        unsigned int team = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        for (int list = 0; list < NUM_DISABLED_LISTS; ++list) {
            int hasActivated;
            do {
                hasActivated = 0;
                unsigned int count = manager->CountDisabledPlayers(team, list);
                unsigned int place = 0;
                if (place < count) {
                    do {
                        unsigned int player = manager->GetDisabledPlayer(team, list, place);
                        if (manager->GetDisabledDaysLeft(team, list, player, cSeason::Get()->GetCurrentDay()) <= 0) {
                            ActivatePlayer(team, list, place);
                            hasActivated = 1;
                            break;
                        }
                        ++place;
                    } while (place < count);
                }
            } while (hasActivated);
        }
    }
}

// The player goes to the first of the organization's clubs that has fewer than 25. When all are full, he takes the
// place of the worst player of his position who is worse than he is, or else of the worst pitcher or hitter.
void ActivatePlayer(unsigned int team, unsigned int list, unsigned int place)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int isPlaced = 0;
    unsigned int player = manager->GetDisabledPlayer(team, list, place);
    unsigned int organization = manager->GetOrganization(team);
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        unsigned int club = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        if (manager->CountTeamPlayers(club) < 25) {
            manager->RemoveDisabledPlayer(team, list, player);
            isPlaced = 1;
            manager->AddTeamPlayer(club, player);
            break;
        }
    }
    cPickListOf<int, 250> players;
    if (!isPlaced) {
        ListAllRosters(&players, organization);
        unsigned int worst = 0;
        SortByOverall(&players, 0);
        int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        float overall = GetPlayerOverall(player, 0);
        float lowest = 0.0f;
        for (unsigned int i = 0; i < players.GetCount(); ++i) {
            unsigned int other = players[i];
            if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, other) == position) {
                float otherOverall = GetPlayerOverall(other, 0);
                if (otherOverall < overall && (!worst || otherOverall < lowest)) {
                    lowest = otherOverall;
                    worst = other;
                }
            }
        }
        if (!worst) {
            int isPitcher = manager->IsPitcher(player);
            for (unsigned int i = 0; i < players.GetCount(); ++i) {
                unsigned int other = players[i];
                if (manager->IsPitcher(other) == isPitcher) {
                    worst = other;
                    break;
                }
            }
        }
        unsigned int club = manager->GetPlayerTeam(worst);
        manager->ReleasePlayer(worst, 0);
        manager->RemoveDisabledPlayer(team, list, player);
        manager->AddTeamPlayer(club, player);
    }
    int injury = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
    int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
    if (injury && days > 0)
        DisablePlayer(manager->GetPlayerTeam(player), player);
}

// Five places count for pitchers, three for an outfield position and one for any other. EA's mistakes: a player
// who is better than one place goes into that place and then into every later one he beats too, so the best player
// can fill them all, where the average of the best few was meant. And the places are never cleared, so each begins
// as whatever its memory held.
float GetPositionStrength(unsigned int team, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int storage[25];
    cPickListBase<int> players(storage, 25);
    unsigned int count = manager->CountTeamPlayers(team);
    unsigned int i;
    for (i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        int first = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        int second = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player);
        if (CanPlayPosition(position, first, second))
            players.Append(player);
    }
    unsigned int numPlayers = players.GetCount();
    unsigned int numCounted = 5;
    if (position != POSITION_PITCHER) {
        numCounted = 1;
        if (position >= POSITION_LEFT_FIELD && position <= POSITION_RIGHT_FIELD)
            numCounted = 3;
    }
    float best[5];
    for (i = 0; i < numPlayers; ++i) {
        float overall = GetPlayerOverall(players[i], 0);
        for (unsigned int j = 0; j < numCounted; ++j) {
            if (overall > best[j]) {
                for (unsigned int k = numCounted - 1; k > j; --k)
                    best[k] = best[k - 1];
                best[j] = overall;
            }
        }
    }
    float sum = 0.0f;
    for (i = 0; i < numCounted; ++i)
        sum += best[i];
    float average = sum / numCounted;
    return average;
}

// Compares the nine positions of the field.
int GetWeakestPosition(unsigned int team)
{
    float strength = 0.0f;
    float lowest = 100.0f;
    unsigned int position = 0;
    unsigned int weakest = 0;
    for (position = 0; position <= POSITION_RIGHT_FIELD; ++position) {
        strength = GetPositionStrength(team, position);
        if (lowest > strength) {
            lowest = strength;
            weakest = position;
        }
    }
    return weakest;
}

// Looks at the players of all four clubs.
int HasExpiredContract(unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPickListOf<int, 250> players;
    ListAllRosters(&players, organization);
    int count = players.GetCount();
    for (int i = 0; i < count; ++i) {
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, players.GetPicked()) == 0)
            return 1;
        players.Step();
    }
    return 0;
}

// Releases them.
void ReleaseExpiredPlayers(unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPickListOf<int, 250> players;
    ListAllRosters(&players, organization);
    int count = players.GetCount();
    for (int i = 0; i < count; ++i) {
        unsigned int player = players.GetPicked();
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player) == 0)
            manager->ReleasePlayer(player, 0);
        players.Step();
    }
}

static int MakeTeam(cDatabaseTableManager* manager, unsigned int team, cPickList<int>* players);

// Divides the players of an organization among its clubs, position by position. A club keeps as many players of each
// position as it had. Those of the major league club are drawn from all the levels, by odds that shift from the lower
// levels to the upper ones over the weeks; the others go down in order. The injured stay where they were. Tired
// pitchers stay out of the draw, but those with the least stamina left get back into it first while the count of the
// rested ones is too low. That count only has the levels with odds above 0, and every tired pitcher of any level takes
// one off.
int DividePlayers(unsigned int organization, int week, int withFreeAgents)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    float odds[kTeamLevelCount];
    unsigned int teams[kTeamLevelCount] = {
        manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_AAA, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization),
        manager->ReadPayloadIntByKey(ORG_TEAM_A, organization)
    };
    if (!withFreeAgents) {
        cPlayerList<3250> freeAgents;
        freeAgents.Clear();
        if (FixRosters(teams[kTeamLevelMajor], &freeAgents))
            return 0;
    } else {
        if (FixRosters(teams[kTeamLevelMajor]))
            return 0;
    }
    switch (week) {
    case 0:
        odds[kTeamLevelA] = 0.25f;
        odds[kTeamLevelAA] = 0.25f;
        odds[kTeamLevelAAA] = 0.25f;
        odds[kTeamLevelMajor] = 0.25f;
        break;
    case 1:
        odds[kTeamLevelA] = 0.15f;
        odds[kTeamLevelAA] = 0.2f;
        odds[kTeamLevelAAA] = 0.4f;
        odds[kTeamLevelMajor] = 0.25f;
        break;
    case 2:
        odds[kTeamLevelA] = 0.0f;
        odds[kTeamLevelAA] = 0.15f;
        odds[kTeamLevelAAA] = 0.35f;
        odds[kTeamLevelMajor] = 0.5f;
        break;
    case 3:
        odds[kTeamLevelA] = 0.0f;
        odds[kTeamLevelAA] = 0.0f;
        odds[kTeamLevelAAA] = 0.3f;
        odds[kTeamLevelMajor] = 0.7f;
        break;
    default:
        odds[kTeamLevelA] = 0.0f;
        odds[kTeamLevelAA] = 0.0f;
        odds[kTeamLevelAAA] = 0.0f;
        odds[kTeamLevelMajor] = 1.0f;
        break;
    }
    cPlayerList<120> players[kTeamLevelCount];
    cPlayerList<120> candidates[kTeamLevelCount];
    cPlayerList<120> injured[kTeamLevelCount];
    cPlayerList<120> tired;
    for (int position = POSITION_PITCHER; position <= POSITION_RELIEVER; ++position) {
        SYNCTASK_run(0);
        int numRested = 0;
        int counts[kTeamLevelCount];
        int level;
        int i;
        for (level = 0; level < kTeamLevelCount; ++level) {
            ListTeamPlayersAtPosition(&candidates[level], teams[level], position);
            RemoveDisabledPlayers(&candidates[level], teams[level], 0);
            RemoveInjuredPlayers(&candidates[level], &injured[level]);
            counts[level] = candidates[level].GetCount();
            if (odds[level] > 0.0f)
                numRested += counts[level];
            if (position == POSITION_PITCHER) {
                for (unsigned int i = 0; i < candidates[level].GetCount(); ++i) {
                    if (lbl_8061930C->ReadExtendedIntByKey(PITCHATTRIB_CURRENT_STAMINA_NL, candidates[level][i])
                        != lbl_8061930C->ReadExtendedIntByKey(PITCHATTRIB_STAMINA, candidates[level][i])) {
                        tired.Append(candidates[level][i]);
                        candidates[level].Remove(i);
                        --numRested;
                        --i;
                    }
                }
            }
        }
        if (position == POSITION_PITCHER && tired.GetCount()) {
            SortByPitcherRating(tired, PITCHATTRIB_CURRENT_STAMINA_NL, 0);
            while (numRested < counts[kTeamLevelMajor]) {
                candidates[kTeamLevelMajor].Append(tired[0]);
                tired.Remove(0);
                ++numRested;
            }
        }
        for (i = 0; i < counts[kTeamLevelMajor]; ++i) {
            float chances[kTeamLevelCount];
            float sum = 0.0f;
            for (level = 0; level < kTeamLevelCount; ++level) {
                if (candidates[level].GetCount()) {
                    sum += odds[level];
                    chances[level] = odds[level];
                } else {
                    chances[level] = 0.0f;
                }
            }
            float roll = (rand() % 10000) * sum * 0.0001f;
            float reached = 0.0f;
            for (level = 0; level < kTeamLevelCount; ++level) {
                reached += chances[level];
                if (roll < reached) {
                    unsigned int index = candidates[level].GetCount() ? rand() % candidates[level].GetCount() : 0;
                    players[kTeamLevelMajor].Append(candidates[level][index]);
                    candidates[level].Remove(index);
                    break;
                }
            }
        }
        int from = 0;
        if (position == POSITION_PITCHER && tired.GetCount()) {
            candidates[kTeamLevelMajor].AppendList(tired);
            tired.Clear();
        }
        for (level = kTeamLevelAAA; level < kTeamLevelCount; ++level) {
            for (i = 0; i < counts[level]; ++i) {
                for (; from < kTeamLevelCount; ++from) {
                    if (candidates[from].GetCount()) {
                        players[level].Append(candidates[from][0]);
                        candidates[from].Remove(0);
                        break;
                    }
                }
            }
        }
        for (level = 0; level < kTeamLevelCount; ++level) {
            if (injured[level].GetCount())
                players[level].AppendList(injured[level]);
            injured[level].Clear();
        }
    }
    for (int level = 0; level < kTeamLevelCount; ++level) {
        SYNCTASK_run(0);
        MakeTeam(manager, teams[level], &players[level]);
    }
    return 1;
}

// The most players that MakeTeam has room for on the bench and in the bullpen. It does not check for more.
enum { MAX_RESERVES = 12, MAX_RELIEVERS = 12 };

// Makes a team of the players in a list and takes them out of it. The player with the lowest overall at a position
// gets it, and the starters with the lowest overalls are the rotation. The others are the bench and the bullpen.
static int MakeTeam(cDatabaseTableManager* manager, unsigned int team, cPickList<int>* players)
{
    unsigned int fielders[NUM_PICKED_FIELDERS];
    int i;
    for (i = 0; i < NUM_PICKED_FIELDERS; ++i)
        fielders[i] = 0;
    cPlayerList<120> candidates;
    cPlayerList<120> starters;
    cPlayerList<120> reserves;
    manager->ClearRoster(team, 1);
    for (i = 0; i < NUM_PICKED_FIELDERS; ++i) {
        ListPlayersOfPosition(players, &candidates, i + 1);
        SortByOverall(&candidates, 0);
        if (candidates.GetCount()) {
            fielders[i] = candidates[0];
            candidates.Remove(0);
            reserves.AppendList(candidates);
        }
    }
    SortByOverall(&reserves, 0);
    for (i = 0; i < NUM_PICKED_FIELDERS; ++i) {
        if (!fielders[i]) {
            fielders[i] = reserves[0];
            reserves.Remove(0);
        }
        manager->AddTeamPlayer(team, fielders[i]);
        players->Remove(players->Find(fielders[i]));
        for (unsigned int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup)
            manager->SetFielder(team, lineup, i + 1, fielders[i]);
    }
    unsigned int j;
    for (j = 0; j < reserves.GetCount(); ++j) {
        manager->AddTeamPlayer(team, reserves[j]);
        players->Remove(players->Find(reserves[j]));
    }
    int numStarters = 0;
    ListPlayersOfPosition(players, &candidates, POSITION_PITCHER);
    SortByOverall(&candidates, 0);
    for (j = 0; j < candidates.GetCount(); ++j) {
        if (numStarters < NUM_ROTATION_PLACES) {
            unsigned int player = candidates[j];
            manager->AddTeamPlayer(team, player);
            manager->SetStarter(team, player, numStarters);
            players->Remove(players->Find(player));
            if (numStarters == 0) {
                for (unsigned int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup)
                    manager->SetFielder(team, lineup, POSITION_PITCHER, player);
            }
            ++numStarters;
        } else {
            break;
        }
    }
    ListPlayersOfPosition(players, &starters, POSITION_PITCHER);
    ListPlayersOfPosition(players, &candidates, POSITION_RELIEVER);
    if (starters.GetCount())
        candidates.AppendList(starters);
    SortByOverall(&candidates, 0);
    for (j = 0; j < candidates.GetCount(); ++j) {
        unsigned int player = candidates[j];
        manager->AddTeamPlayer(team, player);
        players->Remove(players->Find(player));
        if (numStarters < NUM_ROTATION_PLACES) {
            manager->SetStarter(team, player, numStarters);
            if (numStarters == 0) {
                for (unsigned int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup)
                    manager->SetFielder(team, lineup, POSITION_PITCHER, player);
            }
            ++numStarters;
            candidates.Remove(j);
            --j;
        }
    }
    unsigned int bench[MAX_RESERVES];
    unsigned int relievers[MAX_RELIEVERS];
    for (j = 0; j < reserves.GetCount(); ++j)
        bench[j] = reserves[j];
    for (j = 0; j < candidates.GetCount(); ++j)
        relievers[j] = candidates[j];
    SetBullpen(manager, team, relievers, candidates.GetCount(), bench, reserves.GetCount());
    SetDesignatedHitters(manager, team, bench, reserves.GetCount(), 0);
    SetBattingOrders(manager, team);
    return 1;
}

// Finds a club the free agent to go for: of those it can pay, the one whose place by overall is the
// rank, which counts from 0 for the best, or the last one. Returns whether he would earn his place in the
// team, or 0 when it can pay none.
int ChooseFreeAgent(unsigned int organization, cPickList<int>* players, int rank, cFreeAgentChoice* choice)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
    float moneyLeft = manager->GetMoneyLeft(organization);
    unsigned int team = manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    cPlayerList<3250> affordable;
    affordable.AppendList(*players);
    float salary;
    unsigned int years;
    int role;
    for (int i = affordable.GetCount() - 1; i >= 0; --i) {
        demands->Ask(team, affordable[i], &salary, &years, &role, 1, 0);
        if (salary > moneyLeft)
            affordable.Remove(i);
    }
    if (affordable.GetCount() == 0)
        return 0;
    if (rank >= (int)affordable.GetCount())
        rank = affordable.GetCount() - 1;
    SortByOverall(&affordable, 1);
    choice->mPlayer = affordable[rank];
    choice->mIndex = players->Find(choice->mPlayer);
    demands->Ask(team, choice->mPlayer, &choice->mContract.mSalary, &choice->mContract.mYears, &role, 1, 0);
    choice->mContract.mRole = role;
    int unused;
    return WouldMakeRoster(team, choice->mPlayer, 0, &unused);
}

// A salary is stored as a number of steps of 33,000 dollars over 100,000. These work in thousands.
static inline float GetLowestThousands() { return 100.0f; }
static inline float GetThousandsPerStep() { return 33.0f; }
static inline float GetHighestThousands() { return GetLowestThousands() + GetThousandsPerStep() * 255.0f; }

static inline float StepsToThousands(int steps)
{
    return GetLowestThousands() + GetThousandsPerStep() * steps;
}

static inline int ThousandsToSteps(float thousands)
{
    return (int)((thousands - GetLowestThousands()) / GetThousandsPerStep());
}

// The natural logarithm, the exponential and a power.
inline float Log(float x) { return log(x); }
inline float Exp(float x) { return exp(x); }
inline float Pow(float base, float exponent)
{
    return Exp(Log(base) * exponent);
}

// Lists those who can take a place in the lineup of a team: the players on its own bench, or everybody in the clubs of
// the organization below it. When there is nobody there, it is the free agent of the position with the lowest overall.
// EA's mistake: for Single-A the Double-A club is read a second time, so that a Double-A club gets its own players.
static void ListSubstitutes(unsigned int team, cPickList<int>* players, int source, unsigned int lineup, int position)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerList<40> clubPlayers;
    if (source == SUBSTITUTES_TEAM) {
        ListReserves(players, team, lineup);
    } else if (source == SUBSTITUTES_ORGANIZATION) {
        int level = manager->GetTeamLevel(team);
        unsigned int organization = manager->GetOrganization(team);
        unsigned int tripleA = manager->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        unsigned int doubleA = manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        unsigned int singleA = manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        players->Clear();
        if (level <= kTeamLevelMajor) {
            ListRosterPlayers(&clubPlayers, tripleA);
            players->AppendList(clubPlayers);
        }
        if (level <= kTeamLevelAAA) {
            ListRosterPlayers(&clubPlayers, doubleA);
            players->AppendList(clubPlayers);
        }
        if (level <= kTeamLevelAA) {
            ListRosterPlayers(&clubPlayers, singleA);
            players->AppendList(clubPlayers);
        }
        if (!players->GetCount()) {
            cPlayerList<3250> freeAgents;
            ListFreeAgents(&freeAgents, 0);
            RemoveInjuredPlayers(&freeAgents, 0);
            // The count is that of all the free agents, so this only happens when there are none.
            if (!CountPlayersOfPosition(&freeAgents, position)) {
                if (position)
                    RemovePitchers(&freeAgents);
                else
                    RemoveHitters(&freeAgents);
            } else {
                KeepPlayersOfPosition(&freeAgents, position);
            }
            SortByOverall(&freeAgents, 0);
            players->Append(freeAgents[0]);
        }
    }
}

// The same for a place on the pitching staff: the relievers of the team, or those of the clubs below it.
static void ListSubstitutePitchers(unsigned int team, cPickList<int>* players, int source)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerList<40> clubPlayers;
    if (source == SUBSTITUTES_TEAM) {
        ListRelievers(players, team);
    } else if (source == SUBSTITUTES_ORGANIZATION) {
        int level = manager->GetTeamLevel(team);
        unsigned int organization = manager->GetOrganization(team);
        unsigned int tripleA = manager->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
        unsigned int doubleA = manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
        unsigned int singleA = manager->ReadPayloadIntByKey(ORG_TEAM_A, organization);
        players->Clear();
        if (level <= kTeamLevelMajor) {
            ListRelievers(&clubPlayers, tripleA);
            players->AppendList(clubPlayers);
        }
        if (level <= kTeamLevelAAA) {
            ListRelievers(&clubPlayers, doubleA);
            players->AppendList(clubPlayers);
        }
        if (level <= kTeamLevelAA) {
            ListRelievers(&clubPlayers, singleA);
            players->AppendList(clubPlayers);
        }
    }
}

// Finds somebody for an open position in a lineup, on the bench or else in the clubs below. When he comes from
// another club and the team is full, the player with the lowest overall on the bench goes there for him. A free agent
// is signed for what he asks, and then that player is released.
static void FillLineupPlace(unsigned int team, int position, unsigned int lineup)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int player = 0;
    for (int source = 0; source < NUM_SUBSTITUTE_SOURCES; ++source) {
        cPlayerList<120> players;
        ListSubstitutes(team, &players, source, lineup, position);
        RemoveInjuredPlayers(&players, 0);
        RemovePitchers(&players);
        SortByOverall(&players, 1);
        if (!players.GetCount())
            continue;
        if (position == POSITION_DESIGNATED_HITTER) {
            player = FindDesignatedHitter(team, &players);
            if (!player)
                player = FindBestHitter(team, &players);
        } else {
            for (int round = 0; round < NUM_REPLACEMENT_ROUNDS; ++round) {
                player = FindReplacement(&players, position, round);
                if (player)
                    break;
            }
        }
        if (player)
            break;
    }
    if (player) {
        unsigned int from = manager->GetPlayerTeam(player);
        if (from != team) {
            if (from)
                manager->RemoveTeamPlayer(from, player);
            if (manager->CountTeamPlayers(team) >= MAX_ROSTER_PLAYERS) {
                cPlayerList<120> reserves;
                ListReserves(&reserves, team, lineup);
                SortByOverall(&reserves, 0);
                unsigned int worst = reserves[0];
                manager->RemoveTeamPlayer(team, worst);
                if (from)
                    manager->AddTeamPlayer(from, worst);
                else
                    manager->ReleasePlayer(worst, 0);
            }
            if (from) {
                manager->AddTeamPlayer(team, player);
            } else {
                cContract contract;
                int role;
                cSeason::Get()->GetPlayerDemands()->Ask(team, player, &contract.mSalary, &contract.mYears, &role, 1,
                                                        0);
                contract.mRole = role;
                manager->SignPlayerWithTeam(player, team, &contract, &contract, &contract);
            }
        }
        manager->SetFielder(team, lineup, position, player);
    }
}

// Finds a healthy pitcher for the rotation or the bullpen, one of that kind if there is one, among the relievers of
// the team or else of the clubs below, and brings him to the team. A player of its bench goes down for him when the
// team is full.
static unsigned int BringPitcher(unsigned int team, int isStarter)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int pitcher = 0;
    for (int source = 0; source < NUM_SUBSTITUTE_SOURCES; ++source) {
        cPlayerList<40> players;
        ListSubstitutePitchers(team, &players, source);
        RemoveInjuredPlayers(&players, 0);
        if (!players.GetCount())
            continue;
        SortByOverall(&players, 1);
        for (unsigned int i = 0; i < players.GetCount(); ++i) {
            int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, players[i]);
            if (isStarter == (position == POSITION_PITCHER)) {
                pitcher = players[i];
                break;
            }
        }
        if (!pitcher)
            pitcher = players[0];
        break;
    }
    if (pitcher) {
        unsigned int from = manager->GetPlayerTeam(pitcher);
        manager->RemoveTeamPlayer(from, pitcher);
        if (from != team && manager->CountTeamPlayers(team) >= MAX_ROSTER_PLAYERS) {
            cPlayerList<40> reserves;
            ListReserves(&reserves, team, LINEUP_DH_VS_RIGHT);
            SortByOverall(&reserves, 0);
            unsigned int worst = reserves[0];
            manager->RemoveTeamPlayer(team, worst);
            manager->AddTeamPlayer(from, worst);
        }
        manager->AddTeamPlayer(team, pitcher);
    }
    return pitcher;
}

// Fills every open place in the lineups, the rotation and the bullpen, and the designated hitter also in the two
// lineups that don't need one. A team without starters, or one that still lacks a fielder, is made again with its
// organization's rosters.
void FixLineups(unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (!manager->CountStarters(team)) {
        FixRosters(team);
        return;
    }
    for (int position = POSITION_PITCHER; position <= POSITION_DESIGNATED_HITTER; ++position) {
        if (position != POSITION_PITCHER) {
            for (int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup) {
                if (!manager->GetFielder(team, lineup, position))
                    FillLineupPlace(team, position, lineup);
            }
        }
    }
    for (;;) {
        if (manager->CountStarters(team) < NUM_ROTATION_PLACES) {
            unsigned int pitcher = BringPitcher(team, 1);
            unsigned int starters[NUM_ROTATION_PLACES];
            for (int i = 0; i < NUM_ROTATION_PLACES; ++i)
                starters[i] = manager->GetStarter(team, i);
            manager->AddStarter(team, pitcher);
            RestoreRotation(manager, team, starters, manager->GetNextStarter(team));
        } else {
            break;
        }
    }
    if (!manager->CountClosers(team)) {
        unsigned int closer = BringPitcher(team, 0);
        if (closer)
            manager->AddCloser(team, closer);
    }
    if (manager->CountStarters(team) > 0) {
        unsigned int starter = manager->GetStarter(team, 0);
        for (int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup)
            manager->SetFielder(team, lineup, POSITION_PITCHER, starter);
    }
    cPlayerList<40> reserves;
    ListReserves(&reserves, team, LINEUP_DH_VS_RIGHT);
    RemoveHitters(&reserves);
    RemoveInjuredPlayers(&reserves, 0);
    for (unsigned int i = 0; i < reserves.GetCount(); ++i) {
        unsigned int player = reserves[i];
        if (manager->CountLongRelievers(team) < NUM_LONG_RELIEVERS)
            manager->AddLongReliever(team, player);
        else if (manager->CountMiddleRelievers(team) < NUM_MIDDLE_RELIEVERS)
            manager->AddMiddleReliever(team, player);
        else if (manager->CountSetupMen(team) < NUM_SETUP_MEN)
            manager->AddSetupMan(team, player);
    }
    if (!HasFullLineups(team))
        FixRosters(team);
}

// A starting pitcher takes the place of the worst starter who is worse, when the rotation is full, and the bullpen is
// made again. A hitter first gets an open position in each lineup, and then the first one where nobody better plays.
// EA's mistake: the other player's second position is read twice, so the test for one who does not play at his own
// position is never true.
void AddToLineups(unsigned int team, unsigned int player)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (!manager->IsOnTeam(player, team))
        return;
    int isPitcher = manager->IsPitcher(player);
    int primary = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
    float overall = GetPlayerOverall(player, 0);
    if (manager->IsStarter(team, player) || manager->IsLongReliever(team, player)
        || manager->IsMiddleReliever(team, player) || manager->IsSetupMan(team, player)
        || manager->IsCloser(team, player))
        return;
    if (isPitcher) {
        if (primary == POSITION_PITCHER) {
            int count = manager->CountStarters(team);
            if (count < NUM_ROTATION_PLACES) {
                manager->AddStarter(team, player);
                return;
            }
            int worst = 0;
            float lowest = GetPlayerOverall(manager->GetStarter(team, 0), 0);
            for (int i = 1; i < count; ++i) {
                float other = GetPlayerOverall(manager->GetStarter(team, i), 0);
                if (other < lowest) {
                    lowest = other;
                    worst = i;
                }
            }
            if (overall > lowest)
                manager->SetStarter(team, player, worst);
        }
        FixLineups(team);
    } else {
        for (int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup) {
            if (!manager->IsFielder(team, player, lineup)) {
                for (int position = POSITION_PITCHER; position <= POSITION_DESIGNATED_HITTER; ++position) {
                    if (position != POSITION_PITCHER
                        && (position != POSITION_DESIGNATED_HITTER || lineup == LINEUP_DH_VS_LEFT
                            || lineup == LINEUP_DH_VS_RIGHT)
                        && !manager->GetFielder(team, lineup, position)
                        && CanPlayPosition(position, primary,
                                           manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player))) {
                        manager->SetFielder(team, lineup, position, player);
                        break;
                    }
                }
            }
        }
        for (int lineup = 0; lineup < NUM_TEAM_LINEUPS; ++lineup) {
            if (!manager->IsFielder(team, player, lineup)) {
                for (int position = POSITION_PITCHER; position <= POSITION_DESIGNATED_HITTER; ++position) {
                    if (position != POSITION_PITCHER
                        && (position != POSITION_DESIGNATED_HITTER || lineup == LINEUP_DH_VS_LEFT
                            || lineup == LINEUP_DH_VS_RIGHT)
                        && CanPlayPosition(position, primary,
                                           manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, player))) {
                        unsigned int other = manager->GetFielder(team, lineup, position);
                        if (other) {
                            float otherOverall = GetPlayerOverall(other, 0);
                            int otherPrimary = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, other);
                            int otherSecond = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SECONDARY_POSITION, other);
                            if (CanPlayPosition(position, otherSecond) && !CanPlayPosition(position, otherPrimary))
                                otherOverall *= 0.85f;
                            if (overall >= otherOverall) {
                                manager->SetFielder(team, lineup, position, player);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

static void ReturnPlayer(unsigned int team, unsigned int list, unsigned int place);
static void MakeRoom(unsigned int team, int isPitcher);

// Looks through a list again after each player who comes back.
void ReturnHealedPlayers(unsigned int organization)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        unsigned int team = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        for (int list = 0; list < NUM_DISABLED_LISTS; ++list) {
            int hasReturned;
            do {
                hasReturned = 0;
                unsigned int count = manager->CountDisabledPlayers(team, list);
                unsigned int place = 0;
                if (place < count) {
                    do {
                        unsigned int player = manager->GetDisabledPlayer(team, list, place);
                        if (manager->GetDisabledDaysLeft(team, list, player, cSeason::Get()->GetCurrentDay()) <= 0) {
                            ReturnPlayer(team, list, place);
                            hasReturned = 1;
                            break;
                        }
                        ++place;
                    } while (place < count);
                }
            } while (hasReturned);
        }
    }
}

// A player who is hurt for 60 days more goes back to the same list, and one who is hurt for 15 to the first one when
// fewer than two are left on his. Anybody else goes back to the team, and another player makes room for him.
static void ReturnPlayer(unsigned int team, unsigned int list, unsigned int place)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int player = manager->GetDisabledPlayer(team, list, place);
    int days = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
    int today = cSeason::Get()->GetCurrentDay();
    manager->RemoveDisabledPlayer(team, list, player);
    if (days >= 60) {
        manager->AddDisabledPlayer(team, list, player, today);
    } else if (days >= 15 && manager->CountDisabledPlayers(team, list) < 2) {
        manager->AddDisabledPlayer(team, DISABLED_LIST_15_DAYS, player, today);
    } else {
        MakeRoom(team, manager->IsPitcher(player));
        manager->AddTeamPlayer(team, player);
        AddToLineups(team, player);
    }
}

// Sends the worst pitcher or hitter of a full team one level down, where there has to be room first too. From the
// lowest team he is released. A hitter who is on the bench against right-handed pitchers goes before the others.
static void MakeRoom(unsigned int team, int isPitcher)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int hurtPitchers = 0;
    int pitchers = 0;
    int hurtHitters = 0;
    int hitters = 0;
    manager->CountHealthyPlayers(team, &hurtPitchers, &pitchers, &hurtHitters, &hitters);
    int count = manager->CountTeamPlayers(team);
    if (count >= MAX_ROSTER_PLAYERS) {
        cPlayerList<40> players;
        if (isPitcher) {
            ListPitchers(&players, team);
        } else {
            ListReserves(&players, team, LINEUP_DH_VS_RIGHT);
            RemovePitchers(&players);
            if (!players.GetCount()) {
                ListRosterPlayers(&players, team);
                RemovePitchers(&players);
            }
        }
        SortByOverall(&players, 0);
        unsigned int worst = players[0];
        int level = manager->GetTeamLevel(team);
        if (level == kTeamLevelA) {
            manager->ReleasePlayer(worst, 0);
        } else {
            unsigned int organization = manager->GetOrganization(team);
            unsigned int teamBelow = 0;
            switch (level) {
            case kTeamLevelMajor:
                teamBelow = manager->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
                break;
            case kTeamLevelAAA:
                teamBelow = manager->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
                break;
            case kTeamLevelAA:
                teamBelow = manager->ReadPayloadIntByKey(ORG_TEAM_A, organization);
                break;
            }
            MakeRoom(teamBelow, isPitcher);
            manager->RemoveTeamPlayer(team, worst);
            manager->AddTeamPlayer(teamBelow, worst);
            AddToLineups(teamBelow, worst);
        }
    }
}

// What a player of a position is worth by his overall, in thousands of dollars. The manager and the age are
// not used.
float GetMarketValue(cDatabaseTableManager* manager, float overall, int age, int position)
{
    float value = 0.0f;
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
        float rank = 1200.0f - (overall - 0.1f) * 1200.0f;
        rank = CLAMP(rank, 0.0f, 1200.0f);
        value = Exp(8.5f - rank * rank * 5.5e-06f);
    } else if (position >= POSITION_CATCHER && position <= POSITION_SHORTSTOP) {
        float rank = 1200.0f - (overall + 0.05f) * 1200.0f;
        rank = CLAMP(rank, 0.0f, 1200.0f);
        value = Exp(9.5f - Sqrt(rank) * 0.1836772f);
    } else {
        float rank = 1200.0f - (overall + 0.05f) * 1200.0f;
        rank = CLAMP(rank, 0.0f, 1200.0f);
        value = Exp(9.0f - Sqrt(rank) * 0.1474583f);
    }
    float highest = GetHighestThousands();
    value = CLAMP(value, 0.0f, highest);
    return value;
}

// The same as a stored salary.
int GetMarketSalarySteps(cDatabaseTableManager* manager, float overall, int age, int position)
{
    return ThousandsToSteps(GetMarketValue(manager, overall, age, position));
}

// How much of the way from his salary to what he is worth a player of a position asks for.
float GetRaiseShare(int position)
{
    float share;
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER)
        share = 0.55f;
    else if (position >= POSITION_CATCHER && position <= POSITION_SHORTSTOP)
        share = 0.27f;
    else
        share = 0.41f;
    return share;
}

// A polynomial of the fourth degree in the age, plus the stars times another one, plus a half to round.
float SolveRoleCurve(int stars, int age, const float* terms)
{
    float value = 0.0f;
    float x = stars;
    float y = age;
    float y2 = y * y;
    float y3 = y2 * y;
    float y4 = y2 * y2;
    value += terms[0];
    value += terms[1] * y;
    value += terms[2] * y2;
    value += terms[3] * y3;
    value += terms[4] * y4;
    value += terms[5] * x;
    value += terms[6] * x * y;
    value += terms[7] * x * y2;
    value += terms[8] * x * y3;
    value += terms[9] * x * y4;
    return value + 0.5f;
}

extern const float kHitterRoleCurves[4][10];
extern const char kHitterRoles[12];
extern const float kStarterRoleCurves[4][10];
extern const char kStarterRoles[9];
extern const float kRelieverRoleCurves[4][10];
extern const char kRelieverRoles[4];

// The role that a player wants. A curve over his stars and age, which goes by the tier of the club, gives a
// place in a list of roles. A reliever's place moves by one with few or many stars. Of a hitter's roles 4
// and 8 become the next one.
cRole GetWantedRole(unsigned int player, int stars, int age, int tier)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int curves[6] = {0, 0, 1, 2, 2, 2};
    int curve = curves[tier];
    int x = Min(Max(1, stars + 1), 5);
    int y = Min(Max(18, age), 44);
    int shift = 0;
    const float* terms;
    const char* roles;
    int count;
    if (manager->IsPitcher(player)) {
        if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player) == POSITION_PITCHER) {
            terms = kStarterRoleCurves[curve];
            roles = kStarterRoles;
            count = sizeof(kStarterRoles);
        } else {
            terms = kRelieverRoleCurves[curve];
            roles = kRelieverRoles;
            if (x <= 1)
                shift = -1;
            else if (x > 2)
                shift = 1;
            count = sizeof(kRelieverRoles);
        }
    } else {
        terms = kHitterRoleCurves[curve];
        roles = kHitterRoles;
        count = sizeof(kHitterRoles);
    }
    int place = (int)SolveRoleCurve(x, y, terms) + shift;
    // EA's mistake: the last place is the count, one past the end of the list.
    place = CLAMP(place, 0, count);
    int role = roles[place];
    if (!manager->IsPitcher(player) && (role == 8 || role == 4))
        ++role;
    return role;
}

// Starts without a player.
cPlayerDemands::cPlayerDemands()
{
    mPlayer = 0;
    Clear();
}

// Works out what a player asks of a team: his salary, the years and his role, and the least he takes of
// each.
void cPlayerDemands::Ask(unsigned int team, unsigned int player, float* salary, unsigned int* years,
                         int* role, int isAnyLevel, int isForTeam)
{
    gContractTable.Load("contract.csv");
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int days = manager->GetGameDay(0, 0) - manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_BIRTHDAY, player);
    int age = Min((int)(days / 365), 44);
    int stars = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player);
    if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player) == 0)
        age = 18;
    float overall = GetPlayerOverall(player, 0);
    float current = StepsToThousands(manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
    int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
    float worth = GetMarketValue(manager, overall, age, position);
    mSalary = (worth - current) * GetRaiseShare(position) + current;
    float percent = 0.0f;
    float base = GetDemandSeed(player) & 3;
    switch (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player)) {
    case 3:
        percent = base + 7.0f;
        break;
    case 2:
        percent = base + 4.0f;
        break;
    case 1:
        percent = base + 2.0f;
        break;
    case 0:
    default:
        percent = base;
        break;
    }
    percent *= 0.01f;
    mLowestSalary = mSalary - mSalary * percent;
    mLowestSalary = Max(mLowestSalary, GetLowestThousands());
    mLowestSalary = StepsToThousands(ThousandsToSteps(mLowestSalary));
    if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player) && !isForTeam) {
        if (mSalary < current)
            mSalary = current;
        if (mLowestSalary < current)
            mLowestSalary = current;
    }
    mLowestSalary = manager->GetSalary(ThousandsToSteps(mLowestSalary));
    // EA's mistake: GetSalary takes steps and this passes thousands, so the limit is far above any salary.
    float highest = GetHighestThousands();
    mSalary = Min(Max(mSalary, GetLowestThousands()), manager->GetSalary((int)highest));
    mSalary = manager->GetSalary(ThousandsToSteps(mSalary));
    int fewest = gContractTable.GetFewestYears(age, stars);
    int most = gContractTable.GetMostYears(age, stars);
    int wanted = gContractTable.GetYears(age, stars);
    *years = wanted;
    mFewestYears = fewest;
    mMostYears = most;
    mYears = wanted;
    unsigned int organization = manager->GetOrganization(team);
    int tier;
    if (organization)
        tier = manager->ReadLookupIntByKey(TEAM_PAYROLL_TIER, manager->ReadPayloadIntByKey(ORG_TEAM_MLB, organization));
    else
        tier = 4 - stars;
    mLowestRole = GetWantedRole(player, stars, age, tier).mRole;
    unsigned int seed = GetDemandSeed(player) * cSeason::Get()->GetDay();
    int betterTier = Max(0, tier - (int)(seed & 1));
    int betterStars = Min(stars + (int)(seed >> 2 & 1), 4);
    int betterAge = age <= 30 ? age + (31 - age) / 3 : 30;
    mRole = GetWantedRole(player, betterStars, betterAge, betterTier).mRole;
    int numRoles = manager->IsPitcher(player) ? 5 : 4;
    int wantedLevel = mRole / numRoles;
    int roleInLevel = mRole % numRoles;
    int lowestInLevel = mLowestRole % numRoles;
    int level = 0;
    unsigned int club;
    if (isAnyLevel)
        club = 0;
    else if (isForTeam)
        club = team;
    else
        club = manager->GetPlayerTeam(player);
    if (club) {
        switch (manager->GetTeamLevel(club)) {
        case kTeamLevelMajor:
            level = 0;
            break;
        case kTeamLevelAAA:
            level = 1;
            break;
        case kTeamLevelAA:
            level = 2;
            break;
        case kTeamLevelA:
            level = 3;
            break;
        }
        level = Min(wantedLevel, level);
    } else {
        level = wantedLevel;
    }
    if (overall < 0.5f && level <= 1)
        level = 2;
    if (overall < 0.4f && level <= 2)
        level = 3;
    if (level == 0) {
        mSalary = Max(mSalary, 300000.0f);
        mLowestSalary = Max(mLowestSalary, 300000.0f);
    }
    mRole = roleInLevel + level * numRoles;
    mLowestRole = lowestInLevel + level * numRoles;
    if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player)) {
        int promised = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PROMISEDROLE, player);
        if (mLowestRole > promised)
            mLowestRole = promised;
        if (mRole > promised)
            mRole = promised;
    }
    if (mRole > mLowestRole)
        mRole = mLowestRole;
    *role = mRole;
    mPlayer = player;
    *salary = mSalary;
}

// Whether the player takes a contract. The least he takes goes up by the markup. Fewer years than he
// wants have to bring in all what the middle length would, each year too many takes half as much salary
// again, and each step below his lowest role 30 percent more.
int cPlayerDemands::IsAcceptable(unsigned int player, unsigned int team, float salary, unsigned int years,
                                 int role, float markup) const
{
    const float kPenalty = 0.3f;
    bool isEnough = false;
    bool isLongEnough = false;
    bool isGoodRole = false;
    if (mPlayer == player) {
        // EA's mistake again: thousands where GetSalary takes steps.
        float highest = lbl_8061930C->GetSalary((int)GetHighestThousands());
        float least = MIN(mLowestSalary * (markup + 1.0f), highest);
        isEnough = salary >= least;
        if (years >= mFewestYears && years <= mMostYears) {
            isLongEnough = true;
        } else if (years < mFewestYears) {
            int middle = (mMostYears - mFewestYears) / 2 + mFewestYears;
            float wanted = least * middle;
            float offered = salary * years;
            if (offered >= wanted)
                isLongEnough = true;
        } else if (years > mMostYears) {
            float extra = years - mMostYears;
            const float kRate = 1.5f;
            float factor = Pow(kRate, extra);
            float wanted = least * factor;
            if (salary >= wanted)
                isLongEnough = true;
        }
        if (role > mLowestRole) {
            float factor = (role - mLowestRole) * kPenalty + 1.0f;
            float wanted = least * factor;
            if (salary >= wanted)
                isGoodRole = true;
        } else {
            isGoodRole = true;
        }
    }
    return isEnough && isLongEnough && isGoodRole;
}

// Takes the salary of every player of the single-A teams, the last level, down to 0.
void cPlayerDemands::ClearSingleASalaries()
{
    cTeamList<130> teams;
    ListTeams(&teams, TEAMS_A);
    int numTeams = teams.GetCount();
    for (int i = 0; i < numTeams; ++i) {
        unsigned int team = teams[i];
        cPlayerList<40> players;
        ListTeamPlayers(&players, team);
        int numPlayers = players.GetCount();
        for (int j = 0; j < numPlayers; ++j)
            lbl_8061930C->WriteAuxiliaryIntByKey(PLAYERATTRIB_SALARY, players[j], 0);
    }
}

// Starts without anybody.
cStaffDemands::cStaffDemands()
{
    mYears = 0;
    mStaff = 0;
    mSalary = 0.0f;
    mLowestSalary = 0.0f;
}

// The ratings that get the same pay.
struct cRatingBand {
    float mLowest;
    float mHighest;
};
// What they are paid in a job.
struct cSalaryRange {
    float mLowest;
    float mHighest;
};
extern const cRatingBand kRatingBands[11];
extern const cSalaryRange kStaffSalaries[10][11];

// Works out what a manager, a coach, a scout or a trainer asks for in a job: a salary from the range for
// the rating, which changes from day to day, but no less than the current one, and two to six years.
void cStaffDemands::Ask(unsigned int organization, unsigned int staff, int position, float* salary,
                        unsigned int* years, int isUser)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int kind = GetStaffKind(position);
    float rating = manager->GetStaffRating(kind, staff);
    float current = manager->GetStaffSalary(GetStaffSalarySteps(kind, staff));
    int band = 10;
    while (band >= 0 && rating < kRatingBands[band].mLowest)
        --band;
    mLowestSalary = kStaffSalaries[position][band].mLowest;
    float step = manager->GetStaffSalaryStep();
    float difference = kStaffSalaries[position][band].mHighest - mLowestSalary;
    unsigned int day = cSeason::Get()->GetDay();
    unsigned int steps = (int)(difference / step + 0.5f);
    unsigned int seed = GetDemandSeed(staff);
    mSalary = (day % steps) * step + mLowestSalary;
    mYears = (day + seed) % 5 + 2;
    if (mSalary < current)
        mSalary = current;
    *salary = mSalary;
    *years = mYears;
    mStaff = staff;
}

// Whether a member of the staff takes a contract. Every year more than asked for makes up for a tenth of
// the salary.
int cStaffDemands::IsAcceptable(unsigned int organization, unsigned int staff, int position, float salary,
                                unsigned int years, float markup) const
{
    int isAcceptable = 0;
    if (mStaff == staff) {
        if (salary >= mSalary) {
            isAcceptable = 1;
        } else if (years > mYears) {
            float factor = (int)(years - mYears) * 0.1f + 1.0f;
            float offered = salary * factor;
            if (offered >= mSalary)
                isAcceptable = 1;
        }
    }
    return isAcceptable;
}

// Adds the games of a series to the schedule of a level. The better team is at home in the first and
// the last games, except that it opens a series of three, and one of the two kinds of five, on the road.
void cScheduleBuilder::AddPlayoffSeries(int level, int length, unsigned int higher,
                                        unsigned int lower, int flag)
{
    unsigned int home[kMaxGames];
    unsigned int away[kMaxGames];
    unsigned int games = GetGames(length);
    for (unsigned int i = 0; i < games; ++i) {
        home[i] = higher;
        away[i] = lower;
    }
    switch (length) {
    case kOneGame:
        break;
    case kBestOfThree:
        home[0] = lower;
        away[0] = higher;
        break;
    case kBestOfFive:
        home[0] = home[1] = lower;
        away[0] = away[1] = higher;
        break;
    case kBestOfFiveSplit:
        home[2] = home[3] = lower;
        away[2] = away[3] = higher;
        break;
    case kBestOfSeven:
        home[2] = home[3] = home[4] = lower;
        away[2] = away[3] = away[4] = higher;
        break;
    }
    bool isFlagged = flag == 1;
    for (unsigned int i = 0; i < games; ++i)
        mSchedules[level]->Append(home[i], away[i], 0, 0, isFlagged);
    int unk = flag != 1;
    mManager->ChooseNextStarter(higher, unk);
    mManager->ChooseNextStarter(lower, unk);
}

// The most games a series can take.
int cScheduleBuilder::GetGames(int length) const
{
    int games = 1;
    switch (length) {
    case kOneGame:
        break;
    case kBestOfThree:
        games = 3;
        break;
    case kBestOfFive:
    case kBestOfFiveSplit:
        games = 5;
        break;
    case kBestOfSeven:
        games = 7;
        break;
    }
    return games;
}

// Puts the team with the higher value first, for qsort.
int CompareSeededTeams(const void* first, const void* second)
{
    if (((const cSeededTeam*)first)->mValue <= ((const cSeededTeam*)second)->mValue)
        return 1;
    return -1;
}

// Takes the schedules and looks up the two all-star teams of each level.
cSeasonCalendar::cSeasonCalendar(cDatabaseTableManager* manager)
{
    SetSchedules(manager);
    mAllStarTeams[0] = HashTableKey(gAmericanLeagueName);
    mAllStarTeams[1] = HashTableKey(gNationalLeagueName);
    mAllStarTeams[2] = HashTableKey("3A1");
    mAllStarTeams[3] = HashTableKey("3A2");
    mAllStarTeams[4] = HashTableKey("2A1");
    mAllStarTeams[5] = HashTableKey("2A2");
    mAllStarTeams[6] = HashTableKey("1A1");
    mAllStarTeams[7] = HashTableKey("1A2");
}

// The game a search looks at first: the given one going on, or the one before it going back.
static inline unsigned int GetSearchStart(unsigned int game, int search)
{
    if (search != kSearchForward)
        --game;
    return game;
}

// Finds the first game that fits, starting at a game and going on, or starting at the one before it
// and going back. The side, the opponent and the division count only when they are given.
int cSeasonCalendar::FindGame(unsigned int game, int search, int state, int level, unsigned int team,
                              int opponents, int side, unsigned int opponent, int division) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (level == kLevelOfTeam)
        level = manager->GetTeamLevel(team);
    unsigned int first = GetSearchStart(game, search);
    unsigned int last = search == kSearchForward ? mSchedules[level]->GetCount() - 1 : 0;
    int step = search == kSearchForward ? 1 : -1;
    if ((search == kSearchBackward && first < last) || (search == kSearchForward && first > last))
        return kNoGame;
    for (unsigned int i = first;; i += step) {
        if ((search == kSearchForward && i > last) || (search == kSearchBackward && i < last)
            || i == kNoGame)
            return kNoGame;
        int isPlayed = mSchedules[level]->IsPlayed(i);
        if (state == kGamePlayed && !isPlayed)
            continue;
        if (state == kGameNotPlayed && isPlayed == 1)
            continue;
        if (team && !IsTeamInGame(level, i, team))
            continue;
        if (opponents == kOpponentSameDivision) {
            unsigned int other = GetOpponent(level, i, team);
            if (manager->ReadLookupIntByKey(1, team) != manager->ReadLookupIntByKey(1, other))
                continue;
        }
        if (opponents == kOpponentInDivision
            && manager->ReadLookupIntByKey(1, GetOpponent(level, i, team)) != division)
            continue;
        if (opponents == kOpponentRival
            && !manager->GetTeamRivals()->IsRival(team, GetOpponent(level, i, team)))
            continue;
        if (side != NUM_TEAM_SIDES && mSchedules[level]->GetTeam(i, side == TEAM_HOME ? 0 : 1) != team)
            continue;
        if (opponents == kOpponentTeam && GetOpponent(level, i, team) != opponent)
            continue;
        return i;
    }
}

// Whether a team plays in a game.
int cSeasonCalendar::IsTeamInGame(int level, unsigned int game, unsigned int team) const
{
    return GetSide(level, game, team) != NUM_TEAM_SIDES;
}

// Which side of a game a team plays on.
int cSeasonCalendar::GetSide(int level, unsigned int game, unsigned int team) const
{
    unsigned int home = mSchedules[level]->GetTeam(game, TEAM_HOME);
    unsigned int away = mSchedules[level]->GetTeam(game, TEAM_AWAY);
    if (team == home)
        return TEAM_HOME;
    if (team != away)
        return NUM_TEAM_SIDES;
    return TEAM_AWAY;
}

// The other team of a game.
unsigned int cSeasonCalendar::GetOpponent(int level, unsigned int game, unsigned int team) const
{
    int side = GetSide(level, game, team);
    return mSchedules[level]->GetTeam(game, side == TEAM_HOME ? TEAM_AWAY : TEAM_HOME);
}

// Adds up what two teams did this season, in all their games and in those against each other, to
// decide which one is ahead when they are level.
void cSeasonCalendar::AddHeadToHead(int level, cHeadToHeadRecord* first, cHeadToHeadRecord* second) const
{
    unsigned int count = mSchedules[level]->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        if (mSchedules[level]->IsPlayed(i) == 1) {
            unsigned int teams[2];
            int runs[2];
            for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
                teams[side] = mSchedules[level]->GetTeam(i, side);
                runs[side] = mSchedules[level]->GetRuns(i, side);
            }
            for (int j = 0; j < 2; ++j) {
                cHeadToHeadRecord* record = j == 0 ? first : second;
                cHeadToHeadRecord* other = j == 0 ? second : first;
                for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
                    if (record->mTeam == teams[side]) {
                        int away = side == TEAM_HOME;
                        record->mRuns += runs[side];
                        record->mRunsAllowed += runs[away];
                        if (other->mTeam == teams[away]) {
                            if (runs[side] > runs[away])
                                ++record->mWinsAgainst;
                            record->mRunsAgainst += runs[side];
                        }
                    }
                }
            }
        }
    }
}

// Whether a team won a game.
int cSeasonCalendar::DidWin(unsigned int game, unsigned int team) const
{
    int level = lbl_8061930C->GetTeamLevel(team);
    int side = GetSide(level, game, team);
    int won;
    if (side == NUM_TEAM_SIDES)
        won = 0;
    else
        won = mSchedules[level]->GetRuns(game, side) > mSchedules[level]->GetRuns(game, side == TEAM_HOME);
    return won;
}

// The first game of a day.
int cSeasonCalendar::FindFirstGame(int day, int level) const
{
    return mSchedules[level]->FindSortKey(day);
}

// The last game of a day.
int cSeasonCalendar::FindLastGame(int day, int level) const
{
    unsigned int game = mSchedules[level]->FindSortKey(day);
    unsigned int last = 0;
    unsigned int count = mSchedules[level]->GetCount();
    for (; game < count; ++game) {
        if (day != mSchedules[level]->GetDay(game)) {
            last = game - 1;
            break;
        }
    }
    if (game == count)
        return game - 1;
    if (last < count)
        return last;
    return kNoGame;
}

// How many games a day has.
int cSeasonCalendar::CountGames(int day, int level) const
{
    int first = FindFirstGame(day, level);
    if (first == kNoGame)
        return 0;
    return FindLastGame(day, level) - first + 1;
}

// Whether a day of the season falls in a month.
static inline int IsInMonth(int day, int month)
{
    return GetDayDate(day).month == month;
}

// Whether no later game falls in the same month: the next day with games is in another one, or the
// season is over.
int cSeasonCalendar::IsLastDayOfMonth(int day, int level) const
{
    unsigned int count = mSchedules[level]->GetCount();
    int first = FindFirstGame(day, level);
    if (first == kNoGame)
        return 0;
    int month = GetDayDate(day).month;
    for (unsigned int i = first; i < count; ++i) {
        int next = mSchedules[level]->GetDay(i);
        if (next != day) {
            if (!IsInMonth(next, month))
                return 1;
            break;
        }
    }
    return day == mSchedules[level]->GetDay(count - 1);
}

// Whether the all-star game is on a day.
int cSeasonCalendar::HasAllStarGame(int day, int level) const
{
    int game = mSchedules[level]->FindSortKey(day);
    while (game != kNoGame && game < mSchedules[level]->GetCount()
           && mSchedules[level]->GetDay(game) == day) {
        if (IsAllStarGame(game, level) == 1)
            return 1;
        ++game;
    }
    return 0;
}

// Whether the last game of a day has been played. Outside the playoffs, games without a visiting team
// do not count.
int cSeasonCalendar::IsDayPlayed(int day, int level) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int first = FindFirstGame(day, level);
    unsigned int last = FindLastGame(day, level);
    if (first != kNoGame && last != kNoGame) {
        if (!cSeason::Get()->IsPlayoffs()) {
            while (!manager->GetGameTeam(last, TEAM_AWAY, level)) {
                --last;
                if (last < first)
                    return 1;
            }
        }
        return manager->IsGamePlayed(last, level);
    }
    return 1;
}

// Whether a game of a level is its all-star game.
int cSeasonCalendar::IsAllStarGame(unsigned int game, int level) const
{
    return IsAllStarGame(mSchedules[level], game);
}

// Both teams of an all-star game are all-star teams.
int cSeasonCalendar::IsAllStarGame(const DatabasePairedRowArray* schedule, unsigned int game) const
{
    unsigned int home = schedule->GetTeam(game, TEAM_HOME);
    unsigned int away = schedule->GetTeam(game, TEAM_AWAY);
    if ((home == mAllStarTeams[0] || home == mAllStarTeams[1] || home == mAllStarTeams[2]
         || home == mAllStarTeams[3] || home == mAllStarTeams[4] || home == mAllStarTeams[5]
         || home == mAllStarTeams[6] || home == mAllStarTeams[7])
        && (away == mAllStarTeams[0] || away == mAllStarTeams[1] || away == mAllStarTeams[2]
            || away == mAllStarTeams[3] || away == mAllStarTeams[4] || away == mAllStarTeams[5]
            || away == mAllStarTeams[6] || away == mAllStarTeams[7]))
        return 1;
    return 0;
}

// The all-star game of the majors. The minor leagues have none.
int cSeasonCalendar::FindAllStarGame(int level) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (level == kTeamLevelMajor) {
        unsigned int count = manager->CountGames(kTeamLevelMajor);
        for (unsigned int i = 0; i < count; ++i) {
            if (IsAllStarGame(i, level) == 1)
                return i;
        }
    }
    return kNoGame;
}

// Lists the games of a day and returns how many there are. A game without two teams is left out.
int cSeasonCalendar::ListGames(int day, int* games, int unused, int level) const
{
    int found = 0;
    unsigned int count = mSchedules[level]->GetCount();
    for (unsigned int i = mSchedules[level]->FindSortKey(day); i < count; ++i) {
        if (mSchedules[level]->GetDay(i) == day) {
            unsigned int away = mSchedules[level]->GetTeam(i, TEAM_AWAY);
            unsigned int home = mSchedules[level]->GetTeam(i, TEAM_HOME);
            if (away != 0 && home != away)
                games[found++] = i;
        } else {
            break;
        }
    }
    return found;
}

// Lists the games this season that a team has already played against its opponent in one game.
int cSeasonCalendar::ListGamesPlayed(unsigned int game, unsigned int team, int* games, int limit) const
{
    int level = lbl_8061930C->GetTeamLevel(team);
    int found = 0;
    unsigned int i = 0;
    unsigned int opponent = GetOpponent(level, game, team);
    unsigned int count = mSchedules[level]->GetCount();
    for (i = 0; i < count; ++i) {
        if (mSchedules[level]->IsPlayed(i)) {
            if (IsTeamInGame(level, i, team) && IsTeamInGame(level, i, opponent)) {
                games[found++] = i;
                if (found >= limit)
                    break;
            }
        } else {
            break;
        }
    }
    return found;
}

// The wins and losses of a team in a month. The all-star game does not count.
void cSeasonCalendar::GetMonthRecord(unsigned int team, int month, int* wins, int* losses) const
{
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int games[62];
    int count = ListMonthGames(team, games, 62, month);
    int allStarGame = kNoGame;
    int level = lbl_8061930C->GetTeamLevel(team);
    if (level == kTeamLevelMajor)
        allStarGame = FindAllStarGame(kTeamLevelMajor);
    *wins = 0;
    *losses = 0;
    for (int i = 0; i < count; ++i) {
        int game = games[i];
        if (mSchedules[level]->IsPlayed(game) == 1 && allStarGame != game) {
            if (calendar->DidWin(game, team) == 1)
                ++*wins;
            else
                ++*losses;
        }
    }
}

// Lists the games of a team in a month, with the all-star game among them.
int cSeasonCalendar::ListMonthGames(unsigned int team, int* games, int limit, int month) const
{
    int level = lbl_8061930C->GetTeamLevel(team);
    int found = 0;
    int next = 0;
    while (true) {
        int game = FindGame(next, kSearchForward, kGameAnyState, kLevelOfTeam, team, kOpponentAny,
                            NUM_TEAM_SIDES, 0, kNoDivision);
        if (game != kNoGame) {
            int gameMonth = GetDayDate(mSchedules[level]->GetDay(game)).month - 1;
            if (gameMonth == month) {
                if (mSchedules[level]->GetTeam(game, TEAM_HOME)
                    != mSchedules[level]->GetTeam(game, TEAM_AWAY))
                    games[found++] = game;
            } else if (gameMonth >= month) {
                break;
            }
            next = game + 1;
        } else {
            break;
        }
    }
    for (int i = found; i < limit; ++i)
        games[i] = kNoGame;
    return AddAllStarGame(month, games, found, limit, level);
}

// Tells how the series that starts with a game ended for the home team, and moves the game on to the
// one after the series.
int cSeasonCalendar::GetSeriesResult(int* game, int level) const
{
    unsigned int count = mSchedules[level]->GetCount();
    unsigned int first = *game;
    unsigned int home = mSchedules[level]->GetTeam(first, TEAM_HOME);
    unsigned int away = mSchedules[level]->GetTeam(first, TEAM_AWAY);
    unsigned int i = first;
    int wins = 0;
    int losses = 0;
    while (i < count) {
        if (DidWin(i, home))
            ++wins;
        else
            ++losses;
        unsigned int next = i + 1;
        i = FindGame(next, kSearchForward, kGameAnyState, level, home, kOpponentAny, NUM_TEAM_SIDES, 0,
                     kNoDivision);
        if (i == kNoGame) {
            *game = count;
            break;
        }
        if (GetOpponent(level, i, home) != away) {
            *game = next;
            break;
        }
        if (!mSchedules[level]->IsPlayed(i)) {
            *game = i;
            return kSeriesNotFinished;
        }
    }
    if (losses == 0)
        return kSeriesHomeSwept;
    if (wins == 0)
        return kSeriesAwaySwept;
    return kSeriesSplit;
}

// How many games a team still has to play before a game.
int cSeasonCalendar::CountGamesBefore(unsigned int game, unsigned int team) const
{
    int count = 0;
    int level = lbl_8061930C->GetTeamLevel(team);
    unsigned int next = 0;
    for (;;) {
        next = FindGame(next, kSearchForward, kGameNotPlayed, level, team, kOpponentAny, NUM_TEAM_SIDES,
                        0, kNoDivision);
        if (next >= game || next == kNoGame)
            return count;
        ++next;
        ++count;
    }
}

// How many games of the season a team has.
int cSeasonCalendar::CountGames(unsigned int team) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int found = 0;
    int level = manager->GetTeamLevel(team);
    unsigned int count = manager->CountGames(level);
    for (unsigned int i = 0; i < count; ++i) {
        if (IsTeamInGame(level, i, team))
            ++found;
    }
    return found;
}

// The pitcher whose turn it will be to start a game, when nobody misses a turn until then.
unsigned int cSeasonCalendar::GetStartingPitcher(unsigned int game, unsigned int team, int unused) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int starters = manager->CountStarters(team);
    unsigned int current = manager->GetNextStarter(team);
    int position = 0;
    manager->FindStarter(team, current, &position);
    int next = position + CountGamesBefore(game, team);
    return manager->GetStarter(team, next % starters);
}

// Whether one of the four teams of an organization plays its next game on a day.
int cSeasonCalendar::IsNextGameDay(int day, unsigned int organization) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        unsigned int team = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        if (mSchedules[level]->GetCount()) {
            unsigned int first = FindFirstGame(day, level);
            unsigned int last = FindLastGame(day, level);
            if (HasGame(day, team) == 1) {
                unsigned int next = FindGame(0, kSearchForward, kGameNotPlayed, kLevelOfTeam, team,
                                             kOpponentAny, NUM_TEAM_SIDES, 0, kNoDivision);
                if (next != kNoGame && next <= last && next >= first)
                    return 1;
            }
        }
    }
    return 0;
}

// Whether a team plays on a day.
int cSeasonCalendar::HasGame(int day, unsigned int team) const
{
    return FindGame(day, team) != kNoGame;
}

// The game of a team on a day.
int cSeasonCalendar::FindGame(int day, unsigned int team) const
{
    int found = kNoGame;
    int level = lbl_8061930C->GetTeamLevel(team);
    unsigned int count = mSchedules[level]->GetCount();
    for (unsigned int i = mSchedules[level]->FindSortKey(day);
         i < count && mSchedules[level]->GetDay(i) == day; ++i) {
        unsigned int home = mSchedules[level]->GetTeam(i, TEAM_HOME);
        unsigned int away = mSchedules[level]->GetTeam(i, TEAM_AWAY);
        if (home == team || away == team) {
            if (home == away)
                return kNoGame;
            found = i;
            break;
        }
    }
    return found;
}

// How many games a team has left.
int cSeasonCalendar::CountGamesLeft(unsigned int team) const
{
    int level = lbl_8061930C->GetTeamLevel(team);
    unsigned int count = mSchedules[level]->GetCount();
    unsigned int i = mSchedules[level]->FindCodeBoundary();
    int left = 0;
    for (; i < count; ++i) {
        unsigned int home = mSchedules[level]->GetTeam(i, TEAM_HOME);
        unsigned int away = mSchedules[level]->GetTeam(i, TEAM_AWAY);
        if ((home == team || away == team) && home != away)
            ++left;
    }
    return left;
}

// The last day with a game at any level.
int cSeasonCalendar::GetLastDay() const
{
    int last = 0;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        unsigned int count = mSchedules[level]->GetCount();
        if (count) {
            int day = mSchedules[level]->GetDay(count - 1);
            if (day > last)
                last = day;
        }
    }
    return last;
}

// How many games a team of the majors has at home, on the road or in all.
int cSeasonCalendar::GetSeasonLength(int side) const
{
    switch (side) {
    case TEAM_HOME:
        return 81;
    case TEAM_AWAY:
        return 81;
    case NUM_TEAM_SIDES:
        return 162;
    }
    return 0;
}

// The first day with a game at any level.
int cSeasonCalendar::GetFirstDay() const
{
    int first = 0x7FFFFFFF;
    for (int level = 0; level < kTeamLevelCount; ++level) {
        if (mSchedules[level]->GetCount()) {
            int day = mSchedules[level]->GetDay(0);
            if (day < first)
                first = day;
        }
    }
    return first;
}

// The database keeps one schedule for each level.
void cSeasonCalendar::SetSchedules(cDatabaseTableManager* manager)
{
    for (int level = 0; level < kTeamLevelCount; ++level)
        mSchedules[level] = manager->GetPairedRows(level);
}

// Puts the all-star game in its place among the games of its month. Returns the new count.
int cSeasonCalendar::AddAllStarGame(int month, int* games, int count, int limit, int level) const
{
    int total = count;
    unsigned int game = FindAllStarGame(level);
    if (game != kNoGame && month == GetDayDate(mSchedules[level]->GetDay(game)).month - 1) {
        if (count == 0) {
            games[0] = game;
        } else {
            for (int i = 0; i < count; ++i) {
                if (games[i] > game) {
                    for (int j = count; j > i; --j)
                        games[j] = games[j - 1];
                    games[i] = game;
                    break;
                }
            }
        }
        total = count + 1;
    }
    return total;
}

// A random number from zero up to one.
float GetRandomFraction()
{
    float fraction = gDatabaseRandom.Random(1000000, 0, 0) * 0.000001f;
    return fraction;
}

// The factors of the clubs' home parks (stadium.csv). Only the first two of each four are cleared; a
// club that the file leaves out would keep whatever its memory held in the other two.
cStadiumFactors::cStadiumFactors()
{
    for (int i = 0; i < kNumTeams; ++i) {
        mFactors[i].mHomeRuns = 0.0f;
        mFactors[i].mHits = 0.0f;
    }
    Load();
}

// Reads the file: after a line of titles, one line for each club with its name and the four factors.
// The end of the name is written one byte late, past a byte that is already 0.
void cStadiumFactors::Load()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    LoadProgressBuffer();
    int length = 0;
    char* text = (char*)LoadResource("stadium.csv", 0x100, 7, &length);
    char* cursor = text;
    char* end = text + length;
    while (cursor < end && *cursor != '\n')
        ++cursor;
    for (++cursor; cursor < end; ++cursor) {
        int nameLength = GetIdentifierLength(cursor);
        char name[128] = { 0 };
        strncpy(name, cursor, nameLength);
        name[nameLength + 1] = 0;
        int row = manager->GetTeamRow(HashTableKey(name));
        if (row >= 0) {
            while (cursor < end && *cursor != '\n' && *cursor != ',')
                ++cursor;
            ++cursor;
            float homeRuns = atof(cursor);
            while (cursor < end && *cursor != '\n' && *cursor != ',')
                ++cursor;
            ++cursor;
            float hits = atof(cursor);
            while (cursor < end && *cursor != '\n' && *cursor != ',')
                ++cursor;
            ++cursor;
            float triples = atof(cursor);
            while (cursor < end && *cursor != '\n' && *cursor != ',')
                ++cursor;
            ++cursor;
            float doubles = atof(cursor);
            mFactors[row].mHomeRuns = homeRuns;
            mFactors[row].mHits = hits;
            mFactors[row].mTriples = triples;
            mFactors[row].mDoubles = doubles;
        }
        while (cursor < end && *cursor != '\n')
            ++cursor;
    }
    ReleaseResourceArchiveBuffer(text, 7);
    ReleaseProgressBuffer();
}

// The club's row in the database, which is also its place in the table.
int cStadiumFactors::GetRow(unsigned int team) const
{
    return lbl_8061930C->GetTeamRow(team);
}

// How many more home runs than normal there are in the club's park: 0.1 is ten percent more, and 0 is a
// normal park. A club with no row has a normal one.
float cStadiumFactors::GetHomeRuns(unsigned int team) const
{
    unsigned int row = GetRow(team);
    if (row < kNumTeams)
        return mFactors[row].mHomeRuns;
    return 0.0f;
}

// The same for hits of every kind.
float cStadiumFactors::GetHits(unsigned int team) const
{
    unsigned int row = GetRow(team);
    if (row < kNumTeams)
        return mFactors[row].mHits;
    return 0.0f;
}

// The same for triples.
float cStadiumFactors::GetTriples(unsigned int team) const
{
    unsigned int row = GetRow(team);
    if (row < kNumTeams)
        return mFactors[row].mTriples;
    return 0.0f;
}

// The same for doubles.
float cStadiumFactors::GetDoubles(unsigned int team) const
{
    unsigned int row = GetRow(team);
    if (row < kNumTeams)
        return mFactors[row].mDoubles;
    return 0.0f;
}

// Empties the standings of the divisions and the races for the wild card.
void cStandings::Clear()
{
    for (unsigned int i = 0; i < NUM_DIVISIONS; ++i) {
        mDivisions[i].Clear();
        mDivisions[i].cDivisionStandings::ClearSkipped();
    }
    for (unsigned int i = 0; i < NUM_WILD_CARD_RACES; ++i) {
        mWildCards[i].Clear();
        mWildCards[i].cWildCardStandings::ClearSkipped();
    }
}

// RACE_OPEN for a club of another division.
int cStandings::GetStatus(int division, unsigned int team)
{
    unsigned int count = GetDivision(division)->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        if ((*GetDivision(division))[i].mTeam == team)
            return (*GetDivision(division))[i].mRace;
    }
    return RACE_OPEN;
}

// 0 for a club of another division. EA asks whether it is an all-star or bonus club, which gives 0 too.
float cStandings::GetGamesBehind(int division, unsigned int team)
{
    unsigned int count = GetDivision(division)->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        if ((*GetDivision(division))[i].mTeam == team)
            return (*GetDivision(division))[i].mGamesBehind;
    }
    if (IsSpecialTeam(team))
        return 0.0f;
    return 0.0f;
}

// Empties the standings of both halves and the wild cards.
void cSplitSeasonStandings::Clear()
{
    cStandings::Clear();
    for (unsigned int i = 0; i < NUM_DIVISIONS; ++i) {
        mSecondHalf[i].Clear();
        mSecondHalf[i].cDivisionStandings::ClearSkipped();
        mDivisionWildCards[i].Clear();
        mDivisionWildCards[i].cDivisionStandings::ClearSkipped();
    }
}

// In a division whose season has no halves, the status of the whole season.
int cSplitSeasonStandings::GetSecondHalfStatus(int division, unsigned int team)
{
    if (HasDivisionHalves(division) == 1) {
        int place = GetSecondHalf(division)->FindTeam(team);
        if (place != -1)
            return (*GetSecondHalf(division))[place].mRace;
        return RACE_OPEN;
    }
    return GetStatus(division, team);
}

// Works out a division: each half, and the clubs that race for the wild card.
void cSplitSeasonStandings::UpdateDivision(cPickList<int>* teams, int division)
{
    UpdateFirstHalf(teams, division);
    UpdateSecondHalf(teams, division);
    UpdateWildCard(teams, division);
}

// A division whose season has no halves has its whole season here.
void cSplitSeasonStandings::UpdateFirstHalf(cPickList<int>* teams, int division)
{
    if (HasDivisionHalves(division) == 1)
        UpdateHalf(teams, division, 0, GetFirstHalf(division));
    else
        cStandings::UpdateDivision(teams, division);
}

// Most divisions leave the first club of the first half out of the second, but only while mUnk1C of its entry,
// which is not known, is 0.
void cSplitSeasonStandings::UpdateSecondHalf(cPickList<int>* teams, int division)
{
    if (HasDivisionHalves(division) == 1) {
        cDivisionStandings* first = GetFirstHalf(division);
        cDivisionStandings* second = GetSecondHalf(division);
        if (!CanDivisionWinBothHalves(division) && !first->GetCounted(0).mUnk1C)
            second->Skip(first->GetCounted(0).mTeam);
        UpdateHalf(teams, division, 1, second);
    }
}

// Counts the wins and losses in the games that fit, up to a number of games, and the share won. A team
// without a game has a share of 1.
void GetTeamRecord(int* wins, int* losses, float* share, unsigned int game, int search, unsigned int team,
                   int opponents, int side, unsigned int opponent, int division, int count)
{
    *wins = 0;
    *losses = 0;
    *share = 1.0f;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    while ((game = calendar->FindGame(game, search, kGamePlayed, kLevelOfTeam, team, opponents, side, opponent,
                                      division)) != kNoGame) {
        if (calendar->DidWin(game, team))
            ++*wins;
        else
            ++*losses;
        if (search == kSearchForward)
            ++game;
        if (count == 1)
            break;
        --count;
    }
    if (*wins + *losses != 0)
        *share = float(*wins) / float(*wins + *losses);
    else
        *share = 1.0f;
}

// The games a team won at home this season.
int CountHomeWins(unsigned int team)
{
    int wins;
    int losses;
    float share;
    GetTeamRecord(&wins, &losses, &share, 0, kSearchForward, team, kOpponentAny, TEAM_HOME, 0,
                  kNoDivision, 0);
    return wins;
}

// The games a team won on the road this season.
int CountRoadWins(unsigned int team)
{
    int wins;
    int losses;
    float share;
    GetTeamRecord(&wins, &losses, &share, 0, kSearchForward, team, kOpponentAny, TEAM_AWAY, 0,
                  kNoDivision, 0);
    return wins;
}

// Counts the series a team of the majors has played against its rivals, and those in which it won or
// lost every game.
void GetRivalSeries(unsigned int team, int* series, int* won, int* lost)
{
    *series = 0;
    *won = 0;
    *lost = 0;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int game = 0;
    while ((game = calendar->FindGame(game, kSearchForward, kGamePlayed, kTeamLevelMajor, team, kOpponentRival,
                                      NUM_TEAM_SIDES, 0, kNoDivision)) != kNoGame) {
        int side = calendar->GetSide(kTeamLevelMajor, game, team);
        if (side == NUM_TEAM_SIDES)
            side = TEAM_AWAY;
        int result = calendar->GetSeriesResult(&game, kTeamLevelMajor);
        if (result != kSeriesNotFinished) {
            ++*series;
            if ((side == TEAM_HOME && result == kSeriesHomeSwept)
                || (side == TEAM_AWAY && result == kSeriesAwaySwept))
                ++*won;
            else if ((side == TEAM_HOME && result == kSeriesAwaySwept)
                     || (side == TEAM_AWAY && result == kSeriesHomeSwept))
                ++*lost;
        }
    }
}

// The series in which a team beat a rival in every game.
int CountRivalSeriesWon(unsigned int team)
{
    int series;
    int won;
    int lost;
    GetRivalSeries(team, &series, &won, &lost);
    return won;
}

// Whether a team is the best of its league in something. Of teams that are level, the first of the list
// leads.
int LeadsLeague(int team, int lead)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int league = manager->ReadLookupIntByKey(0, team);
    float average = 0.0f;
    float bestAverage = -99999.0f;
    int value = 0;
    int bestValue = -99999;
    int best = 0;
    cTeamList<130> teams;
    ListTeams(&teams, GetLeagueTeams(league) | TEAMS_IN_LEAGUES);
    teams.Rewind();
    int count = teams.GetCount();
    for (int i = 0; i < count; ++i) {
        int other = teams.GetPicked();
        switch (lead) {
        case kLeadWins:
            value = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, other, 1);
            break;
        case kLeadRuns:
            value = manager->GetTeamRuns(other);
            break;
        case kLeadFewestRunsAllowed:
            value = -manager->GetTeamRunsAllowed(other);
            break;
        case kLeadHomeWins:
            value = CountHomeWins(other);
            break;
        case kLeadRoadWins:
            value = CountRoadWins(other);
            break;
        case kLeadHomeRuns:
            value = manager->GetTeamHomeRuns(other, STATS_THIS_YEAR);
            break;
        case kLeadBattingAverage:
            average = manager->GetTeamBattingAverage(other, STATS_THIS_YEAR);
            break;
        case kLeadSteals:
            value = manager->GetTeamSteals(other, STATS_THIS_YEAR);
            break;
        case kLeadSaves:
            value = manager->GetTeamSaves(other, STATS_THIS_YEAR);
            break;
        case kLeadStrikeouts:
            value = manager->GetTeamStrikeouts(other, STATS_THIS_YEAR);
            break;
        case kLeadFewestErrors:
            value = -manager->GetTeamErrors(other, STATS_THIS_YEAR);
            break;
        case kLeadCompleteGames:
            value = manager->GetTeamCompleteGames(other, STATS_THIS_YEAR);
            break;
        case kLeadShutouts:
            value = manager->GetTeamShutouts(other, STATS_THIS_YEAR);
            break;
        }
        if (lead == kLeadBattingAverage) {
            if (average > bestAverage) {
                bestAverage = average;
                best = other;
            }
        } else if (value > bestValue) {
            bestValue = value;
            best = other;
        }
        teams.Step();
    }
    return best == team;
}

// The records of a team in the ten games before a game, at home, on the road and against each division
// of its league.
void GetTeamRecords(unsigned int team, unsigned int game, cTeamRecords* records)
{
    float share = 1.0f;
    GetTeamRecord(&records->mLastTen.mWins, &records->mLastTen.mLosses, &share, game, kSearchBackward,
                  team, kOpponentAny, NUM_TEAM_SIDES, 0, kNoDivision, 10);
    GetTeamRecord(&records->mHome.mWins, &records->mHome.mLosses, &share, 0, kSearchForward,
                  team, kOpponentAny, TEAM_HOME, 0, kNoDivision, 0);
    GetTeamRecord(&records->mRoad.mWins, &records->mRoad.mLosses, &share, 0, kSearchForward,
                  team, kOpponentAny, TEAM_AWAY, 0, kNoDivision, 0);
    int league = lbl_8061930C->ReadLookupIntByKey(0, team);
    GetTeamRecord(&records->mDivisions[0].mWins, &records->mDivisions[0].mLosses, &share, 0, kSearchForward,
                  team, kOpponentInDivision, NUM_TEAM_SIDES, 0, league == 0 ? 0 : 3, 0);
    GetTeamRecord(&records->mDivisions[1].mWins, &records->mDivisions[1].mLosses, &share, 0, kSearchForward,
                  team, kOpponentInDivision, NUM_TEAM_SIDES, 0, league == 0 ? 1 : 4, 0);
    GetTeamRecord(&records->mDivisions[2].mWins, &records->mDivisions[2].mLosses, &share, 0, kSearchForward,
                  team, kOpponentInDivision, NUM_TEAM_SIDES, 0, league == 0 ? 2 : 5, 0);
}

// Lists the teams of a set, in no order.
cTeamRanking::cTeamRanking(unsigned int teams)
{
    ListTeams(&mTeams, teams | TEAMS_IN_LEAGUES);
}

// The list destroys itself.
cTeamRanking::~cTeamRanking()
{
}

// One column of the database keeps the tier by strength, the one before it the tier by payroll.
void cTeamRanking::StoreTiers(int isStrength) const
{
    int count = mTeams.GetCount();
    cDatabaseTableManager* manager = lbl_8061930C;
    int size = count / kNumTiers;
    for (int i = 0; i < count; ++i) {
        int tier = i / size;
        manager->WriteLookupIntByKey(isStrength ? TEAM_STRENGTH_TIER : TEAM_PAYROLL_TIER, mTeams[i], tier);
    }
}

// The best share of games won first, of this season or the last one.
void cTeamRanking::SortByWins(int thisSeason)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int second = thisSeason ? 1 : 0;
    for (unsigned int i = 0; i < mTeams.GetCount(); ++i) {
        float value = manager->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, mTeams[i], second);
        mValues[i] = value;
    }
    Sort();
}

// The strongest first. The ratings give each team a rank, so the lowest number is the best.
void cTeamRanking::SortByStrength()
{
    DatabaseTeamRatings ratings;
    ratings.Load(kTeamLevelMajor);
    for (unsigned int i = 0; i < mTeams.GetCount(); ++i) {
        float value = float(ratings.GetOverallRank(mTeams[i]));
        mValues[i] = -value;
    }
    Sort();
}

// The highest payroll first. An organization pays for its team in the majors.
void cTeamRanking::SortByPayroll()
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < mTeams.GetCount(); ++i) {
        float value = manager->GetPayroll(manager->GetOrganization(mTeams[i]));
        mValues[i] = value;
    }
    Sort();
}

// The place of a team in the order. A team that is not in it is first when IsSpecialTeam accepts it and
// last otherwise.
unsigned int cTeamRanking::GetPlace(int team) const
{
    for (unsigned int i = 0; i < mTeams.GetCount(); ++i) {
        if (team == mTeams[i])
            return i;
    }
    if (IsSpecialTeam(team))
        return 0;
    return mTeams.GetCount();
}

// The sixth of the order a team is in, 0 for the best.
int cTeamRanking::GetTier(int team) const
{
    int size = (int)mTeams.GetCount() / kNumTiers;
    return (int)GetPlace(team) / size;
}

// Puts the teams with the highest values first.
void cTeamRanking::Sort()
{
    for (int i = 0; i < (int)mTeams.GetCount() - 1; ++i) {
        for (int j = i + 1; j < (int)mTeams.GetCount(); ++j) {
            if (mValues[j] > mValues[i]) {
                int team = mTeams[i];
                float value = mValues[i];
                mTeams.Set(i, mTeams[j]);
                mValues[i] = mValues[j];
                mTeams.Set(j, team);
                mValues[j] = value;
            }
        }
    }
}

// The last tier ends with the last team.
int cTeamRanking::GetLastTeam(int tier) const
{
    int size = (int)mTeams.GetCount() / kNumTiers;
    int index = (tier + 1) * size - 1;
    int last = mTeams.GetCount() - 1;
    int place;
    if (last < index)
        place = last;
    else
        place = index;
    return mTeams[place];
}

// The number of games in the majors' schedule tells how far the playoffs are: 20 with the first round,
// 34 with the second. The majors and Single-A play a round before the one that the other two levels
// start with.
int GetPlayoffRound(int level)
{
    cSeason* season = cSeason::Get();
    if (season->IsRegularSeason() == 1 || season->IsSpringTraining() == 1)
        return -1;
    if (season->IsPlayoffs() == 1 && season->ArePlayoffsOver() != 1) {
        int games = lbl_8061930C->CountGames(kTeamLevelMajor);
        if (games == 20) {
            if (level == kTeamLevelMajor || level == kTeamLevelA)
                return 0;
            return 1;
        }
        if (games == 34 && (level == kTeamLevelMajor || level == kTeamLevelA))
            return 1;
        return 2;
    }
    return 3;
}

// Whether a team is one of the four of an organization.
int IsAffiliate(unsigned int organization, unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        if (team == manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization))
            return 1;
    }
    return 0;
}

// The team of an organization at a level of play.
int GetAffiliate(int organization, unsigned int level)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    return manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
}

// The standings of a division. When its league plays two halves, those of the second half once it has
// begun, unless the first is asked for.
cDivisionStandings& GetDivisionStandings(int division, int isFirstHalf)
{
    if (HasDivisionHalves(division) == 1) {
        int level = GetDivisionLevel(division);
        cSplitSeasonStandings* standings = (cSplitSeasonStandings*)cSeason::Get()->GetStandings(level);
        if (!IsSecondHalf(level) || isFirstHalf == 1)
            return *standings->GetFirstHalf(division);
        return *standings->GetSecondHalf(division);
    }
    int level = GetDivisionLevel(division);
    return *cSeason::Get()->GetStandings(level)->GetDivision(division);
}

// The clubs of a division that won neither half of the season, for the wild card. Only one league
// has it, the others give 0.
cDivisionStandings* GetWildCardStandings(int division)
{
    if (HasDivisionWildCard(division) == 1) {
        int level = GetDivisionLevel(division);
        return ((cSplitSeasonStandings*)cSeason::Get()->GetStandings(level))->GetWildCard(division);
    }
    return 0;
}

// The race for the wild card in a league. Only the leagues of the majors and the first minor league
// have one.
cWildCardStandings* GetWildCardRace(int league)
{
    if (HasLeagueWildCard(league) == 1) {
        int level = GetLeagueLevel(league);
        return cSeason::Get()->GetStandings(level)->GetWildCardRace(league);
    }
    return 0;
}

// Whether a level that plays its season in two halves is in the second: the next game is past the
// middle of the schedule.
int IsSecondHalf(int level)
{
    if (level == kTeamLevelAA || level == kTeamLevelA) {
        int game = cSeason::Get()->mCalendar->FindGame(0, kSearchForward, kGameNotPlayed, level, 0,
                                                       kOpponentAny, NUM_TEAM_SIDES, 0, kNoDivision);
        if (game == kNoGame)
            return 1;
        return game + 1 > lbl_8061930C->CountGames(level) / 2;
    }
    return 0;
}

// Reads each player of the team, then finds how strong the team is at each position and what it needs.
void cTradeTeam::Load(unsigned int team, int day, int withInjured)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    cPickListOf<int, 250> players;
    if (withInjured) {
        ListTeamPlayers(&players, team);
    } else {
        ListRosterPlayers(&players, team);
        RemoveInjuredPlayers(&players, 0);
    }
    mDay = day;
    mTeam = team;
    mPlayerCount = players.GetCount();
    for (unsigned int i = 0; i < mPlayerCount; ++i) {
        int player = players[i];
        int row = manager->GetPlayerRow(player);
        int birthday = manager->ReadAuxiliaryIntByRow(1, row);
        int position = manager->ReadAuxiliaryIntByRow(5, row);
        mPlayers[i].mRow = row;
        mPlayers[i].mPlayer = player;
        mPlayers[i].mRating = GetPlayerOverall(player, 0);
        mPlayers[i].mInjury = manager->ReadAuxiliaryIntByRow(0x1E, row);
        mPlayers[i].mDaysHurt = manager->ReadAuxiliaryIntByRow(0x1F, row);
        mPlayers[i].mPosition = GetTradePosition(position);
        mPlayers[i].mAge = (unsigned int)(day - birthday) / 365;
        mPlayers[i].mDurability = manager->GetAuxiliaryNormalizedFieldByKey(0x12, player);
        mPlayers[i].mTradeRating = GetPlayerOverall(player, 0);
        mPlayers[i].mSalary = manager->GetSalary(manager->ReadAuxiliaryIntByRow(PLAYERATTRIB_SALARY, row));
        mPlayers[i].mContractYears = manager->ReadAuxiliaryIntByRow(0x19, row);
        mPlayers[i].mGrade = manager->ReadAuxiliaryIntByRow(0x16, row);
        mPlayers[i].mIsOnTradeBlock = 0;
        for (int j = 0; j <= 2; ++j) {
            if (manager->GetTradeBlockPlayer(team, j) == player) {
                mPlayers[i].mIsOnTradeBlock = 1;
                break;
            }
        }
    }
    for (int position = 0; position < kNumTradePositions; ++position)
        mStrengths[position] = GetStrength(position);
    FindNeeds();
}

// How strong the team is at a position: the average of its best six pitchers, best four outfielders or
// best player.
float cTradeTeam::GetStrength(int position) const
{
    float strength = 0.0f;
    switch (position) {
    case kTradePitcher:
        strength = GetAverageValue(kTradePitcher, 6);
        break;
    case kTradeOutfield:
        strength = GetAverageValue(kTradeOutfield, 4);
        break;
    default:
        strength = GetAverageValue(position, 1);
        break;
    }
    return strength;
}

// Finds the four weakest positions among pitcher, the infield positions and outfield.
void cTradeTeam::FindNeeds()
{
    for (int i = 0; i < kNumNeeds; ++i)
        mNeeds[i].mStrength = 1.0f;
    for (unsigned int position = 0; position <= kTradeOutfield; ++position) {
        for (unsigned int i = 0; i < kNumNeeds; ++i) {
            if (mStrengths[position] < mNeeds[i].mStrength) {
                for (unsigned int j = kNumNeeds - 1; j > i; --j) {
                    mNeeds[j].mStrength = mNeeds[j - 1].mStrength;
                    mNeeds[j].mPosition = mNeeds[j - 1].mPosition;
                }
                mNeeds[i].mStrength = mStrengths[position];
                mNeeds[i].mPosition = position;
                break;
            }
        }
    }
}

// The weights for the team with the lowest payroll and for the one with the highest. A rich team looks
// more at the rating.
static const cTradeWeights kLowPayrollWeights = {0.1f, 0.1f, 0.05f, 0.7f, 0.05f};
static const cTradeWeights kHighPayrollWeights = {0.05f, 0.05f, 0.05f, 0.8f, 0.05f};

// What a player is worth. Young and cheap players with a good rating are worth the most, and the payroll
// of the team decides how much each part counts.
float cTradeTeam::GetPlayerValue(int index, int tier) const
{
    float age = 1.0f - (mPlayers[index].mAge - 19.0f) * 0.04f;
    float salary = 1.0f - mPlayers[index].mSalary
                              / (lbl_8061930C->mSalaryBase + lbl_8061930C->mSalaryStep * 255.0f);
    float grade = mPlayers[index].mGrade * 0.25f;
    float rating = mPlayers[index].mTradeRating * mPlayers[index].mTradeRating;
    float other = 0.0f;
    float payroll = (5 - tier) * 0.2f;
    cTradeWeights weights;
    weights.mAge = kLowPayrollWeights.mAge + payroll * (kHighPayrollWeights.mAge - kLowPayrollWeights.mAge);
    weights.mSalary = kLowPayrollWeights.mSalary
                       + payroll * (kHighPayrollWeights.mSalary - kLowPayrollWeights.mSalary);
    weights.mGrade = kLowPayrollWeights.mGrade
                       + payroll * (kHighPayrollWeights.mGrade - kLowPayrollWeights.mGrade);
    weights.mRating = kLowPayrollWeights.mRating
                       + payroll * (kHighPayrollWeights.mRating - kLowPayrollWeights.mRating);
    weights.mOther = kLowPayrollWeights.mOther
                       + payroll * (kHighPayrollWeights.mOther - kLowPayrollWeights.mOther);
    float value = age * weights.mAge + salary * weights.mSalary + grade * weights.mGrade
                  + rating * weights.mRating;
    return value;
}

// The average value of the best players at a position. A player who is better than one in the list goes
// in before that one, and again before each later one, and the last of the list drops out each time.
float cTradeTeam::GetAverageValue(int position, unsigned int count) const
{
    unsigned int i = 0;
    float average = 0.0f;
    float values[25];
    cPickListBase<float> best(values, 25);
    int tier = lbl_8061930C->ReadLookupIntByKey(TEAM_PAYROLL_TIER, mTeam);
    unsigned int players = mPlayerCount;
    for (i = 0; i < players; ++i) {
        float value = GetPlayerValue(i, tier);
        if (mPlayers[i].mPosition == position) {
            unsigned int found = best.GetCount();
            if (found < count) {
                best.Append(value);
            } else {
                for (unsigned int j = 0; j < found; ++j) {
                    if (value > best[j]) {
                        best.Remove(found - 1);
                        best.InsertAt(j, value);
                    }
                }
            }
        }
    }
    for (i = 0; i < best.GetCount(); ++i)
        average += best[i];
    if (count)
        average /= count;
    else
        average = 0.0f;
    return average;
}

// Loads the team, then others of its level taken at random, until there are six or 127 tries are over.
// A team that finds no other gets the player's own team in the majors.
void cTradeTeams::Load(unsigned int team)
{
    cTeamList<130> allTeams;
    ListTeams(&allTeams, TEAMS_IN_LEAGUES | TEAMS_MAJORS);
    unsigned int i = 0;
    mCount = 0;
    int isKnown = 0;
    int day = lbl_8061930C->GetCurrentDay();
    mTeams[0].Load(team, day, 0);
    ++mCount;
    int storage[126];
    cPickListBase<int> others(storage, 126);
    others.Clear();
    cTeamList<130> teams;
    ListTeams(&teams, GetLevelTeams(lbl_8061930C->GetTeamLevel(team)) | TEAMS_IN_LEAGUES);
    for (i = 0; i < teams.GetCount(); ++i) {
        if (team != teams[i])
            others.Append(teams[i]);
    }
    unsigned int tries = 0;
    while (mCount <= 5) {
        ++tries;
        if (others.GetCount()) {
            int other = others[rand() % others.GetCount()];
            isKnown = 0;
            for (i = 0; i < mCount; ++i) {
                if (mTeams[i].GetID() == other) {
                    isKnown = 1;
                    break;
                }
            }
            if (!isKnown) {
                mTeams[mCount].Load(other, day, 0);
                ++mCount;
            }
        }
        if (!others.GetCount() || tries > 126) {
            if (mCount == 1) {
                unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
                mTeams[mCount].Load(lbl_8061930C->ReadPayloadIntByKey(0, organization), day, 0);
                ++mCount;
            }
            break;
        }
    }
}

// The team at a place.
cTradeTeam* cTradeTeams::GetTeam(int index)
{
    return &mTeams[index];
}

// Finds a team, or loads it over the last one.
cTradeTeam* cTradeTeams::FindTeam(unsigned int team)
{
    cTradeTeam* found = 0;
    unsigned int i = 0;
    for (i = 0; i < kMaxTeams; ++i) {
        if (mTeams[i].GetID() == team) {
            found = &mTeams[i];
            break;
        }
    }
    if (found == 0) {
        int day = lbl_8061930C->GetCurrentDay();
        cTradeTeam* last = &mTeams[kMaxTeams - 1];
        last->Load(team, day, 0);
        found = last;
    }
    return found;
}

// A relief pitcher counts as a pitcher, and each outfield position as outfield.
int GetTradePosition(int position)
{
    switch (position) {
    case POSITION_PITCHER:
    case POSITION_RELIEVER:
        return kTradePitcher;
    case POSITION_INFIELD:
        return kTradeInfield;
    case POSITION_UTILITY:
        return kTradeUtility;
    case POSITION_CATCHER:
        return kTradeCatcher;
    case POSITION_FIRST_BASE:
        return kTradeFirstBase;
    case POSITION_SECOND_BASE:
        return kTradeSecondBase;
    case POSITION_THIRD_BASE:
        return kTradeThirdBase;
    case POSITION_SHORTSTOP:
        return kTradeShortstop;
    case POSITION_LEFT_FIELD:
    case POSITION_CENTER_FIELD:
    case POSITION_RIGHT_FIELD:
    case POSITION_OUTFIELD:
        return kTradeOutfield;
    }
    return kTradePitcher;
}

// No offer yet.
cTradeOffers::cTradeOffers()
{
    mState = kNoOffer;
}

// Nothing to free.
cTradeOffers::~cTradeOffers()
{
}

// Clears the team the search stopped at.
void cTradeOffers::Start()
{
    ResetTradeSearch();
}

// Looks for an offer when the computer's teams may trade: not when the option is off, after the trade
// deadline or in the playoffs.
int cTradeOffers::Update()
{
    if (lbl_8061930C->GetSavedGameOptions()->mCpuInitiatedTrades != 1)
        return kNoOffer;
    cSeason* season = cSeason::Get();
    if ((lbl_8061930C->GetSavedGameOptions()->mTradeDeadline == 1 && season->IsTradeDeadlineOver())
        || season->IsPlayoffs() || season->mState == SEASON_STOPPED)
        return kNoOffer;
    if (FindTradeOffer(&season->mTradeOffer, 0))
        mState = kOfferWaiting;
    else
        mState = kNoOffer;
    return mState;
}

// The points of each goal in units of 25, and whether it gives them only once.
extern const unsigned char kGoalPoints[NUM_POINTS_GOALS];
extern const bool kIsOneTimeGoal[NUM_POINTS_GOALS];

// Frees nothing.
cPointsGame::~cPointsGame()
{
}

// Gives the points for a game that a player won or lost against the computer, if it was at full
// length and reached the ninth inning. A win over one of 16 clubs in its own ballpark gives more, and so
// does a win in the minor leagues.
int AwardGame(int side)
{
    cFullGamePoints game(side);
    cSeason::Get()->GetPoints()->SetDifficulty(game.mProfile, game.GetPlayer().mDifficulty);
    bool counts = true;
    counts = counts && game.mGame->mGame.GetState()->GetInning() > 7 && !game.GetPlayer().mIsComputer;
    counts = counts && game.GetOpponent().mIsComputer;
    counts = counts && game.mIsFullLength;
    if (!counts)
        return 0;
    int points = game.AwardBatting();
    points += game.AwardFielding();
    points += game.AwardPitching();
    points += game.AwardTeam();
    counts = counts
             && game.mGame->mGame.GetState()->GetTeam(side)->GetRuns()
                    > game.mGame->mGame.GetState()->GetTeam(side == 0)->GetRuns();
    if (!counts)
        return points;
    cPointsGoal* const goals[] = {
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_NYY, "NYY"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_BOS, "Bos"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_FLA, "Fla"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_HOU, "Hou"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_PHI, "Phi"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_LA, "LA"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_TEX, "Tex"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_MIN, "Min"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_ANA, "Ana"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_SF, "SF"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_SEA, "Sea"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_NYM, "NYM"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_TOR, "Tor"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_BAL, "Bal"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_CHC, "ChC"),
        new ((cMemHeap*)0x100) cBeatTeamGoal(&game, GOAL_BEAT_ATL, "Atl"),
        new ((cMemHeap*)0x100) cLevelGoal(&game, GOAL_MINORS_LEVEL_1, 1),
        new ((cMemHeap*)0x100) cLevelGoal(&game, GOAL_MINORS_LEVEL_2, 2),
        new ((cMemHeap*)0x100) cLevelGoal(&game, GOAL_MINORS_LEVEL_3, 3),
        0
    };
    points += AwardGoals(goals);
    DeleteGoals(goals);
    return points;
}

// Gives the points for what each batter did.
int cFullGamePoints::AwardBatting()
{
    int points = 0;
    unsigned int count = mPlayer.GetTeam()->mRosterCount;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned char row = i;
        bool counts = true;
        counts = counts && mPlayer.GetTeam()->GetBattingStat(BATTING_GAMES, row, STATS_THIS_GAME) > 0;
        counts = counts && mIsFullLength;
        if (counts) {
            float average = mPlayer.GetTeam()->GetBattingSplitAverage(BATTING_AVERAGE, row, ALL_STAT_SPLITS,
                                                                      STATS_THIS_GAME);
            int atBats = int(mPlayer.GetTeam()->GetBattingSplitAverage(BATTING_AT_BATS, row, ALL_STAT_SPLITS,
                                                                       STATS_THIS_GAME));
            int steals = mPlayer.GetTeam()->GetBattingStat(BATTING_STEALS, row, STATS_THIS_GAME);
            int triples = mPlayer.GetTeam()->GetBattingSplitStat(BATTING_TRIPLES, row, ALL_STAT_SPLITS,
                                                                 STATS_THIS_GAME);
            int homeRuns = mPlayer.GetTeam()->GetBattingSplitStat(BATTING_HOME_RUNS, row, ALL_STAT_SPLITS,
                                                                 STATS_THIS_GAME);
            cPointsGoal* const goals[] = {
                new ((cMemHeap*)0x100) cAverageGoal(this, GOAL_BAT_600, average, 0.6f, 2.0f, atBats),
                new ((cMemHeap*)0x100) cAverageGoal(this, GOAL_BAT_800, average, 0.8f, 2.0f, atBats),
                new ((cMemHeap*)0x100) cAverageGoal(this, GOAL_BAT_1000, average, 1.0f, 2.0f, atBats),
                new ((cMemHeap*)0x100) cCountedGoal(this, GOAL_GRAND_SLAM, row,
                    &cInGameTeam::GetGrandSlams),
                new ((cMemHeap*)0x100) cCountedGoal(this, GOAL_STEAL_HOME, row,
                    &cInGameTeam::GetStealsOfHome),
                new ((cMemHeap*)0x100) cReachGoal(this, GOAL_TWO_STEALS, steals, 2),
                new ((cMemHeap*)0x100) cReachGoal(this, GOAL_TWO_HOME_RUNS, homeRuns, 2),
                new ((cMemHeap*)0x100) cReachGoal(this, GOAL_TRIPLE, triples, 1),
                0
            };
            points += AwardGoals(goals);
            DeleteGoals(goals);
        }
    }
    return points;
}

// Gives the points for the runners each fielder threw out at home.
int cFullGamePoints::AwardFielding()
{
    int points = 0;
    unsigned int count = mPlayer.GetTeam()->mRosterCount;
    for (unsigned int i = 0; i < count; ++i) {
        unsigned char row = i;
        bool counts = true;
        counts = counts && mPlayer.GetTeam()->GetBattingStat(BATTING_GAMES, row, STATS_THIS_GAME) > 0;
        counts = counts && mIsFullLength;
        if (counts) {
            cPointsGoal* const goals[] = {
                new ((cMemHeap*)0x100) cCountedGoal(this, GOAL_THROW_OUT_AT_HOME, row,
                    &cInGameTeam::GetRunnersThrownOutAtHome),
                0
            };
            points += AwardGoals(goals);
            DeleteGoals(goals);
        }
    }
    return points;
}

// Gives the points for what each pitcher did.
int cFullGamePoints::AwardPitching()
{
    int points = 0;
    for (unsigned int i = 0; i < 25; ++i) {
        unsigned char row = i;
        bool counts = true;
        counts = counts && mManager->IsPitcher(mPlayer.GetTeam()->mPlayers.mEntries[row].mPlayerID);
        counts = counts && mPlayer.GetTeam()->GetPitchingStat(PITCHING_GAMES, row, STATS_THIS_GAME) > 0;
        counts = counts && mIsFullLength;
        if (counts) {
            cPointsGoal* const goals[] = {
                new ((cMemHeap*)0x100) cReachGoal(this, GOAL_COMPLETE_GAME,
                    mPlayer.GetTeam()->GetPitchingStat(PITCHING_COMPLETE_GAMES, row, STATS_THIS_GAME),
                    1),
                new ((cMemHeap*)0x100) cReachGoal(this, GOAL_TEN_STRIKEOUTS,
                    mPlayer.GetTeam()->GetPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS,
                                                              STATS_THIS_GAME),
                    10),
                new ((cMemHeap*)0x100) cReachGoal(this, GOAL_FIFTEEN_STRIKEOUTS,
                    mPlayer.GetTeam()->GetPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS,
                                                              STATS_THIS_GAME),
                    15),
                new ((cMemHeap*)0x100) cReachGoal(this, GOAL_TWENTY_STRIKEOUTS,
                    mPlayer.GetTeam()->GetPitchingSplitStat(PITCHING_STRIKEOUTS, row, ALL_STAT_SPLITS,
                                                              STATS_THIS_GAME),
                    20),
                new ((cMemHeap*)0x100) cShutoutGoal(this, GOAL_SHUTOUT,
                    mPlayer.GetTeam()->GetPitchingStat(PITCHING_SHUTOUTS, row, STATS_THIS_GAME), 1),
                new ((cMemHeap*)0x100) cNoHitterGoal(this, GOAL_NO_HITTER, row),
                new ((cMemHeap*)0x100) cPerfectGameGoal(this, GOAL_PERFECT_GAME, row),
                0
            };
            points += AwardGoals(goals);
            DeleteGoals(goals);
        }
    }
    return points;
}

// Gives the points for a home run showdown against the computer, by the batter who was beaten.
int AwardHomeRunShowdown(int side)
{
    cHomeRunShowdownPoints game(side);
    cSeason::Get()->GetPoints()->SetDifficulty(game.mProfile, game.GetPlayer().mDifficulty);
    bool counts = true;
    counts = counts && !game.GetPlayer().mIsComputer && game.GetOpponent().mIsComputer;
    counts = counts && game.mGame->OwnsConditions();
    counts = counts && game.mIsFullLength;
    if (!counts)
        return 0;
    int opponentID = game.mOpponent.mTeam->mPracticeHitterID;
    cPointsGoal* const goals[] = {
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_DOWD, "Jon", "Dowd", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BURNITZ, "Jeromy", "Burnitz",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_FINLEY, "Steve", "Finley",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_GONZALEZ, "Luis", "Gonzalez",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_ABREU, "Bobby", "Abreu", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BELTRAN, "Carlos", "Beltran",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BELTRE, "Adrian", "Beltre",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BLALOCK, "Hank", "Blalock",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_CABRERA, "Miguel", "Cabrera",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_CASTILLA, "Vinny", "Castilla",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_DUNN, "Adam", "Dunn", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_GLAUS, "Troy", "Glaus", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_LOWELL, "Mike", "Lowell",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_ALOU, "Moises", "Alou", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_CHAVEZ, "Eric", "Chavez",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_CHOI, "Hee Seop", "Choi",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_ORTIZ, "David", "Ortiz", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BURRELL, "Pat", "Burrell",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_DYE, "Jermaine", "Dye", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_EDMONDS, "Jim", "Edmonds",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_PUJOLS, "Albert", "Pujols",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_RODRIGUEZ, "Alex", "Rodriguez",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_THOME, "Jim", "Thome", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_SEXSON, "Richie", "Sexson",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_LOPEZ, "Javy", "Lopez", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_DELGADO, "Carlos", "Delgado",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_THOMAS, "Frank", "Thomas",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_GIAMBI, "Jason", "Giambi",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_SOSA, "Sammy", "Sosa", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BIGGIO, "Craig", "Biggio",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BAGWELL, "Jeff", "Bagwell",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_SHEFFIELD, "Gary", "Sheffield",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_PALMEIRO, "Rafael", "Palmeiro",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_RAMIREZ, "Manny", "Ramirez",
            opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_BOONE, "Bret", "Boone", opponentID),
        new ((cMemHeap*)0x100) cBeatPlayerGoal(&game, GOAL_SHOWDOWN_HELTON, "Todd", "Helton",
            opponentID),
        0
    };
    int points = AwardGoals(goals);
    DeleteGoals(goals);
    return points;
}

// A pitcher showdown gives no points. Returns 1 when it would count.
int AwardPitcherShowdown(int side)
{
    cPitcherShowdownPoints game(side);
    cSeason::Get()->GetPoints()->SetDifficulty(game.mProfile, game.GetPlayer().mDifficulty);
    bool counts = true;
    counts = counts && !game.GetPlayer().mIsComputer && game.GetOpponent().mIsComputer;
    counts = counts && game.mGame->OwnsConditions();
    counts = counts && game.mIsFullLength;
    if (!counts)
        return 0;
    return 1;
}

// Gives the points for what the players of a side did, whoever won and whoever the opponent was. The game
// need not reach the ninth inning, but one that was set to be short still gives none.
int AwardGameStatistics(int side)
{
    cFullGamePoints game(side);
    cSeason::Get()->GetPoints()->SetDifficulty(game.mProfile, game.GetPlayer().mDifficulty);
    return game.AwardStatistics();
}

// Gives the points for the batting minigame, by the level the player has reached and by the levels
// passed so far.
int AwardBattingMinigame()
{
    cFullGamePoints game(1);
    bool counts = true;
    counts = counts && game.mIsFullLength;
    counts = counts && game.mManager->GetStoredRowPayload(game.mProfile);
    if (!counts)
        return 0;
    cSeason::Get()->GetPoints()->SetDifficulty(game.mProfile, game.GetPlayer().mDifficulty);
    int level = game.mManager->GetStoredRowPayload(game.mProfile)->GetBestRound();
    cPointsGoal* const goals[] = {
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_BATTING_MINIGAME, level, 2, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_BATTING_MINIGAME + 1, level, 3, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_BATTING_MINIGAME + 2, level, 4, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_BATTING_MINIGAME + 3, level, 5, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_BATTING_MINIGAME + 4, level, 6, 100),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_BATTING_MINIGAME_COUNT + 4,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(0), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_BATTING_MINIGAME_COUNT + 3,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(1), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_BATTING_MINIGAME_COUNT + 2,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(2), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_BATTING_MINIGAME_COUNT + 1,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(3), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_BATTING_MINIGAME_COUNT,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(4), 1),
        0
    };
    int points = AwardGoals(goals);
    DeleteGoals(goals);
    return points;
}

// The same for the first pitching minigame.
int AwardPitchingMinigame1()
{
    cFullGamePoints game(0);
    bool counts = true;
    counts = counts && game.mIsFullLength;
    counts = counts && game.mManager->GetStoredRowPayload(game.mProfile);
    if (!counts)
        return 0;
    cSeason::Get()->GetPoints()->SetDifficulty(game.mProfile, game.GetPlayer().mDifficulty);
    int level = game.mManager->GetStoredRowPayload(game.mProfile)->GetBestRound();
    cPointsGoal* const goals[] = {
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_1, level, 2, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_1 + 1, level, 3, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_1 + 2, level, 4, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_1 + 3, level, 5, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_1 + 4, level, 6, 100),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_1_COUNT + 4,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(0), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_1_COUNT + 3,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(1), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_1_COUNT + 2,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(2), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_1_COUNT + 1,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(3), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_1_COUNT,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(4), 1),
        0
    };
    int points = AwardGoals(goals);
    DeleteGoals(goals);
    return points;
}

// The same for the second pitching minigame.
int AwardPitchingMinigame2()
{
    cFullGamePoints game(0);
    bool counts = true;
    counts = counts && game.mIsFullLength;
    counts = counts && game.mManager->GetStoredRowPayload(game.mProfile);
    if (!counts)
        return 0;
    cSeason::Get()->GetPoints()->SetDifficulty(game.mProfile, game.GetPlayer().mDifficulty);
    int level = game.mManager->GetStoredRowPayload(game.mProfile)->GetBestRound();
    cPointsGoal* const goals[] = {
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_2, level, 2, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_2 + 1, level, 3, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_2 + 2, level, 4, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_2 + 3, level, 5, 100),
        new ((cMemHeap*)0x100) cRangeGoal<int>(&game, GOAL_PITCHING_MINIGAME_2 + 4, level, 6, 100),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_2_COUNT + 4,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(0), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_2_COUNT + 3,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(1), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_2_COUNT + 2,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(2), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_2_COUNT + 1,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(3), 1),
        new ((cMemHeap*)0x100) cCountGoal(&game, GOAL_PITCHING_MINIGAME_2_COUNT,
            game.mManager->GetStoredRowPayload(game.mProfile)->IsPlaceNew(4), 1),
        0
    };
    int points = AwardGoals(goals);
    DeleteGoals(goals);
    return points;
}

// Gives the points for what the team did.
int cFullGamePoints::AwardTeam()
{
    int points = 0;
    cPointsGoal* const goals[] = {
        new ((cMemHeap*)0x100) cExtraInningGoal(this, GOAL_EXTRA_INNING_WIN),
        new ((cMemHeap*)0x100) cReachGoal(this, GOAL_TEN_RUNS, mPlayer.GetTeam()->GetRuns(), 10),
        new ((cMemHeap*)0x100) cReachGoal(this, GOAL_FOUR_TEAM_STEALS, mPlayer.GetTeam()->GetSteals(),
            4),
        0
    };
    points += AwardGoals(goals);
    DeleteGoals(goals);
    return points;
}

// A harder game gives more points.
int ScalePoints(int points, int difficulty)
{
    return points * (difficulty + 1);
}

// The points a goal gives at the lowest difficulty.
int GetGoalPoints(int goal)
{
    return goal >= 0 && goal < NUM_POINTS_GOALS ? kGoalPoints[goal] * 25 : 0;
}

// Whether a goal gives points each time and not only once for a profile.
bool IsRepeatableGoal(int goal)
{
    return goal >= 0 && goal < NUM_POINTS_GOALS ? !kIsOneTimeGoal[goal] : false;
}

// Gives the points for each goal of a list that was done and can still give some. Returns their sum.
int AwardGoals(cPointsGoal* const* goals)
{
    int points = 0;
    for (int i = 0; goals[i]; ++i) {
        cPointsGoal* goal = goals[i];
        bool counts = true;
        counts = counts && goal->mGame->mProfile != -1;
        counts = counts && goal->mGame->mIsFullLength;
        counts = counts
                 && (IsRepeatableGoal(goal->mGoal)
                     || !goal->mGame->mManager->TestRowBit(goal->mGame->mProfile, goal->mGoal));
        if (counts && goals[i]->IsDone()) {
            points += goals[i]->Award();
            goals[i]->Record();
        }
    }
    return points;
}

// Frees the goals of a list.
void DeleteGoals(cPointsGoal* const* goals)
{
    for (int i = 0; goals[i]; ++i)
        delete goals[i];
}

// Builds one of each kind.
DatabaseEmailInbox::DatabaseEmailInbox()
{
}

// The sixteen kinds destroy themselves.
DatabaseEmailInbox::~DatabaseEmailInbox()
{
}

// Empties the inbox and turns every kind on but fan mail.
void DatabaseEmailInbox::Reset()
{
    lbl_8061930C->ClearCompactRows();
    int kind;
    for (kind = 0; kind <= kEmailOwnerNews; ++kind)
        GetKind(kind)->Reset();
    for (kind = 0; kind <= kEmailOwnerNews; ++kind)
        SetBlocked(kind, 0);
    SetBlocked(kEmailFanMail, 1);
}

// Empties the inbox and drops every question, but leaves the kinds on or off.
void DatabaseEmailInbox::Clear()
{
    lbl_8061930C->ClearCompactRows();
    for (int kind = 0; kind <= kEmailOwnerNews; ++kind)
        GetKind(kind)->ClearSlots();
}

// Saves or loads what each kind keeps between days.
void DatabaseEmailInbox::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    for (int kind = 0; kind <= kEmailOwnerNews; ++kind)
        GetKind(kind)->Transfer(cursor, transfer);
}

// Turns one kind of email off or on.
void DatabaseEmailInbox::SetBlocked(unsigned int kind, unsigned int blocked)
{
    if (kind <= kEmailOwnerNews)
        GetKind(kind)->mBlocked = blocked;
}

// Whether the player turned this kind of email off.
unsigned int DatabaseEmailInbox::IsBlocked(unsigned int kind) const
{
    if (kind <= kEmailOwnerNews)
        return GetKind(kind)->mBlocked;
    return 0;
}

// Reports a trade between two teams.
void DatabaseEmailInbox::SendTrade(unsigned int firstPlayer, unsigned int firstTeam, unsigned int secondPlayer,
                                   unsigned int secondTeam)
{
    mTradeNews.SendTrade(firstPlayer, firstTeam, secondPlayer, secondTeam);
}

// Reports an injury in another organization.
void DatabaseEmailInbox::SendInjury(unsigned int player, unsigned int team, int injury, int days)
{
    mInjuryNews.SendInjury(player, team, injury, days);
}

// Reports a player that another team put on the trade block.
void DatabaseEmailInbox::SendTradeBlockPlayer(unsigned int player, unsigned int team)
{
    mTradeBlockNews.SendPlayer(player, team);
}

// Tells the player what the team is expected to do this season.
void DatabaseEmailInbox::SendGoals(unsigned int team, unsigned int strength)
{
    mTeamNews.SendGoals(team, strength);
}

// Greets the player at the start of a dynasty.
void DatabaseEmailInbox::SendWelcome(int isFirst)
{
    mTeamNews.SendWelcome(isFirst);
}

// Passes on one piece of news for the owner.
void DatabaseEmailInbox::SendOwnerNews(signed char code)
{
    mOwnerNews.SendNews(code);
}

// Whether a roll of a hundred falls under the given percentage.
int DatabaseEmailInbox::RollChance(int percent) const
{
    if (rand() % 100 < percent)
        return 1;
    return 0;
}

// Called when something happens in the season, with an event and the day. Each kind of email has
// its own days. The scouts and coaches have more advice as the season goes on, and little in April.
int DatabaseEmailInbox::Update(int event, int day)
{
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* manager = lbl_8061930C;
    cSeason* season = cSeason::Get();
    if (event == kEmailEventGamePlayed) {
        PackedCalendarDate today = GetDayDate(season->GetCurrentDay());
        if (today.month - 1 > 8 || lbl_80622DC4) {
            int isDynasty = lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE;
            if (mTeamNews.SendSeries(game->mGame.mState->GetTeam(0), game->mGame.mState->GetTeam(1), isDynasty))
                mFanMail.SendTeamLetter();
        }
    } else if (event == kEmailEventDay) {
        UpdateKinds(day);
    }
    if (event == kEmailEventNone || !season->IsRegularSeason())
        return 1;
    unsigned int organization = manager->GetLabelRowWord(0);
    cSeasonCalendar* calendar = season->mCalendar;
    unsigned int majorTeam = manager->ReadPayloadIntByKey(0, organization);
    unsigned int team1 = manager->ReadPayloadIntByKey(1, organization);
    unsigned int team2 = manager->ReadPayloadIntByKey(2, organization);
    unsigned int team3 = manager->ReadPayloadIntByKey(3, organization);
    PackedCalendarDate date = GetDayDate(day);
    int chances[12] = { 0, 0, 0, 0, 30, 40, 60, 80, 90, 0, 0, 0 };
    int month = date.month - 1;
    int chance = chances[month];
    int isApril = month == 3;
    switch (event) {
    case kEmailEventGamePlayed:
        date = GetDayDate(season->GetCurrentDay());
        if (date.month - 1 <= 7 || (date.month - 1 == 8 && date.day <= 14)) {
            mLeaderNews.SendGame(game->mGame.mState->GetTeam(0));
            mLeaderNews.SendGame(game->mGame.mState->GetTeam(1));
        }
        break;
    case kEmailEventDay:
        mScoutingReport.SendGameReport(day, majorTeam, 0);
        if (lbl_80622DC8)
            mFanMail.SendLetter();
        UpdateKinds(day);
        break;
    case kEmailEventMonday:
        if (!isApril)
            mPlayerReport.SendUnasked(organization, 0);
        if (RollChance(chance))
            mTradeAdvice.SendPlayer(organization);
        break;
    case kEmailEventWednesday:
        if (!isApril)
            mPlayerReport.SendUnasked(organization, 1);
        break;
    case kEmailEventFriday:
        if (RollChance(chance))
            mLineupAdvice.SendPlayer(organization, 1);
        if (RollChance(chance))
            mLineupAdvice.SendPlayer(organization, 0);
        if (!isApril)
            mPlayerReport.SendUnasked(organization, 2);
        break;
    case kEmailEventSunday:
        if (GetDayDate(season->GetCurrentDay()).month > 7)
            mPlayerAwards.SendAwards(majorTeam);
        break;
    case kEmailEventFifteenth:
        if (!isApril)
            mMoraleReport.CheckTeam(majorTeam);
        mTeamNews.SendRatingWarning(organization);
        if (RollChance(30))
            mFanMail.SendLetter();
        break;
    case kEmailEventTwentieth:
        if (!isApril) {
            mMoraleReport.CheckTeam(team1);
            mRosterAdvice.SendPromotion(organization);
        }
        break;
    case kEmailEventMonthEnd: {
        unsigned int allStarGame = calendar->FindAllStarGame(0);
        if (allStarGame != -1 && calendar->FindFirstGame(season->GetCurrentDay(), 0) > allStarGame
            && GetDayDate(season->GetCurrentDay()).month <= 7)
            mPlayerAwards.SendAwards(majorTeam);
        if (!isApril) {
            mRosterAdvice.SendDemotion(organization);
            mMoraleReport.CheckTeam(team2);
        }
        mDisabledListAdvice.CheckTeam(majorTeam);
        mDisabledListAdvice.CheckTeam(team1);
        mDisabledListAdvice.CheckTeam(team2);
        mDisabledListAdvice.CheckTeam(team3);
        if (date.month >= 4 && date.month <= 8) {
            mMinorsReport.SendHitters(organization);
            mMinorsReport.SendPitchers(organization);
        }
        break;
    }
    }
    return 1;
}

// Removes the emails that were read and have run out.
void DatabaseEmailInbox::RemoveExpired(unsigned int day)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int row = manager->CountCompactRows() - 1; row >= 0; --row) {
        const DatabaseCompactRow* email = manager->GetCompactRow(row);
        if (email->mTiming.mExpiry != 0 && email->mTiming.mExpiry <= day)
            manager->RemoveCompactRow(row);
    }
}

// An email that was read stays for two more weeks.
void DatabaseEmailInbox::SetReadExpiry(unsigned int row)
{
    DatabaseCompactRow* email = lbl_8061930C->GetCompactRow(row);
    if (email)
        email->SetExpiry(cSeason::Get()->GetCurrentDay() + 14);
}

// Lets each kind answer the questions the player asked.
void DatabaseEmailInbox::UpdateKinds(int day)
{
    for (int kind = 0; kind <= kEmailOwnerNews; ++kind)
        GetKind(kind)->Update(day);
}

// Asks one kind of email for a report, as of today.
void DatabaseEmailInbox::Ask(unsigned int kind, int slot, int choice)
{
    if (kind <= kEmailOwnerNews)
        GetKind(kind)->Ask(slot, lbl_8061930C->GetCurrentDay(), choice);
}

// Finds the same one without changing it.
const DatabaseEmailKind* DatabaseEmailInbox::GetKind(int kind) const
{
    return const_cast<DatabaseEmailInbox*>(this)->GetKind(kind);
}

// Finds a kind of email by its number.
DatabaseEmailKind* DatabaseEmailInbox::GetKind(int kind)
{
    switch (kind) {
    case kEmailTradeNews:
        return &mTradeNews;
    case kEmailTradeAdvice:
        return &mTradeAdvice;
    case kEmailTeamNews:
        return &mTeamNews;
    case kEmailLineupAdvice:
        return &mLineupAdvice;
    case kEmailInjuryNews:
        return &mInjuryNews;
    case kEmailMinorsReport:
        return &mMinorsReport;
    case kEmailDisabledListAdvice:
        return &mDisabledListAdvice;
    case kEmailPlayerReport:
        return &mPlayerReport;
    case kEmailRosterAdvice:
        return &mRosterAdvice;
    case kEmailScoutingReport:
        return &mScoutingReport;
    case kEmailFanMail:
        return &mFanMail;
    case kEmailLeaderNews:
        return &mLeaderNews;
    case kEmailMoraleReport:
        return &mMoraleReport;
    case kEmailTradeBlockNews:
        return &mTradeBlockNews;
    case kEmailOwnerNews:
        return &mOwnerNews;
    case kEmailPlayerAwards:
        return &mPlayerAwards;
    default:
        return &mScoutingReport;
    }
}

// Picks the potential of the player an email is about. A staff member with a high skill is
// more likely to notice the players who stand out.
int DatabaseEmailKind::PickBySkill(int skill) const
{
    switch (RollSkill(skill, RandomFraction())) {
    case 0:
    case 4:
        return rand() % 3;
    case 1:
    case 3:
        return rand() % 3 + 1;
    case 2:
        return rand() % 3 + 2;
    }
    return 2;
}

// Takes players out of the list at random until one is found that this kind of email has not
// been about yet. Returns 0 if there is none.
unsigned int DatabaseEmailKind::PickPlayer(cPickList<int>& players, int kind) const
{
    if (players.GetCount() != 0) {
        unsigned int player;
        int isFound = 0;
        do {
            player = players.RemoveAt(rand() % players.GetCount());
            if (!WasPlayerEmailed(player, kind))
                isFound = 1;
        } while (!isFound && players.GetCount() != 0);
        if (isFound)
            return player;
    }
    return 0;
}

// Tests whether the player is on one of the four teams of an organization.
int DatabaseEmailKind::IsPlayerInOrganization(unsigned int player, unsigned int team) const
{
    cPlayerList<120> players;
    ListOrganizationPlayers(&players, team);
    unsigned int count = players.GetCount();
    players.First();
    for (unsigned int i = 0; i < count; ++i) {
        if (players.Get() == player)
            return 1;
        players.Step();
    }
    return 0;
}

// Has nothing of its own to set up.
DatabaseEmailPlayerAwards::DatabaseEmailPlayerAwards()
{
}

// Sends the best pitcher and the best player of the league the team plays in.
void DatabaseEmailPlayerAwards::SendAwards(unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int level = manager->GetTeamLevel(team);
    int league = lbl_8061930C->ReadLookupIntByKey(0, team);
    if (level == 0 && !mBlocked) {
        cTeamList<130> teams;
        if (league == 0)
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_AMERICAN_LEAGUE);
        else if (league == 1)
            ListTeams(&teams, TEAMS_IN_LEAGUES | TEAMS_NATIONAL_LEAGUE);
        cSeasonAwards* awards = cSeason::Get()->GetAwards();
        float value;
        unsigned int pitcher = awards->PickCyYoung(&teams, 1, &value);
        unsigned int player = awards->PickMVP(&teams, 1, &value);
        int role = GetPitcherRole(player);
        float average = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, pitcher, STATS_THIS_YEAR);
        short strikeouts = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, pitcher, STATS_THIS_YEAR,
                                                         ALL_STAT_SPLITS);
        {
            DatabasePackedCodesRow email(GetKind(), pitcher, (short)(average * 1000.0f), 0, 0, strikeouts, 0, 1,
                                         0);
            Send(&email, 0, 0, 0);
        }
        if (manager->IsPitcher(player)) {
            float average = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, STATS_THIS_YEAR);
            short strikeouts = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, STATS_THIS_YEAR,
                                                             ALL_STAT_SPLITS);
            DatabasePackedCodesRow email(GetKind(), player, (short)(average * 1000.0f), strikeouts, 0,
                                         (signed char)role, 0, 0, 0, 0);
            Send(&email, 0, 0, 0);
        } else {
            int runs = manager->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, STATS_THIS_YEAR, ALL_STAT_SPLITS);
            short homeRuns = manager->GetBattingSplitStat(BATTING_HOME_RUNS, player, STATS_THIS_YEAR, ALL_STAT_SPLITS);
            DatabasePackedCodesRow email(GetKind(), player, (short)runs, homeRuns, 0, (signed char)role, 0, 0,
                                         0, 0);
            Send(&email, 0, 0, 0);
        }
    }
}

// Has a text for the best pitcher, and one each for a hitter and a pitcher who is the best player.
int DatabaseEmailPlayerAwards::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    switch (GetCode(email)) {
    case 0:
        text.mSender = 0x1D5A;
        text.mSubject = 0x1D77;
        if (reader.mEmail.GetCodeX() == 0)
            text.mBody = 0x1E31;
        else
            text.mBody = 0x1E32;
        break;
    case 1:
        text.mSender = 0x1D5A;
        text.mSubject = 0x1D78;
        text.mBody = 0x1E33;
        break;
    }
    return PickText(part, text);
}

// Gives this kind its own reason when the button cannot be used.
int DatabaseEmailPlayerAwards::CheckAction(const DatabaseCompactRow& email) const
{
    int result = DatabaseEmailKind::CheckAction(email);
    if (result == 1)
        return 4;
    return result;
}

// Which award the email is about.
int DatabaseEmailPlayerAwards::GetCode(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    return reader.mEmail.GetCodeV();
}

// Has nothing of its own to set up.
DatabaseEmailTeamNews::DatabaseEmailTeamNews()
{
}

// Whether the goals for the season are still in the inbox.
int DatabaseEmailTeamNews::WereGoalsSent() const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int row = manager->CountCompactRows() - 1; row >= 0; --row) {
        const DatabaseCompactRow* email = manager->GetCompactRow(row);
        DatabaseEmailReader reader(*email);
        int kind = email->GetKind();
        int code = reader.mEmail.GetCodeV();
        if (kind == kEmailTeamNews && code == 1)
            return 1;
    }
    return 0;
}

// Sends the goals for the season, which depend on how strong the team is. Sent once per inbox, in
// dynasty mode only.
void DatabaseEmailTeamNews::SendGoals(unsigned int team, unsigned int strength)
{
    if (!WereGoalsSent() && lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE) {
        DatabasePackedCodesRow email(GetKind(), team, strength, 0, 0, 0, 0, 1, 0);
        Send(&email, 0, 0, 0);
    }
}

// Two emails greet the player. The second is sent only while one of the settings is on.
void DatabaseEmailTeamNews::SendWelcome(int isFirst)
{
    if (lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE) {
        DatabasePackedCodesRow email(GetKind(), 0, 0, 0, (signed char)isFirst, 0, 0, 0, 0);
        Send(&email, 0, 0, 0);
    }
}

// Warns the player when the manager rating, from 0 to 10, has dropped to 2 or less.
void DatabaseEmailTeamNews::SendRatingWarning(unsigned int team)
{
    if (lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE) {
        int rating = GetManagerRating();
        if (rating <= 2) {
            DatabasePackedCodesRow email(GetKind(), team, (unsigned int)rating, 0, 0, 0, 0, 2, 0);
            Send(&email, 0, 0, 0);
        }
    }
}

// Whether news with these codes is still in the inbox.
int DatabaseEmailTeamNews::WasSent(int code, int first, int second) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    for (int row = manager->CountCompactRows() - 1; row >= 0; --row) {
        const DatabaseCompactRow* email = manager->GetCompactRow(row);
        DatabaseEmailReader reader(*email);
        int kind = email->GetKind();
        int codeX = reader.mEmail.GetCodeX();
        int codeV = reader.mEmail.GetCodeV();
        int codeY = reader.mEmail.GetCodeY();
        if (kind == kEmailTeamNews && codeV == code && codeX == first && codeY == second)
            return 1;
    }
    return 0;
}

// Tells the player that his team won the championship, or lost its last series.
int DatabaseEmailTeamNews::SendSeries(cInGameTeam* first, cInGameTeam* second, int isDynasty)
{
    if (cSeason::Get()->IsPlayoffs() || lbl_80622DC4) {
        unsigned int team = first->mRecord.mKey;
        cDatabaseTableManager* manager = lbl_8061930C;
        unsigned int otherTeam = second->mRecord.mKey;
        unsigned int organization = manager->GetLabelRowWord(0);
        int level = manager->GetTeamLevel(team);
        int winsNeeded;
        if (manager->ReadLookupIntByKey(0, team) == 6)
            winsNeeded = 7;
        else
            winsNeeded = level != 0 ? 6 : 11;
        unsigned int winner = 0;
        unsigned int loser = 0;
        int wins = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1);
        int otherWins = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, otherTeam, 1);
        if (wins >= winsNeeded) {
            winner = team;
            loser = otherTeam;
        } else if (otherWins >= winsNeeded) {
            winner = otherTeam;
            loser = team;
        }
        if (winner || lbl_80622DC4) {
            manager->ReadPayloadIntByKey(0, organization);
            if (!IsAffiliate(organization, team)) {
                if (!IsAffiliate(organization, otherTeam))
                    return 0;
                team = otherTeam;
            }
            if (team == winner || lbl_80622DC4) {
                if (WasSent(3, 0, level))
                    return 0;
                DatabasePackedCodesRow email(GetKind(), team, 0u, 0u, 0, (signed char)level, 0, 3, 0);
                Send(&email, 0, 0, 0);
                if (level == 0)
                    return 1;
            }
            if ((team == loser || lbl_80622DC4) && level == 0 && !WasSent(3, 1, level)) {
                DatabasePackedCodesRow email(GetKind(), team, 0u, 0u, 1, (signed char)level, 0, 3, 0);
                Send(&email, 0, 0, 0);
            }
        }
    }
    return 0;
}

// Picks the text by the piece of news, then by what it says. Some texts change with the day.
int DatabaseEmailTeamNews::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    switch (GetCode(email)) {
    case 0:
        if (reader.mEmail.GetCodeX() == 0) {
            text.mSender = 0x1D58;
            text.mSubject = 0x1D9E;
            text.mBody = 0x1E6B;
        } else {
            text.mSender = 0x1D58;
            text.mSubject = 0x1D9D;
            text.mBody = 0x1E6A;
        }
        break;
    case 1: {
        text.mSender = 0x1D55;
        int subjects[2] = { 0x1D94, 0x1D95 };
        text.mSubject = subjects[email.GetDay() % 2];
        if (reader.mEmail.GetSecondWord() == 0)
            text.mBody = 0x1E5A;
        else if (reader.mEmail.GetSecondWord() == 1)
            text.mBody = 0x1E59;
        else if (reader.mEmail.GetSecondWord() == 2)
            text.mBody = 0x1E5B;
        else if (reader.mEmail.GetSecondWord() == 3)
            text.mBody = 0x1E58;
        else
            text.mBody = 0x1E57;
        break;
    }
    case 2:
        text.mSender = 0x1D55;
        text.mSubject = 0x1D71;
        text.mBody = 0x1E29;
        break;
    case 3: {
        int codeX = reader.mEmail.GetCodeX();
        int codeY = reader.mEmail.GetCodeY();
        if (codeX == 0) {
            if (codeY == 0) {
                text.mSender = 0x1D55;
                if (lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE) {
                    int subjects[2] = { 0x1D97, 0x1D9A };
                    int bodies[5] = { 0x1E61, 0x1E62, 0x1E63, 0x1E64, 0x1E65 };
                    text.mSubject = subjects[email.GetDay() % 2];
                    text.mBody = bodies[email.GetDay() % 5];
                } else {
                    text.mSender = 0x5D97;
                    text.mSubject = 0x5D96;
                    text.mBody = 0x5D95;
                }
            } else {
                int bodies[2] = { 0x1E66, 0x1E67 };
                text.mSender = 0x1D55;
                text.mSubject = 0x1D9B;
                text.mBody = bodies[email.GetDay() % 2];
            }
        } else {
            int bodies[2] = { 0x1E68, 0x1E69 };
            text.mSender = 0x1D55;
            text.mSubject = 0x1D9C;
            text.mBody = bodies[email.GetDay() % 2];
        }
        break;
    }
    }
    return PickText(part, text);
}

// Which piece of news the email is.
int DatabaseEmailTeamNews::GetCode(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    return reader.mEmail.GetCodeV();
}

// Looks for a player who is hurt for more than two weeks but is not on a disabled list yet.
void DatabaseEmailDisabledListAdvice::CheckTeam(unsigned int team)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int staff = 0;
    int level = manager->GetTeamLevel(team);
    if (cFESettings::Get()->IsOwner())
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_TRAINER), lbl_8061930C->GetLabelRowWord(0));
    int count = manager->CountTeamPlayers(team);
    for (int i = 0; i < count; ++i) {
        unsigned int player = manager->GetTeamPlayer(team, i);
        int injury = manager->ReadAuxiliaryIntByKey(0x1E, player);
        if (injury) {
            if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player) <= 1)
                return;
            int days = manager->ReadAuxiliaryIntByKey(0x1F, player) - 1;
            if (days > 15 && !WasPlayerEmailed(player, kEmailDisabledListAdvice)) {
                for (int list = 0; list < NUM_DISABLED_LISTS; ++list) {
                    if (manager->IsDisabledPlayer(team, list, player))
                        return;
                }
                DatabasePackedCodesRow email(GetKind(), player, (short)days, 0, staff, (short)injury,
                                             (signed char)level, 0, 0);
                Send(&email, 0, 0, 0);
            }
        }
    }
}

// In owner mode the email comes from a named member of the staff.
void DatabaseEmailDisabledListAdvice::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                                    int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 4, text);
    }
}

// Always has the same text.
int DatabaseEmailDisabledListAdvice::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    text.mSender = 0x5BCF;
    text.mSubject = 0x1D69;
    text.mBody = 0x1E20;
    return PickText(part, text);
}

// The button works only while the player still has that injury.
int DatabaseEmailDisabledListAdvice::CheckAction(const DatabaseCompactRow& email) const
{
    int result = DatabaseEmailKind::CheckAction(email);
    if (result != 1)
        return result;
    DatabaseEmailReader reader(email);
    return CheckInjury(reader.GetPlayer(), reader.mEmail.GetInjury());
}

// Sent for injuries of more than five days, and only for good players of other organizations. The
// email also carries whether the player is out for the rest of the season, or of spring training.
void DatabaseEmailInjuryNews::SendInjury(unsigned int player, unsigned int team, int injury, int days)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    if (mBlocked)
        return;
    int level = manager->GetTeamLevel(team);
    unsigned int staff = 0;
    if (cFESettings::Get()->IsOwner())
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(level == 0 ? 6 : 7),
                                                        lbl_8061930C->GetLabelRowWord(0));
    if (days > 5) {
        int code = 0;
        if (injury != 0x31) {
            int day = cSeason::Get()->GetCurrentDay();
            if (days >= cSeason::Get()->mCalendar->GetLastDay() - day) {
                code = 1;
                if (cSeason::Get()->IsSpringTraining())
                    code = 2;
            }
        }
        unsigned int row = manager->GetLabelRowWord(0);
        if (team != manager->ReadPayloadIntByKey(0, row) && team != manager->ReadPayloadIntByKey(1, row)
            && team != manager->ReadPayloadIntByKey(2, row) && team != manager->ReadPayloadIntByKey(3, row)
            && manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, player) > 1) {
            signed char teamRow = manager->GetTeamRow(team);
            DatabasePackedCodesRow email(GetKind(), player, days, teamRow, staff, injury, (signed char)level,
                                         code, 0);
            Send(&email, 0, 0, 0);
        }
    }
}

// One picture for major league injuries and one for the others, like the sender.
int DatabaseEmailInjuryNews::GetPicture(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    if (reader.mEmail.GetCodeU() == 0)
        return 0xD;
    return 0xE;
}

// In owner mode the email comes from a named scout.
void DatabaseEmailInjuryNews::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                            int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 3, text);
    }
}

// One injury has a text of its own. The others have three, by the day, and other bodies when the
// player is out for the rest of the season.
int DatabaseEmailInjuryNews::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    if (reader.mEmail.GetInjury() == 0x31) {
        text.mSubject = 0x1D84;
        text.mBody = 0x1E40;
    } else {
        DatabaseEmailText texts[3] = {
            { 0x5C51, 0x1D6A, 0x1E3D },
            { 0x5C51, 0x1D82, 0x1E3E },
            { 0x5C51, 0x1D83, 0x1E3F },
        };
        text = texts[email.GetDay() % 3];
        if (reader.mEmail.GetCodeV() == 1) {
            switch (text.mBody) {
            case 0x1E3D:
                text.mBody = 0x5D04;
                break;
            case 0x1E3E:
                text.mBody = 0x5D05;
                break;
            case 0x1E3F:
                text.mBody = 0x5D06;
                break;
            }
        } else if (reader.mEmail.GetCodeV() == 2) {
            switch (text.mBody) {
            case 0x1E3D:
                text.mBody = 0x5D10;
                break;
            case 0x1E3E:
                text.mBody = 0x5D11;
                break;
            case 0x1E3F:
                text.mBody = 0x5D12;
                break;
            }
        }
    }
    if (reader.mEmail.GetCodeU() == 0)
        text.mSender = 0x5C51;
    else
        text.mSender = 0x5C52;
    return PickText(part, text);
}

// The button works only while the player still has that injury.
int DatabaseEmailInjuryNews::CheckAction(const DatabaseCompactRow& email) const
{
    int result = DatabaseEmailKind::CheckAction(email);
    if (result != 1)
        return result;
    DatabaseEmailReader reader(email);
    return CheckInjury(reader.GetPlayer(), reader.mEmail.GetInjury());
}

// Has nothing of its own to set up.
DatabaseEmailMinorsReport::DatabaseEmailMinorsReport()
{
}

// Reports the pitcher with the most strikeouts on each of the three farm teams.
void DatabaseEmailMinorsReport::SendPitchers(unsigned int organization)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerList<40> playersAAA;
    cPlayerList<40> playersAA;
    cPlayerList<40> playersA;
    unsigned int teamAAA = manager->ReadPayloadIntByKey(1, organization);
    unsigned int teamAA = manager->ReadPayloadIntByKey(2, organization);
    unsigned int teamA = manager->ReadPayloadIntByKey(3, organization);
    ListPitchers(&playersAAA, teamAAA);
    SortByPitchingAverage(playersAAA, PITCHING_EARNED_RUN_AVERAGE, STATS_AAA, 0);
    SortByPitchingSplit(playersAAA, PITCHING_STRIKEOUTS, STATS_AAA, ALL_STAT_SPLITS, 1);
    playersAAA.Rewind();
    int totalAAA = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, playersAAA.Get(), STATS_AAA, ALL_STAT_SPLITS);
    float averageAAA = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, playersAAA.Get(), STATS_AAA);
    ListPitchers(&playersAA, teamAA);
    SortByPitchingAverage(playersAA, PITCHING_EARNED_RUN_AVERAGE, STATS_AA, 0);
    SortByPitchingSplit(playersAA, PITCHING_STRIKEOUTS, STATS_AA, ALL_STAT_SPLITS, 1);
    playersAA.Rewind();
    int totalAA = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, playersAA.Get(), STATS_AA, ALL_STAT_SPLITS);
    float averageAA = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, playersAA.Get(), STATS_AA);
    ListPitchers(&playersA, teamA);
    SortByPitchingAverage(playersA, PITCHING_EARNED_RUN_AVERAGE, STATS_A, 0);
    SortByPitchingSplit(playersA, PITCHING_STRIKEOUTS, STATS_A, ALL_STAT_SPLITS, 1);
    playersA.Rewind();
    int totalA = manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, playersA.Get(), STATS_A, ALL_STAT_SPLITS);
    float averageA = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, playersA.Get(), STATS_A);
    unsigned int player = playersAAA.Get();
    int role = GetPitcherRole(player);
    DatabasePackedCodesRow emailAAA(GetKind(), player, (short)(averageAAA * 1000.0f), (short)totalAAA,
                                 GetStaffMember(organization, 0, 1), (signed char)role, 1, 0, 0, 0);
    Send(&emailAAA, 0, 0, 0);
    player = playersAA.Get();
    role = GetPitcherRole(player);
    DatabasePackedCodesRow emailAA(GetKind(), player, (short)(averageAA * 1000.0f), (short)totalAA,
                                 GetStaffMember(organization, 0, 2), (signed char)role, 2, 0, 0, 0);
    Send(&emailAA, 0, 0, 0);
    player = playersA.Get();
    role = GetPitcherRole(player);
    DatabasePackedCodesRow emailA(GetKind(), player, (short)(averageA * 1000.0f), (short)totalA,
                                 GetStaffMember(organization, 0, 3), (signed char)role, 3, 0, 0, 0);
    Send(&emailA, 0, 0, 0);
}

// Reports the hitter with the most home runs on each of the three farm teams.
void DatabaseEmailMinorsReport::SendHitters(unsigned int organization)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerList<40> playersAAA;
    cPlayerList<40> playersAA;
    cPlayerList<40> playersA;
    unsigned int teamAAA = manager->ReadPayloadIntByKey(1, organization);
    unsigned int teamAA = manager->ReadPayloadIntByKey(2, organization);
    unsigned int teamA = manager->ReadPayloadIntByKey(3, organization);
    ListTeamPlayers(&playersAAA, teamAAA);
    SortByBattingAverage(playersAAA, BATTING_AVERAGE, STATS_AAA, ALL_STAT_SPLITS, 1);
    SortByBattingSplit(playersAAA, BATTING_HOME_RUNS, STATS_AAA, ALL_STAT_SPLITS, 1);
    playersAAA.Rewind();
    int totalAAA = manager->GetBattingSplitStat(BATTING_HOME_RUNS, playersAAA.Get(), STATS_AAA, ALL_STAT_SPLITS);
    float averageAAA = manager->GetBattingAverage(BATTING_AVERAGE, playersAAA.Get(), STATS_AAA, ALL_STAT_SPLITS);
    ListTeamPlayers(&playersAA, teamAA);
    SortByBattingAverage(playersAA, BATTING_AVERAGE, STATS_AA, ALL_STAT_SPLITS, 1);
    SortByBattingSplit(playersAA, BATTING_HOME_RUNS, STATS_AA, ALL_STAT_SPLITS, 1);
    playersAA.Rewind();
    int totalAA = manager->GetBattingSplitStat(BATTING_HOME_RUNS, playersAA.Get(), STATS_AA, ALL_STAT_SPLITS);
    float averageAA = manager->GetBattingAverage(BATTING_AVERAGE, playersAA.Get(), STATS_AA, ALL_STAT_SPLITS);
    ListTeamPlayers(&playersA, teamA);
    SortByBattingAverage(playersA, BATTING_AVERAGE, STATS_A, ALL_STAT_SPLITS, 1);
    SortByBattingSplit(playersA, BATTING_HOME_RUNS, STATS_A, ALL_STAT_SPLITS, 1);
    playersA.Rewind();
    int totalA = manager->GetBattingSplitStat(BATTING_HOME_RUNS, playersA.Get(), STATS_A, ALL_STAT_SPLITS);
    float averageA = manager->GetBattingAverage(BATTING_AVERAGE, playersA.Get(), STATS_A, ALL_STAT_SPLITS);
    DatabasePackedCodesRow emailAAA(GetKind(), playersAAA.Get(), (short)(averageAAA * 1000.0f), (short)totalAAA,
                                 GetStaffMember(organization, 0, 1), 0, 1, 0, 0, 0);
    Send(&emailAAA, 0, 0, 0);
    DatabasePackedCodesRow emailAA(GetKind(), playersAA.Get(), (short)(averageAA * 1000.0f), (short)totalAA,
                                 GetStaffMember(organization, 0, 2), 0, 2, 0, 0, 0);
    Send(&emailAA, 0, 0, 0);
    DatabasePackedCodesRow emailA(GetKind(), playersA.Get(), (short)(averageA * 1000.0f), (short)totalA,
                                 GetStaffMember(organization, 0, 3), 0, 3, 0, 0, 0);
    Send(&emailA, 0, 0, 0);
}

// Pitchers have two texts, by the day, and hitters one.
int DatabaseEmailMinorsReport::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    bool isPitcher = reader.mEmail.GetCodeX() != 0;
    if (isPitcher) {
        DatabaseEmailText texts[2] = {
            { 0x1D5F, 0x1D6E, 0x1E41 },
            { 0x1D5F, 0x1D85, 0x1E42 },
        };
        text = texts[email.GetDay() % 2];
    } else {
        text.mSender = 0x1D5F;
        text.mSubject = 0x1D6F;
        text.mBody = 0x1E43;
    }
    return PickText(part, text);
}

// In owner mode the email comes from a named manager.
void DatabaseEmailMinorsReport::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                              int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 0, text);
    }
}

// Has nothing of its own to set up.
DatabaseEmailRosterAdvice::DatabaseEmailRosterAdvice()
{
}

// Suggests sending down a player of the top three teams who is doing badly.
void DatabaseEmailRosterAdvice::SendDemotion(unsigned int organization)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    cPlayerList<40> players;
    cPlayerList<120> allPlayers;
    int potential;
    if (cFESettings::Get()->IsDynasty()) {
        potential = PickWeighted(0, 1, 2, 0.6f, 0.3f, 0.1f);
    } else {
        unsigned int firstStaff = GetStaffMember(organization, 0, 0);
        unsigned int secondStaff = GetStaffMember(organization, 0, 1);
        int skill = (int)((lbl_8061930C->ReadTable0IntByKey(0x12, firstStaff)
                           + lbl_8061930C->ReadTable0IntByKey(0x15, firstStaff)
                           + lbl_8061930C->ReadTable0IntByKey(0x12, secondStaff)
                           + lbl_8061930C->ReadTable0IntByKey(0x15, secondStaff))
                          * 0.25f);
        switch (RollSkill(skill, RandomFraction())) {
        case 0:
            potential = 4;
            break;
        case 1:
            potential = 2;
            break;
        case 2:
            potential = 0;
            break;
        case 3:
            potential = 1;
            break;
        case 4:
            potential = 3;
            break;
        default:
            potential = 2;
            break;
        }
    }
    ListTopLevelPlayers(&allPlayers, organization);
    ListPlayersOfPotential(&players, potential, &allPlayers);
    unsigned int player;
    for (int i = players.GetCount() - 1; i >= 0; --i) {
        player = players[i];
        int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        int set = GetLevelStatSet(manager->GetTeamLevel(manager->GetPlayerTeam(player)), 1);
        if (((position == POSITION_PITCHER || position == POSITION_RELIEVER)
            && manager->GetPitchingStat(PITCHING_GAMES, player, set) > 9
             && manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set) > 7.0f)
            || (manager->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS) < 0.25f
                && manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, set, ALL_STAT_SPLITS) > 99))
            continue;
        players.RemoveAt(i);
    }
    if (players.GetCount() != 0) {
        player = PickPlayer(players, kEmailRosterAdvice);
        if (player) {
            int level = manager->GetTeamLevel(manager->GetPlayerTeam(player));
            int newLevel = level + 1;
            DatabasePackedCodesRow email(kEmailRosterAdvice, player, 0,
                                         GetStaffMember(organization, 0, level),
                                         (signed char)level, (signed char)newLevel, 0, 0, 0);
            Send(&email, 0, 0, 0);
        }
    }
}

// Suggests calling up a player of the lower three teams who is doing well, or who is still young.
void DatabaseEmailRosterAdvice::SendPromotion(unsigned int organization)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    int potential;
    if (cFESettings::Get()->IsDynasty()) {
        potential = PickWeighted(2, 3, 4, 0.15f, 0.35f, 0.5f);
    } else {
        unsigned int staff =
            lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MINORS_SCOUT),
                                                    lbl_8061930C->GetLabelRowWord(0));
        potential = PickBySkill((int)(lbl_8061930C->ReadTable0IntByKey(0x12, staff)
                                   + lbl_8061930C->ReadTable0IntByKey(0x15, staff) * 0.5f));
    }
    cPlayerList<40> players;
    cPlayerList<120> allPlayers;
    ListMinorLeaguePlayers(&allPlayers, organization);
    ListPlayersOfPotential(&players, potential, &allPlayers);
    unsigned int player;
    for (int i = players.GetCount() - 1; i >= 0; --i) {
        player = players[i];
        int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        int set = GetLevelStatSet(manager->GetTeamLevel(manager->GetPlayerTeam(player)), 1);
        PackedCalendarDate date = GetDayDate(manager->GetCurrentDay());
        int year = date.year;
        unsigned short birthYear = (unsigned short)manager->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_YEAR, player);
        if (((position == POSITION_PITCHER || position == POSITION_RELIEVER)
            && manager->GetPitchingStat(PITCHING_GAMES, player, set) > 9
             && manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set) < 4.0f)
            || (manager->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS) >= 0.3f
                && manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, set, ALL_STAT_SPLITS) > 99)
            || year - birthYear <= 25)
            continue;
        players.RemoveAt(i);
    }
    if (players.GetCount() != 0) {
        player = PickPlayer(players, kEmailRosterAdvice);
        if (player) {
            int level = manager->GetTeamLevel(manager->GetPlayerTeam(player));
            int newLevel = level - 1;
            DatabasePackedCodesRow email(kEmailRosterAdvice, player, 0,
                                         GetStaffMember(organization, 0, level),
                                         (signed char)level, (signed char)newLevel, 0, 0, 0);
            Send(&email, 0, 0, 0);
        }
    }
}

// Suggests a lower team or a higher one, from the manager of the team the player is on now.
int DatabaseEmailRosterAdvice::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    int sender = 0;
    switch (reader.mEmail.GetCodeX()) {
    case 1:
    case 2:
    case 3:
        sender = 0x1D5F;
        break;
    case 0:
        sender = 0x1D1A;
        break;
    }
    if (reader.mEmail.GetCodeX() < reader.mEmail.GetCodeY()) {
        text.mSender = sender;
        text.mSubject = 0x1D62;
        text.mBody = 0x1E18;
    } else {
        text.mSender = sender;
        text.mSubject = 0x1D61;
        text.mBody = 0x1E17;
    }
    return PickText(part, text);
}

// Gives this kind its own reason when the button cannot be used.
int DatabaseEmailRosterAdvice::CheckAction(const DatabaseCompactRow& email) const
{
    int result = DatabaseEmailKind::CheckAction(email);
    if (result == 1)
        return 5;
    return result;
}

// The major league manager has one picture and the other three share one.
int DatabaseEmailRosterAdvice::GetPicture(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    switch (reader.mEmail.GetCodeX()) {
    case 1:
    case 2:
    case 3:
        return 8;
    case 0:
    default:
        return 7;
    }
}

// In owner mode the email comes from a named manager.
void DatabaseEmailRosterAdvice::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                              int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 0, text);
    }
}

// Sets the texts of the four questions the player can ask.
DatabaseEmailPlayerReport::DatabaseEmailPlayerReport()
    : mSlot0(0x1D1A, 0x1E72, 1), mSlot1(0x1D1B, 0x1E73, 1), mSlot2(0x1D1C, 0x1E74, 1), mSlot3(0x1D1D, 0x1E75, 1)
{
}

// Forgets the players that were asked about.
void DatabaseEmailPlayerReport::Reset()
{
    DatabaseEmailKind::Reset();
    for (int i = 0; i < 4; ++i)
        mPlayers[i] = 0;
}

// Looks through the four teams, best players first, for a healthy one with a reason to write
// about him, and sends the first found.
void DatabaseEmailPlayerReport::SendUnasked(unsigned int organization, int sender)
{
    if (mBlocked)
        return;
    KeepTeamHappiness(1);
    cPlayerList<40> players;
    cPlayerList<40> teamPlayers;
    cDatabaseTableManager* manager = lbl_8061930C;
    int reason = 3;
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        unsigned int team = manager->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        teamPlayers.Clear();
        ListTeamPlayers(&teamPlayers, team);
        for (int potential = 4; potential >= 0; --potential) {
            players.Clear();
            ListPlayersOfPotential(&players, potential, &teamPlayers);
            players.First();
            for (unsigned int i = 0; i < players.GetCount(); ++i) {
                unsigned int player = players.Get();
                int isListed = manager->IsDisabledPlayer(team, 0, player);
                isListed = (isListed != 0) | (manager->IsDisabledPlayer(team, 1, player) != 0);
                int injury = manager->ReadAuxiliaryIntByKey(0x1F, player);
                if (IsUnhappy(player, manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player), &reason) && !isListed
                    && !manager->ReadAuxiliaryIntByKey(0x33, player) && !injury
                    && !WasPlayerEmailed(player, kEmailPlayerReport)) {
                    unsigned int staff = 0;
                    if (sender == 0)
                        staff = GetStaffMember(organization, 0, level);
                    DatabasePackedCodesRow email(kEmailPlayerReport, player, team, staff, (signed char)level,
                                                 (signed char)reason, (signed char)sender, 0, 0);
                    Send(&email, 0, 0, 0);
                    return;
                }
                players.Step();
            }
        }
    }
    KeepTeamHappiness(0);
}

// Picks the text by who writes: the manager, or one of two others.
int DatabaseEmailPlayerReport::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    int sender = 0;
    switch (reader.mEmail.GetCodeX()) {
    case 1:
    case 2:
    case 3:
        sender = 0x1D5F;
        break;
    case 0:
        sender = 0x1D1A;
        break;
    }
    switch (reader.mEmail.GetCodeU()) {
    case 0: {
        DatabaseEmailText texts[2] = {
            { sender, 0x1D7F, 0x1E19 },
            { sender, 0x1D80, 0x1E1A },
        };
        text = texts[email.GetDay() % 2];
        break;
    }
    case 1:
        text.mSender = 0x1D5D;
        text.mSubject = 0x1D64;
        text.mBody = 0x1E39;
        break;
    case 2: {
        DatabaseEmailText texts[3] = {
            { 0x1D5A, 0x1D65, 0x1E3A },
            { 0x1D5A, 0x1D63, 0x1E3B },
            { 0x1D5A, 0x1D66, 0x1E3C },
        };
        text = texts[email.GetDay() % 3];
        break;
    }
    }
    return PickText(part, text);
}

// Answers a question about a player by whether he left the organization, is listed, is hurt, or has
// a reason to be unhappy.
int DatabaseEmailPlayerReport::SendReply(int slot, int day)
{
    unsigned int player = mPlayers[slot];
    if (!player)
        return 0;
    cDatabaseTableManager* manager = lbl_8061930C;
    int answer = 1;
    unsigned int row = manager->GetLabelRowWord(0);
    unsigned int team = manager->GetPlayerTeam(player);
    int reason = 3;
    if (!team || !IsPlayerInOrganization(player, row)) {
        answer = 0;
    } else {
        int isListed = manager->IsDisabledPlayer(team, 0, player);
        isListed = (isListed != 0) | (manager->IsDisabledPlayer(team, 1, player) != 0);
        bool isHurt =
            manager->ReadAuxiliaryIntByKey(0x1F, player) || manager->ReadAuxiliaryIntByKey(0x33, player);
        int hasReason = IsUnhappy(player, manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player), &reason);
        if (isListed && hasReason) {
            answer = 3;
        } else if (isHurt) {
            if (hasReason)
                answer = 2;
        } else if (hasReason) {
            answer = 4;
        }
    }
    int level = manager->GetTeamLevel(team);
    DatabasePackedCodesRow email(kEmailPlayerReport, player, team, GetStaffMember(row, 0, level),
                                 (signed char)reason, (signed char)level, (signed char)slot, answer, 0);
    Send(&email, 0, 1, slot);
    ClearReplies();
    return 1;
}

// Has five answers to a question about a player.
int DatabaseEmailPlayerReport::GetReplyTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    const DatabaseEmailSlot* slot = GetSlot(reader.mEmail.GetCodeU());
    DatabaseEmailText text = { slot->mSender, slot->mSubject, -1 };
    switch (reader.mEmail.GetCodeV()) {
    case 0:
        text.mBody = 0x1E76;
        break;
    case 1:
        text.mBody = 0x1E77;
        break;
    case 2:
        text.mBody = 0x1E78;
        break;
    case 3:
        text.mBody = 0x1E79;
        break;
    case 4:
        text.mBody = 0x1E7A;
        break;
    }
    return PickText(part, text);
}

// Finds the same one without changing it.
const DatabaseEmailSlot* DatabaseEmailPlayerReport::GetSlot(int slot) const
{
    switch (slot) {
    case 0:
        return &mSlot0;
    case 1:
        return &mSlot1;
    case 2:
        return &mSlot2;
    case 3:
        return &mSlot3;
    default:
        return 0;
    }
}

// Finds one of the four questions by number.
DatabaseEmailSlot* DatabaseEmailPlayerReport::GetSlot(int slot)
{
    switch (slot) {
    case 0:
        return &mSlot0;
    case 1:
        return &mSlot1;
    case 2:
        return &mSlot2;
    case 3:
        return &mSlot3;
    default:
        return 0;
    }
}

// Saves or loads the players that were asked about too.
void DatabaseEmailPlayerReport::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    DatabaseEmailKind::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mPlayers, sizeof(mPlayers));
}

// The picture depends on who writes, and for a manager on the level of the team.
int DatabaseEmailPlayerReport::GetPicture(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    int picture = 7;
    bool hasLevel = false;
    int level = 0;
    if (email.mFlags.mReply) {
        hasLevel = true;
        level = reader.mEmail.GetCodeU();
    } else {
        switch (reader.mEmail.GetCodeU()) {
        case 0:
            hasLevel = true;
            level = reader.mEmail.GetCodeX();
            break;
        case 1:
            picture = 4;
            break;
        case 2:
            picture = 2;
            break;
        default:
            picture = 0;
            break;
        }
    }
    if (hasLevel) {
        switch (level) {
        case 1:
        case 2:
        case 3:
            picture = 8;
            break;
        case 0:
            picture = 7;
            break;
        default:
            picture = 7;
            break;
        }
    }
    return picture;
}

// In owner mode the email comes from a named manager.
void DatabaseEmailPlayerReport::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                              int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 0, text);
    }
}

// Suggests trading for a young player of another organization.
void DatabaseEmailTradeAdvice::SendPlayer(unsigned int organization)
{
    if (mBlocked)
        return;
    unsigned int staff = 0;
    if (cFESettings::Get()->IsOwner())
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MINORS_SCOUT),
                                                        lbl_8061930C->GetLabelRowWord(0));
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int player = FindPlayer(organization, staff, 0.15f, 0.35f, 0.5f);
    int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
    if (player) {
        int strength = 1;
        switch (position) {
        case 0:
            strength = 2;
            break;
        case 1:
        case 4:
        case 8:
            strength = 0;
            break;
        case 2:
        case 6:
            strength = 1;
            break;
        case 3:
        case 5:
            switch (rand() % 3) {
            case 0:
                strength = 1;
                break;
            case 1:
                strength = 0;
                break;
            case 2:
                strength = 3;
                break;
            }
            break;
        case 7:
            switch (rand() % 2) {
            case 0:
                strength = 0;
                break;
            case 1:
                strength = 3;
                break;
            }
            break;
        }
        PackedCalendarDate date = GetDayDate(manager->GetCurrentDay());
        int year = date.year;
        if (year - (unsigned short)manager->ReadAuxiliaryFloatByKey(PLAYER_BIRTH_YEAR, player) <= 25) {
            unsigned int team = manager->GetPlayerTeam(player);
            DatabasePackedCodesRow email(kEmailTradeAdvice, player, team, staff, strength,
                                         (signed char)manager->GetTeamLevel(team), 0, 0, 0);
            Send(&email, 0, 0, 0);
        }
    }
}

// Picks a minor league player of another organization with enough innings or at bats.
unsigned int DatabaseEmailTradeAdvice::FindPlayer(unsigned int organization, unsigned int staff,
                                                  float firstOdds, float secondOdds, float thirdOdds) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int filter = TEAMS_AAA;
    int roll = rand() % 3;
    if (roll == 1)
        filter = TEAMS_AA;
    else if (roll == 2)
        filter = TEAMS_A;
    int potential;
    if (cFESettings::Get()->IsDynasty() || !staff)
        potential = PickWeighted(2, 3, 4, firstOdds, secondOdds, thirdOdds);
    else
        potential = PickBySkill(lbl_8061930C->ReadTable3IntByKey(0xE, staff));
    cTeamList<130> teams;
    cPlayerList<40> players;
    ListTeams(&teams, filter);
    unsigned int position = teams.PickPosition();
    unsigned int team = teams[position];
    teams.RemoveAt(position);
    unsigned int teamOrganization = manager->GetOrganization(team);
    int isFound = 0;
    do {
        ListTeamPlayersOfPotential(&players, potential, team);
        if (players.GetCount() == 0 || teamOrganization == organization) {
            position = teams.PickPosition();
            team = teams[position];
            teamOrganization = manager->GetOrganization(team);
            teams.RemoveAt(position);
        } else {
            isFound = 1;
        }
    } while (!isFound && teams.GetCount() != 0);
    if (!isFound)
        return 0;
    int set = GetLevelStatSet(manager->GetTeamLevel(team), 1);
    unsigned int player;
    isFound = 0;
    do {
        position = players.PickPosition();
        player = players[position];
        players.RemoveAt(position);
        int fieldPosition = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        if (fieldPosition != POSITION_RELIEVER && !WasPlayerEmailed(player, kEmailTradeAdvice)) {
            if (fieldPosition == POSITION_PITCHER) {
                float innings = manager->GetPitchingStat(PITCHING_INNINGS, player, set);
                if (innings >= 10.0f)
                    isFound = 1;
            } else if (manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, set, ALL_STAT_SPLITS) > 29) {
                isFound = 1;
            }
        }
    } while (!isFound && players.GetCount() != 0);
    if (isFound)
        return player;
    return 0;
}

// In owner mode the email comes from a named scout.
void DatabaseEmailTradeAdvice::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                             int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 3, text);
    }
}

// Has two texts, by the day.
int DatabaseEmailTradeAdvice::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailText texts[2] = {
        { 0x5C52, 0x1D60, 0x1E15 },
        { 0x5C52, 0x1D79, 0x1E16 },
    };
    text = texts[email.GetDay() % 2];
    return PickText(part, text);
}

// Gives this kind its own reason when the button cannot be used.
int DatabaseEmailTradeAdvice::CheckAction(const DatabaseCompactRow& email) const
{
    int result = DatabaseEmailKind::CheckAction(email);
    if (result == 1)
        return 3;
    return result;
}

// Suggests giving a pitcher, or a hitter, of the lower teams a better place.
void DatabaseEmailLineupAdvice::SendPlayer(unsigned int organization, int isPitcher)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int player = FindPlayer(organization, isPitcher, 0.15f, 0.35f, 0.5f);
    if (!player)
        return;
    int level = manager->GetTeamLevel(manager->GetPlayerTeam(player));
    int role = GetPitcherRole(player);
    int set = GetLevelStatSet(level, 1);
    if (isPitcher) {
        float earnedRuns = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
        short earnedRunCode = (short)(earnedRuns * 1000.0f);
        float innings = manager->GetPitchingStat(PITCHING_INNINGS, player, set)
            + manager->GetPitchingStat(PITCHING_OUTS, player, set) * 0.1f;
        short inningCode = (short)(innings * 10.0f);
        DatabasePackedCodesRow email(kEmailLineupAdvice, player, earnedRunCode, inningCode,
                                     GetStaffMember(organization, role == 1 ? 2 : 0, level),
                                     (signed char)role, (signed char)level, 0, 0, 0);
        Send(&email, 0, 0, 0);
    } else {
        float average = manager->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS);
        short averageCode = (short)(average * 1000.0f);
        short atBats = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, set, ALL_STAT_SPLITS);
        DatabasePackedCodesRow email(kEmailLineupAdvice, player, averageCode, atBats,
                                     GetStaffMember(organization, 0, level), 0,
                                     (signed char)level, 0, 0, 0);
        Send(&email, 0, 0, 0);
    }
}

// Picks a pitcher, or a hitter, of the lower three teams who is doing well enough by now.
unsigned int DatabaseEmailLineupAdvice::FindPlayer(unsigned int organization, int isPitcher, float firstOdds,
                                                   float secondOdds, float thirdOdds) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int potential;
    if (!isPitcher || cFESettings::Get()->IsDynasty()) {
        potential = PickWeighted(2, 3, 4, firstOdds, secondOdds, thirdOdds);
    } else {
        unsigned int staff =
            lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MINORS_PITCHINGCOACH),
                                                    lbl_8061930C->GetLabelRowWord(0));
        if (!staff)
            potential = PickWeighted(2, 3, 4, firstOdds, secondOdds, thirdOdds);
        else
            potential = PickBySkill((lbl_8061930C->ReadTable2IntByKey(0xD, staff)
                                  + lbl_8061930C->ReadTable2IntByKey(0xE, staff)
                                  + lbl_8061930C->ReadTable2IntByKey(0xF, staff))
                                 / 3);
    }
    cPlayerList<40> players;
    cPlayerList<120> allPlayers;
    ListMinorLeaguePlayers(&allPlayers, organization);
    ListPlayersOfPotential(&players, potential, &allPlayers);
    int count = players.GetCount();
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
    int months = date.month - 3;
    int innings = months * 20;
    int atBats = months * 50 + 10;
    for (int i = count - 1; i >= 0; --i) {
        unsigned int player = players[i];
        int position = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        int set = GetLevelStatSet(manager->GetTeamLevel(manager->GetPlayerTeam(player)), 1);
        if ((isPitcher && (position == POSITION_PITCHER || position == POSITION_RELIEVER)
            && manager->GetPitchingStat(PITCHING_INNINGS, player, set) >= innings
            && manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set) <= 3.5f)
            || (!isPitcher && manager->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS) >= 0.29f
                && manager->GetBattingAverage(BATTING_AT_BATS, player, set, ALL_STAT_SPLITS) >= atBats))
            continue;
        players.RemoveAt(i);
    }
    return PickPlayer(players, kEmailLineupAdvice);
}

// A starting pitcher gets the picture of the pitching coach, who is another one in the minors.
int DatabaseEmailLineupAdvice::GetPicture(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    int codeY = reader.mEmail.GetCodeY();
    int codeX = reader.mEmail.GetCodeX();
    bool isPitcher = codeX != 0;
    int picture = 8;
    if (isPitcher && codeX == 1)
        picture = codeY == 0 ? 0xB : 0xC;
    return picture;
}

// In owner mode the email comes from a named member of the staff.
void DatabaseEmailLineupAdvice::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                              int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff) {
            DatabaseLocaleResources* resources = lbl_8061977C;
            int role = 3;
            switch (reader.mEmail.GetCodeX()) {
            case 0:
                break;
            case 1:
                role = 2;
                break;
            }
            AddStaffName(resources, staff, role, text);
        }
    }
}

// A starting pitcher, another pitcher and a hitter have texts of their own. The pitching coach's
// name depends on the level of the team.
int DatabaseEmailLineupAdvice::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    int sender = 0;
    switch (reader.mEmail.GetCodeY()) {
    case 1:
    case 2:
    case 3:
        sender = 0x5C4D;
        break;
    case 0:
        sender = 0x5C4F;
        break;
    }
    bool isPitcher = reader.mEmail.GetCodeX() != 0;
    if (isPitcher) {
        if (reader.mEmail.GetCodeX() == 1) {
            DatabaseEmailText texts[2] = {
                { sender, 0x1D7C, 0x1E34 },
                { sender, 0x1D7D, 0x1E35 },
            };
            text = texts[email.GetDay() % 2];
        } else {
            text.mSender = 0x1D5F;
            text.mSubject = 0x1D7E;
            text.mBody = 0x1E36;
        }
    } else {
        DatabaseEmailText texts[2] = {
            { 0x1D5F, 0x1D7A, 0x1E37 },
            { 0x1D5F, 0x1D7B, 0x1E38 },
        };
        text = texts[email.GetDay() % 2];
    }
    return PickText(part, text);
}

// Sets the texts of the four questions, one for each team of the organization.
DatabaseEmailScoutingReport::DatabaseEmailScoutingReport()
    : mSlot0(0x5C51, 0x1E6E, 0), mSlot1(0x5C52, 0x1E6F, 0), mSlot2(0x5C52, 0x1E70, 0), mSlot3(0x5C52, 0x1E71, 0)
{
}

// Which of the seven reports this is.
int DatabaseEmailScoutingReport::GetReport(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    int report = reader.mEmail.GetCodeU();
    if (report >= 1 && report <= 7)
        return report;
    return 1;
}

// Before a series with a new opponent, sends one report on it. Tries up to seven kinds of report
// at random, and falls back on the ratings.
void DatabaseEmailScoutingReport::SendGameReport(int day, unsigned int team, int level)
{
    if (level != 0 || cSeason::Get()->IsPlayoffs() || mBlocked)
        return;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    if (calendar->HasGame(day, team) != 1)
        return;
    int game = calendar->FindGame(day, team);
    unsigned int opponent = calendar->GetOpponent(0, game, team);
    int last = calendar->FindGame(game, kSearchBackward, kGamePlayed, kTeamLevelMajor, team, kOpponentAny,
                                  NUM_TEAM_SIDES, level, kNoDivision);
    if (last != kNoGame) {
        unsigned int lastOpponent = calendar->GetOpponent(0, last, team);
        if (opponent == lastOpponent || lastOpponent == team)
            return;
        int isSent = 0;
        int tries = 0;
        do {
            int roll = rand() % 7;
            switch (roll) {
            case 0:
                isSent = SendStrengthReport(opponent);
                break;
            case 1:
                isSent = SendStandingReport(opponent, level, day);
                break;
            case 2:
                isSent = SendHitterReport(game, team, level, day);
                break;
            case 3:
                isSent = SendStarterReport(game, opponent);
                break;
            case 4:
                isSent = SendPitchingReport(opponent, level, day);
                break;
            case 5:
                isSent = SendBattingReport(opponent, level, day);
                break;
            case 6:
                isSent = SendRatingReport(opponent, 0, 0);
                break;
            }
            ++tries;
            if (isSent)
                return;
        } while (tries <= 6);
        SendRatingReport(opponent, 0, 0);
    } else {
        SendRatingReport(opponent, 0, 0);
    }
}

// Picks the text by the kind of report, then by what it found.
int DatabaseEmailScoutingReport::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    int report = GetReport(email);
    DatabaseEmailReader reader(email);
    switch (report) {
    case 1:
        text.mSender = 0x5C51;
        text.mSubject = 0x1D70;
        text.mBody = reader.mEmail.GetCodeX() <= 3 ? 0x1E27 : 0x1E28;
        break;
    case 2:
        text.mSender = 0x5C51;
        text.mSubject = 0x1D70;
        text.mBody = 0x1E48;
        break;
    case 3: {
        text.mSender = 0x5C51;
        bool isPitcher = reader.mEmail.GetCodeX() != 0;
        if (isPitcher) {
            text.mSubject = 0x1D89;
            text.mBody = 0x1E49;
        } else {
            text.mSubject = 0x1D8A;
            text.mBody = 0x1E4A;
        }
        break;
    }
    case 4:
        text.mSender = 0x5C51;
        text.mSubject = 0x1D8B;
        text.mBody = 0x1E4B;
        break;
    case 5:
        text.mSender = reader.mEmail.GetCodeV() == 0 ? 0x5C4F : 0x5C4D;
        text.mSubject = 0x1D8C;
        text.mBody = 0x1E4C;
        break;
    case 6:
        text.mSender = reader.mEmail.GetCodeV() == 0 ? 0x5C50 : 0x5C4E;
        text.mSubject = 0x1D8D;
        text.mBody = 0x1E4D;
        break;
    case 7: {
        text.mSender = 0x5C51;
        text.mSubject = 0x1D8E;
        int result = reader.mEmail.GetCodeY();
        if (result >= 0 && result <= 2)
            text.mBody = 0x1E4F;
        else if (result >= 3 && result <= 5)
            text.mBody = 0x1E4E;
        else if (result >= 6 && result <= 8)
            text.mBody = 0x1E50;
        else
            text.mBody = 0x1E51;
        break;
    }
    }
    return PickText(part, text);
}

// The pitching and batting reports show their coach, the others a scout.
int DatabaseEmailScoutingReport::GetPicture(const DatabaseCompactRow& email) const
{
    int report = GetReport(email);
    DatabaseEmailReader reader(email);
    switch (report) {
    case 5:
        if (reader.mEmail.GetCodeV() == 0)
            return 0xB;
        return 0xC;
    case 6:
        if (reader.mEmail.GetCodeV() == 0)
            return 9;
        return 0xA;
    case 1:
    case 7:
        return 0xD;
    }
    return 0xD;
}

// In owner mode the email comes from a named coach or scout.
void DatabaseEmailScoutingReport::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                                int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        int report = GetReport(email);
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff) {
            DatabaseLocaleResources* resources = lbl_8061977C;
            int role = 3;
            if (report == 5)
                role = 2;
            else if (report == 6)
                role = 1;
            AddStaffName(resources, staff, role, text);
        }
    }
}

// Only the third report is about a player.
unsigned int DatabaseEmailScoutingReport::GetPlayer(const DatabaseCompactRow& email) const
{
    if (GetReport(email) != 3)
        return 0;
    return DatabaseEmailKind::GetPlayer(email);
}

// Answers with a report on the next opponent of the team that was asked about.
int DatabaseEmailScoutingReport::SendReply(int slot, int day)
{
    unsigned int opponent = GetOpponent(slot, day);
    if (!opponent)
        return 0;
    return SendRatingReport(opponent, 1, slot);
}

// The team that one of the player's four teams meets on a day, or 0 when it has no game.
unsigned int DatabaseEmailScoutingReport::GetOpponent(int level, int day) const
{
    unsigned int row = lbl_8061930C->GetLabelRowWord(0);
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int field = GetLevelTeamField(level);
    unsigned int team = lbl_8061930C->ReadPayloadIntByKey(field, row);
    if (calendar->HasGame(day, team) != 1)
        return 0;
    return calendar->GetOpponent(level, calendar->FindGame(day, team), team);
}

// Heads the report with the question it answers.
int DatabaseEmailScoutingReport::GetReplyTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    const DatabaseEmailSlot* slot = GetSlot(reader.mEmail.GetCodeV());
    DatabaseEmailText text = { slot->mSender, slot->mSubject, GetTextId(2, email) };
    return PickText(part, text);
}

// Drops an answer about a team that is no longer the next opponent.
void DatabaseEmailScoutingReport::Update(int day)
{
    for (int i = 0; i < CountSlots(); ++i) {
        DatabaseEmailSlot* slot = GetSlot(i);
        if (slot->mReplied) {
            unsigned int team = DatabasePackedCodesRow(slot->mEmail).GetFirstWord();
            if (team != GetOpponent(i, day))
                slot->ClearReply();
        }
    }
    DatabaseEmailKind::Update(day);
}

// Finds the same one without changing it.
const DatabaseEmailSlot* DatabaseEmailScoutingReport::GetSlot(int slot) const
{
    switch (slot) {
    case 0:
        return &mSlot0;
    case 1:
        return &mSlot1;
    case 2:
        return &mSlot2;
    case 3:
        return &mSlot3;
    default:
        return 0;
    }
}

// Finds one of the four questions by number.
DatabaseEmailSlot* DatabaseEmailScoutingReport::GetSlot(int slot)
{
    switch (slot) {
    case 0:
        return &mSlot0;
    case 1:
        return &mSlot1;
    case 2:
        return &mSlot2;
    case 3:
        return &mSlot3;
    default:
        return 0;
    }
}

// Reports what the team is best or worst at. A good scout judges the ratings more harshly.
int DatabaseEmailScoutingReport::SendStrengthReport(unsigned int team)
{
    int best = 0;
    int worst = 0;
    int isWeakness = 0;
    unsigned int staff = 0;
    int bonus = 0;
    if (cFESettings::Get()->IsOwner()) {
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_SCOUT),
                                                        lbl_8061930C->GetLabelRowWord(0));
        if (staff)
            bonus = (RollSkill(lbl_8061930C->ReadTable3IntByKey(SCOUT_POTENTIAL, staff), RandomFraction()) - 2) * -5;
        else
            bonus = 0;
    }
    int worstCode = PickWorstRating(team, bonus, &worst);
    int bestCode = PickBestRating(team, bonus, &best);
    if (worst > 9 && best <= 20) {
        if (rand() % 2)
            isWeakness = 1;
    } else if (worst <= 10) {
        isWeakness = 1;
    } else if (best <= 19) {
        return 0;
    } else {
        isWeakness = 0;
    }
    int code = bestCode;
    if (isWeakness)
        code = worstCode;
    DatabasePackedCodesRow email(kEmailScoutingReport, team, 0, staff, (signed char)code, 0, 1, 0, 0);
    Send(&email, 0, 0, 0);
    return 1;
}

// Reports the wins of the team and how far it is behind. Not sent before May.
int DatabaseEmailScoutingReport::SendStandingReport(unsigned int team, int level, int day)
{
    PackedCalendarDate date = GetDayDate(day);
    if (date.month - 1 <= 3)
        return 0;
    unsigned int staff = 0;
    if (cFESettings::Get()->IsOwner())
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_SCOUT),
                                                        lbl_8061930C->GetLabelRowWord(0));
    if (!cSeason::Get()->IsRegularSeason())
        return 0;
    int division = lbl_8061930C->ReadLookupIntByKey(1, team);
    cDivisionStandings& standings = *cSeason::Get()->GetMajorLeagueStandings()->GetDivision(division);
    cDivisionStanding standing;
    unsigned int i;
    for (i = 0; i < standings.GetCount(); ++i) {
        standing = standings[i];
        if (team == standing.mTeam)
            break;
    }
    if (i >= standings.GetCount())
        return 0;
    float gamesBehind = standing.mGamesBehind;
    int wins = (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1);
    int runs = lbl_8061930C->GetTeamRuns(team);
    DatabasePackedCodesRow email(kEmailScoutingReport, team, (short)(gamesBehind * 10.0f), (short)runs, staff,
                                 (short)wins, 2, 0, 0);
    Send(&email, 0, 0, 0);
    return 1;
}

// Reports the best average in the opponent's lineup. If nobody bats over .300, reports the
// starting pitcher instead.
int DatabaseEmailScoutingReport::SendHitterReport(int game, unsigned int team, int level, int day)
{
    PackedCalendarDate date = GetDayDate(day);
    if (date.month - 1 <= 3)
        return 0;
    unsigned int staff = 0;
    if (cFESettings::Get()->IsOwner())
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_SCOUT),
                                                        lbl_8061930C->GetLabelRowWord(0));
    cDatabaseTableManager* manager = lbl_8061930C;
    int set = GetLevelStatSet(level, 1);
    unsigned int home = manager->GetGameTeam(game, TEAM_HOME, level);
    unsigned int away = manager->GetGameTeam(game, TEAM_AWAY, level);
    int awayLineup;
    int homeLineup;
    manager->GetGameLineupTypes(away, home, manager->GetSavedGameOptions()->mDesignatedHitterRule, &awayLineup,
                                &homeLineup);
    int lineup = awayLineup;
    unsigned int opponent = away;
    if (opponent == team) {
        lineup = homeLineup;
        opponent = home;
    }
    unsigned int starter = manager->GetNextStarter(opponent);
    unsigned int best = 0;
    float average = 0.0f;
    float bestAverage = 0.0f;
    int count = manager->CountBatters(opponent, lineup);
    for (int i = 0; i < count; ++i) {
        unsigned int player = manager->GetBatter(opponent, lineup, i);
        average = manager->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS);
        if (average > bestAverage) {
            bestAverage = average;
            best = player;
        }
    }
    if (bestAverage <= 0.3f) {
        float earnedRuns = manager->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, starter, set);
        float innings = manager->GetPitchingStat(PITCHING_INNINGS, starter, set)
            + manager->GetPitchingStat(PITCHING_OUTS, starter, set) * 0.1f;
        DatabasePackedCodesRow email(kEmailScoutingReport, starter, (short)(earnedRuns * 1000.0f),
                                     (short)(innings * 10.0f), staff, 1,
                                     (signed char)manager->GetTeamRow(opponent), 3, 0, 0);
        Send(&email, 0, 0, 0);
        return 1;
    }
    DatabasePackedCodesRow email(kEmailScoutingReport, best, (short)(bestAverage * 1000.0f), 0, staff, 0,
                                 (signed char)manager->GetTeamRow(opponent), 3, 0, 0);
    Send(&email, 0, 0, 0);
    return 1;
}

// Reports who pitches in the game and who is next in the rotation.
int DatabaseEmailScoutingReport::SendStarterReport(int game, unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int staff = 0;
    unsigned int starter = manager->GetNextStarter(team);
    if (cFESettings::Get()->IsOwner())
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_SCOUT),
                                                        lbl_8061930C->GetLabelRowWord(0));
    unsigned int next = 0;
    for (int i = 0; i <= 4; ++i) {
        if (starter == manager->GetStarter(team, i)) {
            next = manager->GetStarter(team, (i + 1) % 5);
            break;
        }
    }
    if (next == 0)
        return 0;
    DatabasePackedCodesRow email(kEmailScoutingReport, starter, next, staff, 0,
                                 (signed char)manager->GetTeamRow(team), 4, 0, 0);
    Send(&email, 0, 0, 0);
    return 1;
}

// Reports the earned run average of the team's pitchers.
int DatabaseEmailScoutingReport::SendPitchingReport(unsigned int team, int level, int day)
{
    PackedCalendarDate date = GetDayDate(day);
    if (date.month - 1 <= 3)
        return 0;
    unsigned int staff = 0;
    if (cFESettings::Get()->IsOwner()) {
        if (level == kTeamLevelMajor)
            staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_PITCHINGCOACH),
                                                            lbl_8061930C->GetLabelRowWord(0));
        else
            staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MINORS_PITCHINGCOACH),
                                                            lbl_8061930C->GetLabelRowWord(0));
    }
    int set = GetLevelStatSet(level, 1);
    float average = lbl_8061930C->GetTeamEarnedRunAverage(team, set);
    int grade = 1;
    if (average > 4.5f)
        grade = 0;
    else if (average < 4.5f && average > 4.0f)
        grade = 2;
    else if (average <= 0.0f)
        return 0;
    DatabasePackedCodesRow email(kEmailScoutingReport, team, (short)(average * 1000.0f), 0, staff, 0,
                                 (signed char)grade, 5, (signed char)level, 0);
    Send(&email, 0, 0, 0);
    return 1;
}

// Reports three totals of the team at bat.
int DatabaseEmailScoutingReport::SendBattingReport(unsigned int team, int level, int day)
{
    PackedCalendarDate date = GetDayDate(day);
    if (date.month - 1 <= 3)
        return 0;
    unsigned int staff = 0;
    if (cFESettings::Get()->IsOwner()) {
        if (level == kTeamLevelMajor)
            staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_HITTINGCOACH),
                                                            lbl_8061930C->GetLabelRowWord(0));
        else
            staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MINORS_HITTINGCOACH),
                                                            lbl_8061930C->GetLabelRowWord(0));
    }
    cDatabaseTableManager* manager = lbl_8061930C;
    int set = GetLevelStatSet(level, 1);
    int first = manager->GetTeamRuns(team);
    int second = manager->GetTeamHomeRuns(team, set);
    int third = manager->GetTeamSteals(team, set);
    DatabasePackedCodesRow email(kEmailScoutingReport, team, (short)second, (short)first, staff, (short)third,
                                 6, (signed char)level, 0);
    Send(&email, 0, 0, 0);
    return 1;
}

// Reports one of the four ratings of the team, as poor, fair or good.
int DatabaseEmailScoutingReport::SendRatingReport(unsigned int team, int isReply, int slot)
{
    int result = 0;
    int level = lbl_8061930C->GetTeamLevel(team);
    int grade = 0;
    unsigned int staff = 0;
    DatabaseTeamRatings ratings;
    ratings.Load(level);
    int bonus = 0;
    if (cFESettings::Get()->IsOwner()) {
        if (level == kTeamLevelMajor)
            staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_SCOUT),
                                                            lbl_8061930C->GetLabelRowWord(0));
        else
            staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MINORS_SCOUT),
                                                            lbl_8061930C->GetLabelRowWord(0));
        if (staff)
            bonus = (RollSkill(lbl_8061930C->ReadTable3IntByKey(SCOUT_POTENTIAL, staff), RandomFraction()) - 2) * -5;
        else
            bonus = 0;
    }
    switch (rand() % 4) {
    case 0: {
        int rating = ratings.GetPitchingRank(team) + bonus;
        if (rating <= 10) {
            grade = 0;
            result = 0;
        } else if (rating > 20) {
            grade = 2;
            result = 2;
        } else {
            grade = 1;
            result = 1;
        }
        break;
    }
    case 1: {
        int rating = ratings.GetBattingRank(team) + bonus;
        if (rating <= 10) {
            grade = 0;
            result = 3;
        } else if (rating > 20) {
            grade = 2;
            result = 5;
        } else {
            grade = 1;
            result = 4;
        }
        break;
    }
    case 2: {
        int rating = ratings.GetRunningRank(team) + bonus;
        if (rating <= 10) {
            grade = 0;
            result = 6;
        } else if (rating > 20) {
            grade = 2;
            result = 8;
        } else {
            grade = 1;
            result = 7;
        }
        break;
    }
    case 3: {
        int rating = ratings.GetFieldingRank(team) + bonus;
        if (rating <= 10) {
            grade = 0;
            result = 9;
        } else if (rating > 20) {
            grade = 2;
            result = 11;
        } else {
            grade = 1;
            result = 10;
        }
        break;
    }
    }
    DatabasePackedCodesRow email(kEmailScoutingReport, team, 0, staff, (signed char)grade, (signed char)result,
                                 7, (signed char)slot, 0);
    Send(&email, 0, isReply, slot);
    return 1;
}

// Returns the text number of the highest of the team's four ratings.
int DatabaseEmailScoutingReport::PickBestRating(unsigned int team, int bonus, int* rating) const
{
    int report = 5;
    DatabaseTeamRatings ratings;
    ratings.Load(lbl_8061930C->GetTeamLevel(team));
    *rating = ratings.GetBattingRank(team) + bonus;
    int value = ratings.GetPitchingRank(team) + bonus;
    if (value > *rating) {
        *rating = value;
        report = 4;
    }
    value = ratings.GetFieldingRank(team) + bonus;
    if (value > *rating) {
        *rating = value;
        report = 6;
    }
    value = ratings.GetRunningRank(team) + bonus;
    if (value > *rating) {
        *rating = value;
        report = 7;
    }
    return report;
}

// Returns the text number of the lowest of the team's four ratings.
int DatabaseEmailScoutingReport::PickWorstRating(unsigned int team, int bonus, int* rating) const
{
    int report = 1;
    DatabaseTeamRatings ratings;
    ratings.Load(lbl_8061930C->GetTeamLevel(team));
    *rating = ratings.GetBattingRank(team) + bonus;
    int value = ratings.GetPitchingRank(team) + bonus;
    if (value < *rating) {
        *rating = value;
        report = 0;
    }
    value = ratings.GetFieldingRank(team) + bonus;
    if (value < *rating) {
        *rating = value;
        report = 3;
    }
    value = ratings.GetRunningRank(team) + bonus;
    if (value < *rating) {
        *rating = value;
        report = 2;
    }
    return report;
}

// Has nothing of its own to set up.
DatabaseEmailFanMail::DatabaseEmailFanMail()
{
}

// Sends one of eight letters at random.
void DatabaseEmailFanMail::SendLetter()
{
    if (mBlocked)
        return;
    int letter = rand() % 8;
    DatabasePackedCodesRow email(GetKind(), 0, 0, 0, 0, (signed char)letter, 0, 0, 0);
    Send(&email, 0, 0, 0);
}

// Sends the letter that names the major league team, after it has won the championship.
void DatabaseEmailFanMail::SendTeamLetter()
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0));
    DatabasePackedCodesRow email(GetKind(), team, 0, 0, (signed char)1, 0, 0, 0, 0);
    Send(&email, 0, 0, 0);
}

// A letter has one of eight texts. The one that names the team is put together by the day.
int DatabaseEmailFanMail::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    switch (GetCode(email)) {
    case 0: {
        DatabaseEmailText texts[8] = {
            { 0x1D39, 0x1D8F, 0x1E52 },
            { 0x1D3A, 0x1D90, 0x1E53 },
            { 0x1D3B, 0x1D91, 0x1E54 },
            { 0x1D3C, 0x1D92, 0x1E55 },
            { 0x1D3D, 0x1D93, 0x1E56 },
            { 0x4FA1, 0x4FA4, 0x4FA7 },
            { 0x4FA2, 0x4FA5, 0x4FA8 },
            { 0x4FA3, 0x4FA6, 0x4FA9 },
        };
        text = texts[reader.mEmail.GetCodeY()];
        break;
    }
    case 1: {
        int senders[2] = { 0x1D37, 0x1D38 };
        int subjects[3] = { 0x1D96, 0x1D98, 0x1D99 };
        int bodies[5] = { 0x1E5C, 0x1E5D, 0x1E5E, 0x1E5F, 0x1E60 };
        text.mSender = senders[email.GetDay() % 2];
        text.mSubject = subjects[email.GetDay() % 3];
        text.mBody = bodies[email.GetDay() % 5];
        break;
    }
    }
    return PickText(part, text);
}

// Whether the letter names the team.
int DatabaseEmailFanMail::GetCode(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    return reader.mEmail.GetCodeX();
}

// The kind resets itself while it is built.
DatabaseEmailLeaderNews::DatabaseEmailLeaderNews()
{
}

// Forgets the totals that were sent.
void DatabaseEmailLeaderNews::Reset()
{
    DatabaseEmailKind::Reset();
    memset(mBest, 0, sizeof(mBest));
}

// After a major league game, checks the season totals of everyone who added to one.
void DatabaseEmailLeaderNews::SendGame(cInGameTeam* team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int teamRow = team->mRecord.mKey;
    int level = manager->GetTeamLevel(teamRow);
    if (level != kTeamLevelMajor || mBlocked)
        return;
    int count = manager->CountGames(kTeamLevelMajor);
    int games = 0;
    int i;
    for (i = 0; i < count; ++i) {
        unsigned int home = manager->GetGameTeam(i, TEAM_HOME, level);
        unsigned int away = manager->GetGameTeam(i, TEAM_AWAY, level);
        if (teamRow == home || teamRow == away)
            ++games;
    }
    int players = team->mRosterCount;
    for (i = 0; i < players; ++i) {
        unsigned char index = i;
        unsigned int player = team->mPlayers.mEntries[index].mPlayerID;
        if (team->GetBattingSplitStat(BATTING_HOME_RUNS, index, ALL_STAT_SPLITS, STATS_THIS_GAME))
            SendTotal(LEADER_HOME_RUNS, player, team,
                      manager->GetBattingSplitStat(BATTING_HOME_RUNS, player, STATS_THIS_YEAR, ALL_STAT_SPLITS), games);
        if (team->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, index, ALL_STAT_SPLITS, STATS_THIS_GAME))
            SendTotal(LEADER_RUNS_BATTED_IN, player, team,
                      manager->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, player, STATS_THIS_YEAR, ALL_STAT_SPLITS),
                      games);
        if (team->GetBattingStat(BATTING_STEALS, index, STATS_THIS_GAME))
            SendTotal(LEADER_STEALS, player, team, manager->GetBattingStat(BATTING_STEALS, player, STATS_THIS_YEAR),
                      games);
        int total = (int)team->GetBattingSplitAverage(BATTING_HITS, index, ALL_STAT_SPLITS, STATS_THIS_GAME);
        if (total) {
            total = (int)manager->GetBattingAverage(BATTING_HITS, player, STATS_THIS_YEAR, ALL_STAT_SPLITS);
            SendTotal(LEADER_HITS, player, team, total, games);
        }
        if (team->GetBattingSplitStat(BATTING_DOUBLES, index, ALL_STAT_SPLITS, STATS_THIS_GAME))
            SendTotal(LEADER_DOUBLES, player, team,
                      manager->GetBattingSplitStat(BATTING_DOUBLES, player, STATS_THIS_YEAR, ALL_STAT_SPLITS), games);
        if (team->GetBattingSplitStat(BATTING_TRIPLES, index, ALL_STAT_SPLITS, STATS_THIS_GAME))
            SendTotal(LEADER_TRIPLES, player, team,
                      manager->GetBattingSplitStat(BATTING_TRIPLES, player, STATS_THIS_YEAR, ALL_STAT_SPLITS), games);
        if (team->GetPitchingSplitStat(PITCHING_STRIKEOUTS, index, ALL_STAT_SPLITS, STATS_THIS_GAME))
            SendTotal(LEADER_STRIKEOUTS, player, team,
                      manager->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, STATS_THIS_YEAR, ALL_STAT_SPLITS),
                      games);
        if (team->GetPitchingStat(PITCHING_WINS, index, STATS_THIS_GAME))
            SendTotal(LEADER_WINS, player, team, manager->GetPitchingStat(PITCHING_WINS, player, STATS_THIS_YEAR),
                      games);
        if (team->GetPitchingStat(PITCHING_SAVES, index, STATS_THIS_GAME))
            SendTotal(LEADER_SAVES, player, team, manager->GetPitchingStat(PITCHING_SAVES, player, STATS_THIS_YEAR),
                      games);
    }
}

// A total is sent each time it passes another step. From mFrom on the steps are smaller.
struct DatabaseLeaderSteps {
    unsigned short mStep;
    unsigned short mFrom;
    unsigned short mLateStep;
};

// One row for each kind of total.
const DatabaseLeaderSteps kLeaderSteps[NUM_LEADER_TOTALS] = {
    { 10, 60, 1 },  { 50, 150, 10 },  { 30, 60, 5 },  { 100, 200, 10 }, { 25, 50, 5 },
    { 10, 15, 1 },  { 100, 250, 10 }, { 10, 20, 1 },  { 30, 40, 5 },
};

// Sends a total that has reached a round number, along with what it is on pace for.
int DatabaseEmailLeaderNews::SendTotal(int category, unsigned int player, cInGameTeam* team, int total,
                                       int games)
{
    if (lbl_8061930C->GetTeamLevel(team->mRecord.mKey) == 0 && total > mBest[category]) {
        unsigned int staff = 0;
        if (cFESettings::Get()->IsOwner())
            staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_SCOUT),
                                                            lbl_8061930C->GetLabelRowWord(0));
        mBest[category] = total;
        unsigned short count = total;
        bool isLate = count >= kLeaderSteps[category].mFrom && count % kLeaderSteps[category].mLateStep == 0;
        bool isRound = isLate || count % kLeaderSteps[category].mStep == 0;
        if (isRound) {
            Projection projection = GetProjection(category);
            int projected = (this->*projection)(player, total, team, games);
            if (projected > total) {
                DatabasePackedCodesRow email(kEmailLeaderNews, player, category, total, staff, (short)projected,
                                             0, 0, 0);
                return Send(&email, 0, 0, 0);
            }
        }
    }
    return 0;
}

// Hitters are projected by at bats, strikeouts by innings, and wins and saves by games.
DatabaseEmailLeaderNews::Projection DatabaseEmailLeaderNews::GetProjection(int category) const
{
    switch (category) {
    case LEADER_HOME_RUNS:
        return &DatabaseEmailLeaderNews::ProjectBatting;
    case LEADER_RUNS_BATTED_IN:
        return &DatabaseEmailLeaderNews::ProjectBatting;
    case LEADER_STEALS:
        return &DatabaseEmailLeaderNews::ProjectBatting;
    case LEADER_HITS:
        return &DatabaseEmailLeaderNews::ProjectBatting;
    case LEADER_DOUBLES:
        return &DatabaseEmailLeaderNews::ProjectBatting;
    case LEADER_TRIPLES:
        return &DatabaseEmailLeaderNews::ProjectBatting;
    case LEADER_STRIKEOUTS:
        return &DatabaseEmailLeaderNews::ProjectPitching;
    case LEADER_WINS:
        return &DatabaseEmailLeaderNews::ProjectWins;
    case LEADER_SAVES:
        return &DatabaseEmailLeaderNews::ProjectWins;
    default:
        return 0;
    }
}

// Projects a hitter's total from his at bats, the current game included.
int DatabaseEmailLeaderNews::ProjectBatting(unsigned int player, int total, cInGameTeam* team, int games) const
{
    unsigned int teamRow = team->mRecord.mKey;
    int index = team->FindRosterIndex(player, 1);
    cDatabaseTableManager* manager = lbl_8061930C;
    int current = manager->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, player, STATS_THIS_YEAR, ALL_STAT_SPLITS);
    current += team->GetBattingSplitStat(BATTING_PLATE_APPEARANCES, (unsigned char)index, ALL_STAT_SPLITS,
                                         STATS_THIS_GAME);
    int played = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, teamRow, 1);
    if (played > 0) {
        float projected = current * ((float)games / played);
        float result = total * projected / current;
        return (int)result;
    }
    return 0;
}

// Projects a pitcher's total from his innings, the current game included.
int DatabaseEmailLeaderNews::ProjectPitching(unsigned int player, int total, cInGameTeam* team, int games) const
{
    unsigned int teamRow = team->mRecord.mKey;
    int index = team->FindRosterIndex(player, 1);
    cDatabaseTableManager* manager = lbl_8061930C;
    int current = manager->GetPitchingStat(PITCHING_INNINGS, player, STATS_THIS_YEAR);
    current += team->GetPitchingStat(PITCHING_INNINGS, (unsigned char)index, STATS_THIS_GAME);
    int played = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, teamRow, 1);
    if (played > 0) {
        float projected = current * ((float)games / played);
        float result = total * projected / current;
        return (int)result;
    }
    return 0;
}

// Projects a total from the games the pitcher was in.
int DatabaseEmailLeaderNews::ProjectWins(unsigned int player, int total, cInGameTeam* team, int games) const
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int teamRow = team->mRecord.mKey;
    int current = manager->GetPitchingStat(PITCHING_GAMES, player, STATS_THIS_YEAR) + 1;
    int played = (int)manager->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, teamRow, 1);
    if (played > 0) {
        float projected = current * ((float)games / played);
        float result = total * projected / current;
        return (int)result;
    }
    return 0;
}

// One picture for odd days and one for even ones, like the sender.
int DatabaseEmailLeaderNews::GetPicture(const DatabaseCompactRow& email) const
{
    return email.GetDay() % 2 ? 0xD : 2;
}

// On odd days in owner mode the email comes from a named scout.
void DatabaseEmailLeaderNews::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                            int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    int variant = email.GetDay() % 2;
    if (cFESettings::Get()->IsOwner() && variant) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 3, text);
    }
}

// Has one text for odd days and one for even ones.
int DatabaseEmailLeaderNews::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    int variant = email.GetDay() % 2;
    int senders[2] = { 0x1D5A, 0x5C51 };
    text.mSender = senders[variant];
    int subjects[2] = { 0x1D75, 0x1D76 };
    text.mSubject = subjects[variant];
    int bodies[2] = { 0x1E2F, 0x1E30 };
    text.mBody = bodies[variant];
    return PickText(part, text);
}

// Saves or loads the highest totals too.
void DatabaseEmailLeaderNews::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    DatabaseEmailKind::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mBest, sizeof(mBest));
}

// Has nothing of its own to set up.
DatabaseEmailMoraleReport::DatabaseEmailMoraleReport()
{
}

// When the team wins too little, its unhappiest player complains. When it wins a lot, its happiest
// player and another happy one are reported together.
void DatabaseEmailMoraleReport::CheckTeam(unsigned int team)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    if (!manager->GetSavedGameOptions()->mUseRatingBoost)
        return;
    float percentage = cSeason::Get()->GetTeamStrength(team);
    if (percentage <= 0.4f) {
        unsigned int player = 0;
        KeepTeamHappiness(1);
        int isFound = 0;
        float lowest = 10000000.0f;
        int count = manager->CountTeamPlayers(team);
        for (int i = 0; i < count; ++i) {
            unsigned int candidate = manager->GetTeamPlayer(team, i);
            float morale = GetPlayerHappiness(candidate, 0, 0, 0, 0);
            if (morale < lowest && !WasPlayerEmailed(candidate, kEmailMoraleReport)) {
                player = candidate;
                isFound = 1;
                lowest = morale;
            }
        }
        if (isFound) {
            int reason = 3;
            IsUnhappy(player, manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, player), &reason);
            int level = manager->GetTeamLevel(team);
            DatabasePackedCodesRow email(kEmailMoraleReport, player, 0,
                                         GetStaffMember(manager->GetLabelRowWord(0), 0, level),
                                         (signed char)reason, (signed char)level, 0, 0, 0);
            Send(&email, 0, 0, 0);
        }
        KeepTeamHappiness(0);
    } else if (percentage >= 0.6f) {
        unsigned int player = 0;
        KeepTeamHappiness(1);
        int isFound = 0;
        float highest = 0.0f;
        int count = manager->CountTeamPlayers(team);
        for (int i = 0; i < count; ++i) {
            unsigned int candidate = manager->GetTeamPlayer(team, i);
            float morale = GetPlayerHappiness(candidate, 0, 0, 0, 0);
            if (manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_PERSONALITY, candidate) == 3 && morale > highest && morale >= 60.0f
                && !WasPlayerEmailed(candidate, kEmailMoraleReport)) {
                player = candidate;
                isFound = 1;
                highest = morale;
            }
        }
        if (isFound) {
            int level = manager->GetTeamLevel(team);
            isFound = 0;
            cPlayerList<40> players;
            int other;
            float morale = 0.0f;
            ListTeamPlayers(&players, team);
            do {
                other = players.RemoveAt(players.PickPosition());
                if (other != player) {
                    morale = GetPlayerHappiness(other, 0, 0, 0, 0);
                    if (morale >= 50.0f) {
                        isFound = 1;
                        break;
                    }
                }
            } while (!isFound && players.GetCount() != 0);
            if (isFound) {
                DatabasePackedCodesRow email(kEmailMoraleReport, player, other,
                                             GetStaffMember(manager->GetLabelRowWord(0), 0, level),
                                             0, (signed char)level, 0, 0, 0);
                Send(&email, 0, 0, 0);
            }
        }
        KeepTeamHappiness(0);
    }
}

// Comes from the manager of the team, or from the player himself.
int DatabaseEmailMoraleReport::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    int sender = 0;
    switch (reader.mEmail.GetCodeY()) {
    case 1:
    case 2:
    case 3:
        sender = 0x1D5F;
        break;
    case 0:
        sender = 0x1D1A;
        break;
    }
    if (reader.mEmail.GetSecondWord() == 0) {
        if (lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE) {
            DatabaseEmailText texts[2] = {
                { sender, 0x1D67, 0x1E1C },
                { sender, 0x1D67, 0x1E1C },
            };
            text = texts[email.GetDay() % 2];
        } else {
            DatabaseEmailText texts[1] = {
                { sender, 0x1D67, 0x1E1C },
            };
            text = texts[0];
        }
    } else {
        DatabaseEmailText texts[2] = {
            { 0x1D54, 0x1D81, 0x1E1E },
            { 0x1D54, 0x1D81, 0x1E1F },
        };
        text = texts[email.GetDay() % 2];
    }
    return PickText(part, text);
}

// The picture shows whoever writes.
int DatabaseEmailMoraleReport::GetPicture(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    if (reader.mEmail.GetSecondWord() == 0) {
        switch (reader.mEmail.GetCodeY()) {
        case 1:
        case 2:
        case 3:
            return 8;
        case 0:
        default:
            return 7;
        }
    }
    return 4;
}

// In owner mode an email from a manager carries his name.
void DatabaseEmailMoraleReport::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                              int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    if (cFESettings::Get()->IsOwner()) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (reader.mEmail.GetSecondWord() == 0 && staff)
            AddStaffName(lbl_8061977C, staff, 0, text);
    }
}

// Sent for players rated 0.8 or higher out of 1, and only if another organization has the player.
void DatabaseEmailTradeBlockNews::SendPlayer(unsigned int player, unsigned int team)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int row = manager->GetLabelRowWord(0);
    for (DatabaseTeamLevel level = kTeamLevelMajor; level <= kTeamLevelA; ++level) {
        if (team == manager->ReadPayloadIntByKey(GetLevelTeamField(level), row))
            return;
    }
    unsigned int staff = 0;
    if (cFESettings::Get()->IsOwner())
        staff = lbl_8061930C->ReadPayloadReferenceByKey(GetStaffField(STAFF_MLB_SCOUT),
                                                        lbl_8061930C->GetLabelRowWord(0));
    int first = rand() % 2;
    int second;
    if (cFESettings::Get()->IsDynasty()) {
        second = 0;
    } else {
        int roll = rand();
        if (cFESettings::Get()->IsDynasty())
            second = roll;
        else
            second = roll % 2;
    }
    float value = GetPlayerOverall(player, 0);
    float rating = gPlayerRatingSpline.Evaluate(value);
    if (rating < 0.8f)
        return;
    if (WasPlayerEmailed(player, GetKind()))
        return;
    if (manager->IsOnTeam(player, team)) {
        DatabasePackedCodesRow email(GetKind(), player, team, staff, (signed char)first, (signed char)second, 0,
                                     0, 0);
        Send(&email, 0, 0, 0);
    }
}

// The sender changes with the day.
int DatabaseEmailTradeBlockNews::GetPicture(const DatabaseCompactRow& email) const
{
    int variant = email.GetDay() % 4;
    DatabaseEmailReader reader(email);
    switch (variant) {
    case 0:
        switch (reader.mEmail.GetCodeY()) {
        case 0:
            return 2;
        case 1:
        case 2:
            return 1;
        default:
            return 2;
        }
    case 1:
        return 0xD;
    case 2:
        switch (reader.mEmail.GetCodeX()) {
        case 0:
            return 3;
        case 1:
            return 1;
        default:
            return 1;
        }
    case 3:
        return 2;
    }
    return 2;
}

// On the days a scout writes, the email carries his name in owner mode.
void DatabaseEmailTradeBlockNews::GetSenderText(const DatabaseCompactRow& email, unsigned short* text,
                                                int limit) const
{
    DatabaseEmailKind::GetSenderText(email, text, limit);
    int variant = email.GetDay() % 4;
    if (cFESettings::Get()->IsOwner() && variant == 1) {
        DatabaseEmailReader reader(email);
        unsigned int staff = reader.mEmail.GetThirdWord();
        if (staff)
            AddStaffName(lbl_8061977C, staff, 3, text);
    }
}

// Has four texts, by the day. Two of them pick the sender from the email.
int DatabaseEmailTradeBlockNews::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    DatabaseEmailText texts[4] = {
        { 0x1D5C, 0x1D6B, 0x1E44 },
        { 0x5C51, 0x1D86, 0x1E45 },
        { 0x1D5C, 0x1D6C, 0x1E46 },
        { 0x1D5A, 0x1D87, 0x1E47 },
    };
    int variant = email.GetDay() % 4;
    text = texts[variant];
    if (variant == 0) {
        int senders[3] = { 0x1D5A, 0x1D58, 0x1D55 };
        text.mSender = senders[reader.mEmail.GetCodeY()];
    } else if (variant == 2) {
        int senders[2] = { 0x5CFD, 0x1D5E };
        text.mSender = senders[reader.mEmail.GetCodeX()];
    }
    return PickText(part, text);
}

// The button does not work while the setting is on and the season allows no trades.
int DatabaseEmailTradeBlockNews::CheckAction(const DatabaseCompactRow& email) const
{
    int result = DatabaseEmailKind::CheckAction(email);
    if (result != 1)
        return result;
    if (lbl_8061930C->GetSavedGameOptions()->mTradeDeadline == 1 && cSeason::Get()->IsTradeDeadlineOver() != 0)
        return 3;
    return 6;
}

// Sent for major league trades with a good player in them. The better player comes first.
void DatabaseEmailTradeNews::SendTrade(unsigned int firstPlayer, unsigned int firstTeam,
                                       unsigned int secondPlayer, unsigned int secondTeam)
{
    if (mBlocked)
        return;
    cDatabaseTableManager* manager = lbl_8061930C;
    if (manager->GetTeamLevel(firstTeam) == 0 && manager->GetTeamLevel(secondTeam) == 0) {
        int firstPotential = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, firstPlayer);
        int secondPotential = manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, secondPlayer);
        if (firstPotential > 2 || secondPotential > 2) {
            signed char firstRow = manager->GetTeamRow(firstTeam);
            signed char secondRow = manager->GetTeamRow(secondTeam);
            if (secondPotential > firstPotential) {
                DatabasePackedCodesRow email(GetKind(), secondPlayer, firstPlayer, 0, secondRow, firstRow, 0, 0,
                                             0);
                Send(&email, 0, 0, 0);
            } else {
                DatabasePackedCodesRow email(GetKind(), firstPlayer, secondPlayer, 0, firstRow, secondRow, 0, 0,
                                             0);
                Send(&email, 0, 0, 0);
            }
        }
    }
}

// Has two texts, by the day.
int DatabaseEmailTradeNews::GetTextId(int part, const DatabaseCompactRow& email) const
{
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    DatabaseEmailText texts[2] = {
        { 0x1D5A, 0x1D6D, 0x1E24 },
        { 0x1D5A, 0x1D88, 0x1E25 },
    };
    text = texts[email.GetDay() % 2];
    return PickText(part, text);
}

// Has nothing of its own to set up.
DatabaseEmailOwnerNews::DatabaseEmailOwnerNews()
{
}

// A budget cut goes with two of the codes.
void DatabaseEmailOwnerNews::SendNews(int code)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    unsigned int team = manager->ReadPayloadIntByKey(0, manager->GetLabelRowWord(0));
    int money = code == 4 ? -10000000 : code == 3 ? -5000000 : 0;
    DatabasePackedCodesRow email(kEmailOwnerNews, team, money, 0, 0, code, 0, 0);
    Send(&email, 0, 0, 0);
}

// Each piece of news has its own text, from the same sender.
int DatabaseEmailOwnerNews::GetTextId(int part, const DatabaseCompactRow& email) const
{
    int code = GetCode(email);
    DatabaseEmailText text = { -1, -1, -1 };
    DatabaseEmailReader reader(email);
    text.mSender = 0x5A15;
    switch (code) {
    case 1:
        text.mSubject = 0x1D95;
        text.mBody = 0x5C55;
        break;
    case 2:
        text.mSubject = 0x5C6B;
        text.mBody = 0x5C6C;
        break;
    case 5:
        text.mSubject = 0x5C56;
        text.mBody = 0x5C57;
        break;
    case 6:
        text.mSubject = 0x5C58;
        text.mBody = 0x5C59;
        break;
    case 7:
        text.mSubject = 0x5C5A;
        text.mBody = 0x5C5B;
        break;
    case 8:
        text.mSubject = 0x5C5C;
        text.mBody = 0x5C5D;
        break;
    case 9:
        text.mSubject = 0x5C5E;
        text.mBody = 0x5C5F;
        break;
    case 3:
        text.mSubject = 0x5C60;
        text.mBody = 0x5C61;
        break;
    case 4:
        text.mSubject = 0x5C62;
        text.mBody = 0x5C63;
        break;
    case 10:
        text.mSubject = 0x5D0E;
        text.mBody = 0x5D0F;
        break;
    case 11:
        text.mSubject = 0x5DC2;
        text.mBody = 0x5DC3;
        break;
    case 12:
        text.mSubject = 0x5DC4;
        text.mBody = 0x5DC5;
        break;
    case 13:
        text.mSubject = 0x5DC6;
        text.mBody = 0x5DC7;
        break;
    case 14:
        text.mSubject = 0x5DC8;
        text.mBody = 0x5DC9;
        break;
    case 15:
        text.mSubject = 0x5DCA;
        text.mBody = 0x5DCB;
        break;
    case 16:
        text.mSubject = 0x5DCD;
        text.mBody = 0x5DCE;
        break;
    case 17:
        text.mSubject = 0x5DCF;
        text.mBody = 0x5DD0;
        break;
    case 18:
        text.mSubject = 0x5DD1;
        text.mBody = 0x5DD2;
        break;
    }
    return PickText(part, text);
}

// News that something can be built opens the screen it is built on.
int DatabaseEmailOwnerNews::GetAction(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    switch (reader.mEmail.GetCodeU()) {
    case 5:
        return kEmailActionUpgrade;
    case 6:
        return kEmailActionConcession;
    case 7:
        return kEmailActionStore;
    case 8:
        return kEmailActionPromoDay;
    case 9:
        return kEmailActionAttractions;
    default:
        return kEmailActionNone;
    }
}

// Which of the eighteen pieces of news this is, or 0.
int DatabaseEmailOwnerNews::GetCode(const DatabaseCompactRow& email) const
{
    DatabaseEmailReader reader(email);
    int code = reader.mEmail.GetCodeU();
    if (code >= 1 && code <= 18)
        return code;
    return 0;
}

extern "C" {
extern const int* lbl_80622DD0;
}

// What a new price does to the sales: a part that is always the same and a random one on top.
struct PriceEffect {
    float mSpread;
    float mBase;
    int mExtra;
};

extern "C" {
// By how many steps food and drinks are below or above their usual price.
extern const PriceEffect lbl_80601B70[10];
extern const PriceEffect lbl_80601BE8[12];
// The same for souvenirs, by the kind of souvenir: one table for any lower price, and one for each
// step above.
extern const PriceEffect lbl_80601C78[2];
extern const int lbl_80601C90[kNumSouvenirs];
extern const PriceEffect lbl_80601CC8[8][2];
// Which part of the seats a ticket price fills, by section and by how many steps it is above the lowest.
extern const PriceEffect lbl_80601D88[kNumSeatSections][21];
// Which part of the fans buys each good at its usual price.
extern float lbl_806E0328[kNumConcessions];
extern float lbl_806E035C[kNumSouvenirs];
// How much stands, staff, stores and the stadium count in the rating of the ballpark.
extern float lbl_806E03A0[4];
// What a larger or a smaller payroll brings, as a part of the change.
extern float lbl_806EF9B8;
extern float lbl_806EF9BC;
// How many fans come, by the club's record from bad to good,
extern float lbl_806E02D8;
extern float lbl_806E02DC;
extern float lbl_806E02E0;
extern float lbl_806E02E4;
extern float lbl_806E02E8;
extern float lbl_806E02EC;
extern float lbl_806E02F0;
extern float lbl_806E02F4;
extern float lbl_806E02F8;
// by how much the fans care,
extern float lbl_806E02FC;
extern float lbl_806E0300;
extern float lbl_806E0304;
extern float lbl_806E0308;
extern float lbl_806E030C;
extern float lbl_806E0310;
// and by the strength of the visitors.
extern float lbl_806E0314;
extern float lbl_806E0318;
extern float lbl_806E031C;
extern float lbl_806E0320;
extern float lbl_806E0324;
// Values that replace the attendance and the fans' interest while the game is tested.
extern int lbl_80622DD4;
extern float lbl_80622DD8[kNumSeatSections];
extern int lbl_80622DEC;
extern int lbl_80622DF0;

int fn_805986F8(unsigned int team);
float fn_80598764();
float fn_8059889C(unsigned int team);
}

// Sets up the choices for the look of the ballpark, and what each level of an upgrade costs.
cOwnerStadium::cOwnerStadium(cOwnerLedger* ledger)
    : mScoreboard(ledger, kOwnerExpenseScoreboard, 0.3f, 0x14DC),
      mCelebration(ledger, kOwnerExpenseCelebration, 0.3f, 0x14DE),
      mLighting(ledger, kOwnerExpenseLighting, 0.3f, 0x14E0), mLogo(ledger, kOwnerExpenseLogo, 0.3f, 0x14E1),
      mRestaurant(ledger, kOwnerExpenseRestaurant, 0.3f, 0x14E2), mSeats(ledger, kOwnerExpenseSeats, 0.3f, 0x14DD), mIsBuilt(0),
      mIsFullyUpgraded(0), mStoredKey(0)
{
    mName.AddOption(0x264);
    mName.AddOption(0x157C);
    mName.AddOption(0x157D);
    mName.AddOption(0x157E);
    mName.AddOption(0x157F);
    mName.AddOption(0x1580);
    mName.AddOption(0x1581);
    mName.AddOption(0x1582);
    mName.AddOption(0x1583);
    mName.AddOption(0x1584);
    mName.AddOption(0x1585);
    mName.AddOption(0x1586);
    mName.AddOption(0x1587);
    mName.AddOption(0x1588);
    mName.AddOption(0x1589);
    mName.AddOption(0x158A);
    mName.AddOption(0x158B);

    mBackground.SetTitle(0x15E0);
    mBackground.AddOption(0x14F0);
    mBackground.AddOption(0x14F1);
    mBackground.AddOption(0x14F2);

    mWallHeight.SetTitle(0x15E2);
    mWallHeight.AddOption(0x14F6);
    mWallHeight.AddOption(0x14F7);
    mWallHeight.AddOption(0x14F8);
    mWallHeight.AddOption(0x14F9);

    mUnkC8.SetTitle(0x15E3);
    mUnkC8.AddOption(0x1500);
    mUnkC8.AddOption(0x1502);
    mUnkC8.AddOption(0x1501);

    mUnkEC.SetTitle(0x15EA);
    mUnkEC.AddOption(0x1509);
    mUnkEC.AddOption(0x150A);
    mUnkEC.AddOption(0x150B);

    mUnk110.SetTitle(0x15E6);
    mUnk110.AddOption(0x14FD);
    mUnk110.AddOption(0x14FF);
    mUnk110.AddOption(0x14FC);

    mUnk134.SetTitle(0x15E5);
    mUnk134.AddOption(0x14FD);
    mUnk134.AddOption(0x14FC);
    mUnk134.AddOption(0x14FE);

    mUnk158.SetTitle(0x15EB);
    mUnk158.AddOption(0x150F);
    mUnk158.AddOption(0x1510);
    mUnk158.AddOption(0x1511);

    mGrass.SetTitle(0x15E1);
    mGrass.AddOption(0x14F3);
    mGrass.AddOption(0x14F4);
    mGrass.AddOption(0x14F5);

    mMowPattern.SetTitle(0x15E4);
    mMowPattern.AddOption(0x14FA);
    mMowPattern.AddOption(0x14FB);

    mDirt.SetTitle(0x15E8);
    mDirt.AddOption(0x1506);
    mDirt.AddOption(0x1507);
    mDirt.AddOption(0x1508);

    mBattersBox.SetTitle(0x15E7);
    mBattersBox.AddOption(0x1503);
    mBattersBox.AddOption(0x1504);
    mBattersBox.AddOption(0x1505);

    mFieldLogo.SetTitle(0x15E9);
    mFieldLogo.AddOption(0x150C);
    mFieldLogo.AddOption(0x150D);
    mFieldLogo.AddOption(0x150E);

    mScoreboard.AddLevel(0x1518, 0x151E, 0.0f, 0.0f, 1);
    mScoreboard.AddLevel(0x1519, 0x151F, 2.5f, 0.5f, 1);
    mScoreboard.AddLevel(0x151A, 0x1520, 5.0f, 1.0f, 1);
    mScoreboard.AddLevel(0x151B, 0x1521, 10.0f, 2.0f, 1);
    mScoreboard.AddLevel(0x151C, 0x1522, 15.0f, 3.0f, 1);
    mScoreboard.AddLevel(0x151D, 0x1523, 20.0f, 4.0f, 1);
    mScoreboard.BuyLevel(0, -1.0f, -1.0f);

    mCelebration.AddLevel(0x4B3, 0xBBC, 0.0f, 0.0f, 1);
    mCelebration.AddLevel(0x1531, 0x1537, 1.0f, 0.2f, 1);
    mCelebration.AddLevel(0x1532, 0x1538, 2.0f, 0.4f, 1);
    mCelebration.AddLevel(0x1533, 0x1539, 3.0f, 0.6f, 1);
    mCelebration.AddLevel(0x1534, 0x153A, 4.0f, 0.8f, 1);
    mCelebration.AddLevel(0x1535, 0x153B, 5.0f, 1.0f, 1);
    mCelebration.BuyLevel(0, -1.0f, -1.0f);

    mLighting.AddLevel(0x153D, 0x1543, 0.0f, 0.0f, 1);
    mLighting.AddLevel(0x153E, 0x1544, 2.0f, 0.2f, 1);
    mLighting.AddLevel(0x153F, 0x1545, 3.0f, 0.4f, 1);
    mLighting.AddLevel(0x1540, 0x1546, 4.0f, 0.6f, 1);
    mLighting.AddLevel(0x1541, 0x1547, 5.0f, 0.8f, 1);
    mLighting.BuyLevel(0, -1.0f, -1.0f);

    mLogo.AddLevel(0x4B3, 0xBBC, 0.0f, 0.0f, 1);
    mLogo.AddLevel(0x1549, 0x154F, 1.0f, 0.2f, 1);
    mLogo.AddLevel(0x154A, 0x1550, 2.0f, 0.4f, 1);
    mLogo.AddLevel(0x154B, 0x1551, 3.0f, 0.6f, 1);
    mLogo.AddLevel(0x154C, 0x1552, 4.0f, 0.8f, 1);
    mLogo.AddLevel(0x154D, 0x1553, 5.0f, 1.0f, 1);
    mLogo.BuyLevel(0, -1.0f, -1.0f);

    mRestaurant.AddLevel(0x4B3, 0xBBC, 0.0f, 0.0f, 1);
    mRestaurant.AddLevel(0x1555, 0x155B, 1.0f, 0.2f, 1);
    mRestaurant.AddLevel(0x1556, 0x155C, 2.0f, 0.4f, 1);
    mRestaurant.AddLevel(0x1557, 0x155D, 5.0f, 1.0f, 1);
    mRestaurant.AddLevel(0x1558, 0x155E, 7.5f, 1.5f, 1);
    mRestaurant.AddLevel(0x1559, 0x155F, 10.0f, 2.0f, 1);
    mRestaurant.BuyLevel(0, -1.0f, -1.0f);

    mSeats.AddLevel(0x1524, 0x152A, 0.0f, 1.0f, 20000);
    mSeats.AddLevel(0x1525, 0x152B, 4.0f, 6.0f, 5000);
    mSeats.AddLevel(0x1526, 0x152C, 10.0f, 5.0f, 8000);
    mSeats.AddLevel(0x1527, 0x152D, 20.0f, 12.0f, 9050);
    mSeats.AddLevel(0x1528, 0x152E, 30.0f, 10.0f, 10000);
    mSeats.AddLevel(0x1529, 0x152F, 40.0f, 4.0f, 13000);
    mSeats.BuyLevel(0, -1.0f, -1.0f);
}

// Picks the first option of every part but two, and starts every upgrade over.
void cOwnerStadium::SetDefaults()
{
    mIsBuilt = 1;
    for (int part = 0; part < kNumStadiumParts; ++part)
        GetOptions(part)->SelectFirst();
    mUnk134.SetSelection(1);
    mGrass.SetSelection(2);
    for (int upgrade = 0; upgrade < kNumStadiumUpgrades; ++upgrade)
        GetUpgrade(upgrade)->BuyFirstLevel();
    mIsFullyUpgraded = 0;
}

// Forgets the ballpark of the last career.
void cOwnerStadium::ResetState()
{
    mStoredKey = 0;
    mIsBuilt = 0;
}

// Remembers when every upgrade has reached its last level.
void cOwnerStadium::CheckFullyUpgraded()
{
    if (!mIsFullyUpgraded) {
        for (int upgrade = 0; upgrade < kNumStadiumUpgrades; ++upgrade) {
            if (GetUpgrade(upgrade)->GetNextLevel() != -1)
                return;
        }
        mIsFullyUpgraded = 1;
    }
}

// Saves the club that the ballpark belongs to.
void cOwnerStadium::SetStoredKey(int key)
{
    mStoredKey = key;
}

// Returns the choices for one part of the ballpark, in the order of the screen.
cStadiumOptions* cOwnerStadium::GetOptions(int index)
{
    switch (index) {
    case 0:
        return &mName;
    case 1:
        return &mBackground;
    case 2:
        return &mWallHeight;
    case 3:
        return &mUnkC8;
    case 4:
        return &mUnkEC;
    case 5:
        return &mUnk110;
    case 6:
        return &mUnk134;
    case 7:
        return &mUnk158;
    case 8:
        return &mGrass;
    case 9:
        return &mMowPattern;
    case 10:
        return &mDirt;
    case 11:
        return &mBattersBox;
    case 12:
        return &mFieldLogo;
    default:
        return &mName;
    }
}

// Returns one of the six parts that can be built up, in the order of the screen.
cStadiumUpgrade* cOwnerStadium::GetUpgrade(int index)
{
    switch (index) {
    case 0:
        return &mScoreboard;
    case 1:
        return &mSeats;
    case 2:
        return &mCelebration;
    case 3:
        return &mLighting;
    case 4:
        return &mLogo;
    case 5:
        return &mRestaurant;
    default:
        return &mScoreboard;
    }
}

// Saves or loads the choices, the upgrades and the ballpark's state.
void cOwnerStadium::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    mName.Transfer(cursor, transfer);
    mBackground.Transfer(cursor, transfer);
    mWallHeight.Transfer(cursor, transfer);
    mUnkC8.Transfer(cursor, transfer);
    mUnkEC.Transfer(cursor, transfer);
    mUnk110.Transfer(cursor, transfer);
    mUnk134.Transfer(cursor, transfer);
    mUnk158.Transfer(cursor, transfer);
    mGrass.Transfer(cursor, transfer);
    mMowPattern.Transfer(cursor, transfer);
    mDirt.Transfer(cursor, transfer);
    mBattersBox.Transfer(cursor, transfer);
    mFieldLogo.Transfer(cursor, transfer);
    mScoreboard.Transfer(cursor, transfer);
    mCelebration.Transfer(cursor, transfer);
    mLighting.Transfer(cursor, transfer);
    mLogo.Transfer(cursor, transfer);
    mRestaurant.Transfer(cursor, transfer);
    mSeats.Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, &mIsBuilt, sizeof(mIsBuilt));
    transfer.TransferBytes(cursor, &mIsFullyUpgraded, sizeof(mIsFullyUpgraded));
    transfer.TransferBytes(cursor, &mStoredKey, sizeof(mStoredKey));
}

// Counts the levels that were built on top of the first ones; all 29 make a full rating.
float cOwnerStadium::GetRating()
{
    const float levelRating = 1.0f / 29.0f;
    float rating = 0.0f;
    int levels = 0;
    for (int upgrade = 0; upgrade < kNumStadiumUpgrades; ++upgrade) {
        cStadiumUpgrade* item = GetUpgrade(upgrade);
        if (item->GetLevel() > 0)
            levels += item->GetLevel();
    }
    rating = levels * levelRating;
    rating = Max(Min(rating, 1.0f), 0.0f);
    return rating;
}

// Selects the first option the way the player does.
void cStadiumOptions::SelectFirst()
{
    SetSelection(0);
}

// Returns zero when there is no such option.
int cStadiumOptions::GetStoredOption(const int* options, int index)
{
    if (index >= 0 && index < Count()) {
        return options[index];
    }
    return 0;
}

// Saves or loads which option is selected.
void cStadiumOptions::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mSelection, sizeof(mSelection));
}

// Starts without a typed name and without names to choose from.
cStadiumNames::cStadiumNames()
{
    ClearTypedName();
    for (int i = 0; i < kNumStadiumNames; ++i)
        mOptions[i] = 0;
}

// Keeps the name that the user typed.
void cStadiumNames::SetTypedName(const unsigned short* name)
{
    USTR_strcpy(mTypedName, name);
    mTypedName[20] = 0;
}

// Adds a name if there is still room for it.
void cStadiumNames::AddOption(int option)
{
    if (Count() < kNumStadiumNames) {
        mOptions[Count()] = option;
        ++mCount;
    }
}

// Returns the text of a name.
int cStadiumNames::GetOption(int index)
{
    return GetStoredOption(mOptions, index);
}

// Puts the invitation to type a name where the name goes.
void cStadiumNames::ClearTypedName()
{
    USTR_frombytes(mTypedName, (const unsigned char*)"Create Own Name");
    mTypedName[19] = 0;
}

// Forgets the typed name as well.
void cStadiumNames::SelectFirst()
{
    ClearTypedName();
    cStadiumOptions::SelectFirst();
}

// Saves or loads the typed name after the selection.
void cStadiumNames::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cStadiumOptions::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mTypedName, sizeof(mTypedName));
}

// Starts without options.
cStadiumOptionList::cStadiumOptionList()
{
    for (int i = 0; i < kMaxStadiumOptions; ++i)
        mOptions[i] = 0;
}

// Adds an option if there is still room for it.
void cStadiumOptionList::AddOption(int option)
{
    if (Count() < kMaxStadiumOptions) {
        mOptions[Count()] = option;
        ++mCount;
    }
}

// Returns the text of an option.
int cStadiumOptionList::GetOption(int index)
{
    return GetStoredOption(mOptions, index);
}

// Makes room for six levels, none of which is there yet.
cStadiumUpgradeBase::cStadiumUpgradeBase(cOwnerLedger* ledger, int account, float resaleRate, short name)
    : cOwnerItems(ledger, account, kMaxUpgradeLevels, resaleRate, name), mLevelCount(0)
{
}

// Adds a level that the owner can buy once.
void cStadiumUpgradeBase::AddLevel(int name, int description, float price, float yearlyCost, int limit)
{
    if (mLevelCount < *lbl_80622DD0) {
        const float million = 1000000.0f;
        price *= million;
        yearlyCost *= million;
        cOwnerItems::SetItem(mLevelCount, price, yearlyCost, name, 1, limit);
        mDescriptions[mLevelCount].mText = description;
        ++mLevelCount;
    }
}

// Returns what the owner gets for giving up a level.
float cStadiumUpgradeBase::GetLevelResaleValue(int level)
{
    return cOwnerItems::GetResaleValue(level, 1);
}

// Tells whether the upgrade has such a level.
int cStadiumUpgradeBase::IsLevelValid(int level)
{
    if (level >= 0 && level < mLevelCount)
        return 1;
    return 0;
}

// Returns the text that describes a level, or the first level's.
cStadiumUpgradeBase::Description* cStadiumUpgradeBase::GetDescription(int level)
{
    if (IsLevelValid(level))
        return &mDescriptions[level];
    return mDescriptions;
}

// Returns the level that has been built.
int cStadiumUpgrade::GetLevel()
{
    return mLevel;
}

// Returns the level that can be built next, or -1 after the last one.
int cStadiumUpgrade::GetNextLevel()
{
    if (mLevel + 1 >= mLevelCount)
        return -1;
    return mLevel + 1;
}

// Starts at the lowest level.
cStadiumUpgrade::cStadiumUpgrade(cOwnerLedger* ledger, int account, float resaleRate, int name)
    : cStadiumUpgradeBase(ledger, account, resaleRate, name), mLevel(0)
{
}

// Adds up the yearly costs of a level and the ones below it.
float cStadiumUpgrade::GetTotalYearlyCost(int level)
{
    if (IsLevelValid(level)) {
        float total = 0.0f;
        for (int i = 0; i <= level; ++i) {
            total += GetItem(i)->mYearlyCost;
        }
        return total;
    }
    return 0.0f;
}

// Buys the first level once, and any other level only after the one below it.
void cStadiumUpgrade::BuyLevel(int level, float price, float yearlyCost)
{
    if (IsLevelValid(level)) {
        int canBuy = 0;
        if (level == 0)
            canBuy = !GetCount(0);
        else if (level == mLevel + 1)
            canBuy = 1;

        if (canBuy) {
            mLevel = level;
            cOwnerItems::Buy(level, price, yearlyCost, 1);
        }
    }
}

// Sells the highest level that was built. The first one stays.
void cStadiumUpgrade::SellLevel(int level)
{
    if (IsLevelValid(level) && level != 0 && level == mLevel) {
        cOwnerItems::Sell(level, 1);
        --mLevel;
    }
}

// Goes back to the first level.
void cStadiumUpgrade::BuyFirstLevel()
{
    Reset();
    BuyLevel(0, -1.0f, -1.0f);
    mLevel = 0;
}

// Saves or loads the level after what was bought.
void cStadiumUpgrade::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cOwnerItems::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, &mLevel, sizeof(mLevel));
}

// Takes away every level, the first one too.
void cStadiumUpgrade::Reset()
{
    ClearCounts();
    mLevel = -1;
}

// Sets how many seats each section can have. They cost nothing on their own.
cSeatSections::cSeatSections(cOwnerLedger* ledger, float resaleRate, int name)
    : cOwnerItems(ledger, kOwnerExpenseSeatSections, kNumSeatSections, resaleRate, name)
{
    SetItem(0, 0.0f, 0.0f, 0x1612, 16000, 1);
    SetItem(1, 0.0f, 0.0f, 0x1613, 24000, 1);
    SetItem(2, 0.0f, 0.0f, 0x1614, 2000, 1);
    SetItem(3, 0.0f, 0.0f, 0x1615, 23000, 1);
    SetItem(4, 0.0f, 0.0f, 0x1616, 50, 1);
}

// Takes all the seats away.
void cSeatSections::Reset()
{
    ClearCounts();
}

// Sets how many seats each level adds, by section.
cSeatingUpgrade::cSeatingUpgrade(cOwnerLedger* ledger, int account, float resaleRate, int name)
    : cStadiumUpgrade(ledger, kOwnerExpenseSeats, resaleRate, name), mSections(0)
{
    mSections = new ((cMemHeap*)0) cSeatSections(ledger, 0.5f, name);
    for (int level = 0; level < kMaxUpgradeLevels; ++level) {
        for (int section = 0; section < kNumSeatSections; ++section)
            mSeats[level][section] = 0;
    }
    mSeats[0][0] = 12000;
    mSeats[0][1] = 8000;
    mSeats[1][1] = 3000;
    mSeats[1][2] = 2000;
    mSeats[2][3] = 8000;
    mSeats[3][1] = 3000;
    mSeats[3][3] = 6000;
    mSeats[3][4] = 50;
    mSeats[4][0] = 4000;
    mSeats[4][1] = 6000;
    mSeats[5][1] = 4000;
    mSeats[5][3] = 9000;
}

// Deletes the seat sections.
cSeatingUpgrade::~cSeatingUpgrade()
{
    if (mSections) {
        delete mSections;
        mSections = 0;
    }
}

// Adds the level's seats to the sections.
void cSeatingUpgrade::BuyLevel(int level, float price, float yearlyCost)
{
    cStadiumUpgrade::BuyLevel(level, price, yearlyCost);
    for (int section = 0; section < kNumSeatSections; ++section) {
        if (mSeats[level][section] > 0)
            mSections->Buy(section, -1.0f, -1.0f, mSeats[level][section]);
    }
}

// Takes the level's seats away from the sections.
void cSeatingUpgrade::SellLevel(int level)
{
    cStadiumUpgrade::SellLevel(level);
    for (int section = 0; section < kNumSeatSections; ++section) {
        if (mSeats[level][section] > 0)
            mSections->Sell(section, mSeats[level][section]);
    }
}

// Returns how many seats a section has now.
int cSeatingUpgrade::GetSectionSeats(int section)
{
    return mSections->GetCount(section);
}

// Adds up the seats of a level and the ones below it.
int cSeatingUpgrade::GetCapacity(int level)
{
    int total = 0;
    for (int i = 0; i <= level; ++i) {
        for (int section = 0; section < kNumSeatSections; ++section) {
            total += mSeats[i][section];
        }
    }
    return total;
}

// Goes back to the seats of the first level.
void cSeatingUpgrade::BuyFirstLevel()
{
    Reset();
    cStadiumUpgrade::BuyFirstLevel();
}

// Takes away every level and all the seats.
void cSeatingUpgrade::Reset()
{
    cStadiumUpgrade::Reset();
    mSections->Reset();
}

// Saves or loads the sections after the levels.
void cSeatingUpgrade::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cStadiumUpgrade::Transfer(cursor, transfer);
    mSections->Transfer(cursor, transfer);
}

// Opens the club's business. Nothing is booked yet.
cOwnerFinances::cOwnerFinances()
    : mLedger(0), mStands(0), mStaff(0), mStores(0), mPromotions(0), mTicketPrices(0), mConcessionPrices(0),
      mSouvenirPrices(0), mUnk20(0), mDay(-1), mNews(0), mAttendance(0), mNextPayrollDay(0), mPayrollRevenue(0.0f),
      mLastPayrollDay(0), mWasWarned(0), mUnkB8(0.0f), mPayroll(0.0f), mHasStartingBalance(0)
{
    for (int year = 0; year < kMaxOwnerYears; ++year)
        mYearBalances[year] = 0.0f;
    if (!mLedger)
        mLedger = new ((cMemHeap*)0) cOwnerLedger;
    if (!mStaff)
        mStaff = new ((cMemHeap*)0) cOwnerStaff(mLedger, 0.3f, 0x574F);
    if (!mStands)
        mStands = new ((cMemHeap*)0) cConcessionStands(mLedger, 0.3f, 0x577E);
    if (!mConcessionPrices)
        mConcessionPrices = new ((cMemHeap*)0) cConcessionPrices(mStands, mLedger, 0x577F);
    if (!mStores)
        mStores = new ((cMemHeap*)0) cSouvenirStores(mLedger, 0.3f, 0x583A);
    if (!mSouvenirPrices)
        mSouvenirPrices = new ((cMemHeap*)0) cSouvenirPrices(mStores, mLedger, 0x583B);
    if (!mUnk20)
        mUnk20 = new ((cMemHeap*)0) cUnkPrices(mLedger, 0x5C6D);
    if (!mTicketPrices)
        mTicketPrices = new ((cMemHeap*)0) cTicketPrices(mLedger, 0x14C9);
    if (!mPromotions)
        mPromotions = new ((cMemHeap*)0) cOwnerPromotions(mLedger, 0x14CC);
    if (!mNews)
        mNews = new ((cMemHeap*)0) cOwnerNews;
    if (!mAttendance)
        mAttendance = new ((cMemHeap*)0) cOwnerAttendance;
}

// Closes the business, the last part first.
cOwnerFinances::~cOwnerFinances()
{
    if (mAttendance) {
        delete mAttendance;
        mAttendance = 0;
    }
    if (mNews) {
        delete mNews;
        mNews = 0;
    }
    if (mPromotions) {
        delete mPromotions;
        mPromotions = 0;
    }
    if (mTicketPrices) {
        delete mTicketPrices;
        mTicketPrices = 0;
    }
    if (mUnk20) {
        delete mUnk20;
        mUnk20 = 0;
    }
    if (mSouvenirPrices) {
        delete mSouvenirPrices;
        mSouvenirPrices = 0;
    }
    if (mStores) {
        delete mStores;
        mStores = 0;
    }
    if (mConcessionPrices) {
        delete mConcessionPrices;
        mConcessionPrices = 0;
    }
    if (mStands) {
        delete mStands;
        mStands = 0;
    }
    if (mStaff) {
        delete mStaff;
        mStaff = 0;
    }
    if (mLedger) {
        delete mLedger;
        mLedger = 0;
    }
}

// Gives the club its first money: nothing, 2 million, 5 million or 3 percent of the payroll, by the
// budget difficulty. From then on the days are booked, starting before the first game of any league.
void cOwnerFinances::SetStartingBalance(unsigned int organization)
{
    if (cFESettings::Get()->IsOwner() != true || mHasStartingBalance)
        return;
    cDatabaseTableManager* database = lbl_8061930C;
    float payroll = database->GetPayroll(database->GetLabelRowWord(0));
    float balance = 0.0f;
    switch (database->GetSavedGameOptions()->mBudgetDifficulty) {
    case 0:
        balance = 0.0f;
        break;
    case 1:
        balance = 2000000.0f;
        break;
    case 2:
        balance = 5000000.0f;
        break;
    default:
        balance = payroll * 0.03f;
        break;
    }
    mLedger->SetStartingBalance(balance);
    mHasStartingBalance = 1;
    mWasWarned = 0;
    int first = database->GetGameDay(0, kTeamLevelMajor);
    // Nothing uses this count. The ledger's StartSeason begins the same way and does.
    int games = database->CountGames(kTeamLevelMajor);
    for (int league = 0; league < 4; ++league) {
        int count = database->CountGames(league);
        if (count > 0) {
            int day = database->GetGameDay(0, league);
            if (day < first)
                first = day;
        }
    }
    mDay = first;
}

// Starts a season without promotions, and with the payrolls of the day.
void cOwnerFinances::StartSeason()
{
    if (cFESettings::Get()->IsOwner() != true)
        return;
    cSeason* season = cSeason::Get();
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    mPromotions->ClearSchedule();
    mLedger->StartSeason();
    if (season->IsRegularSeason()) {
        UpdatePayrollRevenue(1);
        UpdatePayroll();
        UpdateMinorsPayroll();
    }
    mWasWarned = 0;
    if (!mHasStartingBalance)
        SetStartingBalance(organization);
}

// Writes down how much money the club has at the end of a year.
void cOwnerFinances::SaveYearBalance()
{
    if (cFESettings::Get()->IsOwner() != true)
        return;
    if (mDay != 0) {
        int year = GetDayDate(mDay).year - kFirstOwnerYear;
        if (year >= 0)
            mYearBalances[year] = mLedger->GetBalance();
    }
}

// Does nothing when a season ends.
void cOwnerFinances::EndSeason() {}

// Goes back to a club without money that owns nothing.
void cOwnerFinances::Reset()
{
    if (cFESettings::Get()->IsOwner() != true)
        return;
    mUnkB8 = 0.0f;
    mPayroll = 0.0f;
    for (int year = 0; year < kMaxOwnerYears; ++year)
        mYearBalances[year] = 0.0f;
    mLedger->SetStartingBalance(0.0f);
    mLedger->Reset();
    mNews->Reset();
    mStands->Reset();
    mStores->Reset();
    mTicketPrices->ResetPrices();
    mConcessionPrices->ResetPrices();
    mSouvenirPrices->ResetPrices();
    mStaff->Reset();
    mPromotions->Reset();
    mHasStartingBalance = 0;
    mWasWarned = 0;
}

// Books what the major league players earn in a year.
void cOwnerFinances::UpdatePayroll()
{
    if (cFESettings::Get()->IsOwner() != true)
        return;
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int organization = database->GetLabelRowWord(0);
    mLedger->ClearYearlyExpense(kOwnerExpensePayroll);
    float payroll = database->GetPlayerPayroll(organization);
    mLedger->AddExpense(payroll, kOwnerExpensePayroll, 0, 1);
}

// Books what the minor league players earn in a year.
void cOwnerFinances::UpdateMinorsPayroll()
{
    if (cFESettings::Get()->IsOwner() != true)
        return;
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int organization = database->GetLabelRowWord(0);
    mLedger->ClearYearlyExpense(kOwnerExpenseMinorsPayroll);
    float payroll = database->GetStaffPayroll(organization);
    mLedger->AddExpense(payroll, kOwnerExpenseMinorsPayroll, 0, 1);
}

// Books what the fans paid at the game that was just played, when the club was at home and the game
// has not been booked before. An all-star game can count as a home game too.
void cOwnerFinances::RecordGame()
{
    if (cFESettings::Get()->IsOwner() != true)
        return;
    cSeason* season = cSeason::Get();
    if (!season->IsRegularSeason() && !season->IsPlayoffs())
        return;
    cBackend* setup = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int home = database->GetOrganization(setup->mGame.mState->mTeams[0].mRecord.mKey);
    unsigned int organization = database->GetLabelRowWord(0);
    int game = setup->mConditions->mSeasonGame;
    if (setup->mConditions->mLevel != 0)
        return;
    for (int index = 0; index < mLedger->GetGameCount(); ++index) {
        if (mLedger->GetGame(index) == game)
            return;
    }
    int isHome = organization == home;
    if (!isHome) {
        if (season->mCalendar->IsAllStarGame(game, 0)) {
            int team = cFESettings::FindTeam(database->ReadPayloadIntByKey(0, organization));
            if (HostsAllStarGame(team, season->GetCurrentDay()))
                isHome = 1;
        }
    }
    if (isHome) {
        int last = mLedger->GetLastGame();
        int lastGame = last >= 0 ? mLedger->GetGame(last) : -1;
        if (game > lastGame || season->IsPlayoffs()) {
            mLedger->RecordGame(game);
            mTicketPrices->RecordSales();
            mConcessionPrices->RecordSales();
            mSouvenirPrices->RecordSales();
        }
    }
    if (database->IsScheduleOver(kTeamLevelMajor))
        mPromotions->ClearSchedule();
}

// Books every day since the last one that was booked.
void cOwnerFinances::PassDays()
{
    if (cFESettings::Get()->IsOwner() != true)
        return;
    cSeason* season = cSeason::Get();
    int day = season->GetDay();
    while (day > mDay) {
        if (season->IsRegularSeason() || season->IsPlayoffs())
            mLedger->PassDay();
        ++mDay;
    }
}

// Saves or loads the whole business.
void cOwnerFinances::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mDay, sizeof(mDay));
    mLedger->Transfer(cursor, transfer);
    mStaff->Transfer(cursor, transfer);
    mStands->Transfer(cursor, transfer);
    mConcessionPrices->Transfer(cursor, transfer);
    mTicketPrices->Transfer(cursor, transfer);
    mUnk20->Transfer(cursor, transfer);
    mStores->Transfer(cursor, transfer);
    mSouvenirPrices->Transfer(cursor, transfer);
    mPromotions->Transfer(cursor, transfer);
    TransferFanHappiness(cursor, transfer);
    mNews->Transfer(cursor, transfer);
    mAttendance->Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mYearBalances, sizeof(mYearBalances));
    transfer.TransferBytes(cursor, &mNextPayrollDay, sizeof(mNextPayrollDay));
    transfer.TransferBytes(cursor, &mPayrollRevenue, sizeof(mPayrollRevenue));
    transfer.TransferBytes(cursor, &mLastPayrollDay, sizeof(mLastPayrollDay));
    transfer.TransferBytes(cursor, &mWasWarned, sizeof(mWasWarned));
    transfer.TransferBytes(cursor, &mUnkB8, sizeof(mUnkB8));
    transfer.TransferBytes(cursor, &mPayroll, sizeof(mPayroll));
    transfer.TransferBytes(cursor, &mHasStartingBalance, sizeof(mHasStartingBalance));
}

// Sends the owner's messages of the day. Returns the alert to show, if any.
int cOwnerFinances::UpdateNews()
{
    return mNews->Update();
}

// Weighs what the club has built against what it could build.
float cOwnerFinances::GetBallparkRating()
{
    float rating = 0.0f;
    cDatabaseTableManager* database = lbl_8061930C;
    rating = lbl_806E03A0[0] * mStands->GetRating() + lbl_806E03A0[1] * mStaff->GetRating()
        + lbl_806E03A0[2] * mStores->GetRating() + lbl_806E03A0[3] * database->GetOwnerStadium()->GetRating();
    rating = Max(Min(rating, 1.0f), 0.0f);
    return rating;
}

// Returns a text of the alert that waits.
int cOwnerFinances::TakeAlert(int isTitle)
{
    return mNews->TakeAlert(isTitle);
}

// Returns how much money the club had at the end of a year.
float cOwnerFinances::GetYearBalance(int year)
{
    int index = year - kFirstOwnerYear;
    if (index < 0)
        return 0.0f;
    return mYearBalances[index];
}

// Looks at the payroll once a week. A payroll above 45.5 million brings money in the first year,
// and later a payroll that has changed by 4 million does: the fans follow the players.
void cOwnerFinances::UpdatePayrollRevenue(int isNewSeason)
{
    if (cFESettings::Get()->IsOwner() != true || cSeason::Get()->IsRegularSeason() != true)
        return;
    if (isNewSeason || !mNextPayrollDay || mNextPayrollDay - cSeason::Get()->GetCurrentDay() <= 0) {
        cDatabaseTableManager* database = lbl_8061930C;
        DatabaseEmailInbox* inbox = database->GetEmailInbox();
        cSeason* season = cSeason::Get();
        unsigned int organization = database->GetLabelRowWord(0);
        float excess = 0.0f;
        float payroll = database->GetPayroll(organization);
        if (payroll > 45500000.0f)
            excess = payroll - 45500000.0f;
        float change = payroll - mPayroll;
        float revenue = 0.0f;
        cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
        if (cSeason::Get()->GetCurrentDay() == calendar->GetFirstDay()
            && GetDayDate(cSeason::Get()->GetDay()).year == kFirstOwnerYear) {
            float first = excess * 0.6f;
            float second = excess * 0.25f;
            float third = excess * 0.15f;
            mLedger->ClearYearlyRevenue(kOwnerRevenuePayroll, 0);
            mLedger->ClearYearlyRevenue(kOwnerRevenuePayroll, 1);
            mLedger->ClearYearlyRevenue(kOwnerRevenuePayroll, 2);
            mLedger->AddRevenue(kOwnerRevenuePayroll, 0, first, 0, 0, 1);
            mLedger->AddRevenue(kOwnerRevenuePayroll, 1, second, 0, 0, 1);
            mLedger->AddRevenue(kOwnerRevenuePayroll, 2, third, 0, 0, 1);
            mPayrollRevenue = 0.0f;
            mPayroll = payroll;
        } else if (change > 4000000.0f || change < -4000000.0f) {
            if (change > 0.0f)
                revenue = change * lbl_806EF9B8;
            else
                revenue = change * lbl_806EF9BC;
            if (!mWasWarned && cSeason::Get()->GetCurrentDay() != calendar->GetFirstDay()) {
                inbox->SendOwnerNews(10);
                mWasWarned = 1;
            }
            mPayrollRevenue = revenue / 7.0f;
            mPayroll = payroll;
            float first = mPayrollRevenue * 0.6f;
            float second = mPayrollRevenue * 0.25f;
            float third = mPayrollRevenue * 0.15f;
            mLedger->AddRevenue(kOwnerRevenuePayroll, 0, first, 0, 0, 1);
            mLedger->AddRevenue(kOwnerRevenuePayroll, 1, second, 0, 0, 1);
            mLedger->AddRevenue(kOwnerRevenuePayroll, 2, third, 0, 0, 1);
        } else {
            mPayrollRevenue = 0.0f;
        }
        mNextPayrollDay = cSeason::Get()->GetCurrentDay() + 7;
        mLastPayrollDay = cSeason::Get()->GetCurrentDay();
    } else if (mPayrollRevenue != 0.0f && mLastPayrollDay < cSeason::Get()->GetCurrentDay()) {
        float first = mPayrollRevenue * 0.6f;
        float second = mPayrollRevenue * 0.25f;
        float third = mPayrollRevenue * 0.15f;
        mLedger->AddRevenue(kOwnerRevenuePayroll, 0, first, 0, 0, 1);
        mLedger->AddRevenue(kOwnerRevenuePayroll, 1, second, 0, 0, 1);
        mLedger->AddRevenue(kOwnerRevenuePayroll, 2, third, 0, 0, 1);
        mLastPayrollDay = cSeason::Get()->GetCurrentDay();
    }
}

// Starts without money and without games.
cOwnerLedger::cOwnerLedger()
    : mLastGame(-1), mLastPlayoffGame(-1), mBalance(0.0f), mStartingBalance(0.0f), mSeasonDays(-1),
      mDaysPassed(-1)
{
    Reset();
}

// Books an expense. A yearly amount is paid day by day, anything else leaves the bank now.
void cOwnerLedger::AddExpense(float amount, int account, int item, int isYearly)
{
    if (isYearly) {
        mYearlyExpenses[account][item].mAmount += amount;
    } else {
        mExpenses[account][item] += amount;
        mBalance -= amount;
    }
}

// Returns the last home game of the regular season, or of the playoffs once they have begun.
int cOwnerLedger::GetLastGame()
{
    if (cSeason::Get()->IsPlayoffs())
        return mLastPlayoffGame;
    return mLastGame;
}

// Returns how many home games were played in the regular season, or in the playoffs.
int cOwnerLedger::GetGameCount()
{
    int last;
    if (!cSeason::Get()->IsPlayoffs())
        last = mLastGame;
    else
        last = mLastPlayoffGame;
    return last + 1;
}

// Pays money back, or lowers a yearly amount.
void cOwnerLedger::RemoveExpense(float amount, int account, int item, int isYearly)
{
    if (isYearly)
        mYearlyExpenses[account][item].mAmount -= amount;
    else
        mBalance += amount;
}

// Clears all yearly expenses of an account.
void cOwnerLedger::ClearYearlyExpense(int account)
{
    for (int item = 0; item < kNumLedgerItems; ++item)
        mYearlyExpenses[account][item].mAmount = 0.0f;
}

// Clears one yearly revenue.
void cOwnerLedger::ClearYearlyRevenue(int account, int item)
{
    mYearlyRevenue[account][item].mAmount = 0.0f;
}

// Books what the last home game sold of an item, or a yearly revenue.
void cOwnerLedger::AddRevenue(int account, int item, float price, int available, int sold, int isYearly)
{
    if (isYearly) {
        mYearlyRevenue[account][item].mAmount += price;
    } else if (!cSeason::Get()->IsPlayoffs()) {
        mSales[mLastGame][account][item].mPrice = price;
        mSales[mLastGame][account][item].mAvailable = available;
        mSales[mLastGame][account][item].mSold = sold;
        mBalance += price * sold;
    } else {
        mPlayoffSales[mLastPlayoffGame][account][item].mPrice = price;
        mPlayoffSales[mLastPlayoffGame][account][item].mAvailable = available;
        mPlayoffSales[mLastPlayoffGame][account][item].mSold = sold;
        mBalance += price * sold;
    }
}

// Clears every account and goes back to the starting balance.
void cOwnerLedger::Reset()
{
    int account, item;
    for (account = 0; account < kNumOwnerExpenses; ++account) {
        for (item = 0; item < kNumLedgerItems; ++item)
            mYearlyExpenses[account][item].mAmount = 0.0f;
    }
    for (account = 0; account < kNumOwnerRevenues; ++account) {
        for (item = 0; item < kNumLedgerItems; ++item)
            mYearlyRevenue[account][item].mAmount = 0.0f;
    }
    ClearYear();
    mBalance = mStartingBalance;
}

// Clears what was spent and earned this year, and the games.
void cOwnerLedger::ClearYear()
{
    int i, j, k;
    for (i = 0; i < kNumOwnerExpenses; ++i) {
        for (j = 0; j < kNumLedgerItems; ++j)
            mExpenses[i][j] = 0.0f;
    }
    for (i = 0; i < kNumOwnerRevenues; ++i) {
        for (j = 0; j < kNumLedgerItems; ++j)
            mRevenue[i][j] = 0.0f;
    }
    for (i = 0; i < kMaxHomeGames; ++i) {
        for (j = 0; j < kNumOwnerRevenues; ++j) {
            for (k = 0; k < kNumLedgerItems; ++k) {
                mSales[i][j][k].mPrice = 0.0f;
                mSales[i][j][k].mAvailable = 0;
                mSales[i][j][k].mSold = 0;
            }
        }
        mGames[i].mGame = -1;
        mGames[i].mVisitorStrength = -1.0f;
        mGames[i].mFanInterest = 0;
        mGames[i].mAttendance = -1;
    }
    for (i = 0; i < kMaxPlayoffHomeGames; ++i) {
        for (j = 0; j < kNumOwnerRevenues; ++j) {
            for (k = 0; k < kNumLedgerItems; ++k) {
                mPlayoffSales[i][j][k].mPrice = 0.0f;
                mPlayoffSales[i][j][k].mAvailable = 0;
                mPlayoffSales[i][j][k].mSold = 0;
            }
        }
        mPlayoffGames[i].mGame = -1;
        mPlayoffGames[i].mVisitorStrength = -1.0f;
        mPlayoffGames[i].mFanInterest = 0;
        mPlayoffGames[i].mAttendance = -1;
    }
    mDaysPassed = 0;
    mLastGame = -1;
    mLastPlayoffGame = -1;
    mAverageAttendance = -1;
    mAveragePlayoffAttendance = -1;
}

// Clears the year. The season lasts from the first game day to the last one of any league.
void cOwnerLedger::StartSeason()
{
    ClearYear();
    cDatabaseTableManager* database = lbl_8061930C;
    int first = database->GetGameDay(0, kTeamLevelMajor);
    int last = database->GetGameDay(database->CountGames(kTeamLevelMajor) - 1, kTeamLevelMajor);
    for (int league = 0; league < 4; ++league) {
        int count = database->CountGames(league);
        if (count > 0) {
            int day = database->GetGameDay(0, league);
            if (day < first)
                first = day;
            day = database->GetGameDay(count - 1, league);
            if (day > last)
                last = day;
        }
    }
    mSeasonDays = last - first + 1;
}

// Gives the club its money for a new career.
void cOwnerLedger::SetStartingBalance(float balance)
{
    mStartingBalance = balance;
    mBalance = balance;
}

// Spreads the yearly expenses and revenues over the days of the season.
void cOwnerLedger::BookDay()
{
    int account, item;
    float expense = 0.0f;
    for (account = 0; account < kNumOwnerExpenses; ++account) {
        for (item = 0; item < kNumLedgerItems; ++item) {
            expense = mYearlyExpenses[account][item].mAmount / mSeasonDays;
            mExpenses[account][item] += expense;
            mBalance -= expense;
        }
    }
    float revenue = 0.0f;
    for (account = 0; account < kNumOwnerRevenues; ++account) {
        for (item = 0; item < kNumLedgerItems; ++item) {
            revenue = mYearlyRevenue[account][item].mAmount / mSeasonDays;
            mRevenue[account][item] += revenue;
            mBalance += revenue;
        }
    }
}

// Books a day of the regular season. In the playoffs it books one only after the club has won a series of the
// round: while the series is open nothing is booked.
void cOwnerLedger::PassDay()
{
    if (cSeason::Get()->IsRegularSeason()) {
        BookDay();
        if (mDaysPassed < mSeasonDays)
            ++mDaysPassed;
    } else if (cSeason::Get()->IsPlayoffs()) {
        int state = GetPlayoffStatus(lbl_8061930C->GetLabelRowWord(0), kTeamLevelMajor);
        if (state != RACE_ELIMINATED && state != RACE_OPEN)
            BookDay();
    }
}

// Adds up what an account has spent.
float cOwnerLedger::GetExpense(int account)
{
    float total = 0.0f;
    for (int item = 0; item < kNumLedgerItems; ++item)
        total += mExpenses[account][item];
    return total;
}

// Returns what was spent on one item.
float cOwnerLedger::GetExpense(int account, int item)
{
    return mExpenses[account][item];
}

// Adds up what an account has earned, at the games and day by day.
float cOwnerLedger::GetRevenue(int account)
{
    int game, item;
    float total = 0.0f;
    for (game = 0; game <= mLastGame; ++game) {
        for (item = 0; item < kNumLedgerItems; ++item) {
            Sale& sale = mSales[game][account][item];
            total += sale.mPrice * sale.mSold;
        }
    }
    for (item = 0; item < kNumLedgerItems; ++item)
        total += mRevenue[account][item];
    if (cSeason::Get()->IsPlayoffs()) {
        for (game = 0; game <= mLastPlayoffGame; ++game) {
            for (item = 0; item < kNumLedgerItems; ++item) {
                Sale& sale = mPlayoffSales[game][account][item];
                total += sale.mPrice * sale.mSold;
            }
        }
    }
    return total;
}

// Adds up what one item has earned.
float cOwnerLedger::GetRevenue(int account, int item)
{
    int game;
    float total = 0.0f;
    for (game = 0; game <= mLastGame; ++game) {
        Sale& sale = mSales[game][account][item];
        total += sale.mPrice * sale.mSold;
    }
    total += mRevenue[account][item];
    if (cSeason::Get()->IsPlayoffs()) {
        for (game = 0; game <= mLastPlayoffGame; ++game) {
            Sale& sale = mPlayoffSales[game][account][item];
            total += sale.mPrice * sale.mSold;
        }
    }
    return total;
}

// Adds what the days that are left will cost.
float cOwnerLedger::GetExpectedExpense(int account)
{
    float total = GetExpense(account);
    float daily = 0.0f;
    if (!cSeason::Get()->IsPlayoffs()) {
        for (int item = 0; item < kNumLedgerItems; ++item)
            daily += mYearlyExpenses[account][item].mAmount / mSeasonDays;
        total += daily * (mSeasonDays - mDaysPassed);
    }
    return total;
}

// The same for one item.
float cOwnerLedger::GetExpectedExpense(int account, int item)
{
    float total = GetExpense(account, item);
    if (!cSeason::Get()->IsPlayoffs()) {
        float daily = mYearlyExpenses[account][item].mAmount / mSeasonDays;
        total += daily * (mSeasonDays - mDaysPassed);
    }
    return total;
}

// Adds what the home games and the days that are left will bring.
float cOwnerLedger::GetExpectedRevenue(int account)
{
    int item = 0;
    float perGame = 0.0f;
    float daily = 0.0f;
    float total = GetRevenue(account);
    if (!cSeason::Get()->IsPlayoffs()) {
        for (item = 0; item < kNumLedgerItems; ++item) {
            perGame += GetAverageRevenue(account, item);
            daily += mYearlyRevenue[account][item].mAmount / mSeasonDays;
        }
        int gamesLeft = cSeason::Get()->mCalendar->GetSeasonLength(TEAM_HOME) - GetGameCount();
        total = total + perGame * gamesLeft + daily * (mSeasonDays - mDaysPassed);
    }
    return total;
}

// The same for one item.
float cOwnerLedger::GetExpectedRevenue(int account, int item)
{
    float total = GetRevenue(account, item);
    if (!cSeason::Get()->IsPlayoffs()) {
        int gamesLeft = cSeason::Get()->mCalendar->GetSeasonLength(TEAM_HOME) - GetGameCount();
        total = total + GetAverageRevenue(account, item) * gamesLeft
            + mYearlyRevenue[account][item].mAmount / mSeasonDays * (mSeasonDays - mDaysPassed);
    }
    return total;
}

// Adds up what an account costs on a day of the season.
float cOwnerLedger::GetDailyExpense(int account)
{
    float total = 0.0f;
    for (int item = 0; item < kNumLedgerItems; ++item)
        total += mYearlyExpenses[account][item].mAmount / mSeasonDays;
    return total;
}

// Returns what one item costs on a day of the season.
float cOwnerLedger::GetDailyExpense(int account, int item)
{
    float daily = mYearlyExpenses[account][item].mAmount / mSeasonDays;
    return daily;
}

// Adds up what an account brings on a day of the season.
float cOwnerLedger::GetDailyRevenue(int account)
{
    float total = 0.0f;
    for (int item = 0; item < kNumLedgerItems; ++item)
        total += mYearlyRevenue[account][item].mAmount / mSeasonDays;
    return total;
}

// Returns what one item brings on a day of the season.
float cOwnerLedger::GetDailyRevenue(int account, int item)
{
    float daily = mYearlyRevenue[account][item].mAmount / mSeasonDays;
    return daily;
}

// Saves or loads the whole ledger.
void cOwnerLedger::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, mYearlyExpenses, sizeof(mYearlyExpenses));
    transfer.TransferBytes(cursor, mYearlyRevenue, sizeof(mYearlyRevenue));
    transfer.TransferBytes(cursor, mExpenses, sizeof(mExpenses));
    transfer.TransferBytes(cursor, mRevenue, sizeof(mRevenue));
    transfer.TransferBytes(cursor, mSales, sizeof(mSales));
    transfer.TransferBytes(cursor, mPlayoffSales, sizeof(mPlayoffSales));
    transfer.TransferBytes(cursor, mGames, sizeof(mGames));
    transfer.TransferBytes(cursor, mPlayoffGames, sizeof(mPlayoffGames));
    transfer.TransferBytes(cursor, &mLastGame, sizeof(mLastGame));
    transfer.TransferBytes(cursor, &mLastPlayoffGame, sizeof(mLastPlayoffGame));
    transfer.TransferBytes(cursor, &mBalance, sizeof(mBalance));
    transfer.TransferBytes(cursor, &mStartingBalance, sizeof(mStartingBalance));
    transfer.TransferBytes(cursor, &mSeasonDays, sizeof(mSeasonDays));
    transfer.TransferBytes(cursor, &mDaysPassed, sizeof(mDaysPassed));
    transfer.TransferBytes(cursor, &mAverageAttendance, sizeof(mAverageAttendance));
    transfer.TransferBytes(cursor, &mAveragePlayoffAttendance, sizeof(mAveragePlayoffAttendance));
}

// Returns where a home game is in the calendar, or -1 when it has not been played.
int cOwnerLedger::GetGame(int index)
{
    if (!cSeason::Get()->IsPlayoffs()) {
        if (index >= 0 && index <= mLastGame)
            return mGames[index].mGame;
    } else {
        if (index >= 0 && index <= mLastPlayoffGame)
            return mPlayoffGames[index].mGame;
    }
    return -1;
}

// Averages what an item earned over the home games of the regular season.
float cOwnerLedger::GetAverageRevenue(int account, int item)
{
    float total = 0.0f;
    for (int game = 0; game <= mLastGame; ++game) {
        Sale sale = mSales[game][account][item];
        total += sale.mPrice * sale.mSold;
    }
    if (mLastGame >= 0)
        total /= mLastGame + 1;
    return total;
}

// Averages what an item earned over the last home games.
float cOwnerLedger::GetAverageRevenue(int account, int item, int games)
{
    float total = 0.0f;
    for (int game = 0; game < games; ++game) {
        Sale sale = mSales[mLastGame - game][account][item];
        total += sale.mPrice * sale.mSold;
    }
    total /= games;
    return total;
}

// Averages the part that was sold. Games that had none of the item do not count.
int cOwnerLedger::GetAveragePercentSold(int account, int item)
{
    int game = 0;
    float total = 0.0f;
    int without = 0;
    for (game = 0; game <= mLastGame; ++game) {
        Sale sale = mSales[game][account][item];
        if (sale.mAvailable > 0)
            total += sale.mSold * 100 / sale.mAvailable;
        else
            ++without;
    }
    if (mLastGame - without >= 0)
        total /= mLastGame - without + 1;
    else
        total = 0.0f;
    return (int)total;
}

// The same for the last home games. The games that had none of the item still count in the divisor.
int cOwnerLedger::GetAveragePercentSold(int account, int item, int games)
{
    int game = 0;
    float total = 0.0f;
    int without = 0;
    for (game = 0; game < games; ++game) {
        Sale sale = mSales[mLastGame - game][account][item];
        if (sale.mAvailable > 0)
            total += sale.mSold * 100 / sale.mAvailable;
        else
            ++without;
    }
    if (games - without > 0)
        total /= games;
    else
        total = 0.0f;
    return (int)total;
}

// Returns what a home game sold of an item.
cOwnerLedger::Sale* cOwnerLedger::GetSale(int account, int item, int game)
{
    if (!cSeason::Get()->IsPlayoffs())
        return &mSales[game][account][item];
    return &mPlayoffSales[game][account][item];
}

// Adds up everything that a home game sold.
float cOwnerLedger::GetGameRevenue(int game)
{
    int account, item;
    float total = 0.0f;
    if (!cSeason::Get()->IsPlayoffs()) {
        for (account = 0; account < kNumOwnerRevenues; ++account) {
            for (item = 0; item < kNumLedgerItems; ++item)
                total += mSales[game][account][item].mSold * mSales[game][account][item].mPrice;
        }
    } else {
        for (account = 0; account < kNumOwnerRevenues; ++account) {
            for (item = 0; item < kNumLedgerItems; ++item)
                total += mPlayoffSales[game][account][item].mSold * mPlayoffSales[game][account][item].mPrice;
        }
    }
    return total;
}

// Goes back until the visitors were the team. Returns -1 when they have not come yet.
int cOwnerLedger::FindGameAgainst(int team, int index, int isBefore)
{
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    cDatabaseTableManager* database = lbl_8061930C;
    if (isBefore)
        --index;
    int isFound = 0;
    while (!isFound && index >= 0) {
        int visitors;
        if (!cSeason::Get()->IsPlayoffs()) {
            int home = database->GetGameTeam(mGames[index].mGame, TEAM_HOME, kTeamLevelMajor);
            visitors = calendar->GetOpponent(0, mGames[index].mGame, home);
        } else {
            int home = database->GetGameTeam(mPlayoffGames[index].mGame, TEAM_HOME, kTeamLevelMajor);
            visitors = calendar->GetOpponent(0, mPlayoffGames[index].mGame, home);
        }
        if (visitors == team)
            break;
        --index;
    }
    return index;
}

// Adds a home game, and brings the average attendance up to date.
void cOwnerLedger::RecordGame(int game)
{
    cBackend* setup = lbl_806192E0->mGames[0];
    int attendance = lbl_8061930C->GetOwnerFinances()->mAttendance->GetTotal();
    if (!cSeason::Get()->IsPlayoffs()) {
        ++mLastGame;
        mGames[mLastGame].mGame = game;
        int fanInterest = setup->mConditions->mFanInterest;
        mGames[mLastGame].mFanInterest = fanInterest;
        mGames[mLastGame].mVisitorStrength = setup->mConditions->mVisitorStrength;
        mGames[mLastGame].mAttendance = attendance;
    } else {
        ++mLastPlayoffGame;
        mPlayoffGames[mLastPlayoffGame].mGame = game;
        int fanInterest = setup->mConditions->mFanInterest;
        mPlayoffGames[mLastPlayoffGame].mFanInterest = fanInterest;
        mPlayoffGames[mLastPlayoffGame].mVisitorStrength = setup->mConditions->mVisitorStrength;
        mPlayoffGames[mLastPlayoffGame].mAttendance = attendance;
    }
    if (cSeason::Get()->IsRegularSeason()) {
        if (mLastGame <= 0)
            mAverageAttendance = attendance;
        else
            mAverageAttendance = (mAverageAttendance * mLastGame + attendance) / (mLastGame + 1);
    } else if (cSeason::Get()->IsPlayoffs()) {
        if (mLastPlayoffGame <= 0)
            mAveragePlayoffAttendance = attendance;
        else
            mAveragePlayoffAttendance
                = (mAveragePlayoffAttendance * mLastPlayoffGame + attendance) / (mLastPlayoffGame + 1);
    }
}

// Tells whether a game of the calendar was played at home.
bool cOwnerLedger::HasGame(int game)
{
    return FindGame(game) >= 0;
}

// Finds the home game that was played at a place in the calendar.
int cOwnerLedger::FindGame(int game)
{
    int found = -1;
    int index = 0;
    if (!cSeason::Get()->IsPlayoffs()) {
        for (; index <= mLastGame; ++index) {
            if (game == mGames[index].mGame) {
                found = index;
                break;
            }
        }
    } else {
        for (; index <= mLastPlayoffGame; ++index) {
            if (game == mPlayoffGames[index].mGame) {
                found = index;
                break;
            }
        }
    }
    return found;
}

// Returns how much the fans cared about the club at a home game.
int cOwnerLedger::GetFanInterest(int game)
{
    int index = FindGame(game);
    if (!cSeason::Get()->IsPlayoffs())
        return mGames[index].mFanInterest;
    return mPlayoffGames[index].mFanInterest;
}

// Returns how strong the visitors of a home game were.
float cOwnerLedger::GetVisitorStrength(int game)
{
    int index = FindGame(game);
    if (!cSeason::Get()->IsPlayoffs())
        return mGames[index].mVisitorStrength;
    return mPlayoffGames[index].mVisitorStrength;
}

// Returns how many fans came to a home game.
int cOwnerLedger::GetAttendance(int game)
{
    int index = FindGame(game);
    if (!cSeason::Get()->IsPlayoffs())
        return mGames[index].mAttendance;
    return mPlayoffGames[index].mAttendance;
}

// Returns how many fans come to a home game, in the regular season or in the playoffs.
int cOwnerLedger::GetAverageAttendance()
{
    if (cSeason::Get()->IsPlayoffs())
        return mAveragePlayoffAttendance;
    return mAverageAttendance;
}

// Lists the jobs in the ballpark. They all cost the same.
cOwnerStaff::cOwnerStaff(cOwnerLedger* ledger, float resaleRate, int name)
    : cOwnerItems(ledger, kOwnerExpenseStaff, kNumStaffJobs, resaleRate, name)
{
    SetJob(0, 250000.0f, 125000.0f, 0x5750, 1, 1, 50, 0x5751);
    SetJob(1, 250000.0f, 125000.0f, 0x5752, 1, 1, 50, 0x5753);
    SetJob(2, 250000.0f, 125000.0f, 0x5754, 1, 1, 50, 0x5755);
    SetJob(3, 250000.0f, 125000.0f, 0x5756, 1, 1, 50, 0x5757);
    SetJob(4, 250000.0f, 125000.0f, 0x5758, 1, 1, 50, 0x5759);
    SetJob(5, 250000.0f, 125000.0f, 0x575A, 1, 1, 50, 0x575B);
}

// Lets everybody go.
void cOwnerStaff::Reset()
{
    ClearCounts();
}

// Returns what else is known about a job.
cOwnerStaff::Job* cOwnerStaff::GetJob(int index)
{
    return &mJobs[index];
}

// Sets a job's cost, name and description.
void cOwnerStaff::SetJob(int index, float price, float yearlyCost, int name, int limit, int lotSize, int rating,
                         int description)
{
    cOwnerItems::SetItem(index, price, yearlyCost, name, limit, lotSize);
    mJobs[index].mDescription = description;
    mJobs[index].mRating = rating;
}

// Counts the jobs that are filled.
float cOwnerStaff::GetRating()
{
    const float jobShare = 1.0f / kNumStaffJobs;
    float rating = 0.0f;
    int filled = 0;
    for (int job = 0; job < kNumStaffJobs; ++job) {
        if (GetCount(job) > 0)
            ++filled;
    }
    rating = filled * jobShare;
    rating = Max(Min(rating, 1.0f), 0.0f);
    return rating;
}

// Reads what the shop sells, and starts with nothing bought.
cOwnerItems::cOwnerItems(cOwnerLedger* ledger, int account, int count, float resaleRate, int name)
    : mLedger(ledger), mAccount(account), mResaleRate(resaleRate), mName(name), mItems(0), mItemCount(count),
      mCounts(0)
{
    mItems = new ((cMemHeap*)0) Item[count];
    if (!mCounts)
        mCounts = new ((cMemHeap*)0) int[mItemCount];
    for (int i = 0; i < mItemCount; ++i)
        mCounts[i] = 0;
}

// Releases the items and what the owner has of them.
cOwnerItems::~cOwnerItems()
{
    mLedger = 0;
    if (mItems) {
        delete[] mItems;
        mItems = 0;
    }
    if (mCounts) {
        delete[] mCounts;
        mCounts = 0;
    }
}

// Returns what one item brings when it is sold.
float cOwnerItems::GetUnitResaleValue(int index)
{
    return mItems[index].mPrice * mResaleRate;
}

// Returns how many come in one lot.
int cOwnerItems::GetLotSize(int index)
{
    return mItems[index].mLotSize;
}

// Returns how many the owner has.
int cOwnerItems::GetCount(int index)
{
    return mCounts[index];
}

// Returns how many more the owner can have.
int cOwnerItems::GetCountLeft(int index)
{
    return mItems[index].mLimit - mCounts[index];
}

// Tells whether the bank balance is enough. What costs nothing can always be bought.
int cOwnerItems::CanAfford(int index, int count)
{
    return mLedger->GetBalance() + 0.1f >= mItems[index].mPrice * count || mItems[index].mPrice * count <= 0.0f;
}

// Books the price now and the yearly cost for every year.
void cOwnerItems::Buy(int index, float price, float yearlyCost, int count)
{
    float totalPrice = price * count;
    if (totalPrice < 0.0f)
        totalPrice = mItems[index].mPrice * count;
    float totalYearlyCost = yearlyCost * count;
    if (totalYearlyCost < 0.0f)
        totalYearlyCost = mItems[index].mYearlyCost * count;
    mLedger->AddExpense(totalPrice, mAccount, index, 0);
    mLedger->AddExpense(totalYearlyCost, mAccount, index, 1);
    mCounts[index] += count;
}

// Gives back a part of the price and stops the yearly cost.
void cOwnerItems::Sell(int index, int count)
{
    float totalPrice = mItems[index].mPrice * mResaleRate * count;
    float totalYearlyCost = mItems[index].mYearlyCost * count;
    mLedger->RemoveExpense(totalPrice, mAccount, index, 0);
    mLedger->RemoveExpense(totalYearlyCost, mAccount, index, 1);
    mCounts[index] -= count;
}

// Returns what a number of items bring when they are sold.
float cOwnerItems::GetResaleValue(int index, int count)
{
    return mItems[index].mPrice * mResaleRate * count;
}

// Saves or loads how many of each the owner has. A save can hold fewer kinds.
void cOwnerItems::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    int mode = transfer.GetMode();
    if (mode == 0) {
        int count = 0;
        ReadDatabaseCursorBytes(lbl_8061930C, cursor, &count, sizeof(count));
        if (!transfer.GetSkipCopy())
            mItemCount = count;
        transfer.TransferBytes(cursor, mCounts, count * sizeof(*mCounts));
    } else {
        transfer.TransferBytes(cursor, &mItemCount, sizeof(mItemCount));
        transfer.TransferBytes(cursor, mCounts, mItemCount * sizeof(*mCounts));
    }
}

// Returns what is known about an item.
cOwnerItems::Item* cOwnerItems::GetItem(int index)
{
    return &mItems[index];
}

// Sets an item's price, yearly cost, name and limits.
void cOwnerItems::SetItem(int index, float price, float yearlyCost, int name, int limit, int lotSize)
{
    mItems[index].mLotSize = lotSize;
    mItems[index].mPrice = price;
    mItems[index].mYearlyCost = yearlyCost;
    mItems[index].mLimit = limit;
    mItems[index].mName = name;
}

// Takes everything away without paying it back.
void cOwnerItems::ClearCounts()
{
    for (int i = 0; i < mItemCount; ++i) {
        mCounts[i] = 0;
    }
}

// Starts without a price range.
// Makes room for the prices and their ranges.
cOwnerPrices::cOwnerPrices(cOwnerLedger* ledger, int count, int name)
    : mLedger(ledger), mCount(count), mPrices(0), mRanges(0)
{
    mName = name;
    mPrices = new ((cMemHeap*)0) float[count];
    if (!mRanges)
        mRanges = new ((cMemHeap*)0) Range[count];
}

// Releases the prices and their ranges.
cOwnerPrices::~cOwnerPrices()
{
    if (mPrices) {
        delete[] mPrices;
        mPrices = 0;
    }
    if (mRanges) {
        delete[] mRanges;
        mRanges = 0;
    }
}

// Returns what the fans pay now.
float cOwnerPrices::GetPrice(int index)
{
    return mPrices[index];
}

// Changes what the fans pay.
void cOwnerPrices::SetPrice(int index, float price)
{
    mPrices[index] = price;
}

// Saves or loads the prices.
void cOwnerPrices::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mCount, sizeof(mCount));
    transfer.TransferBytes(cursor, mPrices, mCount * sizeof(*mPrices));
}

// Returns the prices that can be asked for something.
cOwnerPrices::Range* cOwnerPrices::GetRange(int index)
{
    return &mRanges[index];
}

// Sets the prices that can be asked for something, and its name.
void cOwnerPrices::SetRange(int index, float defaultPrice, float step, float highest, float lowest, int name)
{
    mRanges[index].mDefault = defaultPrice;
    mRanges[index].mStep = step;
    mRanges[index].mHighest = highest;
    mRanges[index].mLowest = lowest;
    mRanges[index].mName = name;
}

// Goes back to the prices the game suggests.
void cOwnerPrices::ResetPrices()
{
    for (int index = 0; index < mCount; ++index)
        SetPrice(index, GetRange(index)->mDefault);
}

// Lists the stands, and how much of each good one of them has for a game.
cConcessionStands::cConcessionStands(cOwnerLedger* ledger, float resaleRate, int name)
    : cOwnerItems(ledger, kOwnerExpenseConcessionStands, kNumConcessionStands, resaleRate, name)
{
    for (int stand = 0; stand < kNumConcessionStands; ++stand) {
        for (int good = 0; good < kNumConcessions; ++good)
            mStock[stand][good] = 0;
    }
    mStock[7][11] = 9600;
    mStock[7][8] = 32000;
    mStock[7][2] = 13000;
    mStock[8][7] = 13200;
    mStock[8][12] = 46000;
    mStock[8][11] = 9600;
    mStock[8][3] = 6500;
    mStock[6][0] = 16000;
    mStock[6][4] = 9100;
    mStock[6][10] = 20000;
    mStock[5][9] = 13000;
    mStock[5][6] = 2600;
    mStock[5][5] = 9100;
    mStock[5][0] = 16000;
    mStock[2][4] = 9100;
    mStock[3][5] = 9100;
    mStock[4][2] = 13000;
    mStock[1][1] = 4000;
    mStock[0][6] = 2600;
    Reset();
    SetItem(0, 200000.0f, 200000.0f, 0x5778, 4, 1);
    SetItem(1, 400000.0f, 300000.0f, 0x5779, 4, 1);
    SetItem(3, 800000.0f, 800000.0f, 0x5776, 4, 1);
    SetItem(2, 700000.0f, 700000.0f, 0x5775, 4, 1);
    SetItem(4, 1000000.0f, 1000000.0f, 0x5777, 4, 1);
    SetItem(5, 2000000.0f, 2200000.0f, 0x5773, 1, 1);
    SetItem(6, 2000000.0f, 2200000.0f, 0x5772, 1, 1);
    SetItem(7, 2400000.0f, 2200000.0f, 0x5770, 1, 1);
    SetItem(8, 2400000.0f, 2400000.0f, 0x5771, 1, 1);
}

// Takes all the stands away.
void cConcessionStands::Reset()
{
    ClearCounts();
}

// Adds up what all the stands have.
int cConcessionStands::GetStock(int good)
{
    int total = 0;
    int stand = 0;
    for (stand = 0; stand < kNumConcessionStands; ++stand)
        total += GetCount(stand) * mStock[stand][good];
    return total;
}

// Returns what the stands of one kind have.
int cConcessionStands::GetStock(int good, int stand)
{
    return mStock[stand][good] * GetCount(stand);
}

// Returns what a single stand of the kind has.
int cConcessionStands::GetStandStock(int good, int stand)
{
    return mStock[stand][good];
}

// Compares the stands that were built with how many there can be.
float cConcessionStands::GetRating()
{
    float rating = 0.0f;
    int built = 0;
    int limit = 0;
    for (int index = 0; index < kNumConcessionStands; ++index) {
        limit += GetItem(index)->mLimit;
        if (GetCount(index) > 0)
            built += GetCount(index);
    }
    rating = (float)built / limit;
    rating = Max(Min(rating, 1.0f), 0.0f);
    return rating;
}

// Sets the prices that can be asked for food and drinks.
cConcessionPrices::cConcessionPrices(cConcessionStands* stands, cOwnerLedger* ledger, int name)
    : cOwnerPrices(ledger, kNumConcessions, name), mStands(stands)
{
    SetRange(0, 3.5f, 0.5f, 9.0f, 1.0f, 0x5762);
    SetRange(1, 4.0f, 0.5f, 9.0f, 1.0f, 0x5763);
    SetRange(2, 3.5f, 0.5f, 9.0f, 1.0f, 0x5764);
    SetRange(3, 3.5f, 0.5f, 9.0f, 1.0f, 0x5765);
    SetRange(4, 3.0f, 0.5f, 9.0f, 1.0f, 0x5766);
    SetRange(5, 4.5f, 0.5f, 9.0f, 1.0f, 0x5767);
    SetRange(6, 4.0f, 0.5f, 9.0f, 1.0f, 0x5768);
    SetRange(7, 6.0f, 0.5f, 9.0f, 1.0f, 0x5769);
    SetRange(8, 5.5f, 0.5f, 9.0f, 1.0f, 0x576A);
    SetRange(9, 4.0f, 0.5f, 9.0f, 1.0f, 0x576B);
    SetRange(10, 5.0f, 0.5f, 9.0f, 1.0f, 0x576C);
    SetRange(11, 4.5f, 0.5f, 9.0f, 1.0f, 0x576D);
    SetRange(12, 4.5f, 0.5f, 9.0f, 1.0f, 0x576F);
    ResetPrices();
}

// Sells food and drinks to the fans of the last home game. A part of them buys each good, more when
// it is cheaper than usual and fewer when it is dearer, as long as the stands have some left.
void cConcessionPrices::RecordSales()
{
    int attendance = mLedger->GetAttendance(mLedger->GetGame(mLedger->GetLastGame()));
    for (int good = 0; good < kNumConcessions; ++good) {
        int stock = mStands->GetStock(good);
        if (stock > 0) {
            int sold = 0;
            float difference = GetPrice(good) - GetRange(good)->mDefault;
            if (difference == 0.0f) {
                sold = (int)(attendance * lbl_806E0328[good]);
            } else if (difference > 0.0f) {
                int step = (int)(difference * 2.0f) - 1;
                float wanted = lbl_806E0328[good] * attendance;
                const PriceEffect& effect = lbl_80601BE8[step];
                float change = rand() % 100;
                change *= 0.01f;
                change *= effect.mSpread;
                sold = (int)(wanted
                             - lbl_806E0328[good]
                                 * (change + effect.mBase + effect.mExtra) * attendance);
            } else if (difference < 0.0f) {
                int step = (int)(difference * -2.0f) - 1;
                const PriceEffect& effect = lbl_80601B70[step];
                float change = rand() % 100;
                change *= 0.01f;
                change *= effect.mSpread;
                sold = (int)(lbl_806E0328[good]
                             * (change + effect.mBase + effect.mExtra) * attendance);
            }
            sold = Min(sold, stock);
            mLedger->AddRevenue(kOwnerRevenueConcessions, good, GetPrice(good), stock, sold, 0);
        }
    }
}

// Returns the prices that can be asked for a good. The last one depends on where the club plays.
cOwnerPrices::Range* cConcessionPrices::GetRange(int index)
{
    if (cFESettings::Get()->IsOwner() && index == kNumConcessions - 1) {
        unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
        SetLocalGood(cFESettings::FindTeam(lbl_8061930C->ReadPayloadIntByKey(0, organization)));
    }
    return cOwnerPrices::GetRange(index);
}

// Goes back to the prices the game suggests.
void cConcessionPrices::ResetPrices()
{
    for (int index = 0; index < mCount; ++index)
        SetPrice(index, cOwnerPrices::GetRange(index)->mDefault);
}

// Gives the last good the name of what the team's ballpark is known for.
void cConcessionPrices::SetLocalGood(int team)
{
    const int teams[30] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 29, 17, 18, 19, 20, 21, 22, 23,
        24, 25, 26, 27, 28
    };
    const int names[30] = {
        0x580D, 0x580E, 0x580F, 0x5810, 0x5811, 0x5812, 0x5813, 0x5814, 0x5815, 0x5816, 0x5817,
        0x5818, 0x5819, 0x581A, 0x581B, 0x581C, 0x581D, 0x581E, 0x581F, 0x5820, 0x5821, 0x5822,
        0x5823, 0x5824, 0x5825, 0x5826, 0x5827, 0x5828, 0x5829, 0x582A
    };
    for (int i = 0; i < 30; ++i) {
        if (team == teams[i]) {
            cOwnerPrices::SetRange(kNumConcessions - 1, 4.5f, 0.5f, 9.0f, 1.0f, names[i]);
            break;
        }
    }
}

// Lists the stores, and how much of each good one of them has for a game.
cSouvenirStores::cSouvenirStores(cOwnerLedger* ledger, float resaleRate, int name)
    : cOwnerItems(ledger, kOwnerExpenseSouvenirStores, kNumSouvenirStores, resaleRate, name)
{
    for (int store = 0; store < kNumSouvenirStores; ++store) {
        for (int good = 0; good < kNumSouvenirs; ++good)
            mStock[store][good] = 0;
    }
    mStock[4][0] = 130;
    mStock[4][1] = 320;
    mStock[4][2] = 130;
    mStock[3][3] = 130;
    mStock[3][4] = 660;
    mStock[3][5] = 2600;
    mStock[5][6] = 2600;
    mStock[5][7] = 1300;
    mStock[5][8] = 960;
    mStock[2][9] = 1300;
    mStock[2][10] = 1950;
    mStock[2][11] = 1300;
    mStock[1][12] = 960;
    mStock[0][13] = 660;
    Reset();
    SetItem(4, 900000.0f, 1000000.0f, 0x583C, 1, 1);
    SetItem(3, 500000.0f, 500000.0f, 0x583D, 1, 1);
    SetItem(5, 800000.0f, 800000.0f, 0x583E, 1, 1);
    SetItem(2, 300000.0f, 300000.0f, 0x583F, 1, 1);
    SetItem(1, 200000.0f, 200000.0f, 0x5840, 1, 1);
    SetItem(0, 200000.0f, 100000.0f, 0x5841, 1, 1);
}

// Takes all the stores away.
void cSouvenirStores::Reset()
{
    ClearCounts();
}

// Adds up what all the stores have.
int cSouvenirStores::GetStock(int good)
{
    int total = 0;
    int store = 0;
    for (store = 0; store < kNumSouvenirStores; ++store)
        total += GetCount(store) * mStock[store][good];
    return total;
}

// Returns what the stores of one kind have.
int cSouvenirStores::GetStock(int good, int store)
{
    return mStock[store][good] * GetCount(store);
}

// Returns what a single store of the kind has.
int cSouvenirStores::GetStoreStock(int good, int store)
{
    return mStock[store][good];
}

// Compares the stores that were built with how many there can be.
float cSouvenirStores::GetRating()
{
    float rating = 0.0f;
    int built = 0;
    int limit = 0;
    for (int index = 0; index < kNumSouvenirStores; ++index) {
        limit += GetItem(index)->mLimit;
        if (GetCount(index) > 0)
            built += GetCount(index);
    }
    rating = (float)built / limit;
    rating = Max(Min(rating, 1.0f), 0.0f);
    return rating;
}

// Sets the prices that can be asked for souvenirs.
cSouvenirPrices::cSouvenirPrices(cSouvenirStores* stores, cOwnerLedger* ledger, int name)
    : cOwnerPrices(ledger, kNumSouvenirs, name), mStores(stores)
{
    SetRange(0, 170.0f, 10.0f, 230.0f, 100.0f, 0x582C);
    SetRange(1, 120.0f, 10.0f, 170.0f, 70.0f, 0x582D);
    SetRange(2, 220.0f, 10.0f, 280.0f, 150.0f, 0x582E);
    SetRange(3, 110.0f, 10.0f, 160.0f, 60.0f, 0x582F);
    SetRange(4, 30.0f, 5.0f, 50.0f, 10.0f, 0x5830);
    SetRange(5, 12.0f, 1.0f, 20.0f, 5.0f, 0x5831);
    SetRange(6, 18.0f, 1.0f, 25.0f, 10.0f, 0x5832);
    SetRange(7, 15.0f, 1.0f, 20.0f, 5.0f, 0x5833);
    SetRange(8, 20.0f, 5.0f, 50.0f, 10.0f, 0x5834);
    SetRange(9, 13.0f, 1.0f, 17.0f, 5.0f, 0x5835);
    SetRange(10, 5.0f, 1.0f, 10.0f, 3.0f, 0x5836);
    SetRange(11, 7.0f, 1.0f, 12.0f, 3.0f, 0x5837);
    SetRange(12, 27.0f, 1.0f, 35.0f, 20.0f, 0x5838);
    SetRange(13, 22.0f, 1.0f, 30.0f, 15.0f, 0x5839);
    ResetPrices();
}

// Sells souvenirs to the fans of the last home game, the same way as food and drinks. Cheap and
// expensive souvenirs react differently to a new price.
void cSouvenirPrices::RecordSales()
{
    int attendance = mLedger->GetAttendance(mLedger->GetGame(mLedger->GetLastGame()));
    float wanted = 0.0f;
    for (int good = 0; good < kNumSouvenirs; ++good) {
        int sold = 0;
        wanted = lbl_806E035C[good] * attendance;
        float difference = GetPrice(good) - GetRange(good)->mDefault;
        int step = (int)(difference / GetRange(good)->mStep - 1.0);
        int stock = mStores->GetStock(good);
        if (stock > 0) {
            if (difference == 0.0f) {
                sold = (int)(wanted + 0.5f);
            } else if (difference < 0.0f) {
                const PriceEffect& effect = lbl_80601C78[lbl_80601C90[good]];
                float change = rand() % 100 / 100.0f * effect.mSpread + effect.mBase + effect.mExtra;
                sold = (int)(wanted * change + 0.5f);
            } else if (difference > 0.0f) {
                const PriceEffect& effect = lbl_80601CC8[step][lbl_80601C90[good]];
                float change = rand() % 100 / 100.0f * effect.mSpread + effect.mBase + effect.mExtra;
                sold = (int)(wanted - wanted * change + 0.5f);
            }
            sold = Min(sold, stock);
            mLedger->AddRevenue(kOwnerRevenueSouvenirs, good, GetPrice(good), stock, sold, 0);
        }
    }
}

// Sets the prices that can be asked for a seat in each section. The suites come last.
cTicketPrices::cTicketPrices(cOwnerLedger* ledger, int name) : cOwnerPrices(ledger, kNumSeatSections, name)
{
    SetRange(0, 50.0f, 5.0f, 90.0f, 10.0f, 0x1612);
    SetRange(1, 25.0f, 5.0f, 70.0f, 5.0f, 0x1613);
    SetRange(2, 35.0f, 5.0f, 80.0f, 10.0f, 0x1614);
    SetRange(3, 15.0f, 1.0f, 25.0f, 5.0f, 0x1615);
    SetRange(4, 3000.0f, 500.0f, 7000.0f, 500.0f, 0x1616);
    ResetPrices();
}

// Books the tickets of the last home game. The ones that were given away are spread over the
// sections by size, except for the suites, and bring no money.
void cTicketPrices::RecordSales()
{
    int seats[kNumSeatSections];
    int section = 0;
    int capacity = 0;
    cSeatingUpgrade* seating = (cSeatingUpgrade*)lbl_8061930C->GetOwnerStadium()->GetUpgrade(1);
    cOwnerAttendance* attendance = lbl_8061930C->GetOwnerFinances()->mAttendance;
    int game = mLedger->GetGame(mLedger->GetLastGame());
    int free[kNumSeatSections] = { 0 };
    float shares[kNumSeatSections];
    for (section = 0; section < kNumSeatSections; ++section) {
        seats[section] = seating->GetSectionSeats(section);
        capacity += seats[section];
    }
    for (int section = 0; section < kNumSeatSections - 1; ++section)
        shares[section] = (float)seats[section] / (float)capacity;
    cOwnerPromotions* promotions = lbl_8061930C->GetOwnerFinances()->mPromotions;
    if (promotions->HasPromotion(game)) {
        cOwnerPromotions::Promotion* promotion = promotions->GetPromotion(game);
        if (promotion->mItem == kPromotionFreeTickets) {
            int tickets = promotion->mLots * promotions->GetLotSize(kPromotionFreeTickets);
            int left = tickets;
            for (int section = 0; section < kNumSeatSections - 1; ++section) {
                free[section] = (int)(shares[section] * tickets + 0.5f);
                left -= free[section];
            }
            if (left > 0)
                free[1] -= left;
            else if (left < 0)
                free[0] -= left;
            free[4] = 0;
        }
    }
    if (capacity > 0) {
        for (section = 0; section < kNumSeatSections; ++section) {
            int sold = attendance->GetSection(section) - free[section];
            if (sold < 0)
                sold = 0;
            mLedger->AddRevenue(kOwnerRevenueTickets, section, GetPrice(section), seats[section], sold, 0);
        }
    }
}

// Returns how many steps the price of a section is above the lowest one.
int cTicketPrices::GetPriceStep(int section)
{
    float lowest = GetRange(section)->mLowest;
    float price = GetPrice(section);
    float step = GetRange(section)->mStep;
    return (int)((price - lowest) / step);
}

// Sets three prices of 1 that nothing uses.
cUnkPrices::cUnkPrices(cOwnerLedger* ledger, int name) : cOwnerPrices(ledger, 3, name)
{
    SetRange(0, 1.0f, 1.0f, 1.0f, 1.0f, 0x5C6E);
    SetRange(1, 1.0f, 1.0f, 1.0f, 1.0f, 0x5C6F);
    SetRange(2, 1.0f, 1.0f, 1.0f, 1.0f, 0x5C70);
    ResetPrices();
}

// These prices sell nothing.
void cUnkPrices::RecordSales() {}

// Lists what can be given away. A lot is 1000 pieces and 10 lots is the most.
cOwnerPromotions::cOwnerPromotions(cOwnerLedger* ledger, int name)
    : cOwnerItems(ledger, kOwnerExpensePromotions, kNumPromotions, 0.0f, name)
{
    SetItem(0, 2000.0f, 0.0f, 0x5847, 10000, 1000);
    SetItem(1, 5000.0f, 0.0f, 0x5848, 10000, 1000);
    SetItem(2, 3500.0f, 0.0f, 0x5849, 10000, 1000);
    SetItem(3, 15000.0f, 0.0f, 0x584A, 10000, 1000);
    SetItem(4, 30000.0f, 0.0f, 0x584B, 10000, 1000);
    SetItem(5, 10000.0f, 0.0f, 0x584C, 10000, 1000);
    SetItem(6, 3000.0f, 0.0f, 0x584D, 10000, 1000);
    SetItem(7, 10000.0f, 0.0f, 0x584E, 10000, 1000);
    SetItem(8, 15000.0f, 0.0f, 0x584F, 10000, 1000);
    SetItem(9, 4000.0f, 0.0f, 0x5850, 10000, 1000);
    SetItem(10, 20000.0f, 0.0f, 0x5851, 10000, 1000);
    SetItem(11, 8000.0f, 0.0f, 0x5852, 10000, 1000);
    SetItem(12, 30000.0f, 0.0f, 0x5853, 10000, 1000);
    SetItem(13, 0.0f, 0.0f, 0x5854, 10000, 1000);
    SetItem(14, 15000.0f, 0.0f, 0x5856, 10000, 1000);
    SetItem(15, 4000.0f, 0.0f, 0x5857, 10000, 1000);
    Reset();
}

// Takes everything away and forgets the plans.
void cOwnerPromotions::Reset()
{
    ClearSchedule();
    ClearCounts();
}

// Forgets which games have a promotion.
void cOwnerPromotions::ClearSchedule()
{
    for (int i = 0; i < kMaxScheduledPromotions; ++i) {
        mPromotions[i].mDay = -1;
        mPromotions[i].mIsFirstGame = 1;
        mPromotions[i].mLots = 0;
        mPromotions[i].mItem = kNumPromotions;
    }
    mLastPromotion = -1;
}

// Returns how strong the visitors of a home game were, or how strong they are now. Everybody wants
// to see the all-star game.
float cOwnerPromotions::GetVisitorStrength(int game)
{
    float strength = 0.0f;
    if (mLedger->HasGame(game)) {
        strength = mLedger->GetVisitorStrength(game);
    } else if (cSeason::Get()->mCalendar->IsAllStarGame(game, 0)) {
        strength = 1.0f;
    } else {
        cDatabaseTableManager* database = lbl_8061930C;
        unsigned int team = database->ReadPayloadIntByKey(0, database->GetLabelRowWord(0));
        unsigned int visitors = cSeason::Get()->mCalendar->GetOpponent(0, game, team);
        strength = cSeason::Get()->GetStarterRating(visitors);
    }
    return strength;
}

// Returns how many fans came to a home game, or 0 when it has not been played.
int cOwnerPromotions::GetAttendance(int game)
{
    int attendance = 0;
    if (mLedger->HasGame(game))
        attendance = mLedger->GetAttendance(game);
    return attendance;
}

// Returns how much the fans cared about the club at a home game, or how much they do now.
int cOwnerPromotions::GetFanInterest(int game)
{
    int interest = 0;
    if (mLedger->HasGame(game)) {
        interest = mLedger->GetFanInterest(game);
    } else {
        cDatabaseTableManager* database = lbl_8061930C;
        unsigned int team = database->ReadPayloadIntByKey(0, database->GetLabelRowWord(0));
        interest = cSeason::Get()->GetFanInterest(game, team);
    }
    return interest;
}

// Tells whether something is given away at a game.
bool cOwnerPromotions::HasPromotion(int game)
{
    int day = lbl_8061930C->GetGameDay(game, kTeamLevelMajor);
    for (int i = 0; i <= mLastPromotion; ++i) {
        if (day == mPromotions[i].mDay && mPromotions[i].mIsFirstGame == IsFirstGameOfDay(game, day))
            return 1;
    }
    return 0;
}

// Returns what is given away at a game. Without a promotion it returns the place in front of the
// first one, so ask HasPromotion before.
cOwnerPromotions::Promotion* cOwnerPromotions::GetPromotion(int game)
{
    int day = lbl_8061930C->GetGameDay(game, kTeamLevelMajor);
    for (int i = 0; i <= mLastPromotion; ++i) {
        if (day == mPromotions[i].mDay && mPromotions[i].mIsFirstGame == IsFirstGameOfDay(game, day))
            return &mPromotions[i];
    }
    return &mPromotions[-1];
}

// Buys lots of an item and plans to give them away at a game.
void cOwnerPromotions::Schedule(int item, int lots, int game)
{
    int day = lbl_8061930C->GetGameDay(game, kTeamLevelMajor);
    cOwnerItems::Buy(item, -1.0f, -1.0f, lots);
    ++mLastPromotion;
    mPromotions[mLastPromotion].mDay = day;
    mPromotions[mLastPromotion].mIsFirstGame = IsFirstGameOfDay(game, day);
    mPromotions[mLastPromotion].mLots = lots;
    mPromotions[mLastPromotion].mItem = item;
}

// Schedule buys the promotions.
void cOwnerPromotions::Buy(int index, float price, float yearlyCost, int count) {}

// A promotion cannot be sold again.
void cOwnerPromotions::Sell(int index, int count) {}

// Saves or loads what the owner has and the plans.
void cOwnerPromotions::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cOwnerItems::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mPromotions, sizeof(mPromotions));
    transfer.TransferBytes(cursor, &mLastPromotion, sizeof(mLastPromotion));
}

// Returns how many more fans a promotion brings, as a part of the seats. Few pieces, an item that
// was given away before and strong visitors make it less.
float cOwnerPromotions::GetAttendanceBoost(int game)
{
    float boost = 0.0f;
    if (HasPromotion(game)) {
        Promotion* promotion = GetPromotion(game);
        const float lowest[kNumPromotions] = {
            0.08f, 0.08f, 0.08f, 0.12f, 0.2f, 0.1f, 0.08f, 0.1f, 0.12f, 0.08f, 0.15f, 0.08f, 0.2f, 0.2f, 0.12f, 0.2f
        };
        const float highest[kNumPromotions] = {
            0.1f, 0.1f, 0.1f, 0.15f, 0.3f, 0.12f, 0.1f, 0.12f, 0.15f, 0.1f, 0.2f, 0.1f, 0.3f, 0.3f, 0.15f, 0.3f
        };
        // How often an item can be given away before the fans have enough of it.
        const int repeats[kNumPromotions] = { 4, 2, 3, 1, 1, 1, 4, 2, 1, 3, 1, 2, 1, 2, 1, 2 };
        boost = lowest[promotion->mItem];
        boost += rand() % 100 / 100.0f * (highest[promotion->mItem] - lowest[promotion->mItem]);
        int pieces = promotion->mLots * GetLotSize(promotion->mItem);
        if (pieces <= 3000)
            boost = boost * (pieces / 30) * 0.01f;
        int earlier = CountEarlier(game, promotion->mItem);
        if (earlier > repeats[promotion->mItem]) {
            earlier -= repeats[promotion->mItem];
            const float factors[kNumPromotions] = {
                0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.75f, 0.5f, 0.75f
            };
            for (int i = 0; i < earlier; ++i)
                boost *= factors[promotion->mItem];
        }
        switch (GetHappinessTier(GetVisitorStrength(game))) {
        case 0:
            break;
        case 1:
            boost *= 0.9f;
            break;
        case 2:
            boost *= 0.8f;
            break;
        case 3:
            boost *= 0.5f;
            break;
        }
    }
    return boost;
}

// Counts how often an item was planned before the promotion of a game.
int cOwnerPromotions::CountEarlier(int game, int item)
{
    int count = 0;
    int day = lbl_8061930C->GetGameDay(game, kTeamLevelMajor);
    int isFound = 0;
    for (int i = mLastPromotion; i >= 0; --i) {
        if (!isFound) {
            isFound = day == mPromotions[i].mDay && mPromotions[i].mIsFirstGame == IsFirstGameOfDay(game, day);
        } else if (item == mPromotions[i].mItem && mPromotions[i].mLots > 0) {
            ++count;
        }
    }
    return count;
}

// Tells whether a game is the first of its day for the club: the second game of a doubleheader is not.
int cOwnerPromotions::IsFirstGameOfDay(int game, int day)
{
    cDatabaseTableManager* database = lbl_8061930C;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int previousDay = 0;
    int currentDay = 0;
    unsigned int team = database->GetGameTeam(game, TEAM_HOME, kTeamLevelMajor);
    int current = calendar->FindGame(game, kSearchForward, kGameAnyState, kTeamLevelMajor, team,
                                     kOpponentAny, NUM_TEAM_SIDES, 0, kNoDivision);
    int previous = calendar->FindGame(game, kSearchBackward, kGameAnyState, kTeamLevelMajor, team,
                                      kOpponentAny, NUM_TEAM_SIDES, 0, kNoDivision);
    if (previous != kNoGame)
        previousDay = database->GetGameDay(previous, kTeamLevelMajor);
    if (current != kNoGame)
        currentDay = database->GetGameDay(current, kTeamLevelMajor);
    if (day == previousDay && day == currentDay)
        return 0;
    return 1;
}

// Has told the owner nothing yet.
cOwnerNews::cOwnerNews()
    : mLastDay(0), mDebtCount(0), mDebtDay(0), mLargeDebtCount(0), mLargeDebtDay(0), mHasUpgrades(0),
      mHasConcessionStands(0), mHasSouvenirStores(0), mHasStaff(0), mHadPromotion(0)
{
}

// Forgets what the owner has been told.
void cOwnerNews::Reset()
{
    mDebtCount = 0;
    mDebtDay = 0;
    mLargeDebtCount = 0;
    mLargeDebtDay = 0;
    mHadLargeRevenue = 0;
    mLargeRevenueDay = 0;
    mHasUpgrades = 0;
    mHasConcessionStands = 0;
    mHasSouvenirStores = 0;
    mHasStaff = 0;
    mHadPromotion = 0;
    mLastDay = 0;
}

// Looks once a day at the ballpark and the money and writes to the owner about them. In spring
// training only the second year's first day has news.
int cOwnerNews::Update()
{
    if (cSeason::Get()->IsRegularSeason() && cFESettings::Get()->IsOwner()) {
        int isOn = lbl_8061930C->GetSavedGameOptions()->mHasOwnerNews;
        unsigned int day = cSeason::Get()->GetDay();
        if (isOn == 1 && mLastDay < day) {
            mLastDay = day;
            if (!mHasUpgrades)
                CheckUpgrades();
            if (!mHasConcessionStands)
                CheckConcessionStands();
            if (!mHasSouvenirStores)
                CheckSouvenirStores();
            CheckPromotions();
            if (!mHasStaff)
                CheckStaff();
            int alert = CheckDebt();
            if (!alert)
                alert = CheckGameRevenue();
            if (alert) {
                mAlert = alert;
                return alert;
            }
            SendSeasonNews();
        }
    } else if (cSeason::Get()->IsSpringTraining() && cFESettings::Get()->IsOwner()) {
        unsigned int day = cSeason::Get()->GetDay();
        if (mLastDay < day) {
            mLastDay = day;
            if (GetDayDate(cSeason::Get()->GetDay()).year == kFirstOwnerYear + 1) {
                int daysIn = day - cSeason::Get()->mCalendar->GetFirstDay();
                if (daysIn == 1)
                    lbl_8061930C->GetEmailInbox()->SendOwnerNews(18);
            }
        }
    }
    return 0;
}

// Returns a text of the alert that waits.
int cOwnerNews::TakeAlert(int isTitle)
{
    switch (mAlert) {
    case kAlertDebt:
        mAlert = kAlertNone;
        if (isTitle)
            return 0x594B;
        return 0x594C;
    case kAlertLargeDebt:
        mAlert = kAlertNone;
        if (isTitle)
            return 0x594D;
        return 0x594E;
    case kAlertLargeRevenue:
        mAlert = kAlertNone;
        return 0x59FA;
    case kAlertNone:
        return 0;
    }
    return 0;
}

// Warns the owner when the club owes 5 or 10 million.
int cOwnerNews::CheckDebt()
{
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    cOwnerLedger* ledger = lbl_8061930C->GetOwnerFinances()->mLedger;
    cSeason* season = cSeason::Get();
    int calendarYear = GetDayDate(season->GetDay()).year;
    short year = calendarYear - kFirstOwnerYear;
    float balance = ledger->GetBalance();
    if (balance < -10000000.0f) {
        if (year == mLargeDebtCount) {
            inbox->SendOwnerNews(4);
            if (mLargeDebtCount)
                ++mLargeDebtCount;
        }
        if (!mLargeDebtCount) {
            ++mLargeDebtCount;
            mLargeDebtDay = season->GetDay();
            mAlert = kAlertLargeDebt;
            return kAlertLargeDebt;
        }
    } else if (balance < -5000000.0f) {
        if (year == mDebtCount) {
            inbox->SendOwnerNews(3);
            if (mDebtCount)
                ++mDebtCount;
        }
        if (!mDebtCount) {
            ++mDebtCount;
            mDebtDay = season->GetDay();
            mAlert = kAlertDebt;
            return kAlertDebt;
        }
    }
    return 0;
}

// Praises the owner once, when a home game brings more than 5 million.
int cOwnerNews::CheckGameRevenue()
{
    cOwnerLedger* ledger = lbl_8061930C->GetOwnerFinances()->mLedger;
    float revenue = 0.0f;
    if (ledger->GetLastGame() >= 0)
        revenue = ledger->GetGameRevenue(ledger->GetLastGame());
    if (revenue > 5000000.0f && !mHadLargeRevenue) {
        mHadLargeRevenue = 1;
        mLargeRevenueDay = cSeason::Get()->GetDay();
        mAlert = kAlertLargeRevenue;
        return kAlertLargeRevenue;
    }
    return 0;
}

// Asks for a better ballpark on the first day of every later year, as long as nothing was built.
void cOwnerNews::CheckUpgrades()
{
    cSeason* season = cSeason::Get();
    cDatabaseTableManager* database = lbl_8061930C;
    DatabaseEmailInbox* inbox = database->GetEmailInbox();
    int year = GetDayDate(season->GetDay()).year - kFirstOwnerYear;
    if (year > 0 && season->GetDay() == season->mCalendar->GetFirstDay()) {
        for (int i = 0; i < kNumStadiumUpgrades; ++i) {
            if (database->GetOwnerStadium()->GetUpgrade(i)->GetLevel() > 0)
                mHasUpgrades = 1;
        }
        if (!mHasUpgrades)
            inbox->SendOwnerNews(5);
    }
}

// Asks for food stands after 30 and 120 days, as long as there are none.
void cOwnerNews::CheckConcessionStands()
{
    cSeason* season = cSeason::Get();
    cOwnerFinances* finances = lbl_8061930C->GetOwnerFinances();
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    int daysIn = season->GetDay() - season->mCalendar->GetFirstDay();
    if (daysIn == 30 || daysIn == 120) {
        for (int stand = 0; stand < kNumConcessionStands; ++stand) {
            if (finances->mStands->GetCount(stand) > 0)
                mHasConcessionStands = 1;
        }
        if (!mHasConcessionStands)
            inbox->SendOwnerNews(6);
    }
}

// Asks for souvenir stores after 75 days, and in later years at the all-star game and three days
// into the season, as long as there are none.
void cOwnerNews::CheckSouvenirStores()
{
    cSeason* season = cSeason::Get();
    cOwnerFinances* finances = lbl_8061930C->GetOwnerFinances();
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    int daysIn = season->GetDay() - season->mCalendar->GetFirstDay();
    int year = GetDayDate(season->GetDay()).year - kFirstOwnerYear;
    if ((year == 0 && daysIn == 75)
        || (year > 0 && (season->mCalendar->HasAllStarGame(cSeason::Get()->GetDay(), 0) || daysIn == 3))) {
        for (int store = 0; store < kNumSouvenirStores; ++store) {
            if (finances->mStores->GetCount(store) > 0)
                mHasSouvenirStores = 1;
        }
        if (!mHasSouvenirStores)
            inbox->SendOwnerNews(7);
    }
}

// Asks for a promotion on the day of the all-star game.
void cOwnerNews::CheckPromotions()
{
    cSeason* season = cSeason::Get();
    cOwnerFinances* finances = lbl_8061930C->GetOwnerFinances();
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    int hasPromotion = 0;
    if (season->mCalendar->HasAllStarGame(season->GetDay(), 0)) {
        for (int item = 0; item < kNumPromotions; ++item) {
            if (finances->mPromotions->GetCount(item) > 0)
                hasPromotion = 1;
        }
        if (!hasPromotion)
            inbox->SendOwnerNews(8);
    }
}

// Asks for staff on the first day of later years and at the all-star game, as long as there is none.
void cOwnerNews::CheckStaff()
{
    cSeason* season = cSeason::Get();
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    cOwnerFinances* finances = lbl_8061930C->GetOwnerFinances();
    int year = GetDayDate(season->GetDay()).year - kFirstOwnerYear;
    if (year > 0
        && (season->GetDay() == season->mCalendar->GetFirstDay()
            || season->mCalendar->HasAllStarGame(season->GetDay(), 0))) {
        for (int job = 0; job < kNumStaffJobs; ++job) {
            if (finances->mStaff->GetCount(job) > 0)
                mHasStaff = 1;
        }
        if (!mHasStaff)
            inbox->SendOwnerNews(9);
    }
}

// Saves or loads what the owner has been told.
void cOwnerNews::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mAlert, sizeof(mAlert));
    transfer.TransferBytes(cursor, &mDebtCount, sizeof(mDebtCount));
    transfer.TransferBytes(cursor, &mDebtDay, sizeof(mDebtDay));
    transfer.TransferBytes(cursor, &mLargeDebtCount, sizeof(mLargeDebtCount));
    transfer.TransferBytes(cursor, &mLargeDebtDay, sizeof(mLargeDebtDay));
    transfer.TransferBytes(cursor, &mHadLargeRevenue, sizeof(short));
    transfer.TransferBytes(cursor, &mLargeRevenueDay, sizeof(mLargeRevenueDay));
    transfer.TransferBytes(cursor, &mHasStaff, sizeof(mHasStaff));
    transfer.TransferBytes(cursor, &mHasUpgrades, sizeof(mHasUpgrades));
    transfer.TransferBytes(cursor, &mHasConcessionStands, sizeof(mHasConcessionStands));
    transfer.TransferBytes(cursor, &mHasSouvenirStores, sizeof(mHasSouvenirStores));
    transfer.TransferBytes(cursor, &mHadPromotion, sizeof(mHadPromotion));
    transfer.TransferBytes(cursor, &mLastDay, sizeof(mLastDay));
}

// Sends the messages that belong to a day of the season: the welcome in the first week, the first
// promotion, and the ones about losing money.
void cOwnerNews::SendSeasonNews()
{
    cSeason* season = cSeason::Get();
    cSeasonCalendar* calendar = season->mCalendar;
    DatabaseEmailInbox* inbox = lbl_8061930C->GetEmailInbox();
    unsigned int firstDay = calendar->GetFirstDay();
    unsigned int day = season->GetDay();
    int daysIn = day - firstDay;
    unsigned int year = GetDayDate(day).year - kFirstOwnerYear;
    if (day > firstDay && !mHadPromotion) {
        cDatabaseTableManager* database = lbl_8061930C;
        int yesterday = day - 1;
        unsigned int team = database->ReadPayloadIntByKey(0, database->GetLabelRowWord(0));
        int game = calendar->FindGame(yesterday, team);
        if (game != -1) {
            if (lbl_8061930C->GetOwnerFinances()->mPromotions->HasPromotion(game) == 1) {
                inbox->SendOwnerNews(17);
                mHadPromotion = 1;
            }
        }
    }
    if (year == 0) {
        if (daysIn == 0) {
            inbox->SendOwnerNews(1);
            inbox->SendOwnerNews(2);
            inbox->SendOwnerNews(15);
        } else if (daysIn == 1) {
            inbox->SendOwnerNews(16);
        } else if (daysIn == 2) {
            inbox->SendOwnerNews(12);
        } else if (daysIn == 4) {
            inbox->SendOwnerNews(11);
        }
    } else if (year == 1 && daysIn == 0 && season->IsRegularSeason() == true) {
        cOwnerFinances* finances = lbl_8061930C->GetOwnerFinances();
        if (finances->mLedger->GetBalance() < 0.0f
            && finances->mLedger->GetBalance() - finances->GetYearBalance(0) < 0.0f)
            inbox->SendOwnerNews(13);
    }
    if (calendar->HasAllStarGame(day - 1, 0) && year <= 2
        && lbl_8061930C->GetOwnerFinances()->mLedger->GetBalance() < 0.0f)
        inbox->SendOwnerNews(14);
}

// Starts without fans.
cOwnerAttendance::cOwnerAttendance() {}

// Decides how many fans come to the game that is set up, section by section. The ticket price fills
// a part of the seats, and the club's record, the fans' interest, the visitors, a promotion and the
// playoffs make it more or less. The all-star game does not depend on the clubs.
float cOwnerAttendance::Fill(int)
{
    int capacity = 0;
    cSeatingUpgrade* seating = (cSeatingUpgrade*)lbl_8061930C->GetOwnerStadium()->GetUpgrade(1);
    cDatabaseTableManager* database = lbl_8061930C;
    cTicketPrices* tickets = database->GetOwnerFinances()->mTicketPrices;
    cBackend* setup = lbl_806192E0->mGames[0];
    float filled = 0.0f;
    float total = 0.0f;
    unsigned int team = database->ReadPayloadIntByKey(0, database->GetLabelRowWord(0));
    unsigned int visitors = setup->mGame.mState->mTeams[1].mRecord.mKey;
    int isAllStarGame = cSeason::Get()->mCalendar->IsAllStarGame(setup->mConditions->mSeasonGame, 0);
    float percentage = GetFanHappiness(team, 0) * 100.0f;
    float winning = 1.0f;
    if (!isAllStarGame)
        winning = GetWinningFactor(percentage);
    float visitor = 1.0f;
    if (!isAllStarGame) {
        float strength = cSeason::Get()->GetStarterRating(visitors);
        visitor = GetVisitorFactor(strength);
    }
    float interest = GetInterestFactor(setup->mConditions->mFanInterest);
    float promotion =
        database->GetOwnerFinances()->mPromotions->GetAttendanceBoost(mGame = setup->mConditions->mSeasonGame) + 1.0f;
    float playoffs = GetPlayoffFactor();
    float share = 0.0f;
    for (int section = 0; section < kNumSeatSections; ++section) {
        mSections[section] = 0;
        int seats = seating->GetSectionSeats(section);
        if (seats > 0) {
            int step = tickets->GetPriceStep(section);
            share = rand() % 100 / 100.0f * lbl_80601D88[section][step].mSpread + lbl_80601D88[section][step].mBase;
            int buyers = (int)(seats * share + 0.5f);
            int interested = (int)(buyers * interest + 0.5f);
            int loyal = (int)(interested * winning + 0.5f);
            int promoted = (int)(loyal * promotion + 0.5f);
            int curious = (int)(promoted * visitor + 0.5f);
            int fans = (int)(curious * playoffs + 0.5f);
            mSections[section] = fans;
            mSections[section] = Min(mSections[section], seats);
        }
        total += mSections[section];
        capacity += seats;
        if (lbl_80622DD4)
            mSections[section] = (int)(seats * lbl_80622DD8[section]);
    }
    filled = total / capacity;
    return filled;
}

// More fans come when the club wins.
float cOwnerAttendance::GetWinningFactor(float percentage)
{
    if (percentage <= 20.0)
        return lbl_806E02D8;
    if (percentage <= 30.0f)
        return lbl_806E02DC;
    if (percentage <= 44.0f)
        return lbl_806E02E0;
    if (percentage <= 55.0f)
        return lbl_806E02E4;
    if (percentage <= 65.0f)
        return lbl_806E02E8;
    if (percentage <= 75.0f)
        return lbl_806E02EC;
    if (percentage <= 85.0f)
        return lbl_806E02F0;
    if (percentage <= 94.0f)
        return lbl_806E02F4;
    return lbl_806E02F8;
}

// More fans come when they care about the club.
float cOwnerAttendance::GetInterestFactor(int fanInterest)
{
    if (fanInterest <= 2)
        return lbl_806E02FC;
    if (fanInterest <= 4)
        return lbl_806E0300;
    if (fanInterest == 5)
        return lbl_806E0304;
    if (fanInterest <= 8)
        return lbl_806E0308;
    if (fanInterest <= 10)
        return lbl_806E030C;
    return lbl_806E0310;
}

// More fans come when the visitors are strong.
float cOwnerAttendance::GetVisitorFactor(float strength)
{
    if (strength <= 0.38f)
        return lbl_806E0314;
    if (strength <= 0.54f)
        return lbl_806E0318;
    if (strength <= 0.68f)
        return lbl_806E031C;
    if (strength <= 0.88f)
        return lbl_806E0320;
    return lbl_806E0324;
}

// Saves or loads the last home game's fans.
void cOwnerAttendance::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mGame, sizeof(mGame));
    transfer.TransferBytes(cursor, mSections, sizeof(mSections));
}

// More fans come in every round of the playoffs.
float cOwnerAttendance::GetPlayoffFactor()
{
    float factor = 1.0f;
    if (cSeason::Get()->IsPlayoffs()) {
        int round = GetPlayoffRound(0);
        if (round == 0)
            factor += 0.12f;
        else if (round == 1)
            factor += 0.2f;
        else if (round == 2)
            factor += 0.3f;
    }
    return factor;
}

// How good a club's stars are, as a share of what they would be if every player had all five.
float GetStarPower(unsigned int team)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int stars = 0;
    int count = manager->CountTeamPlayers(team);
    for (int i = 0; i < count; ++i)
        stars = stars + manager->ReadAuxiliaryIntByKey(PLAYERATTRIB_STARPOWER, manager->GetTeamPlayer(team, i)) + 1;
    return (float)stars / ((float)count * 5.0f);
}

// Rounds to the nearest whole number.
inline float Round(const float& value)
{
    return (float)(int)(value > 0.0f ? value + 0.5f : value - 0.5f);
}

// Returns how much the fans care about a team, from 0 to 10. A club that owes more than 10 million
// never gets above 4.
int GetFanInterest(unsigned int team)
{
    int interest;
    if (!lbl_80622DEC) {
        interest = fn_805986F8(team);
        float change = fn_80598764() + fn_8059889C(team);
        change = Round(change);
        interest += (int)change;
    } else {
        interest = lbl_80622DF0;
    }
    if (interest > 10)
        interest = 10;
    else if (interest < 0)
        interest = 0;
    if (interest > 4 && !lbl_80622DEC
        && lbl_8061930C->GetOwnerFinances()->GetLedger()->GetBalance() < -10000000.0f)
        interest = 4;
    return interest;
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

// The first game of a day, found by halving the schedule, or -1.
int DatabasePairedRowArray::FindSortKey(int key) const
{
    unsigned int low = 0;
    unsigned int high = mCount;
    if (high == 0)
        return -1;
    int first = GetDay(0);
    int last = GetDay(high - 1);
    if (key > last || key < first)
        return -1;
    unsigned int middle;
    int found;
    do {
        int half = (high - low) / 2;
        if (half <= 0) {
            int highDay = GetDay(high);
            int lowDay = GetDay(low);
            if (highDay == key)
                return high;
            if (lowDay == key)
                return low;
            return -1;
        }
        middle = half + low;
        found = GetDay(middle);
        if (found > key)
            high = middle;
        else if (found < key)
            low = middle;
        else
            break;
    } while (high != low);
    if (key == found) {
        int row;
        if (middle > low) {
            row = 0;
            for (int i = middle; i >= 0; --i) {
                if (GetDay(i) != key) {
                    row = i + 1;
                    break;
                }
            }
        } else {
            row = middle;
        }
        return row;
    }
    return -1;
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
    const unsigned short baseYear = GetDayDate(1).year;
    const unsigned short rowYear = GetDayDate(source->mColumn0).year;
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
    const unsigned short baseYear = GetDayDate(1).year;
    const unsigned short rowYear = GetDayDate(source->mColumn0).year;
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
    const unsigned short baseYear = GetDayDate(1).year;
    const unsigned short rowYear = GetDayDate(source->mField0).year;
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
    const unsigned short baseYear = GetDayDate(1).year;
    const unsigned short rowYear = GetDayDate(source->mField0).year;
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
    mFirstWord = 0;
    mSecondWord = 0;
    mThirdWord = 0;
    MEM_clear(&mFlags, sizeof(mFlags));
    MEM_clear(&mTiming, sizeof(mTiming));
}

// Transfers each payload word through the native cursor.
void DatabaseCompactRow::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mFirstWord, sizeof(mFirstWord));
    transfer.TransferBytes(cursor, &mSecondWord, sizeof(mSecondWord));
    transfer.TransferBytes(cursor, &mThirdWord, sizeof(mThirdWord));
    transfer.TransferBytes(cursor, &mFlags, sizeof(mFlags));
    transfer.TransferBytes(cursor, &mTiming, sizeof(mTiming));
}

// Stores a row's expiry threshold and sets its high flag.
void DatabaseCompactRow::SetExpiry(int expiry)
{
    mTiming.mExpiry = expiry;
    mFlags.mExpires = 1;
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
                                               short codes, signed char fourth,
                                               signed char fifth, int timing)
{
    WriteDatabaseCompactRowPackedCodes(this, first, firstWord, secondWord,
                                       thirdWord, codes, fourth, fifth, timing);
}

// Combines the two halves of the second payload word before unpacking the codes.
DatabasePackedCodesRow::DatabasePackedCodesRow(int first, unsigned int firstWord, short secondWord,
                                               short secondWordHigh, unsigned int thirdWord,
                                               short codes, signed char fourth, signed char fifth,
                                               int timing)
{
    WriteDatabaseCompactRowPackedCodes(this, first, firstWord, (secondWordHigh << 16) | secondWord,
                                       thirdWord, codes, fourth, fifth, timing);
}

// Combines the two halves of the second payload word while retaining separate codes.
DatabasePackedCodesRow::DatabasePackedCodesRow(int first, unsigned int firstWord, short secondWord,
                                               short secondWordHigh, unsigned int thirdWord,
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
extern "C" cHighScores* GetDatabaseStoredRowPayload(DatabaseStoredRow* row)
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
    row->mPayload.Transfer(cursor, transfer);
}

// Transfers the header and its four fixed records, then clears the replacement selector when loading with copying enabled.
extern "C" void TransferDatabaseStoredRows(DatabaseStoredRows* rows, char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &rows->mCount, sizeof(rows->mCount));
    transfer.TransferBytes(cursor, &rows->mSelectedRow, sizeof(rows->mSelectedRow));
    transfer.TransferBytes(cursor, rows->mControllerProfiles, sizeof(rows->mControllerProfiles));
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
    for (unsigned int index = 0; index < row->mPlayers.mCount; ++index) {
        const unsigned int* wordAtIndex = &row->mPlayers.mValues[index];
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
        if (row->mRotation.mValues[position] != 0xFF)
            ++count;
    }
    return count;
}

// Reads a sequence slot, including the unused-slot marker.
extern "C" unsigned int DatabaseIndexedRowGetSequenceIndex(const DatabaseIndexedRow* row, unsigned int position)
{
    return row->mRotation.mValues[position];
}

// Returns the sequence cursor to the first slot.
extern "C" void DatabaseIndexedRowResetSequenceCursor(DatabaseIndexedRow* row)
{
    row->mRotation.mPosition = 0;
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
                                                    unsigned char index)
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

// What an organization has and what it gives.
struct cTradeSide {
    unsigned int mOrganization; // 0x00
    unsigned int mPlayers;      // 0x04
    int mHealthyPitchers;       // 0x08 nothing reads it
    unsigned int mPitchers;     // 0x0C
    int mTraded;                // 0x10
    int mTradedPitchers;        // 0x14
};

// Says what the rules of the league have against a trade. The number of players counts for the whole organization, as
// do the pitchers, and each organization has to pay for the players it gets.
eTradeProblem CheckTradeRules(const DatabaseLinkRow* trade, int ignoresBudget)
{
    cDatabaseTableManager* manager = lbl_8061930C;
    int problem = TRADE_ALLOWED;
    cTradeSide sides[2];
    unsigned int side = 0;
    unsigned int i;
    for (side = 0; side < 2; ++side) {
        int hurtPitchers;
        int pitchers;
        int hurtHitters;
        int hitters;
        int tradedPitchers = 0;
        unsigned int organization = manager->GetOrganization(GetDatabaseLinkSectionKey(trade, side));
        manager->CountOrganizationPlayers(organization, &hurtPitchers, &pitchers, &hurtHitters, &hitters);
        for (i = 0; i < CountDatabaseLinkSectionWords(trade, side); ++i) {
            if (manager->IsPitcher(GetDatabaseLinkSectionWord(trade, side, i)))
                ++tradedPitchers;
        }
        sides[side].mOrganization = organization;
        sides[side].mPlayers = hurtPitchers + pitchers + hurtHitters + hitters;
        sides[side].mHealthyPitchers = pitchers;
        sides[side].mPitchers = hurtPitchers + pitchers;
        sides[side].mTraded = CountDatabaseLinkSectionWords(trade, side);
        sides[side].mTradedPitchers = tradedPitchers;
        if (!sides[side].mTraded)
            problem = TRADE_FIRST_GIVES_NOBODY + side;
    }
    if (!problem && !sides[1].mTraded && !sides[0].mTraded)
        problem = TRADE_EMPTY;
    for (side = 0; side < 2; ++side) {
        if (!problem) {
            int other = side == 0;
            int more = sides[other].mTraded - sides[side].mTraded;
            int morePitchers = sides[other].mTradedPitchers - sides[side].mTradedPitchers;
            if (sides[side].mPlayers + more > kMaxOrganizationPlayers)
                problem = TRADE_FIRST_HAS_TOO_MANY + side;
            else if (sides[side].mPitchers + morePitchers > kMaxOrganizationPitchers)
                problem = TRADE_FIRST_HAS_TOO_MANY_PITCHERS + side;
        }
    }
    for (side = 0; side < 2; ++side) {
        int other = side == 0;
        if (!problem && !ignoresBudget) {
            float moneyLeft = manager->GetMoneyLeft(sides[side].mOrganization);
            float newMoneyLeft = moneyLeft;
            for (i = 0; i < CountDatabaseLinkSectionWords(trade, side); ++i) {
                float salary = manager->ReadAuxiliaryFloatByKey(PLAYER_SALARY, GetDatabaseLinkSectionWord(trade, side, i));
                newMoneyLeft += salary;
            }
            for (i = 0; i < CountDatabaseLinkSectionWords(trade, other); ++i) {
                float salary = manager->ReadAuxiliaryFloatByKey(PLAYER_SALARY, GetDatabaseLinkSectionWord(trade, other, i));
                newMoneyLeft -= salary;
            }
            if (newMoneyLeft < 0.0f && newMoneyLeft <= moneyLeft)
                problem = TRADE_FIRST_CANNOT_PAY + side;
        }
    }
    return (eTradeProblem)problem;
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
                                                       unsigned int section, unsigned char index)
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

// Empties a team's roster: the lineups, the rotation, the bullpen, the players and the trade block.
// The disabled lists can stay.
extern "C" void ResetDatabaseIndexedRow(DatabaseIndexedRow* row, int keepPairs)
{
    for (unsigned int section = 0; section < 4; ++section) {
        for (unsigned int index = 0; index < 10; ++index)
            row->mSections[section].mIndexes[index] = 0xFF;
        for (unsigned int index = 0; index < 9; ++index)
            row->mSections[section].mMappings[index] = 10;
    }

    cPickListBase<unsigned char>& rotation = row->mRotation;
    for (unsigned int index = 0; index < NUM_ROTATION_PLACES; ++index) {
        if (index >= rotation.mCount)
            rotation.mCount = index + 1;
        rotation.mValues[index] = 0xFF;
    }
    rotation.mPosition = 0;

    row->mLists[0].Clear();
    row->mLists[1].Clear();
    row->mLists[2].Clear();
    row->mLists[3].Clear();

    row->mPlayers.Clear();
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

// The starter at a place in the rotation, or 0 for an empty place.
extern "C" unsigned int ReadDatabaseIndexedRowSequenceWord(const DatabaseIndexedRow* row, unsigned int position)
{
    unsigned int index = DatabaseIndexedRowGetSequenceIndex(row, position);
    if (index == 0xFF)
        return 0;
    const unsigned int* word = row->mPlayers.mValues + index;
    return *word;
}

// When the cursor lies in the active range, resolves it to a backing word.
extern "C" unsigned int ReadDatabaseIndexedRowCurrentWord(const DatabaseIndexedRow* row)
{
    const cPickListBase<unsigned char>& rotation = row->mRotation;
    unsigned int position = rotation.mPosition;
    if (rotation.mCount > position) {
        unsigned int index = rotation.mValues[position];
        if (index != 0xFF) {
            const unsigned int* word = row->mPlayers.mValues + index;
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
            row->mRotation.mPosition = position;
            return;
        }
    }
}

// Reuses the first empty slot, extending the active range when necessary.
extern "C" void AppendDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word)
{
    unsigned char index = IndexedRowFindBackingWord(row, word);
    cPickListBase<unsigned char>& rotation = row->mRotation;
    for (unsigned int position = 0; position < NUM_ROTATION_PLACES; ++position) {
        if (row->mRotation.mValues[position] == 0xFF) {
            if (position >= rotation.mCount)
                rotation.mCount = position + 1;
            row->mRotation.mValues[position] = index;
            return;
        }
    }
}

// Zero clears the selected slot, which still determines the active range.
extern "C" void SetDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word, unsigned int position)
{
    unsigned char index = word ? IndexedRowFindBackingWord(row, word) : 0xFF;
    cPickListBase<unsigned char>& rotation = row->mRotation;
    if (position >= rotation.mCount)
        rotation.mCount = position + 1;
    rotation.mValues[position] = index;
}

// Goes on to the next starter, and from the last to the first.
extern "C" void AdvanceDatabaseIndexedRowSequence(DatabaseIndexedRow* row)
{
    cPickListBase<unsigned char>& rotation = row->mRotation;
    rotation.mPosition = (rotation.mPosition + 1) % rotation.mCount;
}

// Returns the byte-sized backing index or the empty-slot marker.
extern "C" unsigned int FindDatabaseIndexedRowByteIndex(const DatabaseIndexedRow* row, unsigned int word)
{
    unsigned char count = row->mPlayers.mCount;
    for (unsigned char index = 0; index < count; ++index) {
        if (row->mPlayers.mValues[index] == word)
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

    const cPickListBase<unsigned char>& rotation = row->mRotation;
    for (unsigned int position = 0; position < rotation.mCount; ++position) {
        if (rotation.mValues[position] == index)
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
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable1Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
    return date.day;
}

// Projects the packed date in the first column to its calendar year.
float DatabaseTable2Index::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable2Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
    return date.day;
}

// Projects the packed date in the first column to its calendar year.
float DatabaseTable3Index::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable3Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
    return date.day;
}

// Projects the packed date in the first column to its calendar year.
float DatabaseTable4Index::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
    return date.year;
}

// Projects the packed date in the first column to its calendar day.
float DatabaseTable4Index::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(0, row));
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
    const unsigned char* index = position + row->mLists[0].mValues;
    const unsigned int* value = *index + row->mPlayers.mValues;
    return *value;
}

// Looks up a backing word through the second list of byte indexes.
extern "C" unsigned int ReadDatabaseIndexedRowSecondListWord(const DatabaseIndexedRow* row, unsigned char position)
{
    const unsigned char* index = position + row->mLists[1].mValues;
    const unsigned int* value = *index + row->mPlayers.mValues;
    return *value;
}

// Looks up a backing word through the third list of byte indexes.
extern "C" unsigned int ReadDatabaseIndexedRowThirdListWord(const DatabaseIndexedRow* row, unsigned char position)
{
    const unsigned char* index = position + row->mLists[2].mValues;
    const unsigned int* value = *index + row->mPlayers.mValues;
    return *value;
}

// Looks up a backing word through the fourth list of byte indexes.
extern "C" unsigned int ReadDatabaseIndexedRowFourthListWord(const DatabaseIndexedRow* row, unsigned char position)
{
    const unsigned char* index = position + row->mLists[3].mValues;
    const unsigned int* value = *index + row->mPlayers.mValues;
    return *value;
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
