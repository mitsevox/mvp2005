#ifndef REALMEMCARD_GC_BLOCKCALCULATOR_H
#define REALMEMCARD_GC_BLOCKCALCULATOR_H

namespace Realmc {

class CardID;
class FileInfo;

// Memory-card driver interface. Only its block-query declaration is recovered here.
class GCDriver {
public:
    unsigned int GetFileBlocks(const CardID& card, const FileInfo* file, unsigned int* bytes);
};

// Block requirements for a group of memory-card files, from the retail virtual tables.
class BlockCalculator {
public:
    virtual void Clear() = 0;
    virtual unsigned int GetResult() = 0;
    virtual void SetFileInfo(const CardID& card, const FileInfo& file) = 0;
    virtual ~BlockCalculator() {}
};

// GameCube implementation. Its fields are recovered from the target's constructor and virtual methods.
class BlockCalculatorImp : public BlockCalculator {
public:
    BlockCalculatorImp();
    void Init(GCDriver* driver, unsigned int sectorSize);
    virtual void Clear();
    virtual unsigned int GetResult();
    virtual void SetFileInfo(const CardID& card, const FileInfo& file);
    virtual ~BlockCalculatorImp();

private:
    GCDriver* mDriver;
    unsigned int mBlocks;
    unsigned int mFileCount;
    unsigned int mSectorSize;
    unsigned int mUnk14; // Meaning of the word set on the first file is unresolved.
};

}

#endif
