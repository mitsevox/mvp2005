// Runs the card requests that talk to the player, and builds their dialogs. EA's name for this
// file is unknown.
#include "gc_interface.h"
#include "locale.h"

#include <string.h>

extern const unsigned short lbl_806EEA58[2];
extern const unsigned short lbl_806EEA5C[2];

namespace Realmc {

// A card prompt uses the slot's single-letter label in its localized message.
const unsigned short* GCMessage::GetSlotLetter(int channel) {
    if (channel == 1) {
        return lbl_806EEA5C;
    }
    return lbl_806EEA58;
}

// Resolves the offered buttons and formats the card prompt and button text.
void GCMessage::LC_SetOptions(int options, int taskID, char* format) {
    int optionIDs[16];
    memset(optionIDs, 0, sizeof(optionIDs));
    int count = 0;

    if (options & 1) {
        optionIDs[count++] = 3;
    }
    if (options & 2) {
        optionIDs[count++] = 7;
    }
    if (options & 4) {
        optionIDs[count++] = 4;
    }
    if (options & 8) {
        optionIDs[count++] = 9;
    }
    if ((options & 0x10) && taskID == kTaskTrcStartGame) {
        optionIDs[count++] = 6;
    }
    if (options & 0x20) {
        optionIDs[count++] = 8;
    }
    if (options & 0x40) {
        optionIDs[count++] = 7;
    }
    if (options & 0x100) {
        optionIDs[count++] = 11;
    }
    if (options & 0x80) {
        optionIDs[count++] = 10;
    }
    if (options & 0x200) {
        optionIDs[count++] = 12;
    }

    mOptionCount = count;
    mOptionIDs[0] = optionIDs[0];
    mOptionIDs[1] = optionIDs[1];
    mOptionIDs[2] = optionIDs[2];
    mOptionIDs[3] = optionIDs[3];

    switch (mFormatArgCount) {
    case 0:
        mLocalizedMessage = Locale::GetString(mLocalizationID, 0);
        break;
    case 1:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0]);
        break;
    case 2:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1]);
        break;
    case 3:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2]);
        break;
    case 4:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2],
                                          mFormatArgs[3]);
        break;
    case 7:
        mLocalizedMessage = Locale::GetString(mLocalizationID, format, mFormatArgs[0], mFormatArgs[1], mFormatArgs[2],
                                          mFormatArgs[3], mFormatArgs[4], mFormatArgs[5], mFormatArgs[6]);
        break;
    }

    count = mOptionCount;
    if (count > 0) {
        mOptionText[0] = Locale::GetString(mOptionIDs[0], 0);
    }
    if (count > 1) {
        mOptionText[1] = Locale::GetString(mOptionIDs[1], 0);
    }
    if (count > 2) {
        mOptionText[2] = Locale::GetString(mOptionIDs[2], 0);
    }
    if (count > 3) {
        mOptionText[3] = Locale::GetString(mOptionIDs[3], 0);
    }
}

}
