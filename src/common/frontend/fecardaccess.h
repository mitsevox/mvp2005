// fecardaccess.h: what a menu screen needs to save to the memory card and load from it. The code is
// in the front end's object; the path and the names are ours (evidence.tsv).
#ifndef FECARDACCESS_H
#define FECARDACCESS_H

class cRecordCallbackDriver;

// The second base class of the screens that use the memory card: the driver, the data that is
// carried over, and the banner and the icon that the card's own menu shows. In progress.
class cFECardAccess {
public:
    // The banner and the icon come from the menus' miscellaneous archive, which is loaded first
    // unless it already is.
    cFECardAccess(bool archiveLoaded); // 0x80134E38
    virtual ~cFECardAccess();          // 0x80134EC8

private:
    cRecordCallbackDriver* mDriver;
    char mPad04[0x24]; // Not read by the code matched so far.
    int mSections;     // 0x28 which parts of the database are carried over
    int mUnk2C;
    char* mBanner;     // 0x30
    int mBannerSize;
    char* mIcon;       // 0x38
    int mIconSize;
    char* mData;       // 0x40 what is written or was read
    unsigned int mDataSize;
};

#endif
