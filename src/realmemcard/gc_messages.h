// gc_messages.h: how the card library makes a dialog out of a reply. Only the library's own files read it:
// its format strings are in each of them and in none of the game's. The file name is ours.
#ifndef REALMEMCARD_GC_MESSAGES_H
#define REALMEMCARD_GC_MESSAGES_H

#include "gc_interface.h"

// The letters of the two card slots, as they stand in a dialog. Every file has its own copy.
static unsigned short sSlotLetterA[2] = {'A', 0};
static unsigned short sSlotLetterB[2] = {'B', 0};

namespace Realmc {

inline void GCMessage::LC_SetMessage(int message, int options, int taskID) {
    Clear();
    mTaskID = kReplyMessage;
    mData.mLocalizationID = message;
    mFormatArgCount = 0;
    LC_SetOptions(options, taskID, 0);
}

inline void GCMessage::LC_SetMessage(int message, int options, int taskID, int slot) {
    Clear();
    mTaskID = kReplyMessage;
    mData.mLocalizationID = message;
    mFormatArgCount = 1;
    mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
    LC_SetOptions(options, taskID, "s");
}

inline void GCMessage::LC_SetMessage(int message, int options, int slot, const unsigned short* text1,
                                     int taskID) {
    Clear();
    mTaskID = kReplyMessage;
    mData.mLocalizationID = message;
    mFormatArgCount = 2;
    mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
    mFormatArgs[1] = (unsigned int)text1;
    LC_SetOptions(options, taskID, "ss");
}

inline void GCMessage::LC_SetMessage(int message, int options, int taskID, const unsigned short* text1,
                                     const unsigned short* text2, int slot) {
    Clear();
    mTaskID = kReplyMessage;
    mData.mLocalizationID = message;
    mFormatArgCount = 3;
    mFormatArgs[0] = (unsigned int)text1;
    mFormatArgs[1] = (unsigned int)text2;
    mFormatArgs[2] = (unsigned int)GetSlotLetter(slot);
    LC_SetOptions(options, taskID, "sss");
}

inline void GCMessage::LC_SetMessage(int message, int options, int taskID, const unsigned short* text1,
                                     const unsigned short* text2, const unsigned short* text3, int slot) {
    Clear();
    mTaskID = kReplyMessage;
    mData.mLocalizationID = message;
    mFormatArgCount = 4;
    mFormatArgs[0] = (unsigned int)text1;
    mFormatArgs[1] = (unsigned int)text2;
    mFormatArgs[2] = (unsigned int)text3;
    mFormatArgs[3] = (unsigned int)GetSlotLetter(slot);
    LC_SetOptions(options, taskID, "ssss");
}

inline void GCMessage::LC_SetMessage(int message, int options, int slot, const unsigned short* text1,
                                     int number1, int number2, int taskID) {
    Clear();
    mTaskID = kReplyMessage;
    mData.mLocalizationID = message;
    mFormatArgCount = 4;
    mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
    mFormatArgs[1] = (unsigned int)text1;
    mFormatArgs[2] = number1;
    mFormatArgs[3] = number2;
    LC_SetOptions(options, taskID, "ssdd");
}

inline void GCMessage::LC_SetMessage(int message, int options, int slot, const unsigned short* text1,
                                     int number1, int number2, const unsigned short* text2,
                                     int number3, int number4, int taskID) {
    Clear();
    mTaskID = kReplyMessage;
    mData.mLocalizationID = message;
    mFormatArgCount = 7;
    mFormatArgs[0] = (unsigned int)GetSlotLetter(slot);
    mFormatArgs[1] = (unsigned int)text1;
    mFormatArgs[2] = number1;
    mFormatArgs[3] = number2;
    mFormatArgs[4] = (unsigned int)text2;
    mFormatArgs[5] = number3;
    mFormatArgs[6] = number4;
    LC_SetOptions(options, taskID, "ssddsdd");
}

} // namespace Realmc

#endif
