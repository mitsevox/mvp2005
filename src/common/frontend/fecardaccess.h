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

    // What is done with the file. With a NAMED one the settings have its name, and nobody types it.
    enum {
        ACTION_LOAD,
        ACTION_SAVE,
        ACTION_DELETE,
        ACTION_UNK3, // has a title of its own
        ACTION_LOAD_NAMED,
        ACTION_SAVE_NAMED,
        ACTION_NONE
    };

    // The parts of the database a file can hold.
    enum {
        SECTION_OPTIONS = 0x10,
        SECTIONS_SETTINGS = 0x11,
        SECTION_PROFILE = 0x200000,
        SECTIONS_SEASON = 0x3000000
    };

protected:
    void WriteData();
    void ReadData();
    void Prepare();
    void Release(bool forNewData);

    cRecordCallbackDriver* mDriver;
    int mAction;
    unsigned short mFileName[16];
    int mSections; // 0x28 which parts of the database are carried over
    int mUnk2C;
    char* mIcon; // 0x30
    int mIconSize;
    char* mBanner; // 0x38
    int mBannerSize;
    char* mData; // 0x40 what is written or was read
    unsigned int mDataSize;
};

#endif
