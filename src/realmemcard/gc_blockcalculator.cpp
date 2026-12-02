// Both SN maps place these card block calculations in gc_blockcalculator.cpp.
// The ownership of the following function remains provisional.
#include "gc_blockcalculator.h"

namespace Realmc {

// Starts a fresh calculation before a card driver is assigned.
BlockCalculatorImp::BlockCalculatorImp() {
    mSectorSize = 0;
    Clear();
}

// Resets the calculation for the current driver and card sector size.
void BlockCalculatorImp::Init(GCDriver* driver, unsigned int sectorSize) {
    Clear();
    mDriver = driver;
    mSectorSize = sectorSize;
}

// Discards the block tally and count from the previous calculation.
void BlockCalculatorImp::Clear() {
    mBlocks = 0;
    mFileCount = 0;
    mUnk14 = 0;
}

// Adds the blocks required for one file to the current calculation.
void BlockCalculatorImp::SetFileInfo(const CardID& card, const FileInfo& file) {
    mBlocks += mDriver->GetFileBlocks(card, &file, 0);
    ++mFileCount;
    mUnk14 = 1;
}

// Releases the calculator through its base interface.
BlockCalculatorImp::~BlockCalculatorImp() {}

// Supplies the block total for all files added since the last reset.
unsigned int BlockCalculatorImp::GetResult() {
    return mBlocks;
}

}
