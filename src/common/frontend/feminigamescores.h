// feminigamescores.h: the points of the two minigames. The overlays over the game keep them, the
// pause menu and the summaries show them. The class and member names are ours (evidence.tsv).
#ifndef FEMINIGAMESCORES_H
#define FEMINIGAMESCORES_H

class cOverlayManager;
class cTPScene;

// What the batter of the batting minigame has scored. In progress: only what the screens read.
struct cBattingScores {
    enum { NUM_HIT_KINDS = 12 };

    int mPoints;                   // 0x0 of the round that is over
    int mBonus;                    // 0x4
    int mPointsAndBonus;           // 0x8
    int mRoundPoints;              // 0xC
    int mRound;                    // 0x10
    int mOldTotal;                 // 0x14 before the round
    int mTotal;                    // 0x18
    int mHitCounts[NUM_HIT_KINDS]; // 0x1C how many of each kind of hit the whole game had
};

// What the pitcher of the pitching minigame has scored. In progress: only what the screens read.
struct cPitchingScores {
    enum { NUM_PITCH_KINDS = 5, NUM_ROUND_PITCHES = 10 };

    char mPad0[0xAC];                    // 0x0 layout unknown
    int mPitchPoints[NUM_ROUND_PITCHES]; // 0xAC what each pitch of the round brought in
    int mPitchCount;                     // 0xD4 the pitches thrown in the round
    int mTimed;                          // 0xD8 1 when the round is played against the clock
    char mPadDC[0x34];                   // 0xDC layout unknown
    int mRoundPoints;                    // 0x110
    int mRound;                          // 0x114 from 0
    int mRoundCounts[NUM_PITCH_KINDS];   // 0x118 how many of each kind the round had
    int mGameCounts[NUM_PITCH_KINDS];    // 0x12C how many of each kind the whole game had
};

extern "C" {

// The overlays, when they are those of the batting or of the pitching minigame, otherwise 0.
cOverlayManager* fn_800AB578(cOverlayManager* overlays);
cOverlayManager* fn_800AB5C8(cOverlayManager* overlays);

// The points of the batter in a scene.
cBattingScores* fn_800ABF3C(cOverlayManager* overlays, cTPScene* scene);
// The object that runs the rounds of the batting minigame, and its next round.
void* fn_800AEDDC(cOverlayManager* overlays);
void fn_800B5364(void* rounds);
// The text id of a kind of hit.
int fn_800B53A4(cBattingScores* scores, int kind);

// The points of the pitcher, and the next round.
cPitchingScores* fn_800AEC80(cOverlayManager* overlays);
void fn_800B2390(cPitchingScores* scores);
// All points of the game, the best round, and the points that the round asks for.
int fn_800B1FCC(cPitchingScores* scores);
int fn_800B21C0(cPitchingScores* scores);
int fn_800B2204(cPitchingScores* scores);
// A number of points in a round against the clock, measured against those that the round asks for.
int fn_800B2048(cPitchingScores* scores);
// The text id of a kind of pitch.
int fn_800B3150(cPitchingScores* scores, int kind);
}

#endif
