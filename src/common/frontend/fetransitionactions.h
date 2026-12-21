// fetransitionactions.h: what a front end screen change does on the way: set the game mode, play a
// sound, tell the next screen how to open. Each action is a member of cFEStateTransition, read from
// one text field of the transition's record. The path and the class names are ours; the names the
// actions are registered under, and every choice they accept, are EA's (evidence.tsv).
#ifndef FETRANSITIONACTIONS_H
#define FETRANSITIONACTIONS_H

#include "common/parsable.h"
#include "gamelib/tunables.h"

// How the screen being left was left, for the actions that care.
struct cFEExit {
    cFEExit() : mQuiet(0) {}

    int mQuiet; // 0x0 nonzero when the change should make no sound
};

// One action of a transition. Its text may start with a "1," or "0," that switches it on or off.
class cFEAction : public cParsable {
public:
    cFEAction() {}
    virtual ~cFEAction() {}

    // False while the action is left at its "not used" value.
    virtual bool IsSet() const = 0;
    // Carries the action out.
    virtual void Perform(const cFEExit& exit) = 0;
    // Adds the action to its transition's record.
    virtual void Register(cTunables* record) = 0;
    // Reads the leading switch and moves text past it. Empty text is off.
    virtual bool ParseEnabled(const char*& text, int size);
};

// Starts a game mode: gives it to the database and to both teams' settings, and puts the front
// end's own settings back to their defaults.
class cFESetGameMode : public cFEAction {
public:
    cFESetGameMode() : mMode(-999) {}
    virtual ~cFESetGameMode() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);

protected:
    int mMode; // 0x4 one of the game modes, or -999 for none
};

// Changes the mode the front end shows without starting it.
class cFESetSubGameMode : public cFESetGameMode {
public:
    cFESetSubGameMode() {}
    virtual ~cFESetSubGameMode() {}

    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);
};

// Names the states the front end goes to after a game that was played, quit or won on points.
class cFESetReturnStates : public cFEAction {
public:
    cFESetReturnStates() : mPlayed(0), mQuit(0) {}
    virtual ~cFESetReturnStates() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);

private:
    unsigned int mQuit;   // 0x4 name hashes (HashString)
    unsigned int mPlayed; // 0x8
    unsigned int mPoints; // 0xC
};

// Plays a menu sound.
class cFEChangeSoundFX : public cFEAction {
public:
    cFEChangeSoundFX() : mSound(157) {}
    virtual ~cFEChangeSoundFX() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);

private:
    int mSound; // 0x4 157 for none
};

// Changes the movie playing behind the menus. No transition holds one.
class cFEChangeMovie : public cFEAction {
public:
    cFEChangeMovie() : mMovie(-3), mLoop(1) {}
    virtual ~cFEChangeMovie() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);

private:
    int mMovie; // 0x4 -3 keeps the current movie
    int mLoop;  // 0x8
};

// Advances the season a day or loads the default database.
class cFEActionList : public cFEAction {
public:
    cFEActionList() : mActions(0) {}
    virtual ~cFEActionList() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);

private:
    int mActions; // 0x4 a bit for each chosen action
};

// Sets how the next screen behaves: whether it can go back, change teams, save and so on.
class cFEStampFlags : public cFEAction {
public:
    cFEStampFlags() : mFlags(0) {}
    virtual ~cFEStampFlags() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);

private:
    int mFlags; // 0x4 a bit for each chosen flag
};

// Sets which version of a shared screen opens (the batting or the pitching statistics, say).
class cFESetStamp : public cFEAction {
public:
    cFESetStamp() : mStamp(0) {}
    virtual ~cFESetStamp() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual void Perform(const cFEExit& exit);
    virtual void Register(cTunables* record);

private:
    int mStamp; // 0x4 0 for none
};

#endif
