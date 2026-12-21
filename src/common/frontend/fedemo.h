// fedemo.h: cFEDemo, which plays the game by itself when nobody touches it: the demonstration
// behind the title screen, and the games the "soak" test plays one after another. The path and
// every name here are ours (evidence.tsv).
#ifndef FEDEMO_H
#define FEDEMO_H

#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/gamesettings.h"

const TextureSetProfile* FindTextureSetProfile(int sourceKey, int variantKey);

// One of a team's uniforms, by the numbers the uniform files have.
struct cUniformChoice {
    cUniformChoice() : mTeam(0), mUniform(0) {}

    int mTeam;    // 0x0 the place in the team list
    int mUniform; // 0x4
};

class cFEDemo {
public:
    // How the teams and the stadium of a demonstration are picked.
    enum eChoice {
        DEMO_CHOICE_USER,   // the user's own team, most of the time
        DEMO_CHOICE_RANDOM, // any
        DEMO_CHOICE_NEXT    // one after another
    };

    cFEDemo();

    // The user did something: counts the time without input from this frame on.
    void ResetIdleTime();
    // A game starts: counts its time from this frame on.
    void Start();
    // Whether nobody has touched the controls for half a minute.
    bool IsIdle();
    // Whether the demonstration has gone on for long enough.
    bool IsTimeUp();
    // Prepares the next demonstration when it is time for one. True when the front end has to act:
    // to start that game or to end this one.
    bool Update();
    // Puts a game that has just begun where the demonstration should start. In progress.
    void SetUpGame(cScene* scene);
    void SetIsSetUp(int isSetUp);

private:
    // How long a demonstration goes on, in minutes.
    static int GetMinutes();

    void PrepareGame();
    void PrepareMiniGame();
    // The mini games one user plays alone, and the ones two teams play against each other.
    void PrepareSoloGame(int gameMode);
    void PrepareShowdown(int gameMode);

    cUniformChoice PickUniform(int team);
    int PickRandomStadium();
    int PickUserStadium();
    int PickAnyStadium();
    int PickNextStadium();
    int PickStadium();
    unsigned int PickRandomTeam(int side);
    unsigned int PickUserTeam(int side);
    unsigned int PickAnyTeam(int side);
    unsigned int PickNextTeam(int side);
    unsigned int PickTeam(int side);
    // The settings' own number or a random one, for what the teams' line-ups are made with.
    int GetUnk02C(cGameSettings* settings);
    int PickRandomUnk02C(cGameSettings* settings);
    int PickUnk02C(cGameSettings* settings);
    int PickTimeOfDay();

    // Puts a player of the team at bat on a base, as the scene's player with this number.
    void PutRunnerOn(int base, int slot);
    // Has two pitchers of a team warm up.
    void WarmUpBullpen(int side);

    int mIdleStart; // 0x00 the frame of the last input, or -1 when nobody waits for one
    int mGameStart; // 0x04 the frame the demonstration began, or -1 when there is none
    int mDisabled;  // 0x08 no demonstration starts by itself
    int mChoice;    // 0x0C an eChoice
    int mIsSetUp;   // 0x10 SetUpGame has been done for this game
};

#endif
