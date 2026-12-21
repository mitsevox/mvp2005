// festatemachine.cpp: where the front end is in its flow of states.
#include "common/frontend/festatemachine.h"

#include "common/frontend/festate.h"
#include "gamelib/gamelib.h"

static cFEStateMachine* sStateMachine = 0;

// The state each part of the game starts from, by name hash: the ones the override tables were
// loaded with, and the game's own.
static unsigned int sOverrideStates[FE_NUM_GAMESTATES] = { 0 };
static unsigned int sDefaultStates[FE_NUM_GAMESTATES] = { 0 };

// The states passed through, newest last: the screen file each shows and its name.
static unsigned int sHistoryFiles[12] = { 0 };
static unsigned int sHistoryStates[12] = { 0 };
static int sHistoryTop = -1;

cFEStateMachine::cFEStateMachine() : mPlayed(0), mQuit(0) {}

cFEStateMachine::~cFEStateMachine() {}

void cFEStateMachine::Create()
{
    sStateMachine = new (0) cFEStateMachine;
}

void cFEStateMachine::Destroy()
{
    delete sStateMachine;
    sStateMachine = 0;
}

cFEStateMachine* cFEStateMachine::Get()
{
    return sStateMachine;
}

// Quiet: a part of the game starts without the menu's sound.
cFEState* cFEStateMachine::GetStateAfter(int gameState, const char* control)
{
    unsigned int stateName;
    if (cTunablesList::Get()->GetFallback())
        stateName = sOverrideStates[gameState];
    else
        stateName = sDefaultStates[gameState];
    cFEState* state = (cFEState*)cTunablesList::Get()->Find(0x8CA866F4, stateName, 0);
    if (state) {
        if (!control) {
            cFEStateTransition* transition = state->GetTransition(0);
            if (transition)
                return transition->GetTarget();
        } else {
            cFEScreenName name;
            cFEExit exit;
            name = control;
            return state->TakeTransition(name, exit).mState;
        }
    }
    return 0;
}

void cFEStateMachine::SetGameState(int gameState, unsigned int state)
{
    if (gameState < FE_NUM_GAMESTATES) {
        if (cTunablesList::Get()->GetFallback())
            sOverrideStates[gameState] = state;
        else
            sDefaultStates[gameState] = state;
    }
}

void cFEStateMachine::SetReturnStates(unsigned int played, unsigned int quit, unsigned int points)
{
    mPlayed = played;
    mQuit = quit;
    mPoints = points;
}

cFEState* cFEStateMachine::GetReturnState(int gameEnd)
{
    cFEState* state;
    if (gameEnd == FE_GAMEEND_PLAYED)
        state = GetPlayedState();
    else if (gameEnd == FE_GAMEEND_POINTS)
        state = GetPointsState();
    else
        state = GetQuitState();
    UpdateHistory(state, 0);
    return state;
}

cFEState* cFEStateMachine::GetPlayedState()
{
    return (cFEState*)cTunablesList::Get()->Find(cFEState::ClassName(), mPlayed);
}

cFEState* cFEStateMachine::GetQuitState()
{
    return (cFEState*)cTunablesList::Get()->Find(cFEState::ClassName(), mQuit);
}

cFEState* cFEStateMachine::GetPointsState()
{
    return (cFEState*)cTunablesList::Get()->Find(cFEState::ClassName(), mPoints);
}

void cFEStateMachine::ClearHistory()
{
    for (int entry = 0; entry < 12; ++entry) {
        sHistoryStates[entry] = 0;
        sHistoryFiles[entry] = 0;
    }
    sHistoryTop = -1;
}

void cFEStateMachine::UpdateHistory(cFEState* state, cFEState* from)
{
    unsigned int file = state->GetFile();
    unsigned int fromFile = 0;
    if (from)
        fromFile = from->GetFile();
    bool found = false;
    for (int entry = sHistoryTop; entry >= 0; --entry) {
        if (sHistoryFiles[entry] == file) {
            for (int dropped = sHistoryTop; dropped > entry - 1; --dropped) {
                sHistoryStates[dropped] = 0;
                sHistoryFiles[dropped] = 0;
            }
            sHistoryTop = entry - 1;
            found = true;
            break;
        }
    }
    if (!found && from) {
        ++sHistoryTop;
        sHistoryFiles[sHistoryTop] = fromFile;
        sHistoryStates[sHistoryTop] = from->GetNameHash();
    }
}

// Looks for the newest entry of the screen file. Another state in it means the flow came another
// way.
bool cFEStateMachine::CameFrom(unsigned int file, unsigned int state)
{
    for (int entry = sHistoryTop; entry >= 0; --entry) {
        if (sHistoryFiles[entry] == file) {
            if (sHistoryStates[entry] == state)
                return true;
            break;
        }
    }
    return false;
}
