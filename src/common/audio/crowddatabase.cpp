// Reads the crowd database, the text tables of AUDIO/CROWDDB/AUDIOCSV.BIG that say how the crowd reacts
// to each kind of play. The file's name is ours.
#include "common/audio/crowd.h"

#include "common/assetmanager/assetmanager.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"

#include <stdlib.h>
#include <string.h>

// One value of a table's line: the text up to the separator, or a number in a range.
extern "C" void ReadDelimitedToken(const char** cursor, const char** text, unsigned int* remaining,
                                   char separator);
extern "C" int ReadDelimitedIntInRange(const char** cursor, unsigned int* remaining, int* value, int min,
                                       int max, char separator);
extern "C" int ReadDelimitedUnsignedInRange(const char** cursor, unsigned int* remaining,
                                            unsigned int* value, unsigned int min, unsigned int max,
                                            char separator);

// The words of the tables, in the order of the numbers they stand for.
const char* gCrowdYesName = "yes";
const char* gCrowdNoName = "no";
const char* gCrowdSituationNames[NUM_CROWD_SITUATIONS] = {
    "earlyclose",
    "lateclose",
    "homebiglead",
    "awaybiglead",
};
const char* gCrowdSideNames[NUM_CROWD_SIDES] = {
    "home",
    "away",
};
const char* gCrowdCombineNames[NUM_CROWD_COMBINES] = {
    "and",
    "or",
    "none",
};
const char* gCrowdGameStateNames[NUM_CROWD_GAME_STATES] = {
    "homebad",
    "homeverybad",
    "homegood",
    "homeverygood",
    "awaybad",
    "awayverybad",
    "awaygood",
    "awayverygood",
    "gameover",
    "none",
};
const char* gCrowdDepthNames[NUM_CROWD_DEPTHS] = {
    "infield",
    "shallow",
    "deep",
};
const char* gCrowdAreaNames[NUM_CROWD_AREAS] = {
    "infield",
    "shallow_bleacher",
    "shallow_outfield",
    "deep_bleacher",
    "deep_outfield",
};
const char* gCrowdHitTypeNames[NUM_CROWD_HIT_TYPES] = {
    "groundball",
    "linedrive",
    "flyball",
    "popfly",
    "bunt",
};
const char* gCrowdStrengthNames[NUM_CROWD_STRENGTHS] = {
    "low",
    "med",
    "high",
};
const char* gCrowdKindNames[NUM_CROWD_KINDS] = {
    "ohboo",
    "ohcheer",
    "ohapplause",
    "oh",
    "boo",
    "cheerapls",
    "cheershortapls",
    "cheer",
    "applause",
    "angry",
    "anticipation",
    "none",
};
const char* gCrowdScoringPlayNames[NUM_CROWD_SCORING_PLAYS] = {
    "hit",
    "homerun",
    "walk",
    "error",
    "hitbypitch",
};
const char* gCrowdRunCountNames[NUM_CROWD_RUN_COUNTS] = {
    "none",
    "one",
    "multi",
};
const char* gCrowdBaseNames[NUM_CROWD_BASES] = {
    "single",
    "double",
    "triple",
};
const char* gHeckleNames[NUM_HECKLES] = {
    "UMP_BAD_CALL_GENERIC",
    "PITCH_UMP_BAD_CALL",
    "HOME_PITCHER_BALL_NEG",
    "HOME_BATTER_BALL_POS",
    "HOME_BATTER_WALK",
    "ROAD_BATTER_WALK",
    "HOME_BATTER_BEAN",
    "ROAD_BATTER_BEAN",
    "HOME_BATTER_NEARLY_BEAN",
    "ROAD_BATTER_NEARLY_BEAN",
    "HOME_HOMERUN",
    "ROAD_PLAYER_INJURED",
    "INTENTIONAL_BALL_GENERIC",
    "HOME_BATTER_INTENTIONAL_BALL",
    "HOME_BATTER_INTENTIONAL_WALK",
    "ROAD_BATTER_INTENTIONAL_WALK",
    "HOME_BATTER_LOOKING_STRIKE",
    "HOME_BATTER_SWINGING_STRIKE",
    "ROAD_BATTER_SWINGING_STRIKE",
    "HOME_BATTER_LOOKING_STRIKEOUT",
    "ROAD_BATTER_LOOKING_STRIKEOUT",
    "ROAD_BATTER_SWINGING_STRIKEOUT",
    "ROAD_BATTER_STRIKEOUT",
    "HOME_SUBBED_STARTER",
    "ROAD_SUBBED_STARTER",
    "HOME_SUBBED_STARTER_NEG",
    "HOME_SUBBED_RELIEF",
    "ROAD_SUBBED_RELIEF",
    "HOME_ATTEMPT_STEAL",
    "ROAD_ATTEMPT_STEAL",
    "HOME_RUN_SCORED",
    "ROAD_RUN_SCORED",
    "HOME_SPECTACULAR_CATCH",
    "HOME_SPECTACULAR_THROW",
    "HOME_TEAM_JEERING",
    "HOME_REACHED_BASE_GENERAL",
    "HOME_REACHED_BASE_SPECIFIC",
    "ROAD_TEAM_GENERAL_OUT",
    "ROAD_PLAYER_GENERAL_OUT",
    "POOR_FIELDING",
    "POOR_HITTER",
    "POOR_PITCHER",
    "POOR_RUNNER",
    "THROW_ERROR",
    "FIELDING_ERROR",
    "END_OF_GAME_NEG_GENERIC",
    "END_OF_GAME_POS_GENERIC",
    "HOME_PLAYER_UMP_ARGUE",
    "ROAD_PLAYER_UMP_ARGUE",
    "WILD_PITCH_ROAD",
    "WILD_PITCH_HOME",
    "ROAD_BATTER_LOOKING_STRIKE",
    "ROAD_HOME_RUN",
    "HOME_PLAYER_INJURED",
    "ROAD_BATTER_INTENTIONAL_BALL",
    "MOUND_VISIT_HOME_NEG",
    "MOUND_VISIT_HOME_POS",
    "MOUND_VISIT_HOME_NEUTRAL",
    "MOUND_VISIT_ROAD_NEG",
    "MOUND_VISIT_ROAD_POS",
    "MOUND_VISIT_ROAD_NEUTRAL",
    "CHECK_SWING_HOME_POS",
    "CHECK_SWING_HOME_NEG",
    "CHECK_SWING_ROAD_POS",
    "CHECK_SWING_ROAD_NEG",
    "EJECTION_HOME",
    "EJETCION_ROAD",
    "WARNING_HOME",
    "WARNING_ROAD",
    "PICKOFF_ATTEMPT_HOME_BATTING",
    "PICKOFF_ATTEMPT_ROAD_BATTING",
    "DOUBLE_PLAY_HOME_BATTING",
    "DOUBLE_PLAY_ROAD_BATTING",
    0,
};
const char* gGeneralHeckleNames[NUM_GENERAL_HECKLES] = {
    "HOME_BATTER_GENERAL",
    "HOME_BATTER_SPECIFIC",
    "HOME_PITCHER_GENERAL",
    "HOME_PICTHER_SPECIFIC",
    "ROAD_PLAYER_TAUNTING_SPECIFIC",
};
const char* gChantNames[NUM_CHANTS] = {
    "HOME_TEAM_INTENSITY_1",
    "HOME_TEAM_INTENSITY_2",
    "HOME_PLAYER_TYPE_1_INTENSITY_1",
    "HOME_PLAYER_TYPE_1_INTENSITY_2",
    "HOME_PLAYER_TYPE_2_INTENSITY_1",
    "HOME_PLAYER_TYPE_2_INTENSITY_2",
    "HOME_PLAYER_MVP",
    "ROAD_TEAM_GOODBYE",
    "ROAD_PLAYER_OVERRATED",
    "HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_1",
    "HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_2",
    "HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_1",
    "HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_2",
    "HOME_TEAM_ATL_TOMAHAWK",
    "ROAD_PLAYER_NYM_LARRY_INTENSITY_1",
    "ROAD_PLAYER_NYM_LARRY_INTENSITY_2",
    "ROAD_TEAM_ANTI_LA_INTENSITY_1",
    "ROAD_TEAM_ANTI_LA_INTENSITY_2",
    "ROAD_TEAM_ANTI_ARI_INTENSITY_1",
    "ROAD_TEAM_ANTI_ARI_INTENSITY_2",
};

// The reader keeps nothing but the last word it read.
CrowdDatabaseReader::CrowdDatabaseReader()
{
}

// Nothing to let go of.
CrowdDatabaseReader::~CrowdDatabaseReader()
{
}

// Reads the next value of the line as text.
void CrowdDatabaseReader::ReadToken(const char** text, unsigned int* length)
{
    int copied = 0;
    CopyToken(*text, *length, mToken, sizeof(mToken), ',', &copied);
    if (copied < *length) {
        ShiftToGraphicText(mToken, copied, 0);
        *text = *text + copied + 1;
        *length -= copied + 1;
    } else {
        *length = 0;
    }
}

// Reads the next value of the line as a number. False if it is out of range.
bool CrowdDatabaseReader::ReadInt(const char** text, unsigned int* length, int* value, int min, int max,
                                  char separator)
{
    int copied = 0;
    CopyToken(*text, *length, mToken, sizeof(mToken), separator, &copied);
    bool valid = true;
    if (copied < *length) {
        ShiftToGraphicText(mToken, copied, 0);
        int number = atoi(mToken);
        if (number < min || number > max || number < 0) {
            valid = false;
        } else {
            *value = number;
        }
        *text = *text + copied + 1;
        *length -= copied + 1;
    } else {
        *length = 0;
    }
    return valid;
}

// Reads a yes or a no.
bool CrowdDatabaseReader::ReadYesNo(int* value, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    if (strstr(mToken, gCrowdYesName)) {
        *value = 1;
        found = true;
    } else if (strstr(mToken, gCrowdNoName)) {
        *value = 0;
        found = true;
    }
    return found;
}

// Reads the kind of a sound. The word holds its strength too.
int CrowdDatabaseReader::ReadKind(const char** text, unsigned int* length)
{
    int kind = CROWD_NO_EVENT;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_KINDS; ++i) {
        if (strstr(mToken, gCrowdKindNames[i])) {
            kind = i;
            break;
        }
    }
    return kind;
}

// Reads what to do with the second sound.
int CrowdDatabaseReader::ReadCombine(const char** text, unsigned int* length)
{
    int combine = CROWD_COMBINE_NONE;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_COMBINES; ++i) {
        if (strstr(mToken, gCrowdCombineNames[i])) {
            combine = i;
            break;
        }
    }
    return combine;
}

// Reads a whole reaction, the last values of a line.
bool CrowdDatabaseReader::ReadReaction(CrowdReaction* reaction, const char** text, unsigned int* length)
{
    int chance;
    int otherChance;
    bool valid = true;
    int kind = ReadKind(text, length);
    int strength = FindStrength();
    if (!ReadInt(text, length, &chance, 0, 100, ',')) {
        valid = false;
    } else {
        int combine = ReadCombine(text, length);
        int otherKind = ReadKind(text, length);
        int otherStrength = FindStrength();
        if (!ReadInt(text, length, &otherChance, 0, 100, '\r')) {
            valid = false;
        } else {
            reaction->Set(kind, strength, chance, combine, otherKind, otherStrength, otherChance);
        }
    }
    return valid;
}

// Finds a strength in the word that was read last.
int CrowdDatabaseReader::FindStrength()
{
    int strength = CROWD_LOW;
    for (int i = 0; i < NUM_CROWD_STRENGTHS; ++i) {
        if (strstr(mToken, gCrowdStrengthNames[i])) {
            strength = i;
            break;
        }
    }
    return strength;
}

// Reads the side at bat.
bool CrowdDatabaseReader::ReadSide(int* side, const char** text, unsigned int* length)
{
    bool found = false;
    *side = 0;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_SIDES; ++i) {
        if (strstr(mToken, gCrowdSideNames[i])) {
            *side = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads how the game stands.
bool CrowdDatabaseReader::ReadSituation(int* situation, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_SITUATIONS; ++i) {
        if (strstr(mToken, gCrowdSituationNames[i])) {
            *situation = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads how far a fair ball goes.
bool CrowdDatabaseReader::ReadDepth(int* depth, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_DEPTHS; ++i) {
        if (strstr(mToken, gCrowdDepthNames[i])) {
            *depth = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads where a foul ball goes.
bool CrowdDatabaseReader::ReadArea(int* area, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_AREAS; ++i) {
        if (strstr(mToken, gCrowdAreaNames[i])) {
            *area = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads how the ball flies.
bool CrowdDatabaseReader::ReadHitType(int* hitType, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_HIT_TYPES; ++i) {
        if (strstr(mToken, gCrowdHitTypeNames[i])) {
            *hitType = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads what brought a run home.
bool CrowdDatabaseReader::ReadScoringPlay(int* play, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_SCORING_PLAYS; ++i) {
        if (strstr(mToken, gCrowdScoringPlayNames[i])) {
            *play = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads how the side at bat did in the half inning that an out ends.
bool CrowdDatabaseReader::ReadGameState(int* gameState, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_GAME_STATES; ++i) {
        if (strstr(mToken, gCrowdGameStateNames[i])) {
            *gameState = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads whether no runs score, one, or more.
bool CrowdDatabaseReader::ReadRunCount(int* runs, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_RUN_COUNTS; ++i) {
        if (strstr(mToken, gCrowdRunCountNames[i])) {
            *runs = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads the kind of a hit, by the base that the batter reaches.
bool CrowdDatabaseReader::ReadBase(int* base, const char** text, unsigned int* length)
{
    bool found = false;
    ReadToken(text, length);
    for (int i = 0; i < NUM_CROWD_BASES; ++i) {
        if (strstr(mToken, gCrowdBaseNames[i])) {
            *base = i;
            found = true;
            break;
        }
    }
    return found;
}

// Reads what the hecklers shout at when nothing special happens. The loop's end is that of the other
// hecklers, whose table is longer.
int CrowdDatabaseReader::ReadGeneralHeckle(const char** text, unsigned int* length, char)
{
    const char* token = 0;
    int heckle = -1;
    ReadDelimitedToken(text, &token, length, ',');
    if (token) {
        for (int i = 0; i < NUM_HECKLES; ++i) {
            if (strstr(token, gGeneralHeckleNames[i])) {
                heckle = i;
                break;
            }
        }
    }
    return heckle;
}

// Reads the event that the hecklers shout at.
int CrowdDatabaseReader::ReadHeckle(const char** text, unsigned int* length, char)
{
    const char* token = 0;
    int heckle = -1;
    ReadDelimitedToken(text, &token, length, ',');
    if (token) {
        for (int i = 0; i < NUM_HECKLES; ++i) {
            if (strstr(token, gHeckleNames[i])) {
                heckle = i;
                break;
            }
        }
    }
    return heckle;
}

// Reads the name of a chant.
int CrowdDatabaseReader::ReadChant(const char** text, unsigned int* length, char)
{
    const char* token = 0;
    int chant = -1;
    ReadDelimitedToken(text, &token, length, ',');
    if (token) {
        for (int i = 0; i < NUM_CHANTS; ++i) {
            if (strstr(token, gChantNames[i])) {
                chant = i;
                break;
            }
        }
    }
    return chant;
}

// Reads when the hecklers shout at something that happens in the game.
void CrowdDatabaseReader::LoadHeckles(CrowdHeckleTable& shouts, const char* path)
{
    const char* file = 0;
    const char* text = 0;
    unsigned int length = 0;
    int lead = 0;
    unsigned int number = 0;
    file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    bool more = true;
    text = file;
    if (length) {
        SkipTextLine(&text, &length);
        const char* start = text;
        unsigned int size = length;
        int i = 0;
        do {
            shouts.mShouts[i].mEvent = ReadHeckle(&text, &length, ',');
            ReadDelimitedIntInRange(&text, &length, &lead, -100, 100, ',');
            shouts.mShouts[i].mMinLead = lead;
            ReadDelimitedIntInRange(&text, &length, &lead, -100, 100, ',');
            shouts.mShouts[i].mMaxLead = lead;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 200, ',');
            shouts.mShouts[i].mMinIntensity = number;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 200, ',');
            shouts.mShouts[i].mMaxIntensity = number;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 100, '\r');
            shouts.mShouts[i].mChance = number;
            if (text + 1 >= start + size) {
                more = false;
            }
            ++i;
        } while (more);
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads when the hecklers shout with no special reason.
void CrowdDatabaseReader::LoadGeneralHeckles(CrowdGeneralHeckleTable& shouts, const char* path)
{
    const char* file = 0;
    const char* text = 0;
    unsigned int length = 0;
    int lead = 0;
    unsigned int number = 0;
    file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    bool more = true;
    text = file;
    if (length) {
        SkipTextLine(&text, &length);
        const char* start = text;
        unsigned int size = length;
        int i = 0;
        do {
            shouts.mShouts[i].mEvent = ReadGeneralHeckle(&text, &length, ',');
            ReadDelimitedIntInRange(&text, &length, &lead, -100, 100, ',');
            shouts.mShouts[i].mMinLead = lead;
            ReadDelimitedIntInRange(&text, &length, &lead, -100, 100, ',');
            shouts.mShouts[i].mMaxLead = lead;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 200, ',');
            shouts.mShouts[i].mMinIntensity = number;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 200, ',');
            shouts.mShouts[i].mMaxIntensity = number;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 100, '\r');
            shouts.mShouts[i].mChance = number;
            if (text + 1 >= start + size) {
                more = false;
            }
            ++i;
        } while (more);
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads when the crowd starts a chant.
void CrowdDatabaseReader::LoadChants(CrowdChantTable& shouts, const char* path)
{
    const char* file = 0;
    const char* text = 0;
    unsigned int length = 0;
    int lead = 0;
    unsigned int number = 0;
    file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    bool more = true;
    text = file;
    if (length) {
        SkipTextLine(&text, &length);
        const char* start = text;
        unsigned int size = length;
        int i = 0;
        do {
            shouts.mShouts[i].mEvent = ReadChant(&text, &length, ',');
            ReadDelimitedIntInRange(&text, &length, &lead, -100, 100, ',');
            shouts.mShouts[i].mMinLead = lead;
            ReadDelimitedIntInRange(&text, &length, &lead, -100, 100, ',');
            shouts.mShouts[i].mMaxLead = lead;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 200, ',');
            shouts.mShouts[i].mMinIntensity = number;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 200, ',');
            shouts.mShouts[i].mMaxIntensity = number;
            ReadDelimitedUnsignedInRange(&text, &length, &number, 0, 100, '\r');
            shouts.mShouts[i].mChance = number;
            if (text + 1 >= start + size) {
                more = false;
            }
            ++i;
        } while (more);
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a ball or a strike, by the count.
void CrowdDatabaseReader::LoadCountTable(CrowdCountTable& table, const char* path, int minBalls,
                                         int maxBalls, int minStrikes, int maxStrikes)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int balls;
            int strikes;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &balls, minBalls, maxBalls, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &strikes, minStrikes, maxStrikes, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][balls][strikes][situation], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a walk or a new batter, by the runners on base.
void CrowdDatabaseReader::LoadRunnersTable(CrowdRunnersTable& table, const char* path)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int runners;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &runners, 0, 3, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][runners][situation], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a strikeout, by the outs.
void CrowdDatabaseReader::LoadStrikeoutTable(CrowdStrikeoutTable& table, const char* path, int minOuts,
                                             int maxOuts)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int outs;
            int gameState;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &outs, minOuts, maxOuts, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadGameState(&gameState, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][outs][gameState][situation], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a fly ball that is caught, by the outs.
void CrowdDatabaseReader::LoadCatchOutTable(CrowdCatchOutTable& table, const char* path, int minOuts,
                                            int maxOuts)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int outs;
            int flag;
            int gameState;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &outs, minOuts, maxOuts, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&flag, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadGameState(&gameState, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][outs][flag][gameState][situation], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a fair ball that comes down, by how far it went.
void CrowdDatabaseReader::LoadLandFairTable(CrowdLandFairTable& table, const char* path)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int depth;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadDepth(&depth, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][depth][situation], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a foul ball that comes down, by the way it flew and where it went.
void CrowdDatabaseReader::LoadLandFoulTable(CrowdLandFoulTable& table, const char* path)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int hitType;
            int area;
            int obvious;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadHitType(&hitType, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadArea(&area, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&obvious, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][hitType][area][obvious], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a fair ball as it is hit.
void CrowdDatabaseReader::LoadHitContactTable(CrowdHitContactTable& table, const char* path)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int hitType;
            int depth;
            int catchable;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadHitType(&hitType, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadDepth(&depth, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&catchable, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][hitType][depth][catchable][situation], &text,
                              &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a foul ball as it is hit.
void CrowdDatabaseReader::LoadFoulContactTable(CrowdFoulContactTable& table, const char* path)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int hitType;
            int area;
            int obvious;
            int catchable;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadHitType(&hitType, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadArea(&area, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&obvious, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&catchable, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][hitType][area][obvious][catchable][situation], &text,
                              &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a run, by the play that brought it home.
void CrowdDatabaseReader::LoadRunScoredTable(CrowdRunScoredTable& table, const char* path)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    int tied = 0;
    int lastPlay = 0;
    int hasOuts = 0;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int play;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadScoringPlay(&play, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&tied, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&lastPlay, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&hasOuts, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][play][tied][lastPlay][hasOuts][situation], &text,
                              &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a runner who is out, by the outs.
void CrowdDatabaseReader::LoadForceOutTable(CrowdForceOutTable& table, const char* path, int minOuts,
                                            int maxOuts)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    int flag = 0;
    int runScored = 0;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int outs;
            int gameState;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &outs, minOuts, maxOuts, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&flag, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadGameState(&gameState, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&runScored, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][outs][flag][gameState][runScored][situation], &text,
                              &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a hit once the batter has reached a base.
void CrowdDatabaseReader::LoadHitResultTable(CrowdHitResultTable& table, const char* path,
                                             int minRunners, int maxRunners)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    int flag = 0;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int base;
            int runners;
            int runs;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadBase(&base, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &runners, minRunners, maxRunners, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&flag, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadRunCount(&runs, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][base][runners][flag][runs][situation], &text,
                              &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a home run, by the runs it brings.
void CrowdDatabaseReader::LoadHomeRunTable(CrowdRunnersTable& table, const char* path, int minRuns,
                                           int maxRuns)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int runs;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadInt(&text, &length, &runs, minRuns, maxRuns, ',')) {
                SkipTextLine(&text, &length);
                continue;
            }
            --runs;
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][runs][situation], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}

// Reads the reactions to a steal or a pitch at the batter: a yes or a no tells its two cases apart.
void CrowdDatabaseReader::LoadFlagTable(CrowdFlagTable& table, const char* path)
{
    unsigned int length = 0;
    const char* file = (const char*)LoadResource(path, 0x500, 11, (int*)&length);
    const char* text = file;
    const char* end = file + length;
    int flag = 0;
    if (length) {
        SkipTextLine(&text, &length);
        while (text != end && length > 1) {
            int side;
            int situation;
            if (!ReadSide(&side, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadYesNo(&flag, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadSituation(&situation, &text, &length)) {
                SkipTextLine(&text, &length);
                continue;
            }
            if (!ReadReaction(&table.mReactions[side][flag][situation], &text, &length)) {
                SkipTextLine(&text, &length);
            }
        }
    }
    ReleaseResourceArchiveBuffer((void*)file, 11);
}
