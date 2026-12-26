// festate.h: the front end's flow, which is data: a tuning record for each state (a screen) and
// one for each transition out of it (festatetransition.h). The class names and the records' member
// names are EA's (the type ids and the names each record registers); the path and the other names
// are ours (evidence.tsv).
#ifndef FESTATE_H
#define FESTATE_H

#include "common/parsable.h"
#include "gamelib/tunables.h"

struct cFEExit;
class cFEScreenName;
class cFEState;
class cFEStateTransition;

// The transitions out of a state, as name hashes, in the order they are tried.
class cFETransitionList : public cParsable {
public:
    cFETransitionList() : mCount(0), mTransitions(0) {}
    virtual void Parse(const char* text, int size);
    virtual ~cFETransitionList();

    int GetCount() const { return mCount; }
    cFEStateTransition* Get(int index);
    void Copy(const cFETransitionList& other);

private:
    int mCount;                 // 0x4
    unsigned int* mTransitions; // 0x8
};

// Where a control leads: the state, and which transition was taken.
struct cFENextState {
    cFENextState() : mState(0), mTransition(0) {}

    cFEState* mState; // 0x0 0 when no transition can be taken
    int mTransition;  // 0x4
};

// One state of the front end.
class cFEState : public cTunables {
public:
    cFEState();
    virtual ~cFEState();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x8CA866F4; }
    virtual cTunables* Create();
    virtual void CopyOwnedDataTo(cTunables* destination);
    // Keeps the record's name, and files a game state under its part of the game.
    virtual void OnLoaded(unsigned int nameHash);

    static const char* ClassName() { return "cFEState"; }

    cFEStateTransition* GetTransition(int index);
    // Takes the first transition that control can take and says where it leads.
    cFENextState TakeTransition(const cFEScreenName& control, const cFEExit& exit);

    unsigned int GetFile() const { return mFileName; }
    unsigned int GetNameHash() const { return mName; }
    bool IsGameState() const { return mIsGameState; }
    int GetGameState() const { return mGameState; }
    const char* GetLayoutName() const { return mLayoutName; }

private:
    cFETransitionList mTransitions; // 0x4
    bool mIsGameState;              // 0x10 stands for one of the game's parts (eFEGameState)
    int mGameState;                 // 0x14
    unsigned int mFileName;         // 0x18 name hash of the screen file it shows
    unsigned int mName;             // 0x1C the record's own name hash
    char mLayoutName[40];           // 0x20
};

// Registers the two record types, so that the front end's flow can be loaded.
extern "C" void RegisterFrontEndStates();

#endif
