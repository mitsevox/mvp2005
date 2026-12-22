#ifndef REALMEMCARD_GC_BLOCKCALCULATOR_H
#define REALMEMCARD_GC_BLOCKCALCULATOR_H

#include "gc_driver.h"

namespace Realmc {

// Block requirements for a group of memory-card files, from the retail virtual tables.
class BlockCalculator {
public:
    virtual void Clear() = 0;
    virtual unsigned int GetResult() = 0;
    virtual void SetFileInfo(const CardID& card, const FileInfo& file) = 0;
    virtual ~BlockCalculator() {}
};

// In progress. The GameCube implementation counts files and their required blocks.
class BlockCalculatorImp : public BlockCalculator {
public:
    BlockCalculatorImp();
    void Init(GCDriver* driver, unsigned int sectorSize);
    virtual void Clear();
    virtual void SetFileInfo(const CardID& card, const FileInfo& file);
    virtual ~BlockCalculatorImp() {}

    // Supplies the block total for all files added since the last reset.
    virtual unsigned int GetResult() {
        return mBlocks;
    }

private:
    GCDriver* mDriver;
    unsigned int mBlocks;
    unsigned int mFileCount;
    unsigned int mSectorSize;
    unsigned int mUnk14; // Meaning of the word set when a file is added is unresolved.
};

}

#endif
