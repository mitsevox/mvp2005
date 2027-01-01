// speechparms.h: the functions that turn what the game knows into the parameters of the spoken lines.
// Each returns a mask, or one bit, that the line's recordings are chosen by, unless its comment in
// speechparms.cpp says otherwise. The file's name is ours.
#ifndef SPEECHPARMS_H
#define SPEECHPARMS_H

#include "realcore/realmath.h"
#include "common/audio/commentary.h"

class cPlayer;
class cTPScene;
class PlayState;
struct EventSpec;
struct SPCHType_SampleRequestData;
class cBackend;

// The double plays that have lines of their own, by the numbers of the fielders who turn them. The names are
// ours.
enum
{
    DOUBLE_PLAY_3_6_1,
    DOUBLE_PLAY_3_6_3,
    DOUBLE_PLAY_4_6_3,
    DOUBLE_PLAY_5_4_3,
    DOUBLE_PLAY_6_3,
    DOUBLE_PLAY_6_4_3,
    DOUBLE_PLAY_UNK6,
    DOUBLE_PLAY_STRIKEOUT,
    DOUBLE_PLAY_ENDS_INNING
};

int RoundToInt(float value);
int RoundAverage(float average);
int GetNameNumber(int id);
int CountToBit(int balls, int strikes);
int CountToMask(int balls, int strikes);
int WinsInRowToMask(int wins);
int HomeRunsToMask(int homeRuns);
int HomeRunMilestoneToMask(int homeRuns);
int StolenBasesToMask(int bases);
int HitBattersToMask(int hitBatters);
int HitBatterMilestoneToMask(int hitBatters);
int RbisToMask(int rbis, int kind);
int RbiMilestoneToMask(int rbis);
int AtBatsToMask(float atBats);
int HitsToMask(float hits);
int BatterStrikeoutsToMask(int strikeouts);
int PitcherStrikeoutsToMask(unsigned int strikeouts);
int StrikeoutMilestoneToMask(int strikeouts);
int RunsScoredToMask(int runs);
int HomeRunDistanceToMask(int feet);
int SeveralHomeRunsToMask(unsigned int value);
int HitKindToMask(int kind);
int HitSideToMask(int side, int hand);
int HitStrengthToMask(int strength);
int HandToMask(int hand);
int SwingTimingToMask(int value);
int PitchTypeToMask(int pitch);
int GoodPitchCountToMask(int pitches);
int PitchCountToMask(int pitches);
int BuntToMask(const PlayState* play);
int PositioningToMask(const SpeechDetails::Defense* defense, bool skipDoublePlay);
bool IsTeamAhead(int team, const PlayState* play);
bool IsScoreTied(const PlayState* play);
bool IsMajorLeagueGame(const cBackend* game);
int CaseToMask(int value);
int PitchLocationToMask(float x, float y, int hand);
int RunnersToMask(cPlayer* first, cPlayer* second, cPlayer* third);
int PositionToMask(int position);
int PitchZoneToMask(int zone, bool taken, bool unknown);
int OutsToMask(int outs);
int TimeOfDayToMask(int timeOfDay);
int MatchupToMask(const cBackend* game);
int SeriesGameToMask(int, int, int, const cBackend* game);
int ThrowSpeedToMask(int speed);
int FoulAreaToMask(int area, int depth, int unknown);
int CompareToMask(int a, int b);
int PositionToBit(int position);
int TeamSideToMask(int side);
int BoolToMask(int value);
int SeveralSinglesToMask(unsigned int value);
int SeveralDoublesToMask(unsigned int value);
int SeveralErrorsToMask(int value);
int BaseToBit(int base);
int GameProgressToMask(unsigned int inningLimit, unsigned int inning);
int InningStateToMask(const PlayState* play);
int InningStateToMask(int inningLimit, unsigned int inning, int half, int outs);
int ThrowMissToMask(int isOverhead, int event, int runners, cPlayer* thrower, cPlayer* receiver);
int HitCountToMask(unsigned int hits);
int InningHitsToMask(unsigned int count);
int InningToBit(int inning);
int BatterStrengthsToMask(float a, float b, int unknown);
int IsNewParameterValue(EventSpec* event, int parameter, unsigned int value, unsigned int dataId);
void ClearBatterParameterValues();
void ClearFirstParameterValues();
void CommitSaidValues();
void ResetParameterValues();
int IsNewParameter5Value(int value);
int IsNewParameter4Value(int value);
int IsNewParameter6Value(int value);
void SaveParameterValue(EventSpec* event, int parameter, unsigned int value, unsigned int dataId);
int ExpireParameterValues(EventSpec* event);
int RequestSample(SPCHType_SampleRequestData* request);
int MultiplePlayToMask(int outs, int runnersGoing, int unknown2, int unknown3, int unknown4, int hitKind);
int HitDirectionToMask(int depth, int area, int side, int unknown1, int unknown2, const cTPScene* scene);
int UnreachableHitToMask(int canReach, int hit);
int RunsToMask(unsigned int runs);
int TrailingRunsToMask(unsigned int count);
int WalksToMask(unsigned int walks);
int SeveralRunsAllowedToMask(unsigned int value);
int RunsAllowedToMask(unsigned int runs);
int DoublePlayToBit(int kind);
int SinglesToMask(int singles);
int SeveralHitsToMask(unsigned int value);
int PlayerRatingToMask(float rating);
int CloseCallToMask(int value);
int PitchSpeedToMask(int, int speed);
int PlayerHandToMask(cPlayer* player);
int PitcherRunAverageToMask(cPlayer* player);
int LineupSpotToBit(int spot);
int DoubleSwitchSpotToBit(int spot);
int SpeedToMask(float speed);
int BatterSpeedToMask(float rating);
int BatsToMask(int value);
int BatContactToMask(int isBroken, float quality);
void SaveInfielderAngles(cTPScene* scene);
int InningsLeftToMask(unsigned int inning, unsigned int inningLimit);
int HasRecordedNameToMask(int recorded);
int HasThrowToMask(int value);
int MoundVisitToMask(int effect);
int WarmupPitchersToMask(int count, cPlayer* first, cPlayer* second);
int CycleToMask(int needsDouble, int needsTriple, int needsHomeRun, int needsSingle);
int FatigueToMask(float stamina, float warmth);
int BattingMilestoneToMask(int record);
int PitchingMilestoneToMask(int record);
int MilestoneMarginToMask(int margin);
int MilestoneFlagToMask(int value);
int BattingMilestoneSpanToMask(int record, int remaining);
int PitchingMilestoneSpanToMask(int record);
int CloudCoverToMask(int ballpark, int timeOfDay);
int WalkedInRunsToMask(int runs);
void InningsToRecording(int* value);
void NumberFromNineToRecording(int* value);
void StrikeoutsToRecording(int* value);
int PositionGroupToMask(int position);
int PowerToMask(float rating);
int ContactToMask(float rating);
int PowerAgainstPitcherToMask(float rating);
int ContactAgainstPitcherToMask(float rating);
int AgainstLeftToMask(float rating);
int AgainstRightToMask(float rating);
int ContactHitterToMask(float rating);
int BuntingToMask(float rating);
int StarterStaminaToMask(float stamina);
int RelieverStaminaToMask(float stamina);
int OpponentAverageToMask(float average);
int WalksPerNineToMask(int walks);
int StrikeoutsPerNineToMask(int strikeouts);
int LeadToMask(int lead);
int GameLeadToMask(int lead);
int TotalRunsToMask(int runs);
int TemperatureToMask(float temperature);
int MowPatternToMask(int pattern);
int BasesTakenToMask(int a, int b, int c);
int CalledOutsToMask(int value);
int GameTensionToMask(const cTPScene* scene);
int ThrowBaseToMask(int value);
int SeasonStatToMask(int stat);
int ScoreSituationToMask(const PlayState* play);
int DoublePlaysToMask(int doublePlays);
int PitchRatingToMask(int rating);
int BaseAreaToMask(const COORD3& point);
int EntryPositionToMask(cPlayer* player, unsigned int inningLimit, unsigned int inning);
int InfieldGapToMask(int depth, int catchDepth, int area, int hitType, int hitKind, const cTPScene* scene,
                     const COORD3* point1, const COORD3* point2, const COORD3* point3);

#endif
