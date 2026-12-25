// ownerstadium.h: the ballpark that the user designs in owner mode: how it looks, and the parts
// that can be built up. Names are ours (evidence.tsv).
#ifndef OWNERSTADIUM_H
#define OWNERSTADIUM_H

#include "common/database/owneritems.h"

class DatabaseBufferTransfer;
class cOwnerLedger;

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

// The most levels that an upgrade can have.
enum { kMaxUpgradeLevels = 6 };

// A part of the ballpark that is built up level by level. In progress: what the last four virtual
// functions are for is unknown.
class cStadiumUpgradeBase : public cOwnerItems {
public:
    struct Description {
        Description() : mText(0) {}

        int mText; // text id
    };

    cStadiumUpgradeBase(cOwnerLedger* ledger, int account, float resaleRate, short name);
    virtual ~cStadiumUpgradeBase() {}
    virtual int GetLevel() = 0;
    virtual int GetNextLevel() = 0;
    virtual float GetTotalYearlyCost(int level) = 0;
    virtual void BuyLevel(int level, float price, float yearlyCost) = 0;
    virtual void SellLevel(int level) = 0;
    virtual int Unk70() { return 0; }
    virtual int Unk78() { return 0; }
    virtual void BuyFirstLevel() {}
    virtual void Unk88() {}

    // Adds the next level. The price and the yearly cost are in millions.
    void AddLevel(int name, int description, float price, float yearlyCost, int limit);
    int IsLevelValid(int level);
    Description* GetDescription(int level);
    int GetLevelCount() const { return mLevelCount; }
    float GetLevelResaleValue(int level);

protected:
    Description mDescriptions[kMaxUpgradeLevels]; // 0x20
    int mLevelCount;                              // 0x38
};

class cStadiumUpgrade : public cStadiumUpgradeBase {
public:
    cStadiumUpgrade(cOwnerLedger* ledger, int account, float resaleRate, int name);
    virtual ~cStadiumUpgrade() {}
    virtual void Reset();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual int GetLevel();
    virtual int GetNextLevel();
    virtual float GetTotalYearlyCost(int level);
    virtual void BuyLevel(int level, float price, float yearlyCost);
    virtual void SellLevel(int level);
    virtual int Unk70() { return 1; }
    virtual int Unk78() {}
    virtual void BuyFirstLevel();

private:
    int mLevel; // 0x3C
};

const int kNumSeatSections = 5;
enum eSeatSection {
    SEATS_LOWER_DECK,
    SEATS_UPPER_DECK,
    SEATS_FIELD,
    SEATS_OUTFIELD,
    SEATS_LUXURY_BOXES
};

// The seats of the five sections.
class cSeatSections : public cOwnerItems {
public:
    cSeatSections(cOwnerLedger* ledger, float resaleRate, int name);
    virtual ~cSeatSections() {}
    virtual void Reset();
};

// The stands. Every level adds seats to some of the sections.
class cSeatingUpgrade : public cStadiumUpgrade {
public:
    cSeatingUpgrade(cOwnerLedger* ledger, int account, float resaleRate, int name);
    virtual ~cSeatingUpgrade();
    virtual void Reset();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void BuyLevel(int level, float price, float yearlyCost);
    virtual void SellLevel(int level);
    virtual void BuyFirstLevel();

    int GetSectionSeats(int section);
    // How many people the ballpark holds at a level.
    int GetCapacity(int level);

private:
    cSeatSections* mSections;                       // 0x40 owned
    int mSeats[kMaxUpgradeLevels][kNumSeatSections]; // 0x44 what each level adds
};

// The order of the options, and of the upgrades, that the screens use.
const int kNumStadiumParts = 13;
const int kNumStadiumUpgrades = 6;

// The user's own ballpark. In progress: the choices with "mUnk" names are colors or textures.
class cOwnerStadium {
public:
    cOwnerStadium(cOwnerLedger* ledger);
    virtual ~cOwnerStadium() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    // Goes back to an unnamed ballpark with the first level of every upgrade.
    void SetDefaults();
    void ResetState();
    void CheckFullyUpgraded();
    void SetStoredKey(int key);
    // The key of the ballpark in the database.
    int GetStoredKey() const { return mStoredKey; }
    cStadiumOptions* GetOptions(int index);
    cStadiumUpgrade* GetUpgrade(int index);
    // The part of the upgrades that has been built, from 0 to 1.
    float GetRating();
    int IsBuilt() const { return mIsBuilt; }
    int IsFullyUpgraded() const { return mIsFullyUpgraded; }

private:
    cStadiumNames mName;             // 0x000
    cStadiumOptionList mBackground;  // 0x080
    cStadiumOptionList mWallHeight;  // 0x0A4
    cStadiumOptionList mUnkC8;       // 0x0C8
    cStadiumOptionList mUnkEC;       // 0x0EC
    cStadiumOptionList mUnk110;      // 0x110
    cStadiumOptionList mUnk134;      // 0x134
    cStadiumOptionList mUnk158;      // 0x158
    cStadiumOptionList mGrass;       // 0x17C
    cStadiumOptionList mMowPattern;  // 0x1A0
    cStadiumOptionList mDirt;        // 0x1C4
    cStadiumOptionList mBattersBox;  // 0x1E8
    cStadiumOptionList mFieldLogo;   // 0x20C
    cStadiumUpgrade mScoreboard;     // 0x230
    cStadiumUpgrade mCelebration;    // 0x270
    cStadiumUpgrade mLighting;       // 0x2B0
    cStadiumUpgrade mLogo;           // 0x2F0
    cStadiumUpgrade mRestaurant;     // 0x330
    cSeatingUpgrade mSeats;          // 0x370
    int mIsBuilt;                    // 0x42C
    int mIsFullyUpgraded;            // 0x430
    int mStoredKey;                  // 0x434
};

#endif
