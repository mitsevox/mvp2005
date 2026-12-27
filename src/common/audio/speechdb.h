#ifndef SPEECHDB_H
#define SPEECHDB_H

#include <string.h>

#include "common/assetmanager/assetmanager.h"
#include "common/script/scriptmanager.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "common/audio/speechrequest.h"
#include "common/replay/timelinesamples.h"

// The database that decides which line the commentators may say when. It is read from the text tables of
// AUDIO/SPEECHDB/SPEECHDB.BIG: lists of moments, categories, limits, trackers and lines, and tables that
// tie two of the lists together. The enumerators follow EA's names in the lists; the class names are
// ours.

class PlayState;
class Commentator;

// The moments at which something can be said. AR is EA's, for a replay that the game shows on its own.
enum SpeechTrigger
{
    SPEECH_TRIGGER_AFTER_FOUL,
    SPEECH_TRIGGER_BEFORE_1ST_PITCH,
    SPEECH_TRIGGER_AFTER_BALL,
    SPEECH_TRIGGER_AFTER_STRIKE,
    SPEECH_TRIGGER_AFTER_STRIKEOUT,
    SPEECH_TRIGGER_AFTER_PITCHER_INTRO,
    SPEECH_TRIGGER_START_OF_PLAY,
    SPEECH_TRIGGER_STRIKEOUT,
    SPEECH_TRIGGER_STRIKE,
    SPEECH_TRIGGER_DURING_HIT_ISOLATION_AR,
    SPEECH_TRIGGER_DURING_MISEXECUTED_SWING_AR,
    SPEECH_TRIGGER_DURING_CHECK_SWING_CONTACT_AR,
    SPEECH_TRIGGER_DURING_HOMERUN_WATCHING_BALL_AR,
    SPEECH_TRIGGER_DURING_HOMERUN_WATCHING_BATTER_AR,
    SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_FIRST_AR,
    SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_SECOND_AR,
    SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_THIRD_AR,
    SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_HOME_AR,
    SPEECH_TRIGGER_DURING_SPECTACULAR_CATCH_AR,
    SPEECH_TRIGGER_DURING_STRIKEOUT_WATCHING_BATTER_AR,
    SPEECH_TRIGGER_DURING_STRIKEOUT_WATCHING_PITCHER_AR,
    SPEECH_TRIGGER_DURING_STRIKEOUT_LOOKING_CORNER_PITCH_AR,
    SPEECH_TRIGGER_DURING_WALK_CORNER_PITCH_AR,
    SPEECH_TRIGGER_DURING_PITCHER_CATCHES_COMEBACKER_AR,
    SPEECH_TRIGGER_DURING_PITCHER_MISSES_COMEBACKER_AR,
    SPEECH_TRIGGER_DURING_PITCHER_GETS_BATTER_OUT_AR,
    SPEECH_TRIGGER_DURING_INFIELDER_FIELDS_BALL_AR,
    SPEECH_TRIGGER_DURING_INFIELDER_FIELDS_BALL_AND_THROWS_AR,
    SPEECH_TRIGGER_DURING_FIELDER_CATCHING_AR,
    SPEECH_TRIGGER_DURING_STANDARD_DOUBLE_PLAY_AR,
    SPEECH_TRIGGER_DURING_STEAL_SECOND_AR,
    SPEECH_TRIGGER_DURING_STEAL_THIRD_AR,
    SPEECH_TRIGGER_DURING_STEAL_HOME_AR,
    SPEECH_TRIGGER_DURING_HOME_PLATE_COLLISION_AR,
    SPEECH_TRIGGER_DURING_HIT_BY_PITCH_AR,
    SPEECH_TRIGGER_DURING_WILD_PITCH_AR,
    SPEECH_TRIGGER_DURING_SACRIFICE_FLY_AR,
    SPEECH_TRIGGER_DURING_SACRIFICE_BUNT_AR,
    SPEECH_TRIGGER_DURING_BUNT_FOR_BASE_HIT_AR,
    SPEECH_TRIGGER_DURING_FULL_PLAY_AR,
    SPEECH_TRIGGER_DURING_FIRST_OF_TWO_PART_FULL_PLAY_AR,
    SPEECH_TRIGGER_DURING_SECOND_OF_TWO_PART_FULL_PLAY_AR,
    SPEECH_TRIGGER_AFTER_BUNT,
    SPEECH_TRIGGER_DURING_PITCHER_HIT_BY_COMEBACKER_AR,
    SPEECH_TRIGGER_AFTER_OUT_IN_PLAY,
    SPEECH_TRIGGER_BALL,
    SPEECH_TRIGGER_DURING_GENERIC_STRIKEOUT_AR,
    SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_FIRST_AR,
    SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_SECOND_AR,
    SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_THIRD_AR,
    SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_HOME_AR,
    SPEECH_TRIGGER_DURING_CAUGHT_STEALING_SECOND_AR,
    SPEECH_TRIGGER_DURING_CAUGHT_STEALING_THIRD_AR,
    SPEECH_TRIGGER_DURING_CAUGHT_STEALING_HOME_AR,
    SPEECH_TRIGGER_DURING_DOUBLEPLAY_KILLED_BY_SLIDE_AR,
    SPEECH_TRIGGER_DURING_CUTOFF_MAN_FOR_OUT_AR,
    SPEECH_TRIGGER_DURING_CUTOFF_MAN_NO_OUT_AR,
    SPEECH_TRIGGER_PITCH_INITIATED,
    SPEECH_TRIGGER_DURING_STRIKEOUT_LOOKING_HIGH_LOW_PITCH_AR,
    SPEECH_TRIGGER_DURING_WALK_HIGH_LOW_PITCH_AR,
    SPEECH_TRIGGER_WIDGET,
    SPEECH_TRIGGER_BUNT,
    SPEECH_TRIGGER_DURING_RBI_AR,
    SPEECH_TRIGGER_COUNT,
    NUM_SPEECH_TRIGGERS
};

// What a line is about.
enum SpeechCategory
{
    SPEECH_CATEGORY_ENVIRONMENTAL,
    SPEECH_CATEGORY_BATTER_INTRO_AND_ATTRIBUTES_PHASE,
    SPEECH_CATEGORY_BATTER_STATS_PHASE,
    SPEECH_CATEGORY_BATTER_HOT_AND_COLD_ZONES_PHASE,
    SPEECH_CATEGORY_PITCHER_INTRO_PHASE,
    SPEECH_CATEGORY_PITCHER_STATS_AND_ATTRIBUTES_PHASE,
    SPEECH_CATEGORY_PITCHER_INDIVIDUAL_PITCHES_PHASE,
    SPEECH_CATEGORY_PBP,
    SPEECH_CATEGORY_INFORMATIONAL,
    SPEECH_CATEGORY_BALL_IS_FOUL,
    SPEECH_CATEGORY_AGAINST_LEFTY_PITCHERS,
    SPEECH_CATEGORY_AGAINST_RIGHTY_PITCHERS,
    SPEECH_CATEGORY_SWITCH_HITTING,
    SPEECH_CATEGORY_RBIS,
    SPEECH_CATEGORY_USES_ARRAY_BANKS,
    SPEECH_CATEGORY_PITCHER_BATTING,
    SPEECH_CATEGORY_CURRENT_PITCHER_BATTING,
    SPEECH_CATEGORY_STRATEGY,
    SPEECH_CATEGORY_NO_WORKY,
    SPEECH_CATEGORY_COLOUR_COMMENTARY,
    NUM_SPEECH_CATEGORIES
};

// What can keep a line from being said.
enum SpeechConstraint
{
    SPEECH_CONSTRAINT_BATTER_IS_A_PITCHER,
    SPEECH_CONSTRAINT_BATTER_IS_NOT_A_PITCHER,
    SPEECH_CONSTRAINT_BATTER_IS_A_SWITCH_HITTER,
    SPEECH_CONSTRAINT_LEFT_HANDED_PITCHER,
    SPEECH_CONSTRAINT_RIGHT_HANDED_PITCHER,
    SPEECH_CONSTRAINT_GREAT_BUNTER_BATTING,
    SPEECH_CONSTRAINT_ONCE_PER_PLAY,
    SPEECH_CONSTRAINT_ONCE_PER_GAME,
    SPEECH_CONSTRAINT_TWO_OR_THREE_TIMES_PER_BATTER,
    SPEECH_CONSTRAINT_ONCE_PER_BATTER,
    SPEECH_CONSTRAINT_TWO_OR_THREE_TIMES_PER_PITCHER,
    SPEECH_CONSTRAINT_ONCE_PER_PITCHER,
    SPEECH_CONSTRAINT_TEMPORARILY_DISABLE,
    SPEECH_CONSTRAINT_CURRENT_PITCHER_IS_BATTING,
    SPEECH_CONSTRAINT_STADIUM_IS_OPEN_TOPPED,
    SPEECH_CONSTRAINT_ONCE_PER_INNING,
    SPEECH_CONSTRAINT_NEVER_PLAYS,
    SPEECH_CONSTRAINT_RUNNERS_IN_SCORING_POSITION,
    SPEECH_CONSTRAINT_EARLY_IN_THE_GAME,
    SPEECH_CONSTRAINT_MID_WAY_THROUGH_THE_GAME,
    SPEECH_CONSTRAINT_LATE_IN_THE_GAME,
    SPEECH_CONSTRAINT_INTENTIONAL_WALK,
    SPEECH_CONSTRAINT_PLAY_LONG_AT_BAT,
    SPEECH_CONSTRAINT_PLAY_TOO_MANY_MISTAKE_PITCHES_CC,
    SPEECH_CONSTRAINT_ONCE_PER_AT_BAT,
    SPEECH_CONSTRAINT_PLAY_ON_DECK_COMMENT,
    SPEECH_CONSTRAINT_PLAY_TOO_MANY_BALLS_CC,
    SPEECH_CONSTRAINT_PLAY_TOO_MANY_OF_PITCH_TYPE,
    SPEECH_CONSTRAINT_DYNASTY_MODE_ACTIVE,
    SPEECH_CONSTRAINT_PLAY_BEAN_ALMOST_CC,
    SPEECH_CONSTRAINT_PLAY_BUNT_PRE_CC_1,
    SPEECH_CONSTRAINT_PLAY_BUNT_PRE_CC_2,
    SPEECH_CONSTRAINT_PLAY_LEFT_FIELDER_ARM_POWER,
    SPEECH_CONSTRAINT_PLAY_CENTER_FIELDER_ARM_POWER,
    SPEECH_CONSTRAINT_PLAY_RIGHT_FIELDER_ARM_POWER,
    SPEECH_CONSTRAINT_PLAY_BATTER_STATS_WIDGET,
    SPEECH_CONSTRAINT_PLAY_BATTER_HOT_AND_COLD_ZONES_WIDGET,
    SPEECH_CONSTRAINT_PLAY_PITCHER_STATS_AND_ATTRIBUTES_WIDGET,
    SPEECH_CONSTRAINT_PLAY_PITCHER_INDIVIDUAL_PITCHES_WIDGET,
    SPEECH_CONSTRAINT_PLAY_TOO_MANY_OF_PITCH_TYPE_POST_BALL,
    SPEECH_CONSTRAINT_PLAY_TOO_MANY_OF_PITCH_TYPE_POST_STRIKE,
    SPEECH_CONSTRAINT_PLAY_DOUBLE_PLAY_PRE_CC,
    SPEECH_CONSTRAINT_PLAY_HIT_AND_RUN_PRE_CC,
    SPEECH_CONSTRAINT_PLAY_HIT_BEHIND_RUNNER_CC_OFFENCE,
    SPEECH_CONSTRAINT_PLAY_HIT_BEHIND_RUNNER_CC_DEFENCE,
    SPEECH_CONSTRAINT_PLAY_STEAL_PRE_CC_BASE_STEALING,
    SPEECH_CONSTRAINT_PLAY_STEAL_PRE_CC_OFFENCE,
    SPEECH_CONSTRAINT_PLAY_SACFLY_PRE_CC,
    SPEECH_CONSTRAINT_PLAY_SCORING_OPPORTUNITY_CC,
    SPEECH_CONSTRAINT_CHECKED_SWING,
    SPEECH_CONSTRAINT_MISEXECUTED_SWING,
    SPEECH_CONSTRAINT_NO_RESTART_DURING_PLAY,
    SPEECH_CONSTRAINT_BALL_CONTACTED_BAT,
    SPEECH_CONSTRAINT_BALL_PASSED_THROUGH_STRIKE_ZONE,
    SPEECH_CONSTRAINT_MISEXECUTED_PITCH,
    SPEECH_CONSTRAINT_RUNNER_ON_FIRST,
    SPEECH_CONSTRAINT_RUNNER_ON_SECOND,
    SPEECH_CONSTRAINT_PLAY_PENULTIMATE_INNING,
    SPEECH_CONSTRAINT_MAX_OUTS_NOT_REACHED,
    SPEECH_CONSTRAINT_NO_STEAL_ATTEMPTS_IN_PLAY,
    SPEECH_CONSTRAINT_NO_ADVANCES_IN_PLAY,
    SPEECH_CONSTRAINT_ATTEMPTED_BUNT,
    SPEECH_CONSTRAINT_FOUL_OCCURRED,
    SPEECH_CONSTRAINT_BATTER_SWUNG_AT_PITCH,
    SPEECH_CONSTRAINT_BATTER_DID_NOT_SWING_AT_PITCH,
    SPEECH_CONSTRAINT_THREE_PITCHES_THROWN,
    SPEECH_CONSTRAINT_OBVIOUS_BALL,
    SPEECH_CONSTRAINT_DID_NOT_ATTEMPT_SACRIFICE_BUNT,
    SPEECH_CONSTRAINT_PLAY_STRIKEOUT_MANY_IN_GAME_CC,
    SPEECH_CONSTRAINT_PITCH_INTENDED_TO_BE_STRIKE,
    SPEECH_CONSTRAINT_PITCH_INTENDED_TO_BE_BALL,
    SPEECH_CONSTRAINT_ONE_OUT_MADE_IN_PLAY,
    SPEECH_CONSTRAINT_NO_OUTS_MADE_IN_PLAY,
    SPEECH_CONSTRAINT_TWO_OUTS_MADE_IN_PLAY,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_BOBBLED_CATCH,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_BAREHANDED_CATCH,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_MISSED_CATCH,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_TIPPED_CATCH,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_ERROR_CATCH,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_NO_MISSED_CATCHES,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_DIVING_OR_SLIDING_CATCH,
    SPEECH_CONSTRAINT_GENERAL,
    SPEECH_CONSTRAINT_SPECIFIC,
    SPEECH_CONSTRAINT_REAL_GRASS,
    SPEECH_CONSTRAINT_BALL_DID_NOT_CONTACT_BAT,
    SPEECH_CONSTRAINT_LEAD_RUNNER_OUT,
    SPEECH_CONSTRAINT_ANY_RUNNER_OUT,
    SPEECH_CONSTRAINT_NO_RUNNERS_ON_BASE,
    SPEECH_CONSTRAINT_RUN_SCORES_IN_PLAY,
    SPEECH_CONSTRAINT_BATTER_IS_OUT,
    SPEECH_CONSTRAINT_THIRD_BASE_RUNNER_IS_OUT,
    SPEECH_CONSTRAINT_BUNT_SUCCESSFUL,
    SPEECH_CONSTRAINT_RUNNERS_ON_BASE,
    SPEECH_CONSTRAINT_GAME_NOT_OVER,
    SPEECH_CONSTRAINT_NO_HITTER_POSSIBLE,
    SPEECH_CONSTRAINT_GAME_IS_TIED,
    SPEECH_CONSTRAINT_TOP_OF_INNING,
    SPEECH_CONSTRAINT_BOTTOM_OF_INNING,
    SPEECH_CONSTRAINT_IN_FINAL_INNING,
    SPEECH_CONSTRAINT_BATTER_STRUCK_OUT_MORE_THAN_TWICE,
    SPEECH_CONSTRAINT_COMEBACKER_HIT_PITCHER_IN_HEAD,
    SPEECH_CONSTRAINT_COMEBACKER_HIT_PITCHER,
    SPEECH_CONSTRAINT_PITCHER_FIELDED_HIT_BALL,
    SPEECH_CONSTRAINT_NON_PITCHER_FIELDED_HIT_BALL,
    SPEECH_CONSTRAINT_AT_LEAST_TWO_BALLS,
    SPEECH_CONSTRAINT_LESS_THAN_TWO_STRIKES,
    SPEECH_CONSTRAINT_THREE_HUNDRED_KS_IN_SEASON,
    SPEECH_CONSTRAINT_CC_DID_NOT_JUST_PLAY,
    SPEECH_CONSTRAINT_MORE_SPECIFIC,
    SPEECH_CONSTRAINT_IN_BOTTOM_OF_INNING,
    SPEECH_CONSTRAINT_IN_TOP_OF_INNING,
    SPEECH_CONSTRAINT_CLOSE_GAME,
    SPEECH_CONSTRAINT_WIDGET_RATING_LESS_IMPORTANT,
    SPEECH_CONSTRAINT_REPLAY_SHOWING_BLOWN_CALL_BY_UMP,
    SPEECH_CONSTRAINT_REPLAY_NOT_SHOWING_BLOWN_CALL_BY_UMP,
    SPEECH_CONSTRAINT_FIRST_PITCH_OF_GAME,
    SPEECH_CONSTRAINT_DYNASTY_MODE_INACTIVE,
    SPEECH_CONSTRAINT_75_PERCENT,
    SPEECH_CONSTRAINT_PLAY_GENERIC_BALL_PBP,
    SPEECH_CONSTRAINT_PREINTENTIONAL_WALK,
    SPEECH_CONSTRAINT_THREE_TIMES_PER_GAME,
    SPEECH_CONSTRAINT_BALL_DID_NOT_PASS_THROUGH_STRIKE_ZONE,
    SPEECH_CONSTRAINT_SMOKING_JACKET_ACTIVE,
    SPEECH_CONSTRAINT_SMOKING_JACKET_INACTIVE,
    SPEECH_CONSTRAINT_BATTER_PLAYED_LAST_SEASON,
    SPEECH_CONSTRAINT_PITCHER_PLAYED_LAST_SEASON,
    SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_UPPER_EDGE,
    SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_LOWER_EDGE,
    SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_INSIDE_CORNER,
    SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_OUTSIDE_CORNER,
    SPEECH_CONSTRAINT_POOR_BATTER_ONCE_PER_PITCHER_PER_GAME,
    SPEECH_CONSTRAINT_WALK_WILL_SETUP_FORCE_PLAY,
    SPEECH_CONSTRAINT_25_PERCENT,
    SPEECH_CONSTRAINT_RUNNERS_ADVANCED_IN_PLAY,
    SPEECH_CONSTRAINT_FOCUS_ON_BATTER,
    SPEECH_CONSTRAINT_FOCUS_ON_PITCHER,
    SPEECH_CONSTRAINT_STARTING_PITCHER,
    SPEECH_CONSTRAINT_CURRENT_SEASON_PITCHER_COMMENT_VALID,
    SPEECH_CONSTRAINT_CURRENT_SEASON_PITCHER_COMMENT_INVALID,
    SPEECH_CONSTRAINT_CURRENT_SEASON_BATTER_COMMENT_VALID,
    SPEECH_CONSTRAINT_CURRENT_SEASON_BATTER_COMMENT_INVALID,
    SPEECH_CONSTRAINT_GENERAL_PITCHER_COMMENT_VALID,
    SPEECH_CONSTRAINT_MORE_THAN_ONE_INNING_IN_GAME,
    SPEECH_CONSTRAINT_NOT_HEART_OF_THE_LINEUP,
    SPEECH_CONSTRAINT_LESS_THAN_TWO_OUTS,
    SPEECH_CONSTRAINT_FIRST_PITCH_WAS_STRIKE,
    SPEECH_CONSTRAINT_FIRST_PITCH_WAS_BALL,
    SPEECH_CONSTRAINT_AT_LEAST_THREE_STRIKEOUTS_IN_GAME,
    SPEECH_CONSTRAINT_PLAY_WORLD_SERIES_PENULTIMATE_INNING,
    SPEECH_CONSTRAINT_PLAY_COUNT,
    SPEECH_CONSTRAINT_PLAY_PITCHER_HAS_NO_STUFF,
    SPEECH_CONSTRAINT_PLAY_PITCHER_HAS_HIS_STUFF,
    SPEECH_CONSTRAINT_BATTER_FOOTSPEED,
    SPEECH_CONSTRAINT_WIDGET_RATING_MORE_IMPORTANT,
    SPEECH_CONSTRAINT_REGULAR_SEASON,
    NUM_SPEECH_CONSTRAINTS
};

// What is counted for each category.
enum SpeechTrackerKind
{
    SPEECH_TRACKER_PLAY,
    SPEECH_TRACKER_GAME,
    SPEECH_TRACKER_BATTER,
    SPEECH_TRACKER_PITCHER,
    SPEECH_TRACKER_INNING,
    SPEECH_TRACKER_AT_BAT,
    SPEECH_TRACKER_COUNT,
    NUM_SPEECH_TRACKERS
};

// What starts, for cSpeechDB::StartPeriod.
enum SpeechPeriod
{
    SPEECH_PERIOD_GAME,
    SPEECH_PERIOD_INNING,
    SPEECH_PERIOD_AT_BAT,
    SPEECH_PERIOD_PLAY
};

// Reads one value of a table's line: the text up to the separator, or a number in a range.
extern "C" void ReadDelimitedToken(const char** cursor, const char** text, unsigned int* remaining,
                                   char separator);
extern "C" int ReadDelimitedUnsignedInRange(const char** cursor, unsigned int* remaining,
                                            unsigned int* value, unsigned int min, unsigned int max,
                                            char separator);

// One list of the database. The file gives each entry a number of its own; the game counts them from 0,
// first those it knows by name and then the rest. T holds the file's numbers.
template <class E, class T>
class cSpeechTable
{
public:
    cSpeechTable(int numNames);
    ~cSpeechTable();

    void Load(const T* ids);
    void Load(const char* path, const char** names);
    void Unload();
    bool IsLoaded() const;
    bool HasId(unsigned int id) const;
    E GetIndex(T id) const;
    E GetNone() const;

    bool IsValid(E index) const { return index != GetNone(); }
    T GetCount() const { return mCount; }

private:
    T* mpIds;
    E* mpIndexes; // By the file's number; GetNone() where the list has no such entry.
    int mNumNames;
    T mCount;
    T mNumIndexes;
};

// Where a row's entries stand in a pivot's values.
struct SpeechRange
{
    void Clear()
    {
        mFirst = 1;
        mEnd = 0;
    }
    bool IsEmpty() const { return mFirst >= mEnd; }

    unsigned short mFirst;
    unsigned short mEnd;
};

// A table that lists entries of one list for each entry of another.
template <class E1, class T1, class E2, class T2>
class cSpeechPivot
{
public:
    cSpeechPivot(cSpeechTable<E1, T1>* rows, cSpeechTable<E2, T2>* columns);
    ~cSpeechPivot();

    void Load(const char* path);
    void Unload();
    bool IsLoaded() const;
    bool Contains(E1 row, E2 column) const;

    // Stores the column that has this number in the file.
    void SetValue(int index, T2 id) { mpValues[index] = mpColumns->GetIndex(id); }

    cSpeechTable<E1, T1>* mpRows;
    cSpeechTable<E2, T2>* mpColumns;
    SpeechRange* mpRanges;
    T1 mNumRows;
    E2* mpValues;
    unsigned short mNumValues;
};

template <class E, class T>
cSpeechTable<E, T>::cSpeechTable(int numNames)
{
    mNumNames = numNames;
    mpIds = 0;
    mpIndexes = 0;
}

template <class E, class T>
cSpeechTable<E, T>::~cSpeechTable()
{
    if (mpIds) {
        Unload();
    }
}

template <class E, class T>
void cSpeechTable<E, T>::Unload()
{
    if (mpIds) {
        delete[] mpIds;
        mpIds = 0;
    }
    if (mpIndexes) {
        delete[] mpIndexes;
        mpIndexes = 0;
    }
}

template <class E, class T>
bool cSpeechTable<E, T>::IsLoaded() const
{
    if (mpIds) {
        return true;
    }
    return false;
}

// The value that stands for no entry.
template <class E, class T>
E cSpeechTable<E, T>::GetNone() const
{
    return (E)mCount;
}

template <class E, class T>
E cSpeechTable<E, T>::GetIndex(T id) const
{
    return mpIndexes[id];
}

template <class E, class T>
bool cSpeechTable<E, T>::HasId(unsigned int id) const
{
    bool found = false;
    if (id < mNumIndexes && IsValid(mpIndexes[id])) {
        found = true;
    }
    return found;
}

// Fills the list from the game's own numbers.
template <class E, class T>
void cSpeechTable<E, T>::Load(const T* ids)
{
    if (!IsLoaded()) {
        mCount = mNumNames;
        mNumIndexes = 0;
        for (int i = 0; i < mCount; i++) {
            if (mNumIndexes <= ids[i]) {
                mNumIndexes = ids[i] + 1;
            }
        }
        mpIds = new ((cMemHeap*)0) T[mNumNames];
        MEM_validateclasses();
        mpIndexes = new ((cMemHeap*)0) E[mNumIndexes];
        MEM_validateclasses();
        for (int i = 0; i < mNumIndexes; i++) {
            mpIndexes[i] = GetNone();
        }
        for (int i = 0; i < mCount; i++) {
            T id = ids[i];
            mpIds[i] = id;
            mpIndexes[id] = (E)i;
        }
    }
}

// Fills the list from a file with a number and a name on each line, sorted by number. The names that the
// game knows must stand in the order of its own list.
template <class E, class T>
void cSpeechTable<E, T>::Load(const char* path, const char** names)
{
    if (!IsLoaded()) {
        int size;
        char* file = (char*)LoadResource(path, 0x500, 12, &size);
        if (size == 0) {
            ReleaseResourceArchiveBuffer(file, 12);
            return;
        }

        const char* text = file;
        unsigned int left = size;
        const char* end = file + size;
        SkipTextLine(&text, &left);
        mCount = 0;
        mNumIndexes = 0;
        while (text != end && left > 1) {
            unsigned int id = 0;
            ReadDelimitedUnsignedInRange(&text, &left, &id, 1, 1000000, ',');
            if (mNumIndexes <= id) {
                mNumIndexes = (T)id + 1;
            }
            SkipTextLine(&text, &left);
            mCount++;
        }
        if (mCount < mNumNames) {
            ReleaseResourceArchiveBuffer(file, 12);
            return;
        }

        mpIds = new ((cMemHeap*)0) T[mCount];
        MEM_validateclasses();
        mpIndexes = new ((cMemHeap*)0) E[mNumIndexes];
        MEM_validateclasses();
        for (int i = 0; i < mNumIndexes; i++) {
            mpIndexes[i] = GetNone();
        }

        text = file;
        left = size;
        unsigned int last = 0;
        int name = 0;
        int row = 0;
        int other = mNumNames;
        SkipTextLine(&text, &left);
        while (text != end && left > 1) {
            unsigned int id;
            const char* token;
            ReadDelimitedUnsignedInRange(&text, &left, &id, 1, 1000000, ',');
            if (row != 0 && last >= id) {
                ReleaseResourceArchiveBuffer(file, 12);
                Unload();
                return;
            }
            ReadDelimitedToken(&text, &token, &left, '\r');
            if (name < mNumNames && strcmp(token, names[name]) == 0) {
                mpIds[name] = id;
                mpIndexes[id] = (E)name;
                name++;
            } else {
                mpIds[other] = id;
                mpIndexes[id] = (E)other;
                other++;
            }
            last = id;
            row++;
        }
        // Goes over the names that the file does not have.
        for (; name != mNumNames; name++) {
        }
        ReleaseResourceArchiveBuffer(file, 12);
    }
}

template <class E1, class T1, class E2, class T2>
cSpeechPivot<E1, T1, E2, T2>::cSpeechPivot(cSpeechTable<E1, T1>* rows, cSpeechTable<E2, T2>* columns)
{
    mpRows = rows;
    mpColumns = columns;
    mpRanges = 0;
    mpValues = 0;
}

template <class E1, class T1, class E2, class T2>
cSpeechPivot<E1, T1, E2, T2>::~cSpeechPivot()
{
    if (mpValues) {
        Unload();
    }
}

template <class E1, class T1, class E2, class T2>
void cSpeechPivot<E1, T1, E2, T2>::Unload()
{
    if (mpRanges) {
        delete[] mpRanges;
        mpRanges = 0;
    }
    if (mpValues) {
        delete[] mpValues;
        mpValues = 0;
    }
}

template <class E1, class T1, class E2, class T2>
bool cSpeechPivot<E1, T1, E2, T2>::IsLoaded() const
{
    if (mpRanges) {
        return true;
    }
    return false;
}

template <class E1, class T1, class E2, class T2>
bool cSpeechPivot<E1, T1, E2, T2>::Contains(E1 row, E2 column) const
{
    bool found = false;
    if (!mpRanges[row].IsEmpty()) {
        for (int i = mpRanges[row].mFirst; i < mpRanges[row].mEnd; i++) {
            if (mpValues[i] == column) {
                found = true;
                break;
            }
        }
    }
    return found;
}

// Fills the table from a file with a name, a row's number and a column's number on each line. The lines
// of one row must stand together.
template <class E1, class T1, class E2, class T2>
void cSpeechPivot<E1, T1, E2, T2>::Load(const char* path)
{
    if (!IsLoaded() && mpRows->IsLoaded() && mpColumns->IsLoaded()) {
        int size;
        char* file = (char*)LoadResource(path, 0x500, 12, &size);
        mNumValues = 0;
        const char* text = file;
        unsigned int left = size;
        const char* end = file + size;
        SkipTextLine(&text, &left);
        while (text != end && left > 1) {
            SkipTextLine(&text, &left);
            mNumValues++;
        }

        mNumRows = mpRows->GetCount();
        mpRanges = new ((cMemHeap*)0) SpeechRange[mNumRows];
        MEM_validateclasses();
        mpValues = new ((cMemHeap*)0) E2[mNumValues];
        MEM_validateclasses();
        for (int i = 0; i < mNumRows; i++) {
            mpRanges[i].Clear();
        }

        text = file;
        left = size;
        int value = 0;
        SkipTextLine(&text, &left);
        int row = 0;
        while (text != end && left > 1) {
            const char* name;
            unsigned int rowId;
            ReadDelimitedToken(&text, &name, &left, ',');
            ReadDelimitedUnsignedInRange(&text, &left, &rowId, 1, 1000000, ',');
            int newRow = mpRows->GetIndex(rowId);
            if (value == 0 || row != newRow) {
                if (value != 0) {
                    mpRanges[row].mEnd = value;
                }
                row = newRow;
                if (!mpRanges[row].IsEmpty()) {
                    ReleaseResourceArchiveBuffer(file, 12);
                    Unload();
                    return;
                }
                mpRanges[row].mFirst = value;
            }
            unsigned int columnId;
            ReadDelimitedUnsignedInRange(&text, &left, &columnId, 1, 1000000, '\r');
            SetValue(value, columnId);
            value++;
        }
        mpRanges[row].mEnd = value;
        ReleaseResourceArchiveBuffer(file, 12);
    }
}

// Counts how often the lines of one category were said. This one counts nothing.
class cSpeechTracker
{
public:
    virtual ~cSpeechTracker() {}
    virtual void Reset() {}
    virtual void OnStartPeriod(int period) {}
    virtual void AddEvent(int event) {}
    virtual void AddRequest(const SpeechRequest* request) { AddEvent(request->mEvent); }
};

// Counts since the last start of one kind of period.
template <int PERIOD>
class cPeriodSpeechTracker : public cSpeechTracker
{
public:
    cPeriodSpeechTracker() { Reset(); }
    virtual void Reset();
    virtual void OnStartPeriod(int period)
    {
        if (period == PERIOD) {
            mCount = 0;
        }
    }
    virtual void AddEvent(int event) { mCount++; }
    unsigned int GetCount() const;

private:
    unsigned char mCount;
};

template <int PERIOD>
void cPeriodSpeechTracker<PERIOD>::Reset()
{
    mCount = 0;
}

template <int PERIOD>
unsigned int cPeriodSpeechTracker<PERIOD>::GetCount() const
{
    return mCount;
}

// Counts for each player.
template <int MAX_PLAYERS>
class cPlayersSpeechTracker : public cSpeechTracker
{
public:
    cPlayersSpeechTracker() { mNumPlayers = 0; }
    virtual void Reset() { mNumPlayers = 0; }
    unsigned int GetCount(int player) const;

protected:
    void AddPlayer(int player);

private:
    int Find(int player) const;
    int Insert(int player);

    int mPlayers[MAX_PLAYERS];
    unsigned char mCounts[MAX_PLAYERS];
    unsigned char mNumPlayers;
};

// Returns the player's place, or the number of players when the player has none yet.
template <int MAX_PLAYERS>
int cPlayersSpeechTracker<MAX_PLAYERS>::Find(int player) const
{
    for (unsigned char i = 0; i < mNumPlayers; i++) {
        if (player == mPlayers[i]) {
            return i;
        }
    }
    return mNumPlayers;
}

template <int MAX_PLAYERS>
int cPlayersSpeechTracker<MAX_PLAYERS>::Insert(int player)
{
    mPlayers[mNumPlayers] = player;
    mCounts[mNumPlayers] = 0;
    return mNumPlayers++;
}

template <int MAX_PLAYERS>
void cPlayersSpeechTracker<MAX_PLAYERS>::AddPlayer(int player)
{
    int index = Find(player);
    if (mNumPlayers == index) {
        index = Insert(player);
    }
    mCounts[index]++;
}

template <int MAX_PLAYERS>
unsigned int cPlayersSpeechTracker<MAX_PLAYERS>::GetCount(int player) const
{
    int index = Find(player);
    if (mNumPlayers == index) {
        return 0;
    }
    return mCounts[index];
}

// Counts for each batter.
class cBatterSpeechTracker : public cPlayersSpeechTracker<50>
{
public:
    virtual void AddEvent(int event) {}
    virtual void AddRequest(const SpeechRequest* request)
    {
        if (request->mBatterId) {
            AddPlayer(request->mBatterId);
        }
    }
};

// Counts for each pitcher.
class cPitcherSpeechTracker : public cPlayersSpeechTracker<30>
{
public:
    virtual void AddEvent(int event) {}
    virtual void AddRequest(const SpeechRequest* request)
    {
        if (request->mPitcherId) {
            AddPlayer(request->mPitcherId);
        }
    }
};

// Remembers what the count was the last time.
class cCountSpeechTracker : public cSpeechTracker
{
public:
    virtual void AddRequest(const SpeechRequest* request)
    {
        mBalls = request->mBalls;
        mStrikes = request->mStrikes;
    }

private:
    int mStrikes;
    int mBalls;
};

// A line that could be said now, with how well it fits, in percent.
struct SpeechCandidate
{
    SpeechCandidate() : mScore(10.0f), mRequest(gNoSpeechRequest) {}
    SpeechCandidate(SpeechRequest request, float score) : mScore(score), mRequest(request) {}

    float mScore;
    SpeechRequest mRequest;
};

// The lines that fit the moment best, best first.
class cSpeechCandidateList
{
public:
    explicit cSpeechCandidateList(unsigned int capacity);
    virtual ~cSpeechCandidateList();

    void Clear();
    bool Insert(const SpeechCandidate& candidate);
    SpeechCandidate* Choose();
    bool IsEmpty() const { return mCount == 0; }

private:
    unsigned int mCapacity;
    unsigned int mCount;
    SpeechCandidate* mpEntries;
};

// The lines that were asked for and are not known to be said yet, oldest first.
class cSpeechRequestRing
{
public:
    explicit cSpeechRequestRing(unsigned int capacity)
        : mWrite(0), mRead(0), mCapacity(capacity)
    {
        mpEntries = new ((cMemHeap*)0) SpeechCandidate[capacity];
        MEM_validateclasses();
        for (unsigned int i = 0; i < mCapacity; i++) {
            mpEntries[i].mRequest.Clear();
        }
    }
    void Append(const SpeechCandidate& entry)
    {
        mpEntries[mWrite] = entry;
        mWrite = (mWrite + 1) % mCapacity;
        if (mWrite == mRead) {
            mRead = (mWrite + 1) % mCapacity;
        }
    }
    // The newest entry with this event.
    SpeechCandidate* Find(int event)
    {
        SpeechCandidate* found = 0;
        for (int i = mRead; i != mWrite; i = (i + 1) % mCapacity) {
            if (mpEntries[i].mRequest.mEvent == event) {
                found = &mpEntries[i];
            }
        }
        return found;
    }
    // Drops the entries before the first one with the same event, and empties that one.
    void RemoveThrough(const SpeechCandidate* last)
    {
        int i;
        for (i = mRead; i != mWrite; i = (i + 1) % mCapacity) {
            if (mpEntries[i].mRequest.mEvent == last->mRequest.mEvent) {
                mpEntries[i].mRequest.Clear();
                mRead = i;
                break;
            }
        }
        if (i == mWrite) {
            mRead = mWrite;
        }
    }
    virtual ~cSpeechRequestRing()
    {
        if (mpEntries) {
            delete[] mpEntries;
            mpEntries = 0;
        }
    }

    unsigned int mWrite;
    unsigned int mRead;
    unsigned int mCapacity;
    SpeechCandidate* mpEntries;
};

// The tuning value that says how often the commentators talk at each moment. They always do where it is
// NUM_TUNINGS.
static const int kSpeechTriggerTunings[NUM_SPEECH_TRIGGERS] = {
    SPEECH_FREQ_AfterFoul,
    SPEECH_FREQ_BeforeFirstPitch,
    SPEECH_FREQ_AfterBall,
    SPEECH_FREQ_AfterStrike,
    SPEECH_FREQ_AfterStrikeOut,
    SPEECH_FREQ_AfterPitcherIntro,
    SPEECH_FREQ_StartOfPlay,
    SPEECH_FREQ_StrikeOut,
    SPEECH_FREQ_Strike,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    SPEECH_FREQ_AfterBunt,
    NUM_TUNINGS,
    SPEECH_FREQ_AfterOutInPlay,
    SPEECH_FREQ_Ball,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    SPEECH_FREQ_PitchInitiated,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    NUM_TUNINGS,
    SPEECH_FREQ_Count,
};

// Decides what the commentators say.
class cSpeechDB
{
public:
    explicit cSpeechDB(Commentator* commentary);
    ~cSpeechDB();

    void Load();
    void Unload();
    void Reset();
    void StartPeriod(int period);
    bool Say(int trigger, PlayState* play);
    void Say(SpeechRequest* request, PlayState* play);
    void SayVirtual(SpeechRequest* request, PlayState* play);
    void OnEventSaid(int eventId);
    void IgnoreNext() { mIgnoreNext = 1; }
    // Remembers that a play starts, or that one the game played on its own is over.
    void RecordPlay(int started);
    // Remembers which replay is shown.
    void RecordReplay(ReplayReason reason, PlayState* play);

    bool HasTrackerStorage() const;
    cSpeechTracker* FindTracker(int category, int kind);
    cPeriodSpeechTracker<SPEECH_PERIOD_PLAY>* GetPlayTracker(int category);
    cPeriodSpeechTracker<SPEECH_PERIOD_GAME>* GetGameTracker(int category);
    cBatterSpeechTracker* GetBatterTracker(int category);
    cPitcherSpeechTracker* GetPitcherTracker(int category);
    cPeriodSpeechTracker<SPEECH_PERIOD_INNING>* GetInningTracker(int category);
    cPeriodSpeechTracker<SPEECH_PERIOD_AT_BAT>* GetAtBatTracker(int category);

private:
    // What each constraint allows, in the order of their functions.
    float CloseGame(int trigger, int category, PlayState* play);
    float TemporarilyDisable(int trigger, int category, PlayState* play);
    float CurrentPitcherIsBatting(int trigger, int category, PlayState* play);
    float StadiumIsOpenTopped(int trigger, int category, PlayState* play);
    float BatterIsAPitcher(int trigger, int category, PlayState* play);
    float BatterIsNotAPitcher(int trigger, int category, PlayState* play);
    float BatterIsASwitchHitter(int trigger, int category, PlayState* play);
    float LeftHandedPitcher(int trigger, int category, PlayState* play);
    float RightHandedPitcher(int trigger, int category, PlayState* play);
    float GreatBunterBatting(int trigger, int category, PlayState* play);
    float OncePerPlay(int trigger, int category, PlayState* play);
    float OncePerInning(int trigger, int category, PlayState* play);
    float OncePerAtBat(int trigger, int category, PlayState* play);
    float OncePerGame(int trigger, int category, PlayState* play);
    float OncePerBatter(int trigger, int category, PlayState* play);
    float TwoOrThreeTimesPerBatter(int trigger, int category, PlayState* play);
    float OncePerPitcher(int trigger, int category, PlayState* play);
    float TwoOrThreeTimesPerPitcher(int trigger, int category, PlayState* play);
    float NeverPlays(int trigger, int category, PlayState* play);
    float RunnersInScoringPosition(int trigger, int category, PlayState* play);
    float RunnerOnSecond(int trigger, int category, PlayState* play);
    float EarlyInTheGame(int trigger, int category, PlayState* play);
    float MidWayThroughTheGame(int trigger, int category, PlayState* play);
    float LateInTheGame(int trigger, int category, PlayState* play);
    float IntentionalWalk(int trigger, int category, PlayState* play);
    float NoStealAttemptsInPlay(int trigger, int category, PlayState* play);
    float NoAdvancesInPlay(int trigger, int category, PlayState* play);
    float RunnersAdvancedInPlay(int trigger, int category, PlayState* play);
    float PlayLeftFielderArmPower(int trigger, int category, PlayState* play);
    float PlayCenterFielderArmPower(int trigger, int category, PlayState* play);
    float PlayRightFielderArmPower(int trigger, int category, PlayState* play);
    float PlayLongAtBat(int trigger, int category, PlayState* play);
    float PlayTooManyMistakePitchesCc(int trigger, int category, PlayState* play);
    float PlayOnDeckComment(int trigger, int category, PlayState* play);
    float PlayTooManyBallsCc(int trigger, int category, PlayState* play);
    float PlayTooManyOfPitchType(int trigger, int category, PlayState* play);
    float DynastyModeActive(int trigger, int category, PlayState* play);
    float DynastyModeInactive(int trigger, int category, PlayState* play);
    float PlayBeanAlmostCc(int trigger, int category, PlayState* play);
    float PlayBuntPreCc1(int trigger, int category, PlayState* play);
    float PlayBuntPreCc2(int trigger, int category, PlayState* play);
    float PlayBatterStatsWidget(int trigger, int category, PlayState* play);
    float PlayBatterHotAndColdZonesWidget(int trigger, int category, PlayState* play);
    float PlayPitcherStatsAndAttributesWidget(int trigger, int category, PlayState* play);
    float PlayPitcherIndividualPitchesWidget(int trigger, int category, PlayState* play);
    float PreintentionalWalk(int trigger, int category, PlayState* play);
    float PlayTooManyOfPitchTypePostBall(int trigger, int category, PlayState* play);
    float PlayTooManyOfPitchTypePostStrike(int trigger, int category, PlayState* play);
    float PlayDoublePlayPreCc(int trigger, int category, PlayState* play);
    float PlayHitAndRunPreCc(int trigger, int category, PlayState* play);
    float PlayHitBehindRunnerCcOffence(int trigger, int category, PlayState* play);
    float PlayHitBehindRunnerCcDefence(int trigger, int category, PlayState* play);
    float PlayStealPreCcBaseStealing(int trigger, int category, PlayState* play);
    float PlayStealPreCcOffence(int trigger, int category, PlayState* play);
    float PlaySacflyPreCc(int trigger, int category, PlayState* play);
    float PlayScoringOpportunityCc(int trigger, int category, PlayState* play);
    float CheckedSwing(int trigger, int category, PlayState* play);
    float MisexecutedSwing(int trigger, int category, PlayState* play);
    float NoRestartDuringPlay(int trigger, int category, PlayState* play);
    float BallContactedBat(int trigger, int category, PlayState* play);
    float BallDidNotContactBat(int trigger, int category, PlayState* play);
    float BallPassedThroughStrikeZone(int trigger, int category, PlayState* play);
    float BallDidNotPassThroughStrikeZone(int trigger, int category, PlayState* play);
    float MisexecutedPitch(int trigger, int category, PlayState* play);
    float RunnerOnFirst(int trigger, int category, PlayState* play);
    float PlayPenultimateInning(int trigger, int category, PlayState* play);
    float MaxOutsNotReached(int trigger, int category, PlayState* play);
    float AttemptedBunt(int trigger, int category, PlayState* play);
    float DidNotAttemptSacrificeBunt(int trigger, int category, PlayState* play);
    float FoulOccurred(int trigger, int category, PlayState* play);
    float BatterSwungAtPitch(int trigger, int category, PlayState* play);
    float BatterDidNotSwingAtPitch(int trigger, int category, PlayState* play);
    float ThreePitchesThrown(int trigger, int category, PlayState* play);
    float ObviousBall(int trigger, int category, PlayState* play);
    float PlayStrikeoutManyInGameCc(int trigger, int category, PlayState* play);
    float FirstPitchWasStrike(int trigger, int category, PlayState* play);
    float FirstPitchWasBall(int trigger, int category, PlayState* play);
    float PitchIntendedToBeStrike(int trigger, int category, PlayState* play);
    float PitchIntendedToBeBall(int trigger, int category, PlayState* play);
    float OneOutMadeInPlay(int trigger, int category, PlayState* play);
    float NoOutsMadeInPlay(int trigger, int category, PlayState* play);
    float TwoOutsMadeInPlay(int trigger, int category, PlayState* play);
    float ReplayShowingBobbledCatch(int trigger, int category, PlayState* play);
    float ReplayShowingBarehandedCatch(int trigger, int category, PlayState* play);
    float ReplayShowingMissedCatch(int trigger, int category, PlayState* play);
    float ReplayShowingErrorCatch(int trigger, int category, PlayState* play);
    float ReplayShowingTippedCatch(int trigger, int category, PlayState* play);
    float ReplayShowingDivingOrSlidingCatch(int trigger, int category, PlayState* play);
    float ReplayShowingNoMissedCatches(int trigger, int category, PlayState* play);
    float ReplayShowingBlownCallByUmp(int trigger, int category, PlayState* play);
    float ReplayNotShowingBlownCallByUmp(int trigger, int category, PlayState* play);
    float General(int trigger, int category, PlayState* play);
    float Specific(int trigger, int category, PlayState* play);
    float MoreSpecific(int trigger, int category, PlayState* play);
    float RealGrass(int trigger, int category, PlayState* play);
    float LeadRunnerOut(int trigger, int category, PlayState* play);
    float AnyRunnerOut(int trigger, int category, PlayState* play);
    float NoRunnersOnBase(int trigger, int category, PlayState* play);
    float RunScoresInPlay(int trigger, int category, PlayState* play);
    float BatterIsOut(int trigger, int category, PlayState* play);
    float ThirdBaseRunnerIsOut(int trigger, int category, PlayState* play);
    float BuntSuccessful(int trigger, int category, PlayState* play);
    float RunnersOnBase(int trigger, int category, PlayState* play);
    float GameNotOver(int trigger, int category, PlayState* play);
    float NoHitterPossible(int trigger, int category, PlayState* play);
    float GameIsTied(int trigger, int category, PlayState* play);
    float TopOfInning(int trigger, int category, PlayState* play);
    float BottomOfInning(int trigger, int category, PlayState* play);
    float InFinalInning(int trigger, int category, PlayState* play);
    float BatterStruckOutMoreThanTwice(int trigger, int category, PlayState* play);
    float ComebackerHitPitcher(int trigger, int category, PlayState* play);
    float ComebackerHitPitcherInHead(int trigger, int category, PlayState* play);
    float PitcherFieldedHitBall(int trigger, int category, PlayState* play);
    float NonPitcherFieldedHitBall(int trigger, int category, PlayState* play);
    float GeneralPitcherCommentValid(int trigger, int category, PlayState* play);
    float CurrentSeasonPitcherCommentValid(int trigger, int category, PlayState* play);
    float CurrentSeasonPitcherCommentInvalid(int trigger, int category, PlayState* play);
    float CurrentSeasonBatterCommentValid(int trigger, int category, PlayState* play);
    float CurrentSeasonBatterCommentInvalid(int trigger, int category, PlayState* play);
    float AtLeastTwoBalls(int trigger, int category, PlayState* play);
    float LessThanTwoStrikes(int trigger, int category, PlayState* play);
    float ThreeHundredKsInSeason(int trigger, int category, PlayState* play);
    float CcDidNotJustPlay(int trigger, int category, PlayState* play);
    float InBottomOfInning(int trigger, int category, PlayState* play);
    float InTopOfInning(int trigger, int category, PlayState* play);
    float WidgetRatingLessImportant(int trigger, int category, PlayState* play);
    float WidgetRatingMoreImportant(int trigger, int category, PlayState* play);
    float FirstPitchOfGame(int trigger, int category, PlayState* play);
    float SeventyFivePercent(int trigger, int category, PlayState* play);
    float TwentyFivePercent(int trigger, int category, PlayState* play);
    float PlayGenericBallPbp(int trigger, int category, PlayState* play);
    float ThreeTimesPerGame(int trigger, int category, PlayState* play);
    float SmokingJacketActive(int trigger, int category, PlayState* play);
    float SmokingJacketInactive(int trigger, int category, PlayState* play);
    float BatterPlayedLastSeason(int trigger, int category, PlayState* play);
    float PitcherPlayedLastSeason(int trigger, int category, PlayState* play);
    float LastPitchCloseToUpperEdge(int trigger, int category, PlayState* play);
    float LastPitchCloseToLowerEdge(int trigger, int category, PlayState* play);
    float LastPitchCloseToInsideCorner(int trigger, int category, PlayState* play);
    float LastPitchCloseToOutsideCorner(int trigger, int category, PlayState* play);
    float PoorBatterOncePerPitcherPerGame(int trigger, int category, PlayState* play);
    float WalkWillSetupForcePlay(int trigger, int category, PlayState* play);
    float FocusOnBatter(int trigger, int category, PlayState* play);
    float FocusOnPitcher(int trigger, int category, PlayState* play);
    float StartingPitcher(int trigger, int category, PlayState* play);
    float MoreThanOneInningInGame(int trigger, int category, PlayState* play);
    float NotHeartOfTheLineup(int trigger, int category, PlayState* play);
    float LessThanTwoOuts(int trigger, int category, PlayState* play);
    float AtLeastThreeStrikeoutsInGame(int trigger, int category, PlayState* play);
    float PlayWorldSeriesPenultimateInning(int trigger, int category, PlayState* play);
    float PlayCount(int trigger, int category, PlayState* play);
    float PlayPitcherHasNoStuff(int trigger, int category, PlayState* play);
    float BatterFootspeed(int trigger, int category, PlayState* play);
    float PlayPitcherHasHisStuff(int trigger, int category, PlayState* play);
    float RegularSeason(int trigger, int category, PlayState* play);

    // What each kind of comment that stands for more than one event says, in the order of their functions.
    void SayOutfielderArmPowerCenter(SpeechRequest* request, PlayState* play);
    void SayOutfielderArmPowerLeft(SpeechRequest* request, PlayState* play);
    void SayOutfielderArmPowerRight(SpeechRequest* request, PlayState* play);
    void SayBuntPreCc1(SpeechRequest* request, PlayState* play);
    void SayBuntPreCc2(SpeechRequest* request, PlayState* play);
    void SayHitBehindRunnerCcDefence(SpeechRequest* request, PlayState* play);
    void SayHitBehindRunnerCcOffence(SpeechRequest* request, PlayState* play);
    void SayStealPreCcBaseStealing(SpeechRequest* request, PlayState* play);
    void SayStealPreCcOffence(SpeechRequest* request, PlayState* play);
    void SaySacflyPreCc(SpeechRequest* request, PlayState* play);
    void SayHitByPtch(SpeechRequest* request, PlayState* play);
    void SayBuntWithPutout(SpeechRequest* request, PlayState* play);
    void SayBuntForHitBunterPutoutCc(SpeechRequest* request, PlayState* play);
    void SayBuntRunnerOut(SpeechRequest* request, PlayState* play);
    void SayBatterCurrentSeasonStat(SpeechRequest* request, PlayState* play);
    void SayBatterPreviousSeasonStat(SpeechRequest* request, PlayState* play);
    void SayWildPitch(SpeechRequest* request, PlayState* play);
    void SayGeneralRunScoredCc(SpeechRequest* request, PlayState* play);
    void SayGeneralCatchForOutCc(SpeechRequest* request, PlayState* play);
    void SayGeneralForcedOrTaggedOutCc(SpeechRequest* request, PlayState* play);
    void SayHomePlateCollisionCc(SpeechRequest* request, PlayState* play);
    void SayGeneralSacrificeFlyCc(SpeechRequest* request, PlayState* play);
    void SayGeneralStealingCc(SpeechRequest* request, PlayState* play);
    void SayGeneralStrikeoutCc(SpeechRequest* request, PlayState* play);
    void SayPitcherThreeHundredStrikeoutsInSeason(SpeechRequest* request, PlayState* play);
    void SayNoHitterPossible(SpeechRequest* request, PlayState* play);
    void SayMisexecutedSwingIntent(SpeechRequest* request, PlayState* play);
    void SayGeneralHitAndOutcomeCc(SpeechRequest* request, PlayState* play);
    void SayGeneralDoubleplayCc(SpeechRequest* request, PlayState* play);
    void SayGeneralHitByPitchCc(SpeechRequest* request, PlayState* play);
    void SayInfldrErrCatch(SpeechRequest* request, PlayState* play);
    void SayBatterPrevStolenBases(SpeechRequest* request, PlayState* play);
    void SayBatterPrevAvgHrRbi(SpeechRequest* request, PlayState* play);
    void SayPitchIntroLevel1(SpeechRequest* request, PlayState* play);
    void SayPitchIntroLtt(SpeechRequest* request, PlayState* play);
    void SayBatterFootspeed(SpeechRequest* request, PlayState* play);
    void SayGeneralFieldingHitBallCc(SpeechRequest* request, PlayState* play);
    void SayGeneralBuntingCc(SpeechRequest* request, PlayState* play);
    void SayGeneralPickedOffCc(SpeechRequest* request, PlayState* play);
    void SayAllPostPlayCc(SpeechRequest* request, PlayState* play);
    void SayStrikeoutFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayStrikeoutFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayAllRunnerAdvancingCc(SpeechRequest* request, PlayState* play);
    void SayGeneralWalkCc(SpeechRequest* request, PlayState* play);
    void SayStrikeFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayStrikeFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayStrikeLttFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayStrikeLttFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayStrikeoutCcFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayStrikeoutCcFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayBallFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayBallFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayBallLttFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayBallLttFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayBallCcFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayBallCcFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayStrikeCcFocusOnBatter(SpeechRequest* request, PlayState* play);
    void SayStrikeCcFocusOnPitcher(SpeechRequest* request, PlayState* play);
    void SayStrikeoutMissedBunt(SpeechRequest* request, PlayState* play);
    void SayGeneralSafeInReplayCc(SpeechRequest* request, PlayState* play);
    void SayGeneralCutoffPlayNoOutCc(SpeechRequest* request, PlayState* play);
    void SayGeneralRbiCc(SpeechRequest* request, PlayState* play);
    void SayGeneralRunScoredInReplayCc(SpeechRequest* request, PlayState* play);
    void SayPitcherRatedPitch(SpeechRequest* request, PlayState* play);
    void SayPitcherBestPitch(SpeechRequest* request, PlayState* play);
    void SayPitcherPitchList(SpeechRequest* request, PlayState* play);
    void SayPhaseOnePitcherComment(SpeechRequest* request, PlayState* play);
    void SayPitcherEra(SpeechRequest* request, PlayState* play);
    void SayCount(SpeechRequest* request, PlayState* play);
    void SayCountLtt(SpeechRequest* request, PlayState* play);
    void SayBatterCurrent2b(SpeechRequest* request, PlayState* play);
    void SayBatterCurrent3b(SpeechRequest* request, PlayState* play);
    void SayBatterCurrentHits(SpeechRequest* request, PlayState* play);
    void SayBatterCurrentRunsScored(SpeechRequest* request, PlayState* play);
    void SayBatterCurrentStolenBases(SpeechRequest* request, PlayState* play);
    void SayBatterCurrentAvgHrRbi(SpeechRequest* request, PlayState* play);
    void SayReplayedRunner(PlayState* play, TimelineEvent event);

    bool IsCloseGame(PlayState* play);
    float Invert(float score);
    void ResetHistories();
    SpeechCandidate RateEvent(SpeechEvent event, int trigger, PlayState* play);
    float CheckConstraint(int trigger, int category, int constraint, PlayState* play);

    Commentator* mpCommentary;
    cSpeechTable<SpeechTrigger, unsigned char> mTriggers;
    cSpeechTable<SpeechCategory, unsigned char> mCategories;
    cSpeechTable<SpeechConstraint, unsigned char> mConstraints;
    cSpeechTable<SpeechTrackerKind, unsigned char> mTrackerKinds;
    cSpeechTable<VirtualSpeechEvent, unsigned char> mVirtualEvents;
    cSpeechTable<SpeechEvent, unsigned short> mEvents;
    cSpeechPivot<SpeechTrigger, unsigned char, SpeechEvent, unsigned short> mEventsAtTriggers;
    cSpeechPivot<SpeechEvent, unsigned short, SpeechCategory, unsigned char> mCategoriesOfEvents;
    cSpeechPivot<SpeechCategory, unsigned char, SpeechConstraint, unsigned char> mConstraintsOnCategories;
    cSpeechPivot<SpeechCategory, unsigned char, SpeechTrackerKind, unsigned char> mTrackersOfCategories;
    cSpeechPivot<VirtualSpeechEvent, unsigned char, SpeechCategory, unsigned char> mCategoriesOfVirtualEvents;
    cSpeechPivot<SpeechTrigger, unsigned char, VirtualSpeechEvent, unsigned char> mVirtualEventsAtTriggers;
    cSpeechTracker** mpTrackers; // One for each value of mTrackersOfCategories.
    cSpeechCandidateList* mpCandidates;
    cSpeechRequestRing* mpRequests;
    int mIgnoreNext; // The next line that is said was not chosen here.
    // The last line that was said.
    int mLastIsVirtual;
    int mLastEvent;
    int mLastVirtualEvent;
};

#endif
