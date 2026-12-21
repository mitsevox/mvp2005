// festatemachine.h: remembers where the front end is in its flow of states: the state each part of
// the game starts from, the states a game returns to, and the states passed through so that "back"
// works. The path and every name here are ours (evidence.tsv).
#ifndef FESTATEMACHINE_H
#define FESTATEMACHINE_H

class cFEState;

// The parts of the game that have a state of their own (cFEState's "gamestate" choices).
enum eFEGameState {
    FE_GAMESTATE_TITLE,
    FE_GAMESTATE_FRONTEND_START,
    FE_GAMESTATE_FRONTEND,
    FE_GAMESTATE_INGAME,
    FE_GAMESTATE_QUIT,
    FE_GAMESTATE_RESTART,
    FE_GAMESTATE_APT,
    FE_NUM_GAMESTATES
};

// How the last game ended.
enum eFEGameEnd {
    FE_GAMEEND_PLAYED,
    FE_GAMEEND_QUIT,
    FE_GAMEEND_POINTS
};

class cFEStateMachine {
public:
    cFEStateMachine();
    virtual ~cFEStateMachine();

    static void Create();
    static void Destroy();
    static cFEStateMachine* Get();

    // The state a part of the game leads to: its first transition's target, or the target of the
    // transition that control takes.
    cFEState* GetStateAfter(int gameState, const char* control);
    // Files a state under its part of the game, by name hash. 0 takes it out.
    static void SetGameState(int gameState, unsigned int state);

    // Names the states to go to when the next game has been played, quit or won on points.
    void SetReturnStates(unsigned int played, unsigned int quit, unsigned int points);
    // The return state for how the game ended. The history drops back to it.
    cFEState* GetReturnState(int gameEnd);
    cFEState* GetPlayedState();
    cFEState* GetQuitState();
    cFEState* GetPointsState();

    void ClearHistory();
    // Going to state from from: if state's screen is already in the history, everything from it on
    // is dropped, otherwise from is added.
    void UpdateHistory(cFEState* state, cFEState* from);
    // Whether the flow last left the screen file from the state with this name, so that going back
    // to the file means going back to that state.
    bool CameFrom(unsigned int file, unsigned int state);

private:
    unsigned int mPlayed; // 0x0 name hashes of the return states
    unsigned int mQuit;   // 0x4
    unsigned int mPoints; // 0x8
};

#endif
