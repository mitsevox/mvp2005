// fetransitionconditions.h: what must hold for a front end state to take a transition: the button
// that was used, the state the flow came from, the round of the season. Each condition is a member
// of cFEStateTransition, read from one text field of the transition's record. The path and the
// class names are ours; the names the conditions are registered under, and every choice they
// accept, are EA's (evidence.tsv).
#ifndef FETRANSITIONCONDITIONS_H
#define FETRANSITIONCONDITIONS_H

#include "common/frontend/fescreen.h"
#include "common/parsable.h"
#include "gamelib/tunables.h"

// One condition of a transition. Its text may start with a "1," or "0," that switches it on or
// off, and a condition that is off always holds.
class cFECondition : public cParsable {
public:
    cFECondition() {}
    virtual ~cFECondition() {}

    // False while the condition is left at its "not used" value.
    virtual bool IsSet() const = 0;
    // Whether the transition can be taken for control.
    virtual bool Check(const cFEScreenName& control) = 0;
    // Adds the condition to its transition's record.
    virtual void Register(cTunables* record) = 0;
    // Reads the leading switch and moves text past it. Empty text is off.
    virtual bool ParseEnabled(const char*& text, int size);
};

// Leaves the transition out of the game's versions for the listed machines.
class cFEExcludeSKUList : public cFECondition {
public:
    cFEExcludeSKUList() : mSKUs(0) {}
    virtual ~cFEExcludeSKUList() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual bool Check(const cFEScreenName& control);
    virtual void Register(cTunables* record);

private:
    unsigned char mSKUs; // 0x4 a bit for each machine
};

// The control (a button or menu item) that takes the transition.
class cFEControlName : public cFECondition {
public:
    cFEControlName() {}
    virtual ~cFEControlName() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual bool Check(const cFEScreenName& control);
    virtual void Register(cTunables* record);

private:
    cFEScreenName mName; // 0x4
};

// The screen file the flow must go back to: the transition is taken when that file was last left
// from the state the transition leads to.
class cFEPreviousFlow : public cFECondition {
public:
    cFEPreviousFlow() : mFile(0) {}
    virtual ~cFEPreviousFlow() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual bool Check(const cFEScreenName& control);
    virtual void Register(cTunables* record);
    // The check itself, which needs the state the transition leads to.
    virtual bool Check(const cFEScreenName& control, unsigned int target);

private:
    unsigned int mFile; // 0x4 name hash (HashString)
};

// The round of the playoffs that must be on, or the regular season.
class cFERoundIs : public cFECondition {
public:
    cFERoundIs() : mRound(-999) {}
    virtual ~cFERoundIs() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual bool Check(const cFEScreenName& control);
    virtual void Register(cTunables* record);

private:
    int mRound; // 0x4 -999 for any
};

// The round that must not be on.
class cFERoundIsNot : public cFECondition {
public:
    cFERoundIsNot() : mRound(-999) {}
    virtual ~cFERoundIsNot() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual bool Check(const cFEScreenName& control);
    virtual void Register(cTunables* record);

private:
    int mRound; // 0x4 -999 for none
};

// A set of yes-or-no questions about the season and the build, all of which must hold.
class cFECheckList : public cFECondition {
public:
    cFECheckList() : mChecks(0) {}
    virtual ~cFECheckList() {}

    virtual void Parse(const char* text, int size);
    virtual bool IsSet() const;
    virtual bool Check(const cFEScreenName& control);
    virtual void Register(cTunables* record);

private:
    int mChecks; // 0x4 a bit for each chosen check
};

#endif
