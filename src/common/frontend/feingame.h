// feingame.h: what the screens that are shown over a game share. They read the game and the
// players and write what they find into the texts of a layout. The names are ours (evidence.tsv).
#ifndef FEINGAME_H
#define FEINGAME_H

#include "common/ai/general/gameevent.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/frontend/feelement.h"

class cFEScreenAnim;
class cFEShape;
class cFEShapeList;
class cFEText;
class cFETextList;
class cGameSettings;

// The player goes from the pause menu back to the game. A scene's node raises it.
class cReturnFromPauseMenuEvent : public cGameEvent {
public:
    cReturnFromPauseMenuEvent() : cGameEvent(FE_EVENT_RETURN_FROM_PAUSE_MENU) {}
    virtual ~cReturnFromPauseMenuEvent() {}
};

// The game goes on after that, with both lineups in order.
class cReturningToInGameEvent : public cGameEvent {
public:
    cReturningToInGameEvent() : cGameEvent(FE_EVENT_RETURNING_TO_INGAME) {}
    virtual ~cReturningToInGameEvent() {}
};

// Tells the game that a pause menu has come up.
class cGamePausedEvent : public cGameEvent {
public:
    cGamePausedEvent() : cGameEvent(FE_EVENT_GAME_PAUSED) {}
    virtual ~cGamePausedEvent() {}
};

// The controllers (unk_802D73E8.cpp): the shaking, which buttons count, and how far a stick moves
// before it does.
void EnableControllerRumble();
void QueueControllerControlMask(int mask);
void UseRadialControllerDeadZone();
void UsePerAxisControllerDeadZone();
unsigned int ReadPadBackendWord();
// Stops the shaking.
extern "C" void fn_802D7ADC();

// The box with the inning, the count, the outs and the score.
void ShowGameSituation(cFEGroup* group);
// The same for a box whose parts the caller has found. The logos may be missing.
void ShowGameStatus(cFEGroup* inning, cFEShapeList* half, cFEGroup* count, cFEGroup* outsGroup,
                    cFEGroup* score, cFETextList* away, cFETextList* home, cFEShapeList* awayLogo,
                    cFEShapeList* homeLogo);
// All the hits a club has, player by player.
inline int GetTeamHits(cInGameTeam* team) {
    int hits = 0;
    for (unsigned char index = 0; index < team->mRosterCount; ++index)
        hits += (int)team->GetBattingSplitAverage(BATTING_HITS, index, ALL_STAT_SPLITS,
                                                  STATS_THIS_GAME);
    return hits;
}

// All its errors.
inline int GetTeamErrors(cInGameTeam* team) {
    int errors = 0;
    for (unsigned char index = 0; index < team->mRosterCount; ++index)
        errors += team->GetFieldingStat(FIELDING_ERRORS, index, STATS_THIS_GAME);
    return errors;
}

// The runs, hits and errors of both teams.
void ShowLineScore(cFEGridGroup* grid);
// The logo of the team the menu was opened for, and the wind.
void ShowBallpark(cFEGroup* group);
// Who is on base, on a picture of the diamond.
void ShowRunners(cFEGroup* group);
// The wind: an arrow and the speed.
void ShowWind(cFEGroup* group);
// The next three batters, and the pitcher and the batter of now.
void ShowMatchup(cFEGroup* group);
// The name of a pitch, in the color of that pitch.
void ShowPitchName(int pitch, cFEText* text);
// The faces, the teams and the scores of the two players of a showdown.
void ShowShowdownPlayers(cFEGroup* group, int sceneType, int gameOver);
void ShowShowdownPlayer(cTPScene* scene, cFEGroup* group, int gameOver);

// The two ways to write an average: with three digits as in ".300", and with two as in "3.50".
void FormatAverage(char* text, float average);
void FormatEarnedRunAverage(char* text, float average);

// Each writes one fact about a player into the text of the group with that name.
void ShowNumber(int number, cFEGroup* group, const char* name);
void ShowPlayerName(cPlayer* player, cFEGroup* group, const char* name, bool shortName);
void ShowPosition(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name);
void ShowJerseyNumber(cPlayer* player, cFEGroup* group, const char* name);
void ShowHomeRuns(cPlayer* player, cFEGroup* group, const char* name);
// The average against pitchers of one hand, or against all of them.
void ShowBattingAverage(cPlayer* player, cTPScene* scene, cFEGroup* group, const char* name,
                        int allPitchers);
void ShowRunsBattedIn(cPlayer* player, cFEGroup* group, const char* name);
void ShowHits(cPlayer* player, cFEGroup* group, const char* name);
void ShowOnBaseAverage(cPlayer* player, cFEGroup* group, const char* name);
void ShowSpeed(cPlayer* player, cFEGroup* group, const char* name);
void ShowGamesPitched(cPlayer* player, cFEGroup* group, const char* name);
void ShowInningsPitched(cPlayer* player, cFEGroup* group, const char* name);
void ShowHitsAllowed(cPlayer* player, cFEGroup* group, const char* name);
void ShowStrikeouts(cPlayer* player, cFEGroup* group, const char* name);
void ShowEarnedRunAverage(cPlayer* player, cFEGroup* group, const char* name);
void ShowWins(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name);
void ShowLosses(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name);
void ShowSaves(cPlayer* player, cInGameTeam* team, cFEGroup* group, const char* name);
void ShowThrowingHand(cPlayer* player, cFEGroup* group, const char* name);
void ShowWalks(cPlayer* player, cFEGroup* group, const char* name);
void ShowText(const char* text, cFEGroup* group, const char* name);

// The scene in one of the game loop's three slots.
cTPScene* GetSceneAt(unsigned int slot);

// What is being played, an eSceneType.
eSceneType GetSceneType();

// The key of a side's team. In a showdown each player has a game of their own.
int GetTeamKey(int side);
// The controller of a side, -1 for none.
int GetController(int side);
void SetController(int side, int controller);

// The same for the players of a showdown, 0 and 1.
cGameSettings* GetShowdownSettings(int player);
int GetShowdownController(eSceneType sceneType, int player);
void SetShowdownController(eSceneType sceneType, int player, int controller);
int GetShowdownDifficulty(eSceneType sceneType, int player);
void SetShowdownDifficulty(eSceneType sceneType, int player, int difficulty);

// The title of a minigame.
void ShowModeName(cFEText* text);

// The bars and numbers of the minigames.
void ShowMeter(int value, cFEText* valueText, int limit, cFEText* limitText, int height, int y,
               cFEShape* bar);
void ShowTwoDigits(int number, cFEShapeList* ones, cFEScreenAnim* oneDigit, cFEShapeList* tens,
                   cFEScreenAnim* twoDigits);
// The sound of a meter that fills or empties. up and down keep the two sounds, -1 for none.
void PlayMeterSound(int from, int to, int limit, int frames, int* up, int* down);
void StopMeterSound(int moving, int* up, int* down);
// Moves a number towards 0. Returns what is left to total.
int CountDown(int* number, int total, int step);

bool AreRunnersOn();
// 1 when the batter at the plate stands on the left-handed side.
int IsBatterLeftHanded();

// The pitchers a team gives the win, the loss and the save.
int FindSavingPitcher(cInGameTeam* team, int* playerID);
int FindWinningPitcher(cInGameTeam* team, int* playerID);
int FindLosingPitcher(cInGameTeam* team, int* playerID);

// A player's statistics: those of the season, or of this game in a mode that has no season.
int GetBattingTotal(int stat, cPlayer* player);
int GetBattingSplitTotal(int stat, cPlayer* player, int split);
float GetBattingRate(int stat, cPlayer* player, int split);
int GetPitchingTotal(int stat, cPlayer* player);
float GetPitchingRate(int stat, cPlayer* player);
int GetPitchingSplitTotal(int stat, cPlayer* player);
float GetPitchingSplitRate(int stat, cPlayer* player);

// How many pitchers, or others, could still come into the game.
int CountPitchersLeft(cTPScene* scene, int side);
int CountHittersLeft(cTPScene* scene, int side);
// One of the two pitchers in the bullpen.
cPlayer* GetBullpenPitcher(int place);

// Whether the manager of a side can make a change now.
bool HasHittersLeft(cTPScene* scene, int side);
bool CanReplacePitcher(cTPScene* scene, int side);
bool CanPinchHit(cTPScene* scene, int side);
bool CanPinchRun(cTPScene* scene, int side);
bool CanDoubleSwitch(cTPScene* scene, int side);

#endif
