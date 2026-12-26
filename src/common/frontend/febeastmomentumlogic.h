// febeastmomentumlogic.h: how much a game of the season means to the fans, and the swing a club has.
// The class name and the names of the registered values are EA's; the name of the file is ours
// (evidence.tsv).
#ifndef FEBEASTMOMENTUMLOGIC_H
#define FEBEASTMOMENTUMLOGIC_H

#include "common/spline.h"
#include "gamelib/tunables.h"

class cStandings;

// How the fans see the opponent in a game.
enum eOpponentKind {
    OPPONENT_RIVAL,
    OPPONENT_SAME_DIVISION,
    OPPONENT_DIVISION_RIVAL,
    OPPONENT_OTHER
};

// The points that make a game important, and the parts of the momentum, filed under "ml".
class cFEBEASTMomentumLogic : public cTunables {
public:
    cFEBEASTMomentumLogic();
    virtual ~cFEBEASTMomentumLogic() {}
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x6D896082; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);

    static const char* ClassName() { return "cFEBEASTMomentumLogic"; }

    // The values of the game's tuning file.
    static cFEBEASTMomentumLogic* Get();

    // The swing of a club for the meters of the menus, from 0 to 1: by its winning percentage and
    // the games it has won or lost in a row.
    float GetMomentum(unsigned int team);
    // How much a game means to a club's fans, from MinImpact to MaxImpact.
    int GetGameImpact(int game, int level, int isPlayoffs, int isSpringTraining, unsigned int team,
                      int numGames, cStandings* standings, int opponentKind);

private:
    enum { NUM_TIERS = 6 };

    int MinImpact;              // 0x04
    int MaxImpact;              // 0x08
    int PlayoffImpact;          // 0x0C
    int HomeGameImpact;         // 0x10
    int DivisionGameImpact;     // 0x14
    int RivalGameImpact;        // 0x18
    int FacingElimination;      // 0x1C
    int EliminatedFromPlayoffs; // 0x20
    int ClinchingGame;          // 0x24
    int PlayoffClinched;        // 0x28
    // By how many games the club is behind the first of its division.
    int ZeroToThreeGB;        // 0x2C
    int ZeroToThreeGB2;       // 0x30 GB2: an opponent of another division, in its own
    int FourToSevenGB;        // 0x34
    int FourToSevenGB2;       // 0x38
    int EightToTwelveGB;      // 0x3C
    int ThirteenToNineteenGB; // 0x40
    int TwentyToTwentyFiveGB; // 0x44
    // The same for an opponent of the same division.
    int ZeroToFiveGB;      // 0x48
    int SixToTenGB;        // 0x4C
    int ElevenToFifteenGB; // 0x50
    int EightToTenGB;      // 0x54 goes with the two of GB2

    float MinMomentum;                      // 0x58
    float MaxMomentum;                      // 0x5C
    float InitialMomentum;                  // 0x60
    float WinTierPCTEffect[NUM_TIERS];      // 0x64
    float LoseTierPCTEffect[NUM_TIERS];     // 0x7C
    float WinPlayPCTEffectOnMomentum;       // 0x94
    float WinIntervenePCTEffectOnMomentum;  // 0x98
    float WinSimPCTEffectOnMomentum;        // 0x9C
    float LosePlayPCTEffectOnMomentum;      // 0xA0
    float LoseIntervenePCTEffectOnMomentum; // 0xA4
    float LoseSimPCTEffectOnMomentum;       // 0xA8
    bool UseCurve;                          // 0xAC
    cSpline WinEffectSpline;                // 0xB0
    cSpline LoseEffectSpline;               // 0xBC
    // What the constructor sets. Nothing that is known reads them.
    int mUnkC8;      // 0xC8 1
    int mUnkCC;      // 0xCC 0
    float mMomentum; // 0xD0 InitialMomentum
};

#endif
