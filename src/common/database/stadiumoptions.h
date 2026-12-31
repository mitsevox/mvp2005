// stadiumoptions.h: what the user chooses about the looks of the ballpark in owner mode. Names are
// ours (evidence.tsv).
#ifndef STADIUMOPTIONS_H
#define STADIUMOPTIONS_H

class DatabaseBufferTransfer;

// One thing to choose about the ballpark. The choices are text ids.
class cStadiumOptions {
public:
    cStadiumOptions() : mTitle(0), mCount(0), mSelection(0) {}
    virtual ~cStadiumOptions() {}
    virtual int Count() { return mCount; }
    virtual int GetOption(int index) = 0;
    virtual int GetSelection() { return mSelection; }
    virtual void SelectFirst();
    virtual void AddOption(int option) = 0;
    // Keeps the selection if there is no such option.
    virtual void SetSelection(int index)
    {
        if (index >= 0 && index < Count())
            mSelection = index;
    }
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void SetTitle(int title) { mTitle = title; }
    int GetTitle() const { return mTitle; }

protected:
    int GetStoredOption(const int* options, int index);

    int mTitle; // text id
    int mCount;
    int mSelection;
};

const int kNumStadiumNames = 17;

// The ballpark's name. The first option is a name that the user types.
class cStadiumNames : public cStadiumOptions {
public:
    cStadiumNames();
    virtual ~cStadiumNames() {}
    virtual int GetOption(int index);
    virtual void SelectFirst();
    virtual void AddOption(int option);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void SetTypedName(const unsigned short* name);
    void ClearTypedName();
    const unsigned short* GetTypedName() const { return mTypedName; }

private:
    unsigned short mTypedName[21];  // 0x10
    int mOptions[kNumStadiumNames]; // 0x3C
};

const int kMaxStadiumOptions = 4;

// Up to four looks for one part of the ballpark.
class cStadiumOptionList : public cStadiumOptions {
public:
    cStadiumOptionList();
    virtual ~cStadiumOptionList() {}
    virtual int GetOption(int index);
    virtual void AddOption(int option);

private:
    char mUnk10[4];
    int mOptions[kMaxStadiumOptions]; // 0x14
};

#endif
