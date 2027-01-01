// tunables.h: the base of EA's tuning records, small objects whose members are registered by name
// so designers can edit them while the game runs (each class lists its members in Register). The
// code is EA library code (gamelib.h); declarations only. Names are ours
// (evidence.tsv). Layout: only the vtable pointer at 0x0 is known; derived members start at 0x4.
#ifndef TUNABLES_H
#define TUNABLES_H

#include "gamelib/gamelib.h"
#include "realcore/realmath.h"

class cParsable;
struct HANDLE_def;

// A tuning record. Each class passes its type id (HashString of its class name) to the
// constructor and returns it from GetTypeId; the constructor adds the record to the game's list.
class cTunables {
    friend class cCameraHandheldSettings;

public:
    enum { kMaxTypes = 165 };
    // One record of each class that has registered.
    static cTunables* sTypes[kMaxTypes];
    // While a type's members are registered: how many there are so far, and the type.
    static int sMemberCount;
    static unsigned int sMembersType;

    cTunables(unsigned int typeId);
    // The same with the class name, which it hashes for the type id.
    cTunables(const char* name);
    virtual ~cTunables();

    // Lists the class's members, with their ranges and defaults, through the Add calls below.
    virtual void Register() = 0;
    virtual const char* GetName() = 0;
    virtual unsigned int GetTypeId() = 0;
    // A new record of the same class, from cMemHeap::sMain.
    virtual cTunables* Create() = 0;

    // Called before a record of the type is looked for and its values are read.
    virtual void ResetValues() {}
    virtual void CopyOwnedDataTo(cTunables* destination) {}
    // Called once a record's values are read, with the hash of the record's name: overrides convert
    // the values to the game's units, limit them or pass them on.
    virtual void OnLoaded(unsigned int nameHash) {}
    virtual void OnValuesReplaced() {}
    // Whether the tuning menu lists the type.
    virtual int IsSelectable() { return 0; }

    // Register's calls. They are public because a member that is a class of its own adds itself to
    // the record it belongs to (cFEAction::Register).

    // The short tag the record's members are filed under ("bll", "blt"). Does nothing in this
    // build.
    void SetTag(const char* tag);
    // Members added between these two calls belong to the named group.
    void BeginGroup(const char* group);
    void EndGroup(const char* group);

    // Adds one member. range is "min,max,step" as text, def the default as text; either may be 0.
    void AddFloat(const char* name, float* value, const char* range, const char* def);
    void AddInt(const char* name, int* value, const char* range, const char* def);
    void AddByte(const char* name, char* value, const char* range, const char* def);
    void AddBool(const char* name, bool* value, const char* range, const char* def);
    // Adds a member that holds one of choices ("First,Second,..."), stored as its position.
    void AddEnum(const char* name, int* value, const char* choices);
    void AddEnum(const char* name, int* value, const char* choices, const char*);
    // Registers writable text with its length limit, or a companion string with no storage.
    void AddString(const char* name, char* value, int maxLength, const char*);
    // Registers display text without writable storage.
    void AddLabel(const char* name, const char* text);
    // Registers a reference hashed by name, with a comma-separated list of accepted tuning types.
    void AddHash(const char* name, unsigned int* value, const char* typeNames);
    void AddHash(const char* name, unsigned int* value);
    // Registers a normalized RGB triplet.
    void AddColor(const char* name, COORD3* color);
    // Registers three consecutive integers read from one space-separated value.
    void AddIntTriple(const char* name, int* values);
    // Adds a member that holds a choice's name hash, such as an animation event or bone name.
    void AddHashEnum(const char* name, unsigned int* value, const char* choices);
    // Adds a member that reads itself from text (cParsable). kind is the kind of text it reads
    // ("splinedata" for a curve, "a" for an animation list); format describes it, or is 0 (a
    // curve's two axes with their ranges: "Bias,0,1,Rating,0,1").
    void AddParsable(const char* kind, const char* name, cParsable* value, const char* format);

private:
    // Shared registration entry for the typed Add calls.
    void AddMember(int type, const char* kind, const char* name, void* value,
                   const char* options, const char* def, int length);
};

// Makes room for this many members before any record is made.
void ConfigureTuningMemberCapacity(int capacity);

// The game's list of tuning records, found by type id and name. In progress.
class cTunablesList {
public:
    cTunablesList();
    virtual ~cTunablesList();

    // The one list, created on first use.
    static cTunablesList* Get();
    static bool Exists();
    // Reads one named set of tuning records into the corresponding override table.
    int LoadPrimary(const char* name);
    int LoadSecondary(const char* name);
    void Shutdown();
    // Reads the records the game always has, and the front end's own.
    int LoadDefaultTables();
    int LoadFallback();
    // Lets go of every table read over the default one.
    void ClearOverrides();
    // Recreates the second override table with its configured capacity.
    void ResetSecondary();
    // Lets go of it.
    void ClearSecondary();

    cTunables* Find(unsigned int typeId, const char* name);
    cTunables* Find(const char* typeName, unsigned int nameHash);
    // The same with the name already hashed (HashString). A nonzero flag skips the default table.
    cTunables* Find(unsigned int typeId, unsigned int nameHash, int omitDefault);
    // Searches by name alone and returns the raw index value.
    int FindValue(unsigned int nameHash);

private:
    class Table;

public:
    // The front end's own records, or 0 while they are not loaded.
    Table* GetFallback() const { return mFallback; }
    void ClearFallback();

private:
    friend cTunables* FindOrCreateTuningRecord(unsigned int typeId, unsigned int nameHash, Table* table);
    // Reads and parses one table, using the archive when one is open.
    int LoadTable(const char* name, Table*& table, int capacity);
    void CloseArchive();
    void OpenArchive(const char* name);
    void ReplaceTable(Table*& table, int capacity);
    void ClearPrimary();

    // Where the reader of a table is in its text.
    static const char* sParsePosition;

    Table* mDefault;
    Table* mFallback;
    Table* mPrimary;
    Table* mSecondary;       // 0x0C
    char mPad10[8];           // 0x10..0x17 between the table pointers and archive, layout unresolved
    HANDLE_def* mArchive;     // 0x18
};

extern cTunablesList* gTunablesList;

// Whether the list was created already.
inline bool cTunablesList::Exists()
{
    return gTunablesList != 0;
}

#endif
