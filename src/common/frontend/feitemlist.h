// feitemlist.h: the entries a text list or shape list steps through. The class and method names are
// ours (evidence.tsv).
#ifndef FEITEMLIST_H
#define FEITEMLIST_H

// The all-star teams, which come after the teams of the leagues.
enum {
    ALL_STARS_AWAY = 122,
    ALL_STARS_HOME = 123
};

// How many entries a list has and which one shows. The list elements derive from it and keep the
// entries themselves, each with a value. The lists of teams on the menu screens are such lists too:
// the value is the team, and only the teams of one league are in the list at a time. In progress.
class cFEItemList {
public:
    cFEItemList(bool wraps);

    // Step to the next or previous entry; at the end a list that wraps starts over.
    virtual bool Next();
    virtual bool Previous();
    virtual void Remove(int index) = 0;
    virtual void RemoveValue(int value) = 0;
    virtual int GetIndex() { return mIndex; }
    virtual void SetIndex(int index);
    // The entry with this value, or -1.
    virtual int FindValue(int value) = 0;
    virtual void SelectValue(int value) = 0;
    virtual void SetValueAt(int index, int value) = 0;
    virtual int GetValueAt(int index) = 0;
    // The value of the entry that shows.
    virtual int GetValue() = 0;
    virtual void SetValue(int value) = 0;
    virtual int GetCount() { return mCount; }
    virtual void SetCount(int count) { mCount = count; }
    virtual void Clear();
    virtual void SetHasTeams(bool hasTeams) { mHasTeams = hasTeams; }
    virtual void AddTeam(int team) = 0;
    virtual void AddTeamByKey(unsigned int key) = 0;
    virtual bool HasTeams() { return mHasTeams; }
    // Shows a team, and with it the teams of its league.
    virtual void SelectTeam(unsigned int key, bool byTable);
    // Shows a team that is in the list already.
    void SelectTeamByKey(unsigned int key) { SelectValue(key); }
    int FindTeamKey(unsigned int key) { return FindValue(key); }
    unsigned int GetTeamKey() { return GetValue(); }
    unsigned int GetTeamKeyAt(int index) { return GetValueAt(index); }
    // Puts another team in the place of the entry that shows.
    void SetTeamKey(unsigned int key) { SetValue(key); }
    virtual int GetTeam() { return GetValue(); }
    // Fills the list with the teams of the league, in the order of the teams or of a table.
    virtual void AddTeams(bool byTable) = 0;

    // Fills the list with the teams of another league, 0 for the majors to 3 for Single-A, and shows
    // the one that showed there last.
    void SetLeague(int league, bool byTable); // 0x800D0074
    int GetLeague() const { return mLeague; }
    void SetFollowsOrganization(int value) { mFollowsOrganization = value; }
    // Fills the list once more when the teams outside the league tables come in or go.
    void SetExtraTeams(bool extraTeams)
    {
        mExtraTeams = extraTeams;
        AddTeams(false);
    }

protected:
    bool HasExtraTeams() const { return mExtraTeams; }
    bool Wraps() const { return mWraps; }

private:
    int mIndex;
    int mCount;
    unsigned int mWraps : 1;
    unsigned int mHasTeams : 1;   // the layout wants the list filled with teams
    unsigned int mExtraTeams : 1; // the teams outside the league tables can be in the list
    unsigned int mUnkBit3 : 1;
    unsigned int mUnkBits : 28;
    int mLeague;
    int mLastValues[4]; // By league.
    int mFollowsOrganization;
};

#endif
