// fecardaccess.cpp: what a menu screen needs to save to the memory card and load from it. See
// fecardaccess.h.
#include "common/frontend/fecardaccess.h"

#include "common/assetmanager/assetmanager.h"
#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "common/database/season.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/memorycard/recordcallbackdriver.h"

void LoadFrontendMiscBuffer();
void ReleaseFrontendMiscBuffer();

// Makes the driver, and loads the archive that has the banner and the icon.
cFECardAccess::cFECardAccess(bool archiveLoaded)
    : mDriver(0), mAction(ACTION_NONE), mSections(SECTIONS_SETTINGS), mUnk2C(0), mIcon(0),
      mIconSize(0), mBanner(0), mBannerSize(0), mData(0), mDataSize(0) {
    mDriver = new ((cMemHeap*)0x100) cRecordCallbackDriver;
    if (!archiveLoaded)
        LoadFrontendMiscBuffer();
}

// Gives everything back.
cFECardAccess::~cFECardAccess() {
    Release(false);
    if (mDriver) {
        delete mDriver;
        mDriver = 0;
    }
}

// Puts the chosen parts of the database into the buffer, to be saved.
void cFECardAccess::WriteData() {
    DatabaseBufferWriter writer;
    lbl_8061930C->TransferSections(mData, mDataSize, mSections, mUnk2C, writer);
}

// Takes what was loaded out of the buffer. A season replaces the one that is played, with its logos.
void cFECardAccess::ReadData() {
    if (mSections & SECTIONS_SEASON) {
        ReleaseMenuLogos();
        cSeason::Get()->Load(mData, mDataSize, mSections, mUnk2C);
        ReloadMenuLogos();
    } else {
        DatabaseBufferReader reader;
        lbl_8061930C->TransferSections(mData, mDataSize, mSections, mUnk2C, reader);
    }
}

// Makes the buffer, loads the icon and the banner, and tells the driver where the three are.
void cFECardAccess::Prepare() {
    Release(true);
    cOnDemandManager::Get()->ReleaseFinished();
    mData = lbl_8061930C->AllocateTransferScratch(&mDataSize, mSections);
    if (!mIcon)
        mIcon = (char*)LoadResource("saveico.tpl", 0x100, 10, &mIconSize);
    if (!mBanner)
        mBanner = (char*)LoadResource("saveban.tpl", 0x100, 10, &mBannerSize);
    mDriver->SetRegion(mData, mDataSize, 1);
    mDriver->SetRegion(mIcon, mIconSize, 2);
    mDriver->SetRegion(mBanner, mBannerSize, 3);
}

// Gives the buffer back, and the pictures too unless there is more to save or load.
void cFECardAccess::Release(bool forNewData) {
    if (!forNewData) {
        if (mIcon) {
            ReleaseResourceArchiveBuffer(mIcon, 10);
            mIcon = 0;
            mIconSize = 0;
        }
        if (mBanner) {
            ReleaseResourceArchiveBuffer(mBanner, 10);
            mBanner = 0;
            mBannerSize = 0;
        }
        ReleaseFrontendMiscBuffer();
    }
    if (mData) {
        delete[] mData;
        mData = 0;
        mDataSize = 0;
    }
}
