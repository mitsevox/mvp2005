// febeastmomentumlogic.cpp: how much a game means to the fans, and the swing a club has. See
// febeastmomentumlogic.h.
#include "common/frontend/febeastmomentumlogic.h"

#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/standings.h"

#include <stdio.h>

// The name of the values in the tuning file.
static const unsigned int gMomentumTuningName = HashString("MomentImpactVariables", 0);

// Everything else gets its value from the tuning file.
cFEBEASTMomentumLogic::cFEBEASTMomentumLogic()
    : cTunables(0x6D896082)
{
    mUnkC8 = 1;
    mUnkCC = 0;
    mMomentum = InitialMomentum;
}

// The names are EA's. The groups of the momentum are inside a group that is never closed: the last
// call closes the first group again.
void cFEBEASTMomentumLogic::Register()
{
    int i;
    char name[100];
    SetTag("ml");
    BeginGroup("GameImpactVariables");
    AddInt("MinImpact", &MinImpact, 0, "1");
    AddInt("MaxImpact", &MaxImpact, 0, "10");
    AddInt("PlayoffImpact", &PlayoffImpact, 0, "10");
    AddInt("HomeGameImpact", &HomeGameImpact, 0, "1");
    AddInt("DivisionGameImpact", &DivisionGameImpact, 0, "1");
    AddInt("RivalGameImpact", &RivalGameImpact, 0, "2");
    AddInt("FacingElimination", &FacingElimination, 0, "10");
    AddInt("EliminatedFromPlayoffs", &EliminatedFromPlayoffs, 0, "6");
    AddInt("ClinchingGame", &ClinchingGame, 0, "10");
    AddInt("PlayoffClinched", &PlayoffClinched, 0, "2");
    BeginGroup("UserLeadingDivision");
    AddInt("ZeroToThreeGB", &ZeroToThreeGB, 0, "5");
    AddInt("FourToSevenGB", &FourToSevenGB, 0, "4");
    AddInt("EightToTwelveGB", &EightToTwelveGB, 0, "3");
    AddInt("ThirteenToNineteenGB", &ThirteenToNineteenGB, 0, "2");
    AddInt("TwentyToTwentyFiveGB", &TwentyToTwentyFiveGB, 0, "1");
    EndGroup("UserLeadingDivision");
    BeginGroup("OpponentLeadingUserDivision");
    AddInt("ZeroToFiveGB", &ZeroToFiveGB, 0, "3");
    AddInt("SixToTenGB", &SixToTenGB, 0, "2");
    AddInt("ElevenToFifteenGB", &ElevenToFifteenGB, 0, "1");
    EndGroup("OpponentLeadingUserDivision");
    BeginGroup("OpponentLeadingNonUserDivision");
    AddInt("ZeroToThreeGB2", &ZeroToThreeGB2, 0, "3");
    AddInt("FourToSevenGB2", &FourToSevenGB2, 0, "2");
    AddInt("EightToTenGB", &EightToTenGB, 0, "1");
    EndGroup("OpponentLeadingNonUserDivision");
    EndGroup("GameImpactVariables");
    BeginGroup("GameMomentumVariables");
    AddFloat("MinMomentum", &MinMomentum, 0, "-1");
    AddFloat("MaxMomentum", &MaxMomentum, 0, "1");
    AddFloat("InitialMomentum", &InitialMomentum, 0, "0");
    AddFloat("WinPlayPCTEffectOnMomentum", &WinPlayPCTEffectOnMomentum, "0.0,50.0", "3.0");
    AddFloat("WinIntervenePCTEffectOnMomentum", &WinIntervenePCTEffectOnMomentum, "0.0,50.0", "2.0");
    AddFloat("WinSimPCTEffectOnMomentum", &WinSimPCTEffectOnMomentum, "0.0,50.0", "1.0");
    AddFloat("LosePlayPCTEffectOnMomentum", &LosePlayPCTEffectOnMomentum, "0.0,50.0", "1.0");
    AddFloat("LoseIntervenePCTEffectOnMomentum", &LoseIntervenePCTEffectOnMomentum, "0.0,50.0", "2.0");
    AddFloat("LoseSimPCTEffectOnMomentum", &LoseSimPCTEffectOnMomentum, "0.0,50.0", "3.0");
    BeginGroup("CurveEffect");
    AddBool("UseCurve", &UseCurve, 0, "0");
    BeginGroup("WinCurveEffect");
    AddParsable("splinedata", "WinEffectSpline", &WinEffectSpline, "CurrentMomentum,-1,1,Percent,0,1");
    EndGroup("WinCurveEffect");
    BeginGroup("LoseCurveEffect");
    AddParsable("splinedata", "LoseEffectSpline", &LoseEffectSpline, "CurrentMomentum,-1,1,Percent,0,1");
    EndGroup("LoseCurveEffect");
    EndGroup("CurveEffect");
    BeginGroup("TierEffect");
    for (i = 0; i < NUM_TIERS; i++) {
        sprintf(name, "WinTier%dPCTEffect", i + 1);
        AddFloat(name, &WinTierPCTEffect[i], "0.0,200.0", "100.0");
    }
    for (i = 0; i < NUM_TIERS; i++) {
        sprintf(name, "LoseTier%dPCTEffect", i + 1);
        AddFloat(name, &LoseTierPCTEffect[i], "0.0,200.0", "100.0");
    }
    EndGroup("TierEffect");
    EndGroup("GameImpactVariables");
}

// Nothing has to be done with the values once they are read.
void cFEBEASTMomentumLogic::Slot8(unsigned int nameHash)
{
}

// The one set of values, by its name.
cFEBEASTMomentumLogic* cFEBEASTMomentumLogic::Get()
{
    return (cFEBEASTMomentumLogic*)cTunablesList::Get()->Find(0x6D896082, gMomentumTuningName, 0);
}

// Another record of the same kind.
cTunables* cFEBEASTMomentumLogic::Create()
{
    return new (gMainHeap) cFEBEASTMomentumLogic;
}

// A club that has played no game gets the momentum everybody starts with. A record above one half
// adds 0.05, any other takes it away, and each game won or lost in a row counts 0.02. What comes out
// close to an end of the meter is moved away from it, to 0.3 or 0.8.
float cFEBEASTMomentumLogic::GetMomentum(unsigned int team)
{
    float momentum = InitialMomentum - MinMomentum;
    momentum /= MaxMomentum - MinMomentum;
    if ((int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, team, 1) > 0) {
        if (lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, team, 1) > 0.5f)
            momentum += 0.05f;
        else
            momentum -= 0.05f;
        momentum += lbl_8061930C->GetStreak(team) * 0.02f;
        if (momentum < 0.1f)
            momentum = 0.3f;
        else if (momentum > 0.9f)
            momentum = 0.8f;
    }
    return momentum;
}

// Spring training counts the least, and the playoffs have a number of their own. In the season a game
// counts for more at home, against a rival or a club of the same division, and the closer the two
// clubs are to the first of their divisions; that part grows with the games played. A club that can
// clinch the division with the game, or that is out if it loses, gets a number of its own. For one
// that is already in or out the game counts for less.
int cFEBEASTMomentumLogic::GetGameImpact(int game, int level, int isPlayoffs, int isSpringTraining,
                                         unsigned int team, int numGames, cStandings* standings,
                                         int opponentKind)
{
    int impact = MinImpact;
    if (!isSpringTraining) {
        if (isPlayoffs) {
            impact = PlayoffImpact;
        } else {
            int opponentSide = TEAM_AWAY;
            float games = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_GAMES, team, 1);
            float played = games / numGames;
            int division = lbl_8061930C->ReadLookupIntByKey(TEAM_DIVISION, team);
            int race = standings->GetStatus(division, team);
            if (race == RACE_FACING_ELIMINATION)
                return FacingElimination;
            else if (race == RACE_ELIMINATED)
                impact -= EliminatedFromPlayoffs;
            else if (race == RACE_CLINCHED)
                impact -= PlayoffClinched;
            else if (race == RACE_CLINCHING_GAME)
                return ClinchingGame;
            if (lbl_8061930C->GetGameTeam(game, TEAM_HOME, level) == team)
                impact += HomeGameImpact;
            else
                opponentSide = TEAM_HOME;
            if (opponentKind == OPPONENT_RIVAL || opponentKind == OPPONENT_DIVISION_RIVAL)
                impact += RivalGameImpact;
            if (opponentKind == OPPONENT_SAME_DIVISION || opponentKind == OPPONENT_DIVISION_RIVAL)
                impact += DivisionGameImpact;

            int points = 0;
            float behind = standings->GetGamesBehind(division, team);
            if (behind >= 0.0f && behind < 4.0f)
                points = ZeroToThreeGB;
            else if (behind >= 4.0f && behind < 8.0f)
                points = FourToSevenGB;
            else if (behind >= 8.0f && behind < 13.0f)
                points = EightToTwelveGB;
            else if (behind >= 13.0f && behind < 20.0f)
                points = ThirteenToNineteenGB;
            else if (behind >= 20.0f && behind < 26.0f)
                points = TwentyToTwentyFiveGB;
            impact += (int)(points * played + 0.5f);

            points = 0;
            unsigned int opponent = lbl_8061930C->GetGameTeam(game, opponentSide, level);
            int opponentDivision = lbl_8061930C->ReadLookupIntByKey(TEAM_DIVISION, opponent);
            if (lbl_8061930C->GetTeamLevel(team) == lbl_8061930C->GetTeamLevel(opponent)) {
                if (opponentDivision != DIVISION_SPECIAL)
                    behind = standings->GetGamesBehind(opponentDivision, opponent);
                else
                    behind = 0.0f;
            }
            if (opponentDivision == division) {
                if (behind >= 0.0f && behind < 6.0f)
                    points = ZeroToFiveGB;
                else if (behind >= 6.0f && behind < 11.0f)
                    points = SixToTenGB;
                else if (behind >= 11.0f && behind < 16.0f)
                    points = ElevenToFifteenGB;
            } else {
                if (behind >= 0.0f && behind < 4.0f)
                    points = ZeroToThreeGB2;
                else if (behind >= 4.0f && behind < 8.0f)
                    points = FourToSevenGB2;
                else if (behind >= 8.0f && behind < 11.0f)
                    points = EightToTenGB;
            }
            impact += (int)(points * played + 0.5f);
        }
    }
    if (impact > MaxImpact)
        impact = MaxImpact;
    else if (impact < MinImpact)
        impact = MinImpact;
    return impact;
}
